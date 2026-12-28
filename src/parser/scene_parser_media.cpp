#include "scene_parser.h"
#include "xml_reader.h"
#include "nvdb_loader.h"
#include "blackbody.h"

#include <algorithm>
#include <cmath>

// SceneParser: media, their grids and their emission

namespace futaba {

static pugi::xml_node findVolume(const pugi::xml_node& mediumNode, const std::string& name) {
    for (const pugi::xml_node& child : mediumNode.children("volume"))
        if (std::string(child.attribute("name").value()) == name)
            return child;
    return pugi::xml_node();
}

// <medium type="homogeneous|heterogeneous"> or <ref id="..."/>
int SceneParser::parseMedium(const pugi::xml_node& ref) {
    const pugi::xml_node node = follow(ref, m_mediumNodes, "medium");
    const std::string id = node.attribute("id").value();
    if (!id.empty() && m_mediumIds.count(id))
        return m_mediumIds[id];

    const std::string type = attr(node, "type");
    if (type != "homogeneous" && type != "heterogeneous")
        throw std::runtime_error("Medium type '" + type + "' is not supported yet");

    const PropertyList props = parseProperties(node);
    const float scale = props.getFloat("scale", 1.f);
    const Color3f albedo = getSpectrum(props, "albedo", Color3f(0.75f));
    if (!std::isfinite(scale) || scale < 0.f)
        throw std::runtime_error("Medium scale must be finite and nonnegative");
    for (int i = 0; i < 3; ++i)
        if (!(albedo[i] >= 0.f && albedo[i] <= 1.f))
            throw std::runtime_error("Medium albedo must be in [0, 1]");

    Medium medium;
    if (type == "homogeneous") {
        const Color3f sigma_t = getSpectrum(props, "sigma_t", Color3f(1.f)) * scale;
        for (int i = 0; i < 3; ++i)
            if (!std::isfinite(sigma_t[i]) || sigma_t[i] < 0.f)
                throw std::runtime_error("Medium extinction must be finite and nonnegative");
        medium.sigma_s = albedo * sigma_t;
        medium.sigma_a = (Color3f(1.f) - albedo) * sigma_t;
    } else {
        medium.type = MEDIUM_ID_GRID;
        medium.sigma_s = albedo * scale;
        medium.sigma_a = (Color3f(1.f) - albedo) * scale;

        const pugi::xml_node densityNode = findVolume(node, "sigma_t");
        if (!densityNode)
            throw std::runtime_error("A heterogeneous medium needs <volume name=\"sigma_t\" type=\"gridvolume\">");
        medium.grid = parseGridVolume(densityNode, "density");

        if (const pugi::xml_node temperatureNode = findVolume(node, "temperature"))
            medium.emission = parseBlackbodyEmission(temperatureNode, props);
    }

    if (const pugi::xml_node phase = node.child("phase")) {
        const std::string phaseType = attr(phase, "type");
        if (phaseType == "hg") {
            medium.phase.type = PHASE_ID_HG;
            medium.phase.g = getSpectrum(parseProperties(phase), "g", Color3f(0.8f));
        } else if (phaseType != "isotropic") {
            warn("Phase function '" + phaseType + "' is not supported, isotropic used.");
        }
    }

    m_out.media.push_back(medium);
    const int mediumId = (int)m_out.media.size() - 1;
    if (!id.empty())
        m_mediumIds[id] = mediumId;
    return mediumId;
}

// <volume type="gridvolume"> from a NanoVDB file
DensityGrid SceneParser::parseGridVolume(const pugi::xml_node& volumeNode, const std::string& defaultGridName) {
    if (attr(volumeNode, "type") != "gridvolume")
        throw std::runtime_error("Volume type '" + attr(volumeNode, "type") + "' is not supported");

    const PropertyList props = parseProperties(volumeNode);
    const DenseVolume volume = loadNanoVDB((m_baseDir / props.getString("filename")).string(),
                                           props.getString("grid", defaultGridName));
    const Matrix4f gridToWorld = parseToWorld(volumeNode) * volume.gridToWorld;

    AABB gridBox;
    gridBox.expand(Point3f(0.f));
    gridBox.expand(Point3f((float)volume.resolution.x, (float)volume.resolution.y, (float)volume.resolution.z));

    DensityGrid grid;
    grid.offset = (uint32_t)m_out.densities.size();
    grid.resolution = volume.resolution;
    grid.worldToGrid = gridToWorld.inverse();
    grid.bounds = gridBox.transformed(gridToWorld);
    for (float value : volume.values) {
        if (!std::isfinite(value) || (defaultGridName == "density" && value < 0.f))
            throw std::runtime_error("Invalid voxel in " + defaultGridName + " grid");
        grid.maxDensity = std::max(grid.maxDensity, value);
    }

    m_out.densities.insert(m_out.densities.end(), volume.values.begin(), volume.values.end());
    return grid;
}

// <volume name="temperature" type="gridvolume">, in kelvin after temperature_offset and temperature_scale
BlackbodyEmission SceneParser::parseBlackbodyEmission(const pugi::xml_node& volumeNode, const PropertyList& mediumProps) {
    constexpr int tableSize = 1024;

    BlackbodyEmission emission;
    emission.temperature = parseGridVolume(volumeNode, "temperature");
    emission.scale = mediumProps.getFloat("emission_scale", 1.f);
    emission.temperatureOffset = mediumProps.getFloat("temperature_offset", 0.f);
    emission.temperatureScale = mediumProps.getFloat("temperature_scale", 1.f);

    const float hottest = (emission.temperature.maxDensity - emission.temperatureOffset) * emission.temperatureScale;
    if (hottest <= 100.f) {
        warn("The temperature grid never exceeds 100 K, so the medium emits no light.");
        return emission;
    }

    emission.enabled = true;
    emission.tableOffset = (uint32_t)m_out.blackbody.size();
    emission.tableSize = tableSize;
    emission.tableMaxKelvin = hottest;
    for (int i = 0; i < tableSize; ++i)
        m_out.blackbody.push_back(blackbodyColour(hottest * (float)i / (float)(tableSize - 1)));
    return emission;
}

void SceneParser::setShapeMedium(MediumInterface& medium, const pugi::xml_node& node) {
    const std::string side = attr(node, "name");
    if (side == "interior")
        medium.inside = parseMedium(node);
    else if (side == "exterior")
        medium.outside = parseMedium(node);
    else
        warn("A medium on a shape needs name=\"interior\" or \"exterior\", ignored.");
}

} // namespace futaba
