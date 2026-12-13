#include "axis_gizmo.h"
#include <nanogui/opengl.h>

namespace futaba {

void drawAxisGizmo(NVGcontext* vg, const PerspectiveCamera& camera, int windowWidth) {
    const float size    = 80.f;
    const float margin  = 20.f;
    const float centerX = windowWidth - size / 2.f - margin;
    const float centerY = size / 2.f + margin;
    const float length  = size * 0.35f;

    nvgSave(vg);

    nvgBeginPath(vg);
    nvgCircle(vg, centerX, centerY, size / 2.f);
    nvgFillColor(vg, nvgRGBA(40, 40, 40, 150));
    nvgFill(vg);

    auto drawAxis = [&](const Vector3f& axis, NVGcolor color, const char* label) {
        const float endX = centerX + dot(axis, camera.right) * length;
        const float endY = centerY - dot(axis, camera.trueUp) * length;

        nvgBeginPath(vg);
        nvgMoveTo(vg, centerX, centerY);
        nvgLineTo(vg, endX, endY);
        nvgStrokeColor(vg, color);
        nvgStrokeWidth(vg, 2.f);
        nvgStroke(vg);

        nvgBeginPath(vg);
        nvgCircle(vg, endX, endY, 8.f);
        nvgFillColor(vg, color);
        nvgFill(vg);

        nvgFontSize(vg, 14.f);
        nvgFontFace(vg, "sans-bold");
        nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        nvgFillColor(vg, nvgRGBA(255, 255, 255, 255));
        nvgText(vg, endX, endY, label, nullptr);
    };

    drawAxis(Vector3f(1, 0, 0), nvgRGBA(255, 50, 50, 255), "X");
    drawAxis(Vector3f(0, 1, 0), nvgRGBA(50, 255, 50, 255), "Y");
    drawAxis(Vector3f(0, 0, 1), nvgRGBA(50, 50, 255, 255), "Z");

    nvgRestore(vg);
}

} // namespace futaba
