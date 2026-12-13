#pragma once

#include <stdexcept>
#include <string>
#include <unordered_map>
#include <variant>
#include "types.cuh"

namespace futaba {

// Named values read from the XML children of a node, e.g.
//   <float name="intIOR" value="1.5"/>  ->  getFloat("intIOR")
// Getters without a default throw if the property is missing.
class PropertyList {
public:
    void setBoolean(const std::string& name, bool value)               { m_props[name] = value; }
    void setInteger(const std::string& name, int value)                { m_props[name] = value; }
    void setFloat  (const std::string& name, float value)              { m_props[name] = value; }
    void setString (const std::string& name, const std::string& value) { m_props[name] = value; }
    void setColor  (const std::string& name, const Color3f& value)     { m_props[name] = Color{ value }; }
    void setPoint  (const std::string& name, const Point3f& value)     { m_props[name] = value; }
    void setVector (const std::string& name, const Vector3f& value)    { m_props[name] = Vector{ value }; }

    bool        getBoolean(const std::string& name) const { return get<bool>(name, "boolean"); }
    int         getInteger(const std::string& name) const { return get<int>(name, "integer"); }
    float       getFloat  (const std::string& name) const { return get<float>(name, "float"); }
    std::string getString (const std::string& name) const { return get<std::string>(name, "string"); }
    Color3f     getColor  (const std::string& name) const { return get<Color>(name, "color").value; }
    Point3f     getPoint  (const std::string& name) const { return get<Point3f>(name, "point"); }
    Vector3f    getVector (const std::string& name) const { return get<Vector>(name, "vector").value; }

    bool        getBoolean(const std::string& name, bool def) const               { return has(name) ? getBoolean(name) : def; }
    int         getInteger(const std::string& name, int def) const                { return has(name) ? getInteger(name) : def; }
    float       getFloat  (const std::string& name, float def) const              { return has(name) ? getFloat(name)   : def; }
    std::string getString (const std::string& name, const std::string& def) const { return has(name) ? getString(name)  : def; }
    Color3f     getColor  (const std::string& name, const Color3f& def) const     { return has(name) ? getColor(name)   : def; }
    Point3f     getPoint  (const std::string& name, const Point3f& def) const     { return has(name) ? getPoint(name)   : def; }
    Vector3f    getVector (const std::string& name, const Vector3f& def) const    { return has(name) ? getVector(name)  : def; }

    bool has(const std::string& name) const { return m_props.count(name) != 0; }

    bool isFloat(const std::string& name) const {
        const auto it = m_props.find(name);
        return it != m_props.end() && std::holds_alternative<float>(it->second);
    }

    bool isString(const std::string& name) const {
        const auto it = m_props.find(name);
        return it != m_props.end() && std::holds_alternative<std::string>(it->second);
    }

private:
    // Color3f and Vector3f are the same C++ type, so wrap them to keep
    // <color> and <vector> distinct.
    struct Color  { Color3f  value; };
    struct Vector { Vector3f value; };

    using Value = std::variant<bool, int, float, std::string, Point3f, Color, Vector>;

    template <typename T>
    const T& get(const std::string& name, const char* typeName) const {
        const auto it = m_props.find(name);
        if (it == m_props.end())
            throw std::runtime_error("Property '" + name + "' is missing");
        const T* value = std::get_if<T>(&it->second);
        if (!value)
            throw std::runtime_error("Property '" + name + "' should be a <" +
                                     typeName + ">");
        return *value;
    }

    std::unordered_map<std::string, Value> m_props;
};

} // namespace futaba
