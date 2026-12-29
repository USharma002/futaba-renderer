#include "material_panel.h"
#include "common.cuh"
#include <nanogui/nanogui.h>
#include <nanogui/entypo.h>
#include <nanogui/opengl.h>
#include <algorithm>
#include <cstdio>

namespace futaba {

namespace {

using nanogui::Color;
using nanogui::Vector2i;

constexpr int   PANEL_WIDTH  = 290;
constexpr int   ROW_HEIGHT   = 21;
constexpr float LABEL_WIDTH  = 0.42f;   // share of a row taken by its label
constexpr float FIELD_RADIUS = 4.f;
constexpr float FONT_SIZE    = 15.f;

const Color WINDOW_COLOR(48, 255);
const Color TITLE_COLOR(36, 255);
const Color SECTION_COLOR(61, 255);
const Color FIELD_COLOR(84, 255);
const Color HOVER_COLOR(101, 255);
const Color FILL_COLOR(71, 114, 179, 255);
const Color BORDER_COLOR(29, 255);
const Color TEXT_COLOR(230, 255);

float clamp01(float v) {
    return std::min(std::max(v, 0.f), 1.f);
}

// ---------------------------------------------------------------------------
// Color conversions. Materials store linear RGB, the picker works in sRGB.
// ---------------------------------------------------------------------------

float toLinear(float v) {
    return v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f);
}

struct HSV {
    float hue        = 0.f;
    float saturation = 0.f;
    float value      = 0.f;
};

Color3f hsvToRgb(float hue, float saturation, float value) {
    const float sector   = std::fmod(hue, 1.f) * 6.f;
    const int   index    = (int)sector;
    const float fraction = sector - index;
    const float p = value * (1.f - saturation);
    const float q = value * (1.f - saturation * fraction);
    const float t = value * (1.f - saturation * (1.f - fraction));
    switch (index) {
        case 0:  return Color3f(value, t, p);
        case 1:  return Color3f(q, value, p);
        case 2:  return Color3f(p, value, t);
        case 3:  return Color3f(p, q, value);
        case 4:  return Color3f(t, p, value);
        default: return Color3f(value, p, q);
    }
}

// Greys have no hue and black has no saturation: those keep the values from previous
HSV rgbToHsv(const Color3f& c, const HSV& previous) {
    const float largest = std::max({ c.x, c.y, c.z });
    const float range   = largest - std::min({ c.x, c.y, c.z });

    HSV hsv = previous;
    hsv.value = largest;
    if (largest <= 0.f)
        return hsv;
    hsv.saturation = range / largest;
    if (range <= 0.f)
        return hsv;

    float sector;
    if (largest == c.x)
        sector = (c.y - c.z) / range;
    else if (largest == c.y)
        sector = 2.f + (c.z - c.x) / range;
    else
        sector = 4.f + (c.x - c.y) / range;
    hsv.hue = sector < 0.f ? sector / 6.f + 1.f : sector / 6.f;
    return hsv;
}

Color displayColor(const Color3f& linear) {
    return Color(clamp01(toSRGB(linear.x)), clamp01(toSRGB(linear.y)), clamp01(toSRGB(linear.z)), 1.f);
}

Color hueColor(float hue) {
    const Color3f c = hsvToRgb(hue, 1.f, 1.f);
    return Color(c.x, c.y, c.z, 1.f);
}

// ---------------------------------------------------------------------------
// Widgets
// ---------------------------------------------------------------------------

void drawText(NVGcontext* ctx, float x, float y, int align, const std::string& text) {
    nvgFontSize(ctx, FONT_SIZE);
    nvgFontFace(ctx, "sans");
    nvgTextAlign(ctx, align | NVG_ALIGN_MIDDLE);
    nvgFillColor(ctx, TEXT_COLOR);
    nvgText(ctx, x, y, text.c_str(), nullptr);
}

// A label on the left and a field on the right
class Row : public nanogui::Widget {
public:
    Row(nanogui::Widget* parent, const std::string& title) : Widget(parent), m_title(title) {}

