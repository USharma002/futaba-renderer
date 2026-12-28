#pragma once

#include <algorithm>
#include <vector>

#include "common.cuh"
#include "aabb.cuh"
#include "direction_cone.cuh"
#include "light_sample.cuh"

namespace futaba {
// Based on Estevez & Kulla (2018), "Importance Sampling of Many Lights with Adaptive Tree Splitting"

struct LightBounds {
    AABB          box;
    float         power      = 0.f;     // E in the paper: strongest radiance times area, or intensity
    DirectionCone normalCone;           // w and thetaO in the paper
    float         cosTheta_e = 0.f;     // how far light spreads beyond the normals
    bool          twoSided   = false;
    int           triangleId = -1;      // -1 if the light isn't a triangle
    int           emitterId  = -1;      // -1 for a group of lights

    Point3f centroid() const {
        return box.centroid();
    }

    static LightBounds Union(const LightBounds& a, const LightBounds& b) {
        if (a.normalCone.isEmpty()) return b;
        if (b.normalCone.isEmpty()) return a;

        LightBounds result;
        result.box = a.box;
        result.box.expand(b.box);
        result.power      = a.power + b.power;
        result.normalCone = DirectionCone::Union(a.normalCone, b.normalCone);
        result.cosTheta_e = fminf(a.cosTheta_e, b.cosTheta_e);
        result.twoSided   = a.twoSided || b.twoSided;
        return result;
    }
};

// Leaf: bounds.emitterId is the light. Inner node: bounds.emitterId = -1, children at this node + 1 and rightChild.
// Aligned so the GPU can read a node in four 16-byte loads.
struct alignas(16) LightBVHNode {
    LightBounds bounds;
    int         rightChild = -1;

    HD bool isLeaf() const { return bounds.emitterId >= 0; }
};

// Picks a light by walking down a tree, choosing each child in proportion to its importance.
// The environment light has no position, so it is chosen before the tree, with environmentPmf().
struct BVHLightSampler {
    LightBVHNode* nodes         = nullptr;   // nodes[0] is the root
    uint32_t*     bitTrails     = nullptr;   // per light, its path from the root: bit i is 1 if it turns right at depth i
    int*          lightOffsets  = nullptr;   // per emitter, its first index in lights minus its first triangleId

    uint32_t      nodeCount     = 0;
    int           environmentId = -1;

    // 50% chance of choosing the envmap for now
    HD float environmentPmf() const {
        if (environmentId < 0) return 0.f;
        return nodeCount > 0 ? 0.5f : 1.f;
    }

    // Lights with no power stay out of the tree.
    // Allocates nodes and bitTrails (lightCount entries) with new[]; uploadLightBVH deletes them.
    void build(LightBounds* lights, uint32_t lightCount) {
        LightBounds* end = std::partition(lights, lights + lightCount,
                                  [](const LightBounds& light) { return light.power > 0.f; });
        const int count = (int)(end - lights);
        if (count == 0) return;

        nodes = new LightBVHNode[2 * lightCount];
        bitTrails = new uint32_t[lightCount]();
        nodeCount++;

        subDivide(nodes[0], lights, 0, count, 0, 0);
    }

    void sortByAxis(LightBounds* lights, int left, int right, int axis){
        std::sort(lights + left, lights + right,
        [axis](const LightBounds& a, const LightBounds& b) {
            return a.centroid()[axis] < b.centroid()[axis];
        });
    }

    void subDivide(LightBVHNode &root, LightBounds* lights, int left, int right, uint32_t bitTrail, int depth){
        if (right - left == 1){
            root.bounds = lights[left];

            if (root.bounds.triangleId >= 0){
                bitTrails[lightOffsets[root.bounds.emitterId] + root.bounds.triangleId] = bitTrail;
            }

            return;
        }

        for(int i = left; i < right; i++){
            root.bounds = LightBounds::Union(root.bounds, lights[i]);
        }

        int splitPosition = left + 1;
        int bestAxis = 0;
        float currCost = infinity();

        for(int axis = 0; axis < 3; axis++){
            sortByAxis(lights, left, right, axis);

            int N = right - left;
            std::vector<LightBounds> leftToRight(N);
            std::vector<LightBounds> rightToLeft(N);

            leftToRight[0] = lights[left];
            for(int i=1; i < N; i++){
                leftToRight[i] = LightBounds::Union(leftToRight[i - 1], lights[left + i]);
            }

            rightToLeft[N - 1] = lights[right - 1];
            for(int i= N - 2; i >= 0; i--){
                rightToLeft[i] = LightBounds::Union(rightToLeft[i + 1], lights[left + i]);
            }

            for(int i = 0; i < N - 1; i++){
                float cost = splitCost(root.bounds, axis, leftToRight[i], rightToLeft[i + 1]);

                if (cost < currCost){
                    splitPosition = left + i + 1;
                    bestAxis = axis;
                    currCost = cost;
                }
            }
        }

        sortByAxis(lights, left, right, bestAxis);

        uint32_t leftNodeIndex = nodeCount++;
        subDivide(nodes[leftNodeIndex], lights, left, splitPosition, bitTrail, depth + 1);
        uint32_t rightNodeIndex = nodeCount++;
        root.rightChild = rightNodeIndex;

        subDivide(nodes[rightNodeIndex], lights, splitPosition, right, bitTrail | (1u << depth), depth + 1);
    }

