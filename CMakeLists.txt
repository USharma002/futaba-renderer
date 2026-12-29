cmake_minimum_required(VERSION 3.24)

if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES)
    set(CMAKE_CUDA_ARCHITECTURES 75 86 89)
endif()

project(futaba LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# Compiler flags
# ---------------------------------------------------------------------------
if(MSVC)
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/Ox> $<$<COMPILE_LANGUAGE:CXX>:/Ot>
                        $<$<COMPILE_LANGUAGE:CXX>:/Oi> $<$<COMPILE_LANGUAGE:CXX>:/Gy>
                        $<$<COMPILE_LANGUAGE:CXX>:/fp:fast> $<$<COMPILE_LANGUAGE:CXX>:/GL>)
    add_link_options(/OPT:REF /OPT:ICF /LTCG)
    # No /GL here: whole-program optimization breaks CUDA kernel registration.
    set(CMAKE_CUDA_FLAGS "${CMAKE_CUDA_FLAGS} -Xcompiler=\"/Ox /Ot /Oi /Gy /fp:fast\"")
else()
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-O3> $<$<COMPILE_LANGUAGE:CXX>:-ffast-math>
                        $<$<COMPILE_LANGUAGE:CXX>:-march=native>)
endif()

set(CMAKE_CUDA_FLAGS "${CMAKE_CUDA_FLAGS} -O3 --use_fast_math")

find_package(CUDAToolkit REQUIRED)

# ---------------------------------------------------------------------------
# Third-party
# ---------------------------------------------------------------------------
set(NANOGUI_BUILD_PYTHON   OFF CACHE BOOL "" FORCE)
set(NANOGUI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(NANOGUI_BUILD_SHARED   OFF CACHE BOOL "" FORCE)
add_subdirectory(ext/nanogui)

# ---------------------------------------------------------------------------
# Renderer
# ---------------------------------------------------------------------------
add_executable(futaba
    main.cpp

    src/render/renderer.cu
    src/render/offline.cpp

    src/parser/scene_loader.cpp
    src/parser/scene_parser.cpp
    src/parser/scene_parser_gltf.cpp
    src/parser/scene_parser_media.cpp
    src/parser/scene_parser_shapes.cpp
    src/parser/scene_parser_textures.cpp
    src/parser/xml_reader.cpp
    src/scene/scene_upload.cpp
    src/parser/obj_loader.cpp
    src/parser/ply_loader.cpp
    src/parser/gltf_loader.cpp
    src/parser/image_loader.cpp
    src/parser/nvdb_loader.cpp
    src/medium/blackbody.cpp
    src/films/bitmap.cpp

    src/gui/viewer.cpp
    src/gui/camera_controller.cpp
    src/gui/display.cpp
    src/gui/settings_panel.cpp
    src/gui/material_panel.cpp
    src/gui/axis_gizmo.cpp

    ext/pugixml/src/pugixml.cpp
)

target_include_directories(futaba PRIVATE
    src/accel
    src/bsdfs
    src/core
    src/denoiser
    src/emitters
    src/films
    src/frame
    src/gui
    src/integrator
    src/lightsamplers
    src/phase
    src/materials
    src/medium
    src/parser
    src/render
    src/sampler
    src/scene
    src/sensors
    src/shapes
    src/textures

    ext/pugixml/src
    ext/tinyexr
    ext/cgltf
    ext/nanovdb
    ext/nanogui/include
    ext/nanogui/ext/glfw/include
    ext/nanogui/ext/nanovg/src
    ext/nanogui/ext/nanovg/example
    ${NANOGUI_EXTRA_INCS}
)

target_compile_definitions(futaba PRIVATE ${NANOGUI_EXTRA_DEFS} FUTABA_ICON="${CMAKE_SOURCE_DIR}/assets/futaba-icon.png")

target_link_libraries(futaba PRIVATE nanogui CUDA::cudart)

# ---------------------------------------------------------------------------
# OptiX (required)
# ---------------------------------------------------------------------------
set(OPTIX_ROOT "C:/ProgramData/NVIDIA Corporation/OptiX SDK 9.0.0" CACHE PATH "OptiX SDK root")

if(EXISTS "${OPTIX_ROOT}/include/optix.h")
    message(STATUS "OptiX found: ${OPTIX_ROOT}")

    target_sources(futaba PRIVATE src/accel/optix_accel.cu src/render/optix_renderer.cu src/denoiser/denoiser.cu)
    target_include_directories(futaba PRIVATE "${OPTIX_ROOT}/include")
    target_link_libraries(futaba PRIVATE CUDA::cuda_driver)

    set(FUTABA_OPTIX_PTX "${CMAKE_BINARY_DIR}/futaba_optix.ptx")
    target_compile_definitions(futaba PRIVATE FUTABA_HAS_OPTIX FUTABA_OPTIX_PTX="${FUTABA_OPTIX_PTX}")

    get_target_property(FUTABA_INCLUDE_DIRS futaba INCLUDE_DIRECTORIES)
    set(FUTABA_PTX_INCLUDES)
    foreach(dir ${FUTABA_INCLUDE_DIRS})
        if(IS_ABSOLUTE "${dir}")
            list(APPEND FUTABA_PTX_INCLUDES "-I${dir}")
        else()
            list(APPEND FUTABA_PTX_INCLUDES "-I${CMAKE_SOURCE_DIR}/${dir}")
        endif()
    endforeach()

    file(GLOB_RECURSE FUTABA_DEVICE_HEADERS CONFIGURE_DEPENDS src/*.cuh src/*.h)
    get_filename_component(FUTABA_HOST_COMPILER_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)

    add_custom_command(
        OUTPUT  "${FUTABA_OPTIX_PTX}"
        COMMAND "${CMAKE_CUDA_COMPILER}" -ptx -arch=compute_75 -O3 --use_fast_math -std=c++17 -lineinfo
                -ccbin "${FUTABA_HOST_COMPILER_DIR}"
                ${FUTABA_PTX_INCLUDES}
                "${CMAKE_SOURCE_DIR}/src/render/optix_programs.cu" -o "${FUTABA_OPTIX_PTX}"
        DEPENDS src/render/optix_programs.cu ${FUTABA_DEVICE_HEADERS}
        COMMENT "Compiling OptiX programs to PTX"
        VERBATIM)
    add_custom_target(futaba_optix_ptx DEPENDS "${FUTABA_OPTIX_PTX}")
    add_dependencies(futaba futaba_optix_ptx)
else()
    message(FATAL_ERROR "OptiX SDK not found at '${OPTIX_ROOT}'. Set OPTIX_ROOT to the SDK folder.")
endif()