    Vector2i preferredSize(NVGcontext*) const override { return Vector2i(PANEL_WIDTH, ROW_HEIGHT); }

protected:
    float fieldX() const { return mPos.x() + LABEL_WIDTH * mSize.x(); }
    float fieldWidth() const { return (1.f - LABEL_WIDTH) * mSize.x(); }
    float centerY() const { return mPos.y() + 0.5f * mSize.y(); }

    void drawLabel(NVGcontext* ctx) const {
        drawText(ctx, fieldX() - 10.f, centerY(), NVG_ALIGN_RIGHT, m_title);
    }

    void drawField(NVGcontext* ctx, const Color& color) const {
        nvgBeginPath(ctx);
        nvgRoundedRect(ctx, fieldX(), mPos.y() + 1.f, fieldWidth(), mSize.y() - 2.f, FIELD_RADIUS);
        nvgFillColor(ctx, color);
        nvgFill(ctx);
    }

    std::string m_title;
};

// A number shown as a filled bar; drag inside it to change the value
class ValueRow : public Row {
public:
    ValueRow(nanogui::Widget* parent, const std::string& title, float& value, float minValue, float maxValue,
             std::function<void()> onChange)
        : Row(parent, title), m_value(value), m_min(minValue), m_max(maxValue), m_onChange(std::move(onChange)) {
        setCursor(nanogui::Cursor::HResize);
    }

    void draw(NVGcontext* ctx) override {
        drawLabel(ctx);
        drawField(ctx, mMouseFocus ? HOVER_COLOR : FIELD_COLOR);

        const float filled = clamp01((m_value - m_min) / (m_max - m_min)) * fieldWidth();
        if (filled > 0.f) {
            nvgSave(ctx);
            nvgIntersectScissor(ctx, fieldX(), (float)mPos.y(), filled, (float)mSize.y());
            drawField(ctx, FILL_COLOR);
            nvgRestore(ctx);
        }

        char text[32];
        std::snprintf(text, sizeof(text), "%.3f", m_value);
        drawText(ctx, fieldX() + fieldWidth() - 8.f, centerY(), NVG_ALIGN_RIGHT, text);
    }

    bool mouseButtonEvent(const Vector2i& p, int button, bool down, int) override {
        m_dragging = button == GLFW_MOUSE_BUTTON_LEFT && down && p.x() >= fieldX();
        if (m_dragging)
            setFromMouse(p);
        return true;
    }

    bool mouseDragEvent(const Vector2i& p, const Vector2i&, int, int) override {
        if (m_dragging)
            setFromMouse(p);
        return true;
    }

private:
    void setFromMouse(const Vector2i& p) {
        m_value = m_min + clamp01((p.x() - fieldX()) / fieldWidth()) * (m_max - m_min);
        m_onChange();
    }

    float& m_value;
    float  m_min;
    float  m_max;
    bool   m_dragging = false;
    std::function<void()> m_onChange;
};

// A color swatch; click it to open or close the picker below
class ColorRow : public Row {
public:
    ColorRow(nanogui::Widget* parent, const std::string& title, const Color3f& color, bool textured)
        : Row(parent, title), m_color(color), m_textured(textured) {
        if (!textured)
            setCursor(nanogui::Cursor::Hand);
    }

    void setPicker(nanogui::Widget* picker) { m_picker = picker; }

    void draw(NVGcontext* ctx) override {
        drawLabel(ctx);
        if (m_textured) {
            drawField(ctx, SECTION_COLOR);
            drawText(ctx, fieldX() + 8.f, centerY(), NVG_ALIGN_LEFT, "Image texture");
            return;
        }
        drawField(ctx, displayColor(m_color));
        nvgStrokeColor(ctx, mMouseFocus ? TEXT_COLOR : BORDER_COLOR);
        nvgStrokeWidth(ctx, 1.f);
        nvgStroke(ctx);
    }

