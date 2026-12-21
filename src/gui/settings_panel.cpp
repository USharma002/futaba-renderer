#include "settings_panel.h"
#include "camera_controller.h"
#include <nanogui/nanogui.h>
#include <nanogui/entypo.h>
#include <cmath>
#include <cstdio>

namespace futaba {

SettingsPanel::SettingsPanel(nanogui::Screen* screen, RenderSettings& settings,
                             Callbacks callbacks)
    : m_screen(screen), m_settings(settings), m_callbacks(std::move(callbacks))
{
    auto* window = new nanogui::Window(screen, "Settings");
    window->setPosition(nanogui::Vector2i(15, 15));
    window->setLayout(new nanogui::GroupLayout(10, 5, 5, 5));
    m_window = window;

    addFileButtons();
    addSceneSection();
    addIntegratorSection();
    addCameraSection();

    m_fpsLabel = new nanogui::Label(m_window, "FPS: 0.0", "sans-bold");

    addRenderSettingsWindow();
}

void SettingsPanel::addFileButtons() {
    auto* row = new nanogui::Widget(m_window);
    row->setLayout(new nanogui::BoxLayout(nanogui::Orientation::Horizontal,
                                          nanogui::Alignment::Fill, 0, 3));

    auto* reset = new nanogui::Button(row, "Reset");
    reset->setCallback([this] { m_callbacks.restart(); });

    auto* save = new nanogui::Button(row, "Save EXR");
    save->setCallback([this] {
        const std::string path = nanogui::file_dialog({{"exr", "OpenEXR"}}, true);
        if (!path.empty())
            m_callbacks.saveImage(path);
    });
}

void SettingsPanel::addSceneSection() {
    new nanogui::Label(m_window, "Scene", "sans-bold");
    m_sceneLabel    = new nanogui::Label(m_window, "No scene loaded");
    m_triangleLabel = new nanogui::Label(m_window, "Triangles: 0");

    auto* load = new nanogui::Button(m_window, "Load Scene...");
    load->setCallback([this] {
        const std::string path = nanogui::file_dialog({{"xml", "Scene XML"}}, false);
        if (!path.empty())
            m_callbacks.loadScene(path);
    });
}

void SettingsPanel::addIntegratorSection() {
    new nanogui::Label(m_window, "Integrator", "sans-bold");

    auto* integrator = new nanogui::ComboBox(m_window, {"Path", "Phong", "AO", "Normals", "Albedo", "Depth", "Primitives", "Heatmap", "VolPath"});
    integrator->setSelectedIndex((int)m_settings.integrator);
    integrator->setCallback([this](int index) {
        m_settings.integrator = (IntegratorType)index;
        m_callbacks.restart();
    });

    auto* renderSettings = new nanogui::Button(m_window, "Render Settings...", ENTYPO_ICON_COG);
    renderSettings->setCallback([this] {
        m_renderSettings->setVisible(!m_renderSettings->visible());
        if (m_renderSettings->visible())
            m_renderSettings->requestFocus();
    });

    auto* vertexNormals = new nanogui::CheckBox(m_window, "Use Vertex Normals");
    vertexNormals->setChecked(m_settings.vertexNormals);
    vertexNormals->setCallback([this](bool checked) {
        m_settings.vertexNormals = checked;
        m_callbacks.restart();
    });

    auto* antialiasing = new nanogui::CheckBox(m_window, "Antialiasing");
    antialiasing->setChecked(m_settings.antialiasing);
    antialiasing->setCallback([this](bool checked) {
        m_settings.antialiasing = checked;
        m_callbacks.restart();
    });

    auto* nee = new nanogui::CheckBox(m_window, "Next Event Estimation");
    nee->setChecked(m_settings.nee);
    nee->setCallback([this](bool checked) {
        m_settings.nee = checked;
        m_callbacks.restart();
    });

    m_maxDepth = addIntBox("Depth", m_settings.maxDepth, MAX_DEPTH_LIMIT);
    addIntBox("RR", m_settings.rrDepth, MAX_DEPTH_LIMIT);
}

void SettingsPanel::addRenderSettingsWindow() {
    auto* window = new nanogui::Window(m_screen, "Render Settings");
    auto* layout = new nanogui::GridLayout(nanogui::Orientation::Horizontal, 2,
                                           nanogui::Alignment::Middle, 10, 8);
    layout->setColAlignment({ nanogui::Alignment::Maximum, nanogui::Alignment::Fill });
    window->setLayout(layout);

    auto* close = new nanogui::Button(window->buttonPanel(), "", ENTYPO_ICON_CROSS);
    close->setCallback([window] { window->setVisible(false); });

    new nanogui::Label(window, "Tonemapping", "sans-bold");
    auto* tonemap = new nanogui::ComboBox(window, {"None", "Reinhard", "ACES", "Filmic"});
    tonemap->setSelectedIndex((int)m_settings.tonemap);
    tonemap->setCallback([this](int index) {
        m_settings.tonemap = (TonemapType)index;
    });

    new nanogui::Label(window, "Light sampler", "sans-bold");
    auto* lightSampler = new nanogui::ComboBox(window, {"Uniform", "Power"});
    lightSampler->setSelectedIndex((int)m_settings.lightSampler);
    lightSampler->setCallback([this](int index) {
        m_settings.lightSampler = (LightSamplerType)index;
        m_callbacks.restart();
    });

    new nanogui::Label(window, "Denoiser", "sans-bold");
    auto* denoiser = new nanogui::ComboBox(window, {"None", "OptiX Denoiser"});
    denoiser->setSelectedIndex(m_settings.denoise ? 1 : 0);
    denoiser->setCallback([this](int index) {
        m_settings.denoise = index == 1;
    });

    new nanogui::Label(window, "Accumulation", "sans-bold");
    auto* accumulate = new nanogui::CheckBox(window, "Accumulate");
    accumulate->setChecked(m_settings.accumulate);
    accumulate->setCallback([this](bool checked) {
        m_settings.accumulate = checked;
        m_callbacks.restart();
    });

    m_screen->performLayout();
    window->setPosition(nanogui::Vector2i(m_window->position().x() + m_window->width() + 10,
                                          m_window->position().y()));
    window->setVisible(false);
    m_renderSettings = window;
}

void SettingsPanel::addCameraSection() {
    m_fov = addFloatSlider("FOV", CameraController::kMinFov, CameraController::kMaxFov, "%.1f",
                           [this](float v) { m_callbacks.fovChanged(v); });
    m_aperture = addFloatSlider("Aperture radius", 0.f, 0.5f, "%.3f",
                                [this](float v) { m_callbacks.apertureChanged(v); });
    m_focusDistance = addFloatSlider("Focus distance", 0.1f, 20.f, "%.2f",
                                     [this](float v) { m_callbacks.focusDistanceChanged(v); });
    m_moveSpeed = addFloatSlider("Move speed (units/s)", 0.001f, 10.f, "%.3g",
                                 [this](float v) { m_callbacks.moveSpeedChanged(v); }, true);
}

SettingsPanel::FloatSlider SettingsPanel::addFloatSlider(const std::string& title, float minValue,
                                                         float maxValue, const char* format,
                                                         std::function<void(float)> onChange,
                                                         bool logarithmic) {
    new nanogui::Label(m_window, title, "sans-bold");

    auto* row = new nanogui::Widget(m_window);
    row->setLayout(new nanogui::BoxLayout(nanogui::Orientation::Horizontal,
                                          nanogui::Alignment::Middle, 0, 10));

    FloatSlider s;
    s.format = format;
    s.logarithmic = logarithmic;
    s.slider = new nanogui::Slider(row);
    s.setRange(minValue, maxValue);
    s.slider->setFixedWidth(100);
    s.label = new nanogui::Label(row, "");
    s.label->setFixedWidth(45);

    nanogui::Label* label = s.label;
    s.slider->setCallback([label, format, onChange, logarithmic](float position) {
        const float v = logarithmic ? std::pow(10.f, position) : position;
        char text[32];
        std::snprintf(text, sizeof(text), format, v);
        label->setCaption(text);
        onChange(v);
    });
    return s;
}

void SettingsPanel::FloatSlider::setRange(float minValue, float maxValue) {
    if (logarithmic)
        slider->setRange({std::log10(minValue), std::log10(maxValue)});
    else
        slider->setRange({minValue, maxValue});
}

void SettingsPanel::FloatSlider::setValue(float v) {
    slider->setValue(logarithmic ? std::log10(v) : v);
    char text[32];
    std::snprintf(text, sizeof(text), format, v);
    label->setCaption(text);
}

nanogui::IntBox<int>* SettingsPanel::addIntBox(const std::string& title, int& value, int maxValue) {
    auto* row = new nanogui::Widget(m_window);
    row->setLayout(new nanogui::BoxLayout(nanogui::Orientation::Horizontal,
                                          nanogui::Alignment::Middle, 0, 10));

    auto* label = new nanogui::Label(row, title, "sans-bold");
    label->setFixedWidth(60);

    auto* box = new nanogui::IntBox<int>(row, value);
    box->setEditable(true);
    box->setSpinnable(true);
    box->setMinValue(1);
    box->setMaxValue(maxValue);
    box->setFixedWidth(80);
    box->setCallback([this, &value](int v) {
        value = v;
        m_callbacks.restart();
    });
    return box;
}

void SettingsPanel::setSceneInfo(const std::string& name, size_t renderedTriangles, size_t storedTriangles) {
    m_sceneLabel->setCaption(name);
    m_triangleLabel->setCaption("Triangles: " + std::to_string(renderedTriangles) +
                                " (" + std::to_string(storedTriangles) + " stored)");
    m_screen->performLayout();
}

void SettingsPanel::setFov(float fov) {
    m_fov.setValue(fov);
}

void SettingsPanel::setLens(float aperture, float focusDistance) {
    m_aperture.setValue(aperture);
    m_focusDistance.setValue(focusDistance);
}
void SettingsPanel::setMoveSpeed(float unitsPerSecond) {
    m_moveSpeed.setValue(unitsPerSecond);
}

void SettingsPanel::setMoveSpeedRange(float minUnitsPerSecond, float maxUnitsPerSecond) {
    m_moveSpeed.setRange(minUnitsPerSecond, maxUnitsPerSecond);
}

void SettingsPanel::setMaxDepth(int depth) {
    m_settings.maxDepth = depth < MAX_DEPTH_LIMIT ? depth : MAX_DEPTH_LIMIT;
    m_maxDepth->setValue(m_settings.maxDepth);
}

void SettingsPanel::setFps(float fps) {
    char text[32];
    std::snprintf(text, sizeof(text), "FPS: %.1f", fps);
    m_fpsLabel->setCaption(text);
}

} // namespace futaba
