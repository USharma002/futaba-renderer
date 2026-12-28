#pragma once

#include <string>

namespace futaba {

// Settings for a render without the GUI. 0 or empty means "use the scene's value".
struct OfflineOptions {
    std::string scenePath;
    std::string outputPath;
    int         spp        = 0;
    int         maxDepth   = 0;   // -1 is unlimited
    int         width      = 0;
    int         height     = 0;
    std::string integrator;
    std::string lightSampler;     // uniform, power or bvh; empty is power
};

// Loads the scene, renders it at the film resolution and saves an EXR.
// Returns false (after printing the reason) if anything failed.
bool renderOffline(const OfflineOptions& options);

} // namespace futaba
