#include "xml_reader.h"

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace futaba {

std::string attr(const pugi::xml_node& node, const char* name) {
    const pugi::xml_attribute a = node.attribute(name);
    if (!a)
        throw std::runtime_error(std::string("<") + node.name() + "> is missing attribute '" + name + "'");
    return a.value();
}

static bool onlySpacesAfter(const std::string& s, size_t used) {
    return s.find_first_not_of(" \t\r\n", used) == std::string::npos;
}

bool tryParseFloat(const std::string& s, float& value) {
    try {
        size_t used = 0;
        value = std::stof(s, &used);
        return onlySpacesAfter(s, used);
    } catch (const std::exception&) {
        return false;
    }
}

float parseFloat(const std::string& s) {
    float value;
    if (!tryParseFloat(s, value))
        throw std::runtime_error("Expected a number, got '" + s + "'");
    return value;
}

static int parseInt(const std::string& s) {
    try {
        size_t used = 0;
        const int value = std::stoi(s, &used);
        if (onlySpacesAfter(s, used))
            return value;
    } catch (const std::exception&) {
    }
    throw std::runtime_error("Expected an integer, got '" + s + "'");
}

// "1 2 3" or "1, 2, 3"
static std::vector<float> parseFloats(std::string s) {
    std::replace(s.begin(), s.end(), ',', ' ');
    std::istringstream stream(s);
    std::vector<float> values;
    float v;
    while (stream >> v)
        values.push_back(v);
    return values;
}

static Vector3f parseVec3(const std::string& s) {
    const std::vector<float> v = parseFloats(s);
    if (v.size() != 3)
        throw std::runtime_error("Expected 3 values, got '" + s + "'");
    return Vector3f(v[0], v[1], v[2]);
}

// One value is a grey
static Vector3f parseColor(const std::string& s) {
    const std::vector<float> v = parseFloats(s);
    if (v.size() == 1)
        return Vector3f(v[0], v[0], v[0]);
    if (v.size() == 3)
        return Vector3f(v[0], v[1], v[2]);
    throw std::runtime_error("Expected 1 or 3 values, got '" + s + "'");
}

// value="x, y, z" (one value fills all three), or separate x, y, z attributes
static Vector3f parseXYZ(const pugi::xml_node& node, float defaultValue) {
    if (node.attribute("value"))
        return parseColor(attr(node, "value"));
    return Vector3f(node.attribute("x").as_float(defaultValue),
                    node.attribute("y").as_float(defaultValue),
                    node.attribute("z").as_float(defaultValue));
}

PropertyList parseProperties(const pugi::xml_node& node) {
    PropertyList props;

    for (const pugi::xml_node& child : node.children()) {
        const std::string tag = child.name();

        if (tag == "point") {
            const Vector3f v = parseXYZ(child, 0.f);
            props.setPoint(attr(child, "name"), Point3f(v.x, v.y, v.z));
        } else if (tag == "vector") {
            props.setVector(attr(child, "name"), parseXYZ(child, 0.f));
        } else if (tag == "boolean") {
            const std::string value = attr(child, "value");
            props.setBoolean(attr(child, "name"), value == "true" || value == "1");
        } else if (tag == "integer") {
            props.setInteger(attr(child, "name"), parseInt(attr(child, "value")));
        } else if (tag == "float") {
            // Values that are not plain numbers, like "50mm", are kept as strings
            const std::string value = attr(child, "value");
            float number;
            if (tryParseFloat(value, number))
                props.setFloat(attr(child, "name"), number);
            else
                props.setString(attr(child, "name"), value);
        } else if (tag == "string") {
            props.setString(attr(child, "name"), attr(child, "value"));
        } else if (tag == "color" || tag == "rgb" || tag == "spectrum") {
            props.setColor(attr(child, "name"), parseColor(attr(child, "value")));
        }
    }
    return props;
}

Matrix4f parseTransform(const pugi::xml_node& node) {
    Matrix4f transform;

    for (const pugi::xml_node& op : node.children()) {
        const std::string tag = op.name();
        Matrix4f step;

        if (tag == "translate") {
            step = Matrix4f::translate(parseXYZ(op, 0.f));
        } else if (tag == "scale") {
            step = Matrix4f::scale(parseXYZ(op, 1.f));
        } else if (tag == "rotate") {
            Vector3f axis(op.attribute("x").as_float(0.f), op.attribute("y").as_float(0.f),
                          op.attribute("z").as_float(0.f));
            if (op.attribute("axis"))
                axis = parseVec3(attr(op, "axis"));
            else if (!op.attribute("x") && !op.attribute("y") && !op.attribute("z") &&
                     std::string(node.attribute("name").value()) == "to_uv")
                axis = Vector3f(0.f, 0.f, 1.f);
            step = Matrix4f::rotate(axis, parseFloat(attr(op, "angle")));
        } else if (tag == "matrix") {
            const std::vector<float> values = parseFloats(attr(op, "value"));
            if (values.size() != 16)
                throw std::runtime_error("<matrix> expects 16 values");
            for (int row = 0; row < 4; ++row)
                for (int column = 0; column < 4; ++column)
                    step.m[row][column] = values[row * 4 + column];
        } else if (tag == "lookat") {
            const Vector3f origin = parseVec3(attr(op, "origin"));
            const Vector3f target = parseVec3(attr(op, "target"));
            const Vector3f up = op.attribute("up") ? parseVec3(attr(op, "up")) : Vector3f(0.f, 1.f, 0.f);
            step = Matrix4f::lookAt(Point3f(origin.x, origin.y, origin.z), Point3f(target.x, target.y, target.z), up);
        } else {
            throw std::runtime_error("Unknown transform op <" + tag + ">");
        }

        // Later operations apply after earlier ones
        transform = step * transform;
    }
    return transform;
}

Matrix4f parseToWorld(const pugi::xml_node& node) {
    Matrix4f toWorld;
    for (const pugi::xml_node& child : node.children("transform"))
        toWorld = parseTransform(child);
    return toWorld;
}

static void substituteDefaults(pugi::xml_node node, const std::vector<std::pair<std::string, std::string>>& defaults) {
    for (pugi::xml_attribute attribute : node.attributes()) {
        std::string value = attribute.value();
        if (value.find('$') == std::string::npos)
            continue;

        for (const auto& [key, replacement] : defaults) {
            for (size_t at = value.find(key); at != std::string::npos; at = value.find(key, at + replacement.size()))
                value.replace(at, key.size(), replacement);
        }
        attribute.set_value(value.c_str());
    }
    for (pugi::xml_node child : node.children())
        substituteDefaults(child, defaults);
}

void substituteDefaults(pugi::xml_node root) {
    std::vector<std::pair<std::string, std::string>> defaults;
    for (const pugi::xml_node& d : root.children("default"))
        defaults.emplace_back("$" + std::string(d.attribute("name").value()), d.attribute("value").value());
    if (defaults.empty())
        return;

    // Longest first, so $scale is not replaced inside $scale_x
    std::sort(defaults.begin(), defaults.end(),
              [](const auto& a, const auto& b) { return a.first.size() > b.first.size(); });
    substituteDefaults(root, defaults);
}

Color3f getSpectrum(const PropertyList& props, const std::string& name, const Color3f& def) {
    if (props.isFloat(name))
        return Color3f(props.getFloat(name));
    return props.getColor(name, def);
}

} // namespace futaba