    float M_omega(float cosTheta_o, float cosTheta_e){
        float theta_e = acosf(cosTheta_e);
        float theta_o = acosf(cosTheta_o);

        float theta_w = fminf(theta_o + theta_e, M_PI);

        float normalConeTerm = 2 * M_PI * ( 1 - cosTheta_o);
        float effectTerm = M_PI * (2 * theta_w * sinf(theta_o) - cosf(theta_o - 2 * theta_w) - 2 * theta_o * sinf(theta_o) + cosf(theta_o)) / 2.f;
        return normalConeTerm + effectTerm;
    }

    float splitCost(const LightBounds& node, int axis, const LightBounds& left, const LightBounds& right){
        float EL = left.power;
        float ER = right.power;

        float MAL = left.box.surfaceArea();
        float MAR = right.box.surfaceArea();

        float M_omegaL = M_omega(left.normalCone.cosTheta, left.cosTheta_e);
        float M_omegaR = M_omega(right.normalCone.cosTheta, right.cosTheta_e);

        const Vector3f extent = node.box.max - node.box.min;
        float K = maxComponent(extent) / extent[axis];

        return K * (EL * MAL * M_omegaL + ER * MAR * M_omegaR);
    }

    // n is the shading normal at ref, zero inside a medium
    HD static float importance(const LightBounds &bounds, const Point3f& ref, const Normal3f& n) {
        const Point3f center = bounds.box.centroid();
        const float   radius = 0.5f * length(bounds.box.max - bounds.box.min);
        const float   d      = length(ref - center);

        const Vector3f toRef = normalize(ref - center);
        const float theta_u = d > radius ? asinf(radius / d) : M_PI;

        float cosTheta_i = 1.f;
        if (dot(n, n) > 0.f) {
            float theta_i = SafeACos(fabsf(dot(n, toRef)));
            float theta_dash_i = fmaxf(theta_i - theta_u, 0.f);
            cosTheta_i = cosf(theta_dash_i);
        }

        float cosTheta = dot(bounds.normalCone.w, toRef);
        if (bounds.twoSided) cosTheta = fabsf(cosTheta);
        float theta = SafeACos(cosTheta);
        float theta_o = acosf(bounds.normalCone.cosTheta);
        float theta_e = acosf(bounds.cosTheta_e);
        float theta_dash = fmaxf(theta - theta_o - theta_u, 0.f);

        const float d2 = fmaxf(d * d, 0.25f * radius * radius);
        float Is = fabsf(cosTheta_i) * bounds.power / d2;
        return theta_dash < theta_e ? cosf(theta_dash) * Is : 0.f;
    }

    HD LightSample sample(const Point3f& ref, const Normal3f& n, float u) const {
        const float pEnv = environmentPmf();
        if (u < pEnv)
            return LightSample{environmentId, -1, pEnv};
        if (nodeCount == 0){
            return LightSample{};
        }

        u = (u - pEnv) / (1.f - pEnv);

        uint32_t curr = 0;
        float pmf = 1.f - pEnv;
        LightBVHNode node = nodes[curr];
        while (!node.isLeaf()){
            const LightBVHNode leftChild = nodes[curr + 1];
            const LightBVHNode rightChild = nodes[node.rightChild];

            float IL = importance(leftChild.bounds, ref, n);
            float IR = importance(rightChild.bounds, ref, n);

            if (IL + IR <= 0.f) return LightSample{};

            const float pLeft = IL / (IL + IR);
            if (u < pLeft){
                u = u / pLeft;
                pmf *= pLeft;
                curr = curr + 1;
            }else{
                u = (u - pLeft) / (1.f - pLeft);
                pmf *= 1.f - pLeft;
                curr = node.rightChild;
            }

            node = nodes[curr];
        }

        return LightSample{node.bounds.emitterId, node.bounds.triangleId, pmf};
    }

    HD float pmf(const Point3f& ref, const Normal3f& n, int emitterId, int triangleId) const {
        const float pEnv = environmentPmf();
        if (emitterId == environmentId) return pEnv;
        if (nodeCount == 0) return 0.f;

        uint32_t bitTrail = bitTrails[lightOffsets[emitterId] + triangleId];

        uint32_t curr = 0;
        float pmf = 1.f - pEnv;
        LightBVHNode node = nodes[curr];
        while (!node.isLeaf()){
            const LightBVHNode leftChild = nodes[curr + 1];
            const LightBVHNode rightChild = nodes[node.rightChild];

            float IL = importance(leftChild.bounds, ref, n);
            float IR = importance(rightChild.bounds, ref, n);

            if (IL + IR <= 0.f) return 0.f;

            const float pLeft = IL / (IL + IR);
            if (bitTrail & 1){
                pmf *= 1.f - pLeft;
                curr = node.rightChild;
            }else{
                pmf *= pLeft;
                curr = curr + 1;
            }

            bitTrail >>= 1;
            node = nodes[curr];
        }
        return pmf;
    }
};

} // namespace futaba