    bool mouseButtonEvent(const Vector2i&, int button, bool down, int) override {
        if (m_picker && button == GLFW_MOUSE_BUTTON_LEFT && down) {
            m_picker->setVisible(!m_picker->visible());
            screen()->performLayout();
        }
        return true;
    }

private:
    const Color3f&   m_color;
    bool             m_textured;
    nanogui::Widget* m_picker = nullptr;
};

// Saturation and value in a square, hue in the bar next to it
class ColorPicker : public nanogui::Widget {
public:
    ColorPicker(nanogui::Widget* parent, Color3f& color, std::function<void()> onChange)
        : Widget(parent), m_color(color), m_onChange(std::move(onChange)) {
        setCursor(nanogui::Cursor::Crosshair);
    }

    Vector2i preferredSize(NVGcontext*) const override { return Vector2i(PANEL_WIDTH, 150); }

    void draw(NVGcontext* ctx) override {
        updateFromColor();

        const float x = (float)mPos.x(), y = (float)mPos.y(), w = squareWidth(), h = (float)mSize.y();
        const Color white(255, 255), black(0, 255), transparent(0, 0);
        fillRect(ctx, x, y, w, h, nvgLinearGradient(ctx, x, y, x + w, y, white, hueColor(m_hsv.hue)));
        fillRect(ctx, x, y, w, h, nvgLinearGradient(ctx, x, y, x, y + h, transparent, black));

        const float barX    = x + w + GAP;
        const float segment = h / 6.f;
        for (int i = 0; i < 6; ++i) {
            const float top = y + i * segment;
            fillRect(ctx, barX, top, HUE_WIDTH, segment,
                     nvgLinearGradient(ctx, barX, top, barX, top + segment, hueColor(i / 6.f), hueColor((i + 1) / 6.f)));
        }

        nvgBeginPath(ctx);
        nvgCircle(ctx, x + m_hsv.saturation * w, y + (1.f - clamp01(m_hsv.value)) * h, 5.f);
        nvgFillColor(ctx, displayColor(m_color));
        nvgFill(ctx);
        drawOutline(ctx);

        nvgBeginPath(ctx);
        nvgRoundedRect(ctx, barX - 2.f, y + m_hsv.hue * h - 3.f, HUE_WIDTH + 4.f, 6.f, 2.f);
        drawOutline(ctx);
    }

    bool mouseButtonEvent(const Vector2i& p, int button, bool down, int) override {
        m_dragging    = button == GLFW_MOUSE_BUTTON_LEFT && down;
        m_draggingHue = p.x() > mPos.x() + squareWidth() + 0.5f * GAP;
        if (m_dragging)
            setFromMouse(p);
        return true;
    }

    bool mouseDragEvent(const Vector2i& p, const Vector2i&, int, int) override {
        if (m_dragging)
            setFromMouse(p);
        return true;
    }

private:
    static constexpr float HUE_WIDTH = 18.f;
    static constexpr float GAP       = 10.f;

    float squareWidth() const { return mSize.x() - HUE_WIDTH - GAP; }

    static void fillRect(NVGcontext* ctx, float x, float y, float w, float h, const NVGpaint& paint) {
        nvgBeginPath(ctx);
        nvgRect(ctx, x, y, w, h);
        nvgFillPaint(ctx, paint);
        nvgFill(ctx);
    }

    // White on black, visible on any color
    static void drawOutline(NVGcontext* ctx) {
        nvgStrokeColor(ctx, Color(0, 255));
        nvgStrokeWidth(ctx, 3.f);
        nvgStroke(ctx);
        nvgStrokeColor(ctx, Color(255, 255));
        nvgStrokeWidth(ctx, 1.5f);
        nvgStroke(ctx);
    }

    // Follows changes made through the R, G and B rows
    void updateFromColor() {
        if (m_color.x == m_shown.x && m_color.y == m_shown.y && m_color.z == m_shown.z)
            return;
        m_hsv   = rgbToHsv(toSRGB(m_color), m_hsv);
        m_shown = m_color;
    }

