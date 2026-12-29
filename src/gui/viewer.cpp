#include "viewer.h"

#include <chrono>
#include <cstdio>
#include "axis_gizmo.h"
#include "bitmap.h"
#include "scene_loader.h"

#include <nanogui/nanogui.h>
#include <stb_image.h>
#include <filesystem>

namespace futaba {

Viewer::Viewer(int width, int height)
    : nanogui::Screen(nanogui::Vector2i(width, height), "Futaba Renderer")
{
    SettingsPanel::Callbacks callbacks;
    callbacks.loadScene  = [this](const std::string& path) { loadScene(path); };
    callbacks.saveImage  = [this](const std::string& path) { saveImage(path); };
    callbacks.restart    = [this] { restartAccumulation(); };
    callbacks.fovChanged = [this](float fov) {
        m_cameraController.setFov(fov);
        cameraChanged();
    };
    callbacks.apertureChanged = [this](float radius) {
        m_cameraController.setAperture(radius);
        cameraChanged();
    };
    callbacks.focusDistanceChanged = [this](float distance) {
        m_cameraController.setFocusDistance(distance);
        cameraChanged();
    };
    callbacks.moveSpeedChanged = [this](float unitsPerSecond) {
        m_cameraController.setMoveSpeed(unitsPerSecond);
    };
    m_panel = std::make_unique<SettingsPanel>(this, m_settings, callbacks);
    m_panel->setFov(m_cameraController.fov());
    m_panel->setLens(m_cameraController.aperture(), m_cameraController.focusDistance());

    GLFWimage icon;
    int channels = 0;
    icon.pixels = stbi_load(FUTABA_ICON, &icon.width, &icon.height, &channels, 4);
    if (icon.pixels) {
        glfwSetWindowIcon(glfwWindow(), 1, &icon);
        stbi_image_free(icon.pixels);
    }

    setVisible(true);
    performLayout();

    m_display = std::make_unique<Display>();
    handleResize();
}

Viewer::~Viewer() {
    m_scene.clear();
}

// ---------------------------------------------------------------------------
// Main loop
// ---------------------------------------------------------------------------

void Viewer::run() {
    double lastTime = glfwGetTime();
    m_fpsTimer = lastTime;

    while (!glfwWindowShouldClose(glfwWindow())) {
        glfwPollEvents();

        const double now = glfwGetTime();
        const float  dt  = (float)(now - lastTime);
        lastTime = now;

        updateFps(now);
        handleResize();
        if (m_cameraController.update(dt))
            cameraChanged();

        renderAndPresent();
    }
}

void Viewer::renderAndPresent() {
    uchar4* pixels = m_display->map();
    renderFrame(m_scene, m_camera, m_settings, *m_film, pixels);
    if (m_settings.denoise)
        m_denoiser.denoise(*m_film, m_settings.tonemap, pixels);
    m_display->unmap();

    int fbWidth, fbHeight;
    glfwGetFramebufferSize(glfwWindow(), &fbWidth, &fbHeight);
    m_display->draw(fbWidth, fbHeight);

    drawContents();
    drawAxisGizmo(nvgContext(), m_camera, size().x());
    drawWidgets();
    glfwSwapBuffers(glfwWindow());
}

void Viewer::updateFps(double now) {
    m_fpsFrames++;
    if (now - m_fpsTimer >= 1.0) {
        m_panel->setFps((float)(m_fpsFrames / (now - m_fpsTimer)));
        m_fpsFrames = 0;
        m_fpsTimer  = now;
    }
}

void Viewer::handleResize() {
    int fbWidth, fbHeight;
    glfwGetFramebufferSize(glfwWindow(), &fbWidth, &fbHeight);
    if (fbWidth <= 0 || fbHeight <= 0)
        return;
    if (fbWidth == m_display->width() && fbHeight == m_display->height())
        return;

    m_display->resize(fbWidth, fbHeight);
    m_film = std::make_unique<HDRFilm>(fbWidth, fbHeight);
    cameraChanged();
}

// ---------------------------------------------------------------------------
// Scene and image files
// ---------------------------------------------------------------------------

void Viewer::loadScene(const std::string& path) {
    LoadedScene loaded;
    std::string error;

    const auto start = std::chrono::steady_clock::now();
    if (!futaba::loadScene(path, loaded, error)) {
        fprintf(stderr, "Scene load failed: %s\n", error.c_str());
        new nanogui::MessageDialog(this, nanogui::MessageDialog::Type::Warning,
                                   "Scene load failed", error);
        return;
    }

    printSceneInfo(loaded, path,
                   std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count(),
                   m_settings.lightSampler);
    m_materialPanel.hide();
    loaded.upload(m_scene);

    // Move speed defaults to 10% of the scene box's largest side per second
    const AABB bounds = futaba::computeSceneBounds(loaded);
    float largestSide = 1.f;
    if (!bounds.isEmpty())
        largestSide = fmaxf(maxComponent(bounds.max - bounds.min), 1e-3f);

    m_panel->setMoveSpeedRange(0.001f * largestSide, 10.f * largestSide);
    m_cameraController.setMoveSpeed(0.1f * largestSide);
    m_panel->setMoveSpeed(m_cameraController.moveSpeed());

    if (loaded.hasCamera) {
        m_cameraController.lookAt(loaded.camOrigin, loaded.camTarget,
                                  loaded.camUp, loaded.camFov);
        m_cameraController.setAperture(loaded.camAperture);
        m_cameraController.setFocusDistance(loaded.camFocusDistance);
        m_panel->setFov(m_cameraController.fov());
    }

    // The lens sliders follow the scene's size, and always reach the camera's own values
    const float aperture = m_cameraController.aperture();
    const float focusDistance = m_cameraController.focusDistance();
    m_panel->setLensRange(fmaxf(0.01f * largestSide, aperture),
                          fminf(0.001f * largestSide, focusDistance),
                          fmaxf(10.f * largestSide, focusDistance));
    m_panel->setLens(aperture, focusDistance);

    if (loaded.maxDepth > 0)
        m_panel->setMaxDepth(loaded.maxDepth);
    if (loaded.rrDepth > 0)
        m_panel->setRrDepth(loaded.rrDepth);
    m_panel->setSceneInfo(std::filesystem::path(path).filename().string(),
                          loaded.renderedTriangleCount(), loaded.faces.size());
    cameraChanged();
}

void Viewer::saveImage(const std::string& path) {
    const bool saveDenoised = m_settings.denoise && m_film->sampleCount > 0;
    std::unique_ptr<Bitmap> image(saveDenoised ? m_denoiser.toBitmap(*m_film) : m_film->toBitmap());
    image->saveEXR(path);
}

// ---------------------------------------------------------------------------
// State changes
// ---------------------------------------------------------------------------

void Viewer::editMaterialAt(const nanogui::Vector2i& p) {
    const Point2f position((p.x() + 0.5f) / width(), (p.y() + 0.5f) / height());
    const int id = pickMaterial(m_scene, m_camera, m_settings, position);
    if (id < 0) {
        m_materialPanel.hide();
        return;
    }
    m_materialPanel.show(m_scene.readMaterial(id), [this, id](const Material& material) {
        m_scene.writeMaterial(id, material);
        restartAccumulation();
    });
}

void Viewer::cameraChanged() {
    m_camera = m_cameraController.camera(aspect());
    restartAccumulation();
}

void Viewer::restartAccumulation() {
    if (m_film)
        m_film->clear();
}

float Viewer::aspect() const {
    return (float)m_display->width() / (float)m_display->height();
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------

bool Viewer::keyboardEvent(int key, int scancode, int action, int modifiers) {
    if (Screen::keyboardEvent(key, scancode, action, modifiers))
        return true;

    if (action == GLFW_PRESS)
        m_cameraController.setKey(key, true);
    else if (action == GLFW_RELEASE)
        m_cameraController.setKey(key, false);
    return true;
}

bool Viewer::mouseButtonEvent(const nanogui::Vector2i& p, int button, bool down,
                              int modifiers) {
    if (Screen::mouseButtonEvent(p, button, down, modifiers))
        return true;

    if (button == GLFW_MOUSE_BUTTON_LEFT && down && (modifiers & GLFW_MOD_CONTROL)) {
        editMaterialAt(p);
        return true;
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT || button == GLFW_MOUSE_BUTTON_RIGHT) {
        m_cameraController.setDragging(down);
        return true;
    }
    return false;
}

bool Viewer::mouseMotionEvent(const nanogui::Vector2i& p, const nanogui::Vector2i& rel,
                              int button, int modifiers) {
    if (Screen::mouseMotionEvent(p, rel, button, modifiers))
        return true;

    if (!m_cameraController.isDragging())
        return false;

    m_cameraController.rotate((float)rel.x(), (float)rel.y());
    cameraChanged();
    return true;
}

bool Viewer::scrollEvent(const nanogui::Vector2i& p, const nanogui::Vector2f& rel) {
    if (Screen::scrollEvent(p, rel))
        return true;

    if (m_cameraController.zoom(rel.y())) {
        m_panel->setFov(m_cameraController.fov());
        cameraChanged();
    }
    return true;
}

} // namespace futaba
