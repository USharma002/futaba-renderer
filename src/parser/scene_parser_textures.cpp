#include "scene_parser.h"
#include "xml_reader.h"

#include <algorithm>
#include <execution>

// SceneParser: images and textures

namespace futaba {

static Color3f meanColor(const Image& image) {
    double sum[3] = { 0.0, 0.0, 0.0 };
    for (uint32_t texel : image.texels) {
        const Color3f color = decodeTexel(texel, image.format);
        sum[0] += color.x;
        sum[1] += color.y;
        sum[2] += color.z;
    }
    const double n = (double)std::max<size_t>(image.texels.size(), 1);
    return Color3f((float)(sum[0] / n), (float)(sum[1] / n), (float)(sum[2] / n));
}

static bool isGrey(const Image& image) {
    return std::all_of(image.texels.begin(), image.texels.end(), [](uint32_t texel) {
        const uint32_t red = texel & 255u;
        return ((texel >> 8) & 255u) == red && ((texel >> 16) & 255u) == red;
    });
}

// An error is kept until the image is used, since the scene may never use it
SceneParser::DecodedImage SceneParser::decodeImage(const std::string& file) {
    DecodedImage decoded;
    try {
        decoded.image = futaba::loadImage(file);
        decoded.mean = meanColor(decoded.image);
    } catch (const std::exception& e) {
        decoded.error = e.what();
    }
    return decoded;
}

void SceneParser::decodeImagesAhead(const pugi::xml_node& root) {
    for (const pugi::xpath_node& found : root.select_nodes(".//texture | .//emitter[@type='envmap']")) {
        const pugi::xml_node node = found.node();
        const std::string filename = node.find_child_by_attribute("string", "name", "filename").attribute("value").value();
        if (!filename.empty())
            m_decodedImages[(m_baseDir / filename).string()] = DecodedImage();
    }

    std::for_each(std::execution::par, m_decodedImages.begin(), m_decodedImages.end(),
                  [](auto& entry) { entry.second = decodeImage(entry.first); });
}

// A bitmap texture over the image's pixels, which are appended to LoadedScene::texels once per file
Texture SceneParser::loadImage(const std::filesystem::path& path, bool raw) {
    const std::string file = path.string();
    const std::string key = file + (raw ? "|raw" : "");
    if (const auto it = m_images.find(key); it != m_images.end())
        return it->second;

    DecodedImage decoded;
    if (const auto it = m_decodedImages.find(file); it != m_decodedImages.end()) {
        decoded = std::move(it->second);
        m_decodedImages.erase(it);
    } else {
        decoded = decodeImage(file);
    }
    if (!decoded.error.empty())
        throw std::runtime_error(decoded.error);

    Image& image = decoded.image;
    if (raw && image.format == TexelFormat::SRGB8) {
        image.format = TexelFormat::Linear8;
        decoded.mean = meanColor(image);
        if (isGrey(image))
            image.format = TexelFormat::Grey8;
    }

    Texture texture;
    texture.width = image.width;
    texture.height = image.height;
    texture.format = image.format;
    texture.mean = decoded.mean;
    texture.offset = (uint32_t)m_out.texels.size();
    m_out.texels.insert(m_out.texels.end(), image.texels.begin(), image.texels.end());

    m_images[key] = texture;
    return texture;
}

int SceneParser::addTexture(const Texture& texture) {
    m_out.textures.push_back(texture);
    return (int)m_out.textures.size() - 1;
}

// <texture type="bitmap|checkerboard"> or <ref id="..."/>. Returns the texture id, or -1.
// raw skips sRGB decoding (normal and bump maps).
int SceneParser::parseTexture(const pugi::xml_node& ref, bool raw) {
    const pugi::xml_node node = follow(ref, m_textureNodes, "texture");
    const std::string type = node.attribute("type") ? node.attribute("type").value() : "bitmap";
    const PropertyList props = parseProperties(node);

    Texture tex;
    if (type == "bitmap") {
        tex = loadImage(m_baseDir / props.getString("filename"), raw || props.getBoolean("raw", false));
        tex.bilinear = props.getString("filter_type", "bilinear") != "nearest";

        const std::string wrap = props.getString("wrap_mode", "repeat");
        if (wrap == "mirror")
            tex.wrap = WrapMode::Mirror;
        else if (wrap == "clamp")
            tex.wrap = WrapMode::Clamp;
    } else if (type == "checkerboard") {
        tex.type = TextureType::Checkerboard;
        tex.color0 = props.getColor("color0", Color3f(0.4f));
        tex.color1 = props.getColor("color1", Color3f(0.2f));
        tex.mean = (tex.color0 + tex.color1) * 0.5f;
    } else {
        warn("Texture type '" + type + "' is not supported, ignored.");
        return -1;
    }

    for (const pugi::xml_node& child : node.children("transform")) {
        if (std::string(child.attribute("name").value()) != "to_uv")
            continue;
        const Matrix4f M = parseTransform(child);
        tex.uvScale = Point2f(M.m[0][0], M.m[1][1]);
        tex.uvCross = Point2f(M.m[0][1], M.m[1][0]);
        tex.uvOffset = Point2f(M.m[0][3], M.m[1][3]);
    }
    return addTexture(tex);
}

} // namespace futaba
