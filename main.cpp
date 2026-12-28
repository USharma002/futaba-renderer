#include <nanogui/nanogui.h>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include "offline.h"
#include "viewer.h"

static void printUsage() {
    std::cout <<
        "Usage:\n"
        "  futaba                         open the viewer\n"
        "  futaba scene.xml               open the viewer with the scene loaded\n"
        "  futaba scene.xml -o out.exr    render without the viewer and save the image\n"
        "\n"
        "Options for -o (default: the scene's values):\n"
        "  --spp N            samples per pixel\n"
        "  --depth N          max path depth, -1 for unlimited\n"
        "  --width N          image width\n"
        "  --height N         image height\n"
        "  --integrator NAME  path, volpath, normals, ao, albedo, depth, phong, primitives, heatmap\n"
        "  --light-sampler NAME  uniform, power (default), bvh\n";
}

int main(int argc, char** argv) {
    futaba::OfflineOptions options;

    for (int i = 1; i < argc; ++i) {
        const char* arg  = argv[i];
        const bool  more = i + 1 < argc;
        if ((!strcmp(arg, "-h") || !strcmp(arg, "--help"))) {
            printUsage();
            return 0;
        }
        else if (!strcmp(arg, "-o") && more)           options.outputPath = argv[++i];
        else if (!strcmp(arg, "--spp") && more)        options.spp        = std::atoi(argv[++i]);
        else if (!strcmp(arg, "--depth") && more)      options.maxDepth   = std::atoi(argv[++i]);
        else if (!strcmp(arg, "--integrator") && more) options.integrator = argv[++i];
        else if (!strcmp(arg, "--light-sampler") && more) options.lightSampler = argv[++i];
        else if (!strcmp(arg, "--width") && more)      options.width     = std::atoi(argv[++i]);
        else if (!strcmp(arg, "--height") && more)     options.height     = std::atoi(argv[++i]);
        else if (arg[0] != '-' && options.scenePath.empty()) options.scenePath = arg;
        else {
            std::cerr << "Unknown or incomplete argument '" << arg << "'\n\n";
            printUsage();
            return 1;
        }
    }

    if (!options.outputPath.empty()) {
        if (options.scenePath.empty()) {
            std::cerr << "-o needs a scene file\n\n";
            printUsage();
            return 1;
        }
        return futaba::renderOffline(options) ? 0 : 1;
    }

    try {
        nanogui::init();
        {
            futaba::Viewer viewer(800, 600);
            if (!options.scenePath.empty())
                viewer.loadScene(options.scenePath);
            viewer.run();
        }
        nanogui::shutdown();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return -1;
    }
    return 0;
}
