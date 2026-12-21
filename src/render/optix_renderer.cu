#include "optix_renderer.h"
#include "optix_context.h"
#include "frame_params.h"

#include <optix_stubs.h>
#include <optix_stack_size.h>
#include <fstream>
#include <sstream>
#include <string>

namespace futaba {

namespace {

struct alignas(OPTIX_SBT_RECORD_ALIGNMENT) SbtRecord {
    char header[OPTIX_SBT_RECORD_HEADER_SIZE];
};

struct OptixRenderer {
    OptixModule             module   = nullptr;
    OptixProgramGroup       groups[3] = {};
    OptixPipeline           pipeline = nullptr;
    OptixShaderBindingTable sbt      = {};
    CUdeviceptr             d_params = 0;
    bool                    ready    = false;

    explicit OptixRenderer(const char* entry) {
        std::ifstream file(FUTABA_OPTIX_PTX);
        if (!file) {
            std::fprintf(stderr, "OptiX: cannot open %s\n", FUTABA_OPTIX_PTX);
            return;
        }
        std::stringstream ss;
        ss << file.rdbuf();
        const std::string ptx = ss.str();

        OptixModuleCompileOptions moduleOptions = {};
        OptixPipelineCompileOptions pipelineOptions = {};
        pipelineOptions.traversableGraphFlags            = OPTIX_TRAVERSABLE_GRAPH_FLAG_ALLOW_SINGLE_LEVEL_INSTANCING;
        pipelineOptions.numPayloadValues                 = 5;
        pipelineOptions.numAttributeValues               = 2;
        pipelineOptions.pipelineLaunchParamsVariableName = "params";
        pipelineOptions.usesPrimitiveTypeFlags           = (unsigned int)OPTIX_PRIMITIVE_TYPE_FLAGS_TRIANGLE;

        char   log[4096];
        size_t logSize = sizeof(log);
        if (optixModuleCreate(optixContext(), &moduleOptions, &pipelineOptions, ptx.c_str(), ptx.size(),
                              log, &logSize, &module) != OPTIX_SUCCESS) {
            std::fprintf(stderr, "OptiX module: %s\n", log);
            return;
        }

        OptixProgramGroupDesc desc[3] = {};
        desc[0].kind                         = OPTIX_PROGRAM_GROUP_KIND_RAYGEN;
        desc[0].raygen.module                = module;
        desc[0].raygen.entryFunctionName     = entry;
        desc[1].kind                         = OPTIX_PROGRAM_GROUP_KIND_MISS;
        desc[1].miss.module                  = module;
        desc[1].miss.entryFunctionName       = "__miss__none";
        desc[2].kind                         = OPTIX_PROGRAM_GROUP_KIND_HITGROUP;
        desc[2].hitgroup.moduleCH            = module;
        desc[2].hitgroup.entryFunctionNameCH = "__closesthit__triangle";

        OptixProgramGroupOptions groupOptions = {};
        logSize = sizeof(log);
        OPTIX_CHECK(optixProgramGroupCreate(optixContext(), desc, 3, &groupOptions, log, &logSize, groups));

        OptixPipelineLinkOptions linkOptions = {};
        linkOptions.maxTraceDepth = 1;
        logSize = sizeof(log);
        OPTIX_CHECK(optixPipelineCreate(optixContext(), &pipelineOptions, &linkOptions, groups, 3,
                                        log, &logSize, &pipeline));

        OptixStackSizes stackSizes = {};
        for (OptixProgramGroup group : groups)
            OPTIX_CHECK(optixUtilAccumulateStackSizes(group, &stackSizes, pipeline));
        unsigned int fromTraversal, fromState, continuation;
        OPTIX_CHECK(optixUtilComputeStackSizes(&stackSizes, 1, 0, 0, &fromTraversal, &fromState, &continuation));
        OPTIX_CHECK(optixPipelineSetStackSize(pipeline, fromTraversal, fromState, continuation, 2));

        SbtRecord records[3];
        for (int i = 0; i < 3; ++i)
            OPTIX_CHECK(optixSbtRecordPackHeader(groups[i], &records[i]));
        CUdeviceptr d_records = 0;
        CUDA_CHECK(cudaMalloc((void**)&d_records, sizeof(records)));
        CUDA_CHECK(cudaMemcpy((void*)d_records, records, sizeof(records), cudaMemcpyHostToDevice));

        sbt.raygenRecord                = d_records;
        sbt.missRecordBase              = d_records + sizeof(SbtRecord);
        sbt.missRecordStrideInBytes     = sizeof(SbtRecord);
        sbt.missRecordCount             = 1;
        sbt.hitgroupRecordBase          = d_records + 2 * sizeof(SbtRecord);
        sbt.hitgroupRecordStrideInBytes = sizeof(SbtRecord);
        sbt.hitgroupRecordCount         = 1;

        CUDA_CHECK(cudaMalloc((void**)&d_params, sizeof(FrameParams)));
        ready = true;
    }
};

OptixRenderer& rendererFor(IntegratorType type) {
    if (type == IntegratorType::Path) {
        static OptixRenderer path("__raygen__path");
        return path;
    }
    if (type == IntegratorType::VolPath) {
        static OptixRenderer volpath("__raygen__volpath");
        return volpath;
    }
    static OptixRenderer diagnostic("__raygen__diagnostic");
    return diagnostic;
}

} // namespace

bool launchOptix(const FrameParams& params) {
    OptixRenderer& renderer = rendererFor(params.settings.integrator);
    if (!renderer.ready)
        return false;

    CUDA_CHECK(cudaMemcpy((void*)renderer.d_params, &params, sizeof(FrameParams), cudaMemcpyHostToDevice));
    OPTIX_CHECK(optixLaunch(renderer.pipeline, 0, renderer.d_params, sizeof(FrameParams), &renderer.sbt,
                            (unsigned int)params.width, (unsigned int)params.height, 1));
    CUDA_CHECK(cudaGetLastError());
    CUDA_CHECK(cudaDeviceSynchronize());
    return true;
}

} // namespace futaba
