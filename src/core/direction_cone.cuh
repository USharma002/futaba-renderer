#pragma once

#include "types.cuh"
#include "common.cuh"
#include <cmath>

namespace futaba{

struct DirectionCone{
    float cosTheta = infinity();    // the extent of the cone
    Vector3f w;                     // axis of the cone

    DirectionCone() = default;
    HD DirectionCone(Vector3f w, float cosTheta): cosTheta(cosTheta), w(normalize(w)) {}

    HD bool isEmpty() const { return cosTheta == infinity(); }

    HD static DirectionCone Union(const DirectionCone& a, const DirectionCone& b) {
        if (a.isEmpty()) return b;
        if (b.isEmpty()) return a;

        // If one covers the other, return the bigger one
        float thetaA = SafeACos(a.cosTheta);
        float thetaB = SafeACos(b.cosTheta);
        float thetaD = SafeACos(dot(a.w, b.w));

        if (fminf(thetaD + thetaB, M_PI) <= thetaA){
            return a;
        }

        if (fminf(thetaD + thetaA, M_PI) <= thetaB){
            return b;
        }

        float thetaO = (thetaA + thetaB + thetaD)/2.f;
        if (thetaO >= M_PI){
            // Entire sphere
            return DirectionCone(a.w, -1.f);
        }

        float thetaR = thetaO - thetaA;
        Vector3f wr = cross(a.w, b.w);

        if (wr.lengthSquared() == 0.f){
            // Same axis: keep the wider cone. Opposite axes: entire sphere
            if (dot(a.w, b.w) > 0.f) return thetaA >= thetaB ? a : b;
            return DirectionCone(a.w, -1.f);
        }

        Vector3f w = Matrix4f::rotate(wr, radToDeg(thetaR)) * a.w;

        return DirectionCone(w, cosf(thetaO));
    }
};

}
