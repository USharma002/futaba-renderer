#pragma once

#include <string>
#include <pugixml.hpp>
#include "proplist.h"
#include "types.cuh"

namespace futaba {

// A required attribute; throws if it is missing
std::string attr(const pugi::xml_node& node, const char* name);

// The whole string must be a number: "1.5" is, "50mm" is not
bool  tryParseFloat(const std::string& s, float& value);
float parseFloat(const std::string& s);

// The <float>, <color>, <string>, ... children of node
PropertyList parseProperties(const pugi::xml_node& node);

// <transform> with translate, scale, rotate, matrix and lookat, applied in order
Matrix4f parseTransform(const pugi::xml_node& node);

// The last <transform> child of node, or identity
Matrix4f parseToWorld(const pugi::xml_node& node);

// Mitsuba's <default name="x" value="..."/>: replaces $x in every attribute
void substituteDefaults(pugi::xml_node root);

// A property given either as one float or as a colour
Color3f getSpectrum(const PropertyList& props, const std::string& name, const Color3f& def);

} // namespace futaba
