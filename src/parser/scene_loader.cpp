#include "scene_loader.h"
#include "scene_parser.h"
#include "text_reader.h"
#include "xml_reader.h"

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <map>

namespace futaba {

// Line of a character offset in the file's text, counted from 1
static int lineNumber(const std::string& text, ptrdiff_t offset) {
    const ptrdiff_t end = std::min<ptrdiff_t>(offset, (ptrdiff_t)text.size());
    return 1 + (int)std::count(text.begin(), text.begin() + end, '\n');
}

static void removeDuplicates(std::vector<std::string>& messages) {
    std::vector<std::string> unique;
    for (const std::string& m : messages)
        if (std::find(unique.begin(), unique.end(), m) == unique.end())
            unique.push_back(m);
    messages = unique;
}

bool loadScene(const std::string& xmlPath, LoadedScene& out, std::string& error) {
    out = LoadedScene();

    // The text is kept to turn error offsets into line numbers
    std::string text;
    try {
        text = readFile(xmlPath);
    } catch (const std::exception& e) {
        error = e.what();
        return false;
    }

    pugi::xml_document doc;
    const pugi::xml_parse_result result = doc.load_buffer(text.data(), text.size());
    if (!result) {
        error = "XML parse error at line " + std::to_string(lineNumber(text, result.offset)) + ": " +
                result.description();
        return false;
    }

    const pugi::xml_node root = doc.child("scene");
    if (!root) {
        error = "Root element is not <scene>";
        return false;
    }
    substituteDefaults(root);

    SceneParser parser(std::filesystem::path(xmlPath).parent_path(), out);
    parser.collectIds(root);
    parser.decodeImagesAhead(root);

    for (const pugi::xml_node& node : root.children()) {
        try {
            parser.parseTopLevel(node);
        } catch (const std::exception& e) {
            error = "<" + std::string(node.name()) + "> at line " +
                    std::to_string(lineNumber(text, node.offset_debug())) + ": " + e.what();
            return false;
        }
    }

    removeDuplicates(out.warnings);

    if (out.instances.empty()) {
        error = "Scene contains no geometry.";
        return false;
    }
    return true;
}

// "diffuse 3, mirror 1"
static std::string countList(const std::map<std::string, int>& counts) {
    std::string text;
    for (const auto& [name, n] : counts) {
        if (!text.empty())
            text += ", ";
        text += name + " " + std::to_string(n);
    }
    return text;
}

static void printMedia(const LoadedScene& s) {
    int boundaries = 0;
    for (const MeshInstance& inst : s.instances)
        boundaries += inst.medium.isMediumTransition();

    int grids = 0;
    for (const Medium& medium : s.media)
        grids += medium.type == MEDIUM_ID_GRID;

    printf("  Media      %zu homogeneous, %d grid, %d boundary meshes\n", s.media.size() - grids, grids, boundaries);

    for (const Medium& medium : s.media) {
        if (medium.type != MEDIUM_ID_GRID)
            continue;
        const DensityGrid& g = medium.grid;
        printf("             grid %dx%dx%d, max density %.3g, bounds (%.4g, %.4g, %.4g) to (%.4g, %.4g, %.4g)\n",
               g.resolution.x, g.resolution.y, g.resolution.z, g.maxDensity,
               g.bounds.min.x, g.bounds.min.y, g.bounds.min.z, g.bounds.max.x, g.bounds.max.y, g.bounds.max.z);
        if (medium.emission.enabled)
            printf("             blackbody emission up to %.0f K, scale %.3g\n",
                   medium.emission.tableMaxKelvin, medium.emission.scale);
    }
}

static void printCamera(const LoadedScene& s) {
    if (!s.hasCamera) {
        printf("  Camera     none in the file\n");
        return;
    }
    printf("  Camera     vertical fov %.2f deg, film %dx%d, aperture %.3g, focus %.3g\n",
           s.camFov, s.filmWidth, s.filmHeight, s.camAperture, s.camFocusDistance);

    const LensEffects& lens = s.camLensEffects;
    if (lens.distorts() || lens.chromatic())
        printf("  Lens       distortion k1 %.3g k2 %.3g, lateral %.3g/%.3g/%.3g, axial %.3g/%.3g/%.3g\n",
               lens.k1, lens.k2, lens.lateral.x, lens.lateral.y, lens.lateral.z,
               lens.axial.x, lens.axial.y, lens.axial.z);
}

void printSceneInfo(const LoadedScene& s, const std::string& xmlPath, double loadMs, LightSamplerType lightSampler) {
    static const char* bsdfNames[] = { "diffuse", "dielectric", "mirror", "conductor", "roughconductor",
                                       "plastic", "roughplastic", "roughdielectric", "thindielectric",
                                       "microfacet", "null", "diffusetransmission", "principled" };
    static const char* emitterNames[] = { "none", "area", "envmap", "point", "spot" };
    static const char* lightSamplerNames[] = { "uniform", "power", "bvh" };

    size_t withUVs = 0, withNormals = 0;
    for (const Mesh& mesh : s.meshes) {
        withUVs += mesh.hasVertexTexcoords ? mesh.faceCount : 0;
        withNormals += mesh.hasVertexNormals ? mesh.faceCount : 0;
    }

    std::map<std::string, int> bsdfCount;
    int albedoTex = 0, specularTex = 0, normalTex = 0, bumpTex = 0, twoSided = 0;
    for (const Material& m : s.materials) {
        ++bsdfCount[(size_t)m.type < std::size(bsdfNames) ? bsdfNames[m.type] : "?"];
        albedoTex += m.albedoTex >= 0;
        specularTex += m.specularTex >= 0;
        normalTex += m.normalTex >= 0;
        bumpTex += m.bumpTex >= 0;
        twoSided += m.twoSided;
    }

    std::map<std::string, int> emitterCount;
    for (const Emitter& e : s.emitters)
        ++emitterCount[(size_t)e.type < std::size(emitterNames) ? emitterNames[(size_t)e.type] : "?"];

    printf("\nScene %s (loaded in %.0f ms)\n", std::filesystem::path(xmlPath).filename().string().c_str(), loadMs);
    printf("  Geometry   %zu triangles rendered, %zu stored with %zu vertices in %zu meshes, %zu instances "
           "(with UVs %zu, with vertex normals %zu)\n",
           s.renderedTriangleCount(), s.faces.size(), s.vertexPositions.size(), s.meshes.size(),
           s.instances.size(), withUVs, withNormals);
    printf("  Materials  %zu: %s\n", s.materials.size(), countList(bsdfCount).c_str());
    printf("             textured: albedo %d, specular %d, normal %d, bump %d; two-sided %d\n",
           albedoTex, specularTex, normalTex, bumpTex, twoSided);
    printf("  Textures   %zu, %.1f M texels (%.0f MB)\n", s.textures.size(),
           s.texels.size() / 1e6, s.texels.size() * sizeof(uint32_t) / (1024.0 * 1024.0));
    printf("  Emitters   %zu: %s\n", s.emitters.size(), s.emitters.empty() ? "none" : countList(emitterCount).c_str());
    printf("  Lights     %s light sampler\n",
           (size_t)lightSampler < std::size(lightSamplerNames) ? lightSamplerNames[(size_t)lightSampler] : "?");

    if (!s.media.empty())
        printMedia(s);

    if (s.environmentId >= 0) {
        const Emitter& env = s.emitters[s.environmentId];
        const Texture& image = s.textures[env.envmap.textureId];
        printf("  Sky        envmap %dx%d, scale %.3g\n", image.width, image.height, env.envmap.scale.x);
    }

    printCamera(s);

    if (s.sampleCount > 0 || s.maxDepth != 0 || !s.integrator.empty())
        printf("  Render     integrator %s, spp %d, max depth %d\n",
               s.integrator.empty() ? "-" : s.integrator.c_str(), s.sampleCount, s.maxDepth);

    if (!s.warnings.empty()) {
        printf("  Warnings\n");
        for (const std::string& w : s.warnings)
            printf("    - %s\n", w.c_str());
    }
    fflush(stdout);
}

} // namespace futaba