    void setFromMouse(const Vector2i& p) {
        const float down = clamp01((p.y() - mPos.y()) / (float)mSize.y());
        if (m_draggingHue) {
            m_hsv.hue = std::min(down, 0.9999f);
        } else {
            m_hsv.saturation = clamp01((p.x() - mPos.x()) / squareWidth());
            m_hsv.value      = 1.f - down;
        }
        const Color3f srgb = hsvToRgb(m_hsv.hue, m_hsv.saturation, m_hsv.value);
        m_color = Color3f(toLinear(srgb.x), toLinear(srgb.y), toLinear(srgb.z));
        m_shown = m_color;
        m_onChange();
    }

    Color3f& m_color;
    Color3f  m_shown = Color3f(-1.f);   // the color m_hsv was made from
    HSV      m_hsv;
    bool     m_dragging    = false;
    bool     m_draggingHue = false;
    std::function<void()> m_onChange;
};

// A section title; click it to show or hide the section's rows
class SectionHeader : public nanogui::Widget {
public:
    SectionHeader(nanogui::Widget* parent, const std::string& title) : Widget(parent), m_title(title) {
        setCursor(nanogui::Cursor::Hand);
    }

    void setContent(nanogui::Widget* content) { m_content = content; }

    Vector2i preferredSize(NVGcontext*) const override { return Vector2i(PANEL_WIDTH, 24); }

