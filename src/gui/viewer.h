#pragma once

#include <memory>
#include <string>
#include <nanogui/screen.h>

#include "camera_controller.h"
#include "denoiser.h"
#include "display.h"
#include "material_panel.h"
#include "renderer.h"
#include "settings_panel.h"

namespace futaba {

// Main window: owns the scene, camera, film and UI, and runs the
// render loop (input -> render one sample -> draw).
class Viewer : public nanogui::Screen {
public:
    Viewer(int width, int height);
    ~Viewer() override;

    void run();

    bool keyboardEvent(int key, int scancode, int action, int modifiers) override;
    bool mouseButtonEvent(const nanogui::Vector2i& p, int button, bool down,
                          int modifiers) override;
    bool mouseMotionEvent(const nanogui::Vector2i& p, const nanogui::Vector2i& rel,
                          int button, int modifiers) override;
    bool scrollEvent(const nanogui::Vector2i& p, const nanogui::Vector2f& rel) override;

    void loadScene(const std::string& path);

private:
    void saveImage(const std::string& path);

    void handleResize();
    void updateFps(double now);
    void renderAndPresent();

    void editMaterialAt(const nanogui::Vector2i& p);
    void cameraChanged();
    void restartAccumulation();
    float aspect() const;

    Scene                          m_scene;
    RenderSettings                 m_settings;
    CameraController               m_cameraController;
    PerspectiveCamera              m_camera;
    std::unique_ptr<HDRFilm>       m_film;
    std::unique_ptr<Display>       m_display;
    std::unique_ptr<SettingsPanel> m_panel;
    MaterialPanel                  m_materialPanel{this};
    Denoiser                       m_denoiser;

    double m_fpsTimer   = 0.0;
    int    m_fpsFrames  = 0;
};

} // namespace futaba
