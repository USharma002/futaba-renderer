#pragma once

#include <functional>
#include <string>
#include "renderer.h"

namespace nanogui {
class Screen;
class Widget;
class Window;
class Button;
class ComboBox;
class Label;
class Slider;
template <typename Scalar> class IntBox;
}

namespace futaba {

// The "Settings" window. Edits RenderSettings in place and reports
// user actions through callbacks.
class SettingsPanel {
public:
    struct Callbacks {
        std::function<void(const std::string& path)> loadScene;
        std::function<void(const std::string& path)> saveImage;
        std::function<void()>                         restart;
        std::function<void(float fov)>                fovChanged;
        std::function<void(float radius)>             apertureChanged;
        std::function<void(float distance)>           focusDistanceChanged;
        std::function<void(float unitsPerSecond)>     moveSpeedChanged;
    };

    SettingsPanel(nanogui::Screen* screen, RenderSettings& settings,
                  Callbacks callbacks);

    void setSceneInfo(const std::string& name, size_t renderedTriangles, size_t storedTriangles);
    void setFov(float fov);
    void setLens(float aperture, float focusDistance);
    void setLensRange(float maxAperture, float minFocusDistance, float maxFocusDistance);
    void setMoveSpeed(float unitsPerSecond);
    void setMoveSpeedRange(float minUnitsPerSecond, float maxUnitsPerSecond);
    void setFps(float fps);
    void setMaxDepth(int depth);
    void setRrDepth(int depth);

    static constexpr int MAX_DEPTH_LIMIT = 4096;

private:
    void setCollapsed(bool collapsed);
    void addFileButtons();
    void addSceneSection();
    void addIntegratorSection();
    void addRenderSettingsWindow();
    void addCameraSection();
    nanogui::IntBox<int>* addIntBox(const std::string& title, int& value, int maxValue);

    struct FloatSlider {
        nanogui::Slider* slider      = nullptr;
        nanogui::Label*  label       = nullptr;
        const char*      format      = "%.2f";
        bool             logarithmic = false;   // the slider moves through powers of ten
        void setRange(float minValue, float maxValue);
        void setValue(float v);
    };
    FloatSlider addFloatSlider(const std::string& title, float minValue, float maxValue,
                               const char* format, std::function<void(float)> onChange,
                               bool logarithmic = false);

    nanogui::Screen* m_screen;
    nanogui::Window* m_window = nullptr;
    nanogui::Window* m_renderSettings = nullptr;
    RenderSettings&  m_settings;
    Callbacks        m_callbacks;

    nanogui::Button*   m_collapse   = nullptr;
    bool               m_collapsed  = false;
    nanogui::ComboBox* m_integrator = nullptr;

    nanogui::Label*  m_sceneLabel    = nullptr;
    nanogui::Label*  m_triangleLabel = nullptr;
    nanogui::Label*  m_fpsLabel      = nullptr;
    nanogui::IntBox<int>* m_maxDepth = nullptr;
    nanogui::IntBox<int>* m_rrDepth  = nullptr;
    FloatSlider      m_fov;
    FloatSlider      m_aperture;
    FloatSlider      m_focusDistance;
    FloatSlider      m_moveSpeed;
};

} // namespace futaba