    void draw(NVGcontext* ctx) override {
        const float centerY = mPos.y() + 0.5f * mSize.y();

        nvgBeginPath(ctx);
        nvgRoundedRect(ctx, (float)mPos.x(), (float)mPos.y(), (float)mSize.x(), (float)mSize.y(), FIELD_RADIUS);
        nvgFillColor(ctx, mMouseFocus ? FIELD_COLOR : SECTION_COLOR);
        nvgFill(ctx);

        const int icon = m_content->visible() ? ENTYPO_ICON_CHEVRON_DOWN : ENTYPO_ICON_CHEVRON_RIGHT;
        nvgFontSize(ctx, 14.f);
        nvgFontFace(ctx, "icons");
        nvgTextAlign(ctx, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        nvgFillColor(ctx, TEXT_COLOR);
        nvgText(ctx, mPos.x() + 13.f, centerY, nanogui::utf8(icon).data(), nullptr);

        drawText(ctx, mPos.x() + 26.f, centerY, NVG_ALIGN_LEFT, m_title);
    }

    bool mouseButtonEvent(const Vector2i&, int button, bool down, int) override {
        if (button == GLFW_MOUSE_BUTTON_LEFT && down) {
            m_content->setVisible(!m_content->visible());
            screen()->performLayout();
        }
        return true;
    }

private:
    std::string      m_title;
    nanogui::Widget* m_content = nullptr;
};

nanogui::BoxLayout* columnLayout(int margin, int spacing) {
    return new nanogui::BoxLayout(nanogui::Orientation::Vertical, nanogui::Alignment::Fill, margin, spacing);
}

nanogui::Theme* panelTheme(const nanogui::Theme& base) {
    auto* theme = new nanogui::Theme(base);
    theme->mWindowCornerRadius      = 6;
    theme->mWindowFillFocused       = WINDOW_COLOR;
    theme->mWindowFillUnfocused     = WINDOW_COLOR;
    theme->mWindowHeaderGradientTop = TITLE_COLOR;
    theme->mWindowHeaderGradientBot = TITLE_COLOR;
    theme->mWindowHeaderSepTop      = TITLE_COLOR;
    theme->mWindowHeaderSepBot      = BORDER_COLOR;
    theme->mWindowTitleFocused      = TEXT_COLOR;
    theme->mWindowTitleUnfocused    = TEXT_COLOR;
    return theme;
}

} // namespace

// ---------------------------------------------------------------------------
// Panel
// ---------------------------------------------------------------------------

void MaterialPanel::show(const Material& material, std::function<void(const Material&)> onChange) {
    hide();
    m_material = material;
    m_onChange = std::move(onChange);

    m_window = new nanogui::Window(m_screen, "Material");
    m_window->setTheme(panelTheme(*m_screen->theme()));
    m_window->setLayout(columnLayout(10, 5));

    auto* close = new nanogui::Button(m_window->buttonPanel(), "", ENTYPO_ICON_CROSS);
    close->setCallback([this] { m_window->setVisible(false); });

    switch (m_material.type) {
        case BSDF_ID_DIFFUSE:
            addDiffuse();
            break;
        case BSDF_ID_PRINCIPLED:
            addPrincipled();
            break;
        default:
            new nanogui::Label(m_window, "This BSDF can't be edited yet");
            break;
    }

    m_screen->performLayout();
    m_window->setPosition(nanogui::Vector2i(m_screen->width() - m_window->width() - 15, 120));
}

void MaterialPanel::hide() {
    if (m_window)
        m_window->dispose();
    m_window = nullptr;
}

void MaterialPanel::addDiffuse() {
    m_window->setTitle("Diffuse BSDF");
    addColor(m_window, "Reflectance", m_material.albedo, m_material.albedoTex);
}

void MaterialPanel::addPrincipled() {
    m_window->setTitle("Principled BSDF");
    addColor(m_window, "Base Color", m_material.albedo, m_material.albedoTex);
    addValue(m_window, "Metallic", m_material.metallic, 0.f, 1.f);
    addValue(m_window, "Roughness", m_material.roughness, 0.f, 1.f);
    addValue(m_window, "IOR", m_material.intIOR, 1.f, 2.5f);

    nanogui::Widget* subsurface = addSection("Subsurface");
    addValue(subsurface, "Flatness", m_material.flatness, 0.f, 1.f);

    nanogui::Widget* specular = addSection("Specular");
    addValue(specular, "Tint", m_material.specTint, 0.f, 1.f);
    addValue(specular, "Anisotropic", m_material.anisotropic, 0.f, 1.f);

    nanogui::Widget* transmission = addSection("Transmission");
    addValue(transmission, "Weight", m_material.specTrans, 0.f, 1.f);

    nanogui::Widget* clearcoat = addSection("Clearcoat");
    addValue(clearcoat, "Weight", m_material.clearcoat, 0.f, 1.f);
    addValue(clearcoat, "Gloss", m_material.clearcoatGloss, 0.f, 1.f);

    nanogui::Widget* sheen = addSection("Sheen");
    addValue(sheen, "Weight", m_material.sheen, 0.f, 1.f);
    addValue(sheen, "Tint", m_material.sheenTint, 0.f, 1.f);
}

nanogui::Widget* MaterialPanel::addSection(const std::string& title) {
    auto* header  = new SectionHeader(m_window, title);
    auto* content = new nanogui::Widget(m_window);
    content->setLayout(columnLayout(0, 3));
    header->setContent(content);
    return content;
}

void MaterialPanel::addValue(nanogui::Widget* parent, const std::string& title, float& value,
                             float minValue, float maxValue) {
    new ValueRow(parent, title, value, minValue, maxValue, [this] { m_onChange(m_material); });
}

void MaterialPanel::addColor(nanogui::Widget* parent, const std::string& title, Color3f& color, int textureId) {
    const bool textured = textureId >= 0;
    auto* row = new ColorRow(parent, title, color, textured);
    if (textured)
        return;

    auto* picker = new nanogui::Widget(parent);
    picker->setLayout(columnLayout(0, 3));
    picker->setVisible(false);
    row->setPicker(picker);

    new ColorPicker(picker, color, [this] { m_onChange(m_material); });
    addValue(picker, "R", color.x, 0.f, 1.f);
    addValue(picker, "G", color.y, 0.f, 1.f);
    addValue(picker, "B", color.z, 0.f, 1.f);
}

} // namespace futaba
