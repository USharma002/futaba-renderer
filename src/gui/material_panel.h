#pragma once

#include <functional>
#include <string>
#include "material.cuh"

namespace nanogui {
class Screen;
class Widget;
class Window;
}

namespace futaba {

// The material window: the parameters of one material, grouped into sections
class MaterialPanel {
public:
    explicit MaterialPanel(nanogui::Screen* screen) : m_screen(screen) {}

    // onChange receives the edited material each time a parameter moves
    void show(const Material& material, std::function<void(const Material&)> onChange);
    void hide();

private:
    void addDiffuse();
    void addPrincipled();

    nanogui::Widget* addSection(const std::string& title);
    void addValue(nanogui::Widget* parent, const std::string& title, float& value, float minValue, float maxValue);
    void addColor(nanogui::Widget* parent, const std::string& title, Color3f& color, int textureId);

    nanogui::Screen* m_screen;
    nanogui::Window* m_window = nullptr;
    Material         m_material;
    std::function<void(const Material&)> m_onChange;
};

} // namespace futaba
