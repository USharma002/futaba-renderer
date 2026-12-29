#define _CRT_SECURE_NO_WARNINGS
#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

#include "gltf_loader.h"
#include "image_loader.h"
#include "common.cuh"

#include <algorithm>
#include <cmath>
#include <execution>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <unordered_map>

namespace futaba {

// ---------------------------------------------------------------------------
// File
// ---------------------------------------------------------------------------

using GLTFFile = std::unique_ptr<cgltf_data, decltype(&cgltf_free)>;

static GLTFFile openFile(const std::string& path) {
    cgltf_options options = {};
    cgltf_data* data = nullptr;
    if (cgltf_parse_file(&options, path.c_str(), &data) != cgltf_result_success)
        throw std::runtime_error("missing, or not a glTF 2.0 file");

    GLTFFile file(data, cgltf_free);
    if (cgltf_load_buffers(&options, data, path.c_str()) != cgltf_result_success)
        throw std::runtime_error("its .bin buffers cannot be read");
    if (cgltf_validate(data) != cgltf_result_success)
        throw std::runtime_error("its data is damaged");
    return file;
}

static bool startsWith(const std::string& text, const std::string& prefix) {
    return text.compare(0, prefix.size(), prefix) == 0;
}

static bool isSupportedExtension(const std::string& name) {
    return name == "KHR_texture_transform" || name == "KHR_mesh_quantization" ||
           name == "KHR_materials_transmission" || name == "KHR_materials_ior" ||
           name == "KHR_materials_clearcoat" || name == "KHR_materials_emissive_strength";
}

// Without these the file still loads, but looks different
static bool isOptionalExtension(const std::string& name) {
    return startsWith(name, "KHR_materials_") || name == "KHR_lights_punctual";
}

static void checkExtensions(const cgltf_data& data, std::vector<std::string>& warnings) {
    for (size_t i = 0; i < data.extensions_required_count; ++i) {
        const std::string name = data.extensions_required[i];
        if (!isSupportedExtension(name) && !isOptionalExtension(name))
            throw std::runtime_error("it needs the extension " + name + ", which is not supported");
    }
    for (size_t i = 0; i < data.extensions_used_count; ++i) {
        const std::string name = data.extensions_used[i];
        if (!isSupportedExtension(name))
            warnings.push_back("glTF extension " + name + " is not supported, ignored.");
    }
}

// ---------------------------------------------------------------------------
// Images
// ---------------------------------------------------------------------------

static std::vector<unsigned char> decodeBase64(const std::string& text) {
    size_t size = text.size() / 4 * 3;
    if (!text.empty() && text.back() == '=')
        size -= text[text.size() - 2] == '=' ? 2 : 1;

    cgltf_options options = {};
    void* decoded = nullptr;
    if (cgltf_load_buffer_base64(&options, size, text.c_str(), &decoded) != cgltf_result_success)
        throw std::runtime_error("Cannot decode an image embedded in the glTF file");

    const unsigned char* begin = (const unsigned char*)decoded;
    std::vector<unsigned char> bytes(begin, begin + size);
    free(decoded);
    return bytes;
}

static std::vector<unsigned char> readBytes(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Cannot open image '" + path.string() + "'");
    return std::vector<unsigned char>(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

// The PNG or JPG file of an image: inside the .glb, inside the JSON as base64, or a separate file
static std::vector<unsigned char> imageFile(const cgltf_image& image, const std::filesystem::path& folder) {
    if (image.buffer_view) {
        const unsigned char* begin = cgltf_buffer_view_data(image.buffer_view);
        if (!begin)
            throw std::runtime_error("An image in the glTF file has no data");
        return std::vector<unsigned char>(begin, begin + image.buffer_view->size);
    }
    if (!image.uri)
        throw std::runtime_error("An image in the glTF file has no data");

    std::string uri = image.uri;
    if (startsWith(uri, "data:"))
        return decodeBase64(uri.substr(uri.find(',') + 1));

    uri.resize(cgltf_decode_uri(uri.data()));
    return readBytes(folder / std::filesystem::u8path(uri));
}

static float channelValue(uint32_t texel, int channel) {
    return (float)((texel >> (8 * channel)) & 255u) / 255.f;
}

static bool hasTransparentPixel(const Image& image) {
    return std::any_of(image.texels.begin(), image.texels.end(), [](uint32_t texel) { return (texel >> 24) < 255u; });
}

static uint32_t toByte(float value) {
    return (uint32_t)(clamp(value, 0.f, 1.f) * 255.f + 0.5f);
}

static uint32_t packRGB(const Color3f& c) {
    return toByte(c.x) | (toByte(c.y) << 8) | (toByte(c.z) << 16);
}

static Image multiplyColor(const Image& source, const Color3f& factor) {
    if (factor.x == 1.f && factor.y == 1.f && factor.z == 1.f)
        return source;

    // sRGB bytes cannot hold values above 1, which bright emission needs
    const bool isHDR = factor.x > 1.f || factor.y > 1.f || factor.z > 1.f;

    Image image = source;
    image.format = isHDR ? TexelFormat::RGB9E5 : TexelFormat::SRGB8;
    for (uint32_t& texel : image.texels) {
        const Color3f color = decodeTexel(texel, source.format) * factor;
        texel = isHDR ? encodeRGB9E5(color.x, color.y, color.z) : packRGB(toSRGB(color));
    }
    return image;
}

// One channel times factor, as a grey image
static Image extractChannel(const Image& source, int channel, float factor) {
    Image image = source;
    image.format = TexelFormat::Grey8;
    for (uint32_t& texel : image.texels)
        texel = packRGB(Color3f(channelValue(texel, channel) * factor));
    return image;
}

static Image normalImage(const Image& source, float scale) {
    Image image = source;
    image.format = TexelFormat::Linear8;
    if (scale == 1.f)
        return image;

    for (uint32_t& texel : image.texels) {
        const Vector3f normal((2.f * channelValue(texel, 0) - 1.f) * scale,
                              (2.f * channelValue(texel, 1) - 1.f) * scale,
                              2.f * channelValue(texel, 2) - 1.f);
        const Vector3f unit = normalize(normal);
        texel = packRGB(Color3f(0.5f * unit.x + 0.5f, 0.5f * unit.y + 0.5f, 0.5f * unit.z + 0.5f));
    }
    return image;
}

// Inverts the clearcoat alpha of Principled, lerp(0.1, 0.001, gloss), for alpha = roughness^2
static float clearcoatGloss(float roughness) {
    return clamp((0.1f - roughness * roughness) / (0.1f - 0.001f), 0.f, 1.f);
}

// ---------------------------------------------------------------------------
// Reader
// ---------------------------------------------------------------------------

class GLTFReader {
public:
    GLTFReader(const cgltf_data& data, const std::filesystem::path& folder, LoadedScene& out);

    GLTFScene read();

private:
    struct DecodedImage {
        Image       image;
        std::string error;
    };

    const cgltf_data& m_data;
    LoadedScene&      m_out;
    GLTFScene         m_scene;

    std::vector<DecodedImage>                      m_images;      // like cgltf_data::images
    std::unordered_map<std::string, Texture>       m_pixels;      // by image and what was done to it
    std::unordered_map<const cgltf_primitive*, int> m_meshIds;
    int m_defaultMaterial = -1;

    void warn(const std::string& message) { m_out.warnings.push_back(message); }

    void readNode(const cgltf_node& node);
    int  meshId(const cgltf_primitive& primitive);
    int  materialId(const cgltf_material* material);

    GLTFMaterial readMaterial(const cgltf_material& source);
    void readOpacity(Material& m, const cgltf_material& source);
    void readClearcoat(Material& m, const cgltf_clearcoat& clearcoat);
    void readEmission(GLTFMaterial& m, const cgltf_material& source);

    bool         hasImage(const cgltf_texture_view& view) const { return view.texture && view.texture->image; }
    size_t       imageIndex(const cgltf_texture_view& view) const { return view.texture->image - m_data.images; }
    const Image& sourceImage(const cgltf_texture_view& view) const;

    int  colorTexture(const cgltf_texture_view& view, const Color3f& factor);
    int  channelTexture(const cgltf_texture_view& view, int channel, float factor);
    int  cutoutTexture(const cgltf_texture_view& view, float factor, float cutoff);
    int  glossTexture(const cgltf_texture_view& view, float factor);
    int  normalTexture(const cgltf_texture_view& view);
    void setValue(float& value, int& textureId, float factor, const cgltf_texture_view& view, int channel);

    void storePixels(const std::string& key, const Image& image);
    int  addTexture(const cgltf_texture_view& view, const std::string& key);
};

GLTFReader::GLTFReader(const cgltf_data& data, const std::filesystem::path& folder, LoadedScene& out)
    : m_data(data), m_out(out), m_images(data.images_count)
{
    std::for_each(std::execution::par, m_images.begin(), m_images.end(), [&](DecodedImage& decoded) {
        const size_t index = &decoded - m_images.data();
        try {
            decoded.image = loadImageFromMemory(imageFile(data.images[index], folder));
        } catch (const std::exception& e) {
            decoded.error = e.what();
        }
    });
}

GLTFScene GLTFReader::read() {
    for (size_t i = 0; i < m_data.materials_count; ++i)
        m_scene.materials.push_back(readMaterial(m_data.materials[i]));

    const cgltf_scene* scene = m_data.scene ? m_data.scene : m_data.scenes;
    if (scene) {
        for (size_t i = 0; i < scene->nodes_count; ++i)
            readNode(*scene->nodes[i]);
    } else {
        for (size_t i = 0; i < m_data.nodes_count; ++i)
            if (!m_data.nodes[i].parent)
                readNode(m_data.nodes[i]);
    }
    return std::move(m_scene);
}

// ---------------------------------------------------------------------------
// Nodes and meshes
// ---------------------------------------------------------------------------

static Matrix4f worldMatrix(const cgltf_node& node) {
    float columns[16];
    cgltf_node_transform_world(&node, columns);

    Matrix4f M;
    for (int row = 0; row < 4; ++row)
        for (int column = 0; column < 4; ++column)
            M.m[row][column] = columns[column * 4 + row];
    return M;
}

void GLTFReader::readNode(const cgltf_node& node) {
    if (node.skin)
        warn("glTF skinning is not supported, the model is loaded in its rest pose.");

    if (node.mesh) {
        const Matrix4f toWorld = worldMatrix(node);
        for (size_t i = 0; i < node.mesh->primitives_count; ++i) {
            const cgltf_primitive& primitive = node.mesh->primitives[i];
            const int mesh = meshId(primitive);
            if (mesh >= 0)
                m_scene.parts.push_back(GLTFPart{ mesh, materialId(primitive.material), toWorld });
        }
    }

    for (size_t i = 0; i < node.children_count; ++i)
        readNode(*node.children[i]);
}

static std::vector<float> readFloats(const cgltf_accessor& accessor, size_t components) {
    std::vector<float> values(accessor.count * components);
    if (cgltf_num_components(accessor.type) != components ||
        cgltf_accessor_unpack_floats(&accessor, values.data(), values.size()) != values.size())
        throw std::runtime_error("a mesh has unreadable vertex data");
    return values;
}

static std::vector<int> readIndices(const cgltf_primitive& primitive, size_t vertexCount) {
    std::vector<int> indices(primitive.indices ? primitive.indices->count : vertexCount);
    if (!primitive.indices) {
        for (size_t i = 0; i < indices.size(); ++i)
            indices[i] = (int)i;
    } else if (cgltf_accessor_unpack_indices(primitive.indices, indices.data(), sizeof(int), indices.size()) != indices.size()) {
        throw std::runtime_error("a mesh has unreadable indices");
    }
    indices.resize(indices.size() / 3 * 3);
    return indices;
}

static OBJMesh readMesh(const cgltf_primitive& primitive, const cgltf_accessor& positions) {
    OBJMesh mesh;
    const std::vector<float> p = readFloats(positions, 3);
    for (size_t i = 0; i < p.size(); i += 3)
        mesh.positions.push_back(Point3f(p[i], p[i + 1], p[i + 2]));
    mesh.vertexIndex = readIndices(primitive, positions.count);

    if (const cgltf_accessor* normals = cgltf_find_accessor(&primitive, cgltf_attribute_type_normal, 0)) {
        const std::vector<float> n = readFloats(*normals, 3);
        for (size_t i = 0; i < n.size(); i += 3)
            mesh.normals.push_back(Vector3f(n[i], n[i + 1], n[i + 2]));
        mesh.normalIndex = mesh.vertexIndex;
    }
    if (const cgltf_accessor* texcoords = cgltf_find_accessor(&primitive, cgltf_attribute_type_texcoord, 0)) {
        const std::vector<float> uv = readFloats(*texcoords, 2);
        for (size_t i = 0; i < uv.size(); i += 2)
            mesh.texcoords.push_back(Point2f(uv[i], uv[i + 1]));
        mesh.texcoordIndex = mesh.vertexIndex;
    }
    return mesh;
}

// The mesh of a primitive, shared by every node that uses it, or -1 if it has no triangles
int GLTFReader::meshId(const cgltf_primitive& primitive) {
    if (const auto it = m_meshIds.find(&primitive); it != m_meshIds.end())
        return it->second;

    int id = -1;
    const cgltf_accessor* positions = cgltf_find_accessor(&primitive, cgltf_attribute_type_position, 0);
    if (primitive.type != cgltf_primitive_type_triangles) {
        warn("glTF points, lines, triangle strips and fans are not supported, skipped.");
    } else if (positions) {
        if (cgltf_find_accessor(&primitive, cgltf_attribute_type_color, 0))
            warn("glTF vertex colors are not supported, ignored.");

        OBJMesh mesh = readMesh(primitive, *positions);
        if (mesh.triangleCount() > 0) {
            id = (int)m_scene.meshes.size();
            m_scene.meshes.push_back(std::move(mesh));
        }
    }
    m_meshIds[&primitive] = id;
    return id;
}

// ---------------------------------------------------------------------------
// Materials
// ---------------------------------------------------------------------------

// The values glTF gives a material that sets nothing
static Material defaultMaterial() {
    Material m(Color3f(1.f), BSDF_ID_PRINCIPLED, 1.5f);
    m.extIOR    = 1.f;
    m.metallic  = 1.f;
    m.roughness = 1.f;
    return m;
}

int GLTFReader::materialId(const cgltf_material* material) {
    if (material)
        return (int)(material - m_data.materials);

    if (m_defaultMaterial < 0) {
        m_defaultMaterial = (int)m_scene.materials.size();
        GLTFMaterial m;
        m.material = defaultMaterial();
        m_scene.materials.push_back(m);
    }
    return m_defaultMaterial;
}

GLTFMaterial GLTFReader::readMaterial(const cgltf_material& source) {
    GLTFMaterial result;
    Material& m = result.material;
    m = defaultMaterial();

    const cgltf_pbr_metallic_roughness& pbr = source.pbr_metallic_roughness;
    m.albedo = Color3f(pbr.base_color_factor[0], pbr.base_color_factor[1], pbr.base_color_factor[2]);
    if (hasImage(pbr.base_color_texture)) {
        m.albedoTex = colorTexture(pbr.base_color_texture, m.albedo);
        m.albedo = m_out.textures[m.albedoTex].mean;
    }

    // Roughness is in green and metallic in blue
    setValue(m.roughness, m.roughnessTex, pbr.roughness_factor, pbr.metallic_roughness_texture, 1);
    setValue(m.metallic, m.metallicTex, pbr.metallic_factor, pbr.metallic_roughness_texture, 2);

    if (hasImage(source.normal_texture))
        m.normalTex = normalTexture(source.normal_texture);
    if (source.has_ior)
        m.intIOR = source.ior.ior;
    if (source.has_transmission)
        setValue(m.specTrans, m.specTransTex, source.transmission.transmission_factor,
                 source.transmission.transmission_texture, 0);
    if (source.has_clearcoat)
        readClearcoat(m, source.clearcoat);
    readOpacity(m, source);

    // Glass needs to know which side it is on
    m.twoSided = source.double_sided && m.specTrans == 0.f;

    readEmission(result, source);
    return result;
}

void GLTFReader::readOpacity(Material& m, const cgltf_material& source) {
    const cgltf_texture_view& view = source.pbr_metallic_roughness.base_color_texture;
    const float alpha = source.pbr_metallic_roughness.base_color_factor[3];
    if (source.alpha_mode == cgltf_alpha_mode_opaque)
        return;

    const bool textured = hasImage(view) && hasTransparentPixel(sourceImage(view));
    if (hasImage(view) && !textured && alpha == 1.f)
        warn("glTF material '" + std::string(source.name ? source.name : "") +
             "' has a cutout, but its image has no transparent pixels. It is loaded as solid.");

    const bool isCutout = source.alpha_mode == cgltf_alpha_mode_mask;
    if (textured && isCutout)
        m.opacityTex = cutoutTexture(view, alpha, source.alpha_cutoff);
    else if (textured)
        m.opacityTex = channelTexture(view, 3, alpha);
    else if (isCutout)
        m.opacity = alpha >= source.alpha_cutoff ? 1.f : 0.f;
    else
        m.opacity = alpha;
}

void GLTFReader::readClearcoat(Material& m, const cgltf_clearcoat& clearcoat) {
    setValue(m.clearcoat, m.clearcoatTex, clearcoat.clearcoat_factor, clearcoat.clearcoat_texture, 0);

    m.clearcoatGloss = clearcoatGloss(clearcoat.clearcoat_roughness_factor);
    if (hasImage(clearcoat.clearcoat_roughness_texture)) {
        m.clearcoatGlossTex = glossTexture(clearcoat.clearcoat_roughness_texture, clearcoat.clearcoat_roughness_factor);
        m.clearcoatGloss = m_out.textures[m.clearcoatGlossTex].mean.x;
    }
}

void GLTFReader::readEmission(GLTFMaterial& m, const cgltf_material& source) {
    const float strength = source.has_emissive_strength ? source.emissive_strength.emissive_strength : 1.f;
    const float* factor = source.emissive_factor;
    Color3f radiance(factor[0] * strength, factor[1] * strength, factor[2] * strength);
    if (getLuminance(radiance) <= 0.f)
        return;

    int textureId = -1;
    if (hasImage(source.emissive_texture)) {
        textureId = colorTexture(source.emissive_texture, radiance);
        radiance = m_out.textures[textureId].mean;
    }

    m.isEmissive = getLuminance(radiance) > 0.f;
    m.emitter.type            = EmitterType::Area;
    m.emitter.area.radiance   = radiance;
    m.emitter.area.twoSided   = source.double_sided;
    m.emitter.area.instanceId = 0;
    m.emitter.area.textureId  = textureId;
}

// ---------------------------------------------------------------------------
// Textures. Futaba's replace a value, so the glTF factor is multiplied into the pixels.
// ---------------------------------------------------------------------------

const Image& GLTFReader::sourceImage(const cgltf_texture_view& view) const {
    const DecodedImage& decoded = m_images[imageIndex(view)];
    if (!decoded.error.empty())
        throw std::runtime_error(decoded.error);
    return decoded.image;
}

int GLTFReader::colorTexture(const cgltf_texture_view& view, const Color3f& factor) {
    const std::string key = std::to_string(imageIndex(view)) + " color " + std::to_string(factor.x) + " " +
                            std::to_string(factor.y) + " " + std::to_string(factor.z);
    if (!m_pixels.count(key))
        storePixels(key, multiplyColor(sourceImage(view), factor));
    return addTexture(view, key);
}

int GLTFReader::channelTexture(const cgltf_texture_view& view, int channel, float factor) {
    const std::string key = std::to_string(imageIndex(view)) + " channel " + std::to_string(channel) + " " +
                            std::to_string(factor);
    if (!m_pixels.count(key))
        storePixels(key, extractChannel(sourceImage(view), channel, factor));
    return addTexture(view, key);
}

int GLTFReader::cutoutTexture(const cgltf_texture_view& view, float factor, float cutoff) {
    const std::string key = std::to_string(imageIndex(view)) + " cutout " + std::to_string(factor) + " " +
                            std::to_string(cutoff);
    if (!m_pixels.count(key)) {
        Image image = extractChannel(sourceImage(view), 3, factor);
        for (uint32_t& texel : image.texels)
            texel = packRGB(Color3f(channelValue(texel, 0) >= cutoff ? 1.f : 0.f));
        storePixels(key, image);
    }
    return addTexture(view, key);
}

int GLTFReader::glossTexture(const cgltf_texture_view& view, float factor) {
    const std::string key = std::to_string(imageIndex(view)) + " gloss " + std::to_string(factor);
    if (!m_pixels.count(key)) {
        Image image = extractChannel(sourceImage(view), 1, factor);
        for (uint32_t& texel : image.texels)
            texel = packRGB(Color3f(clearcoatGloss(channelValue(texel, 0))));
        storePixels(key, image);
    }
    return addTexture(view, key);
}

int GLTFReader::normalTexture(const cgltf_texture_view& view) {
    const std::string key = std::to_string(imageIndex(view)) + " normal " + std::to_string(view.scale);
    if (!m_pixels.count(key))
        storePixels(key, normalImage(sourceImage(view), view.scale));
    return addTexture(view, key);
}

// A material value with an optional texture in one channel. A factor of 0 needs no texture.
void GLTFReader::setValue(float& value, int& textureId, float factor, const cgltf_texture_view& view, int channel) {
    value = factor;
    if (factor == 0.f || !hasImage(view))
        return;
    textureId = channelTexture(view, channel, factor);
    value = m_out.textures[textureId].mean.x;
}

void GLTFReader::storePixels(const std::string& key, const Image& image) {
    Texture texture;
    texture.width  = image.width;
    texture.height = image.height;
    texture.format = image.format;
    texture.mean   = meanColor(image);
    texture.offset = (uint32_t)m_out.texels.size();
    m_out.texels.insert(m_out.texels.end(), image.texels.begin(), image.texels.end());
    m_pixels[key] = texture;
}

// The pixels of key with the view's sampler and KHR_texture_transform
int GLTFReader::addTexture(const cgltf_texture_view& view, const std::string& key) {
    Texture texture = m_pixels.at(key);

    if (const cgltf_sampler* sampler = view.texture->sampler) {
        if (sampler->wrap_s != sampler->wrap_t)
            warn("glTF textures that wrap differently along u and v use the u mode for both.");
        if (sampler->wrap_s == cgltf_wrap_mode_mirrored_repeat)
            texture.wrap = WrapMode::Mirror;
        else if (sampler->wrap_s == cgltf_wrap_mode_clamp_to_edge)
            texture.wrap = WrapMode::Clamp;
        texture.bilinear = sampler->mag_filter != cgltf_filter_type_nearest;
    }

    int texcoord = view.texcoord;
    if (view.has_transform) {
        const cgltf_texture_transform& transform = view.transform;
        const float c = std::cos(transform.rotation);
        const float s = std::sin(transform.rotation);
        texture.uvScale  = Point2f(c * transform.scale[0], c * transform.scale[1]);
        texture.uvCross  = Point2f(s * transform.scale[1], -s * transform.scale[0]);
        texture.uvOffset = Point2f(transform.offset[0], transform.offset[1]);
        if (transform.has_texcoord)
            texcoord = transform.texcoord;
    }
    if (texcoord != 0)
        warn("glTF textures on a second UV set are not supported, the first set is used.");

    m_out.textures.push_back(texture);
    return (int)m_out.textures.size() - 1;
}

// ---------------------------------------------------------------------------

GLTFScene loadGLTF(const std::string& path, LoadedScene& out) {
    const GLTFFile file = openFile(path);
    checkExtensions(*file, out.warnings);
    GLTFReader reader(*file, std::filesystem::path(path).parent_path(), out);
    return reader.read();
}

} // namespace futaba
