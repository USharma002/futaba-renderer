#pragma once

#include <vector>

#include "common.cuh"
#include "aabb.cuh"
#include "triangle.cuh"

namespace futaba {

// Leaf: triCount triangles from indices[firstTriIndex].
// Inner node: triCount = 0, children at leftNode and leftNode + 1.
struct BVHNode{
    AABB aabb;
    uint32_t leftNode, firstTriIndex, triCount;

    HD bool isLeaf(){
        return triCount > 0;
    }
};

// Binned SAH BVH, built on the CPU. Triangles stay in place; indices is reordered instead.
struct BVH {
    BVHNode*  nodes      = nullptr;   // nodes[0] is the root
    uint32_t* indices    = nullptr;   // triangle ids, grouped by leaf
    uint32_t  nodeCount  = 0;

    void buildBVH(const Triangle* tris, uint32_t count) {
        std::vector<AABB> boxes(count);
        std::vector<Point3f> centroids(count);
        for (uint32_t i = 0; i < count; ++i) {
            boxes[i].expand(tris[i].p0);
            boxes[i].expand(tris[i].p1);
            boxes[i].expand(tris[i].p2);
            centroids[i] = tris[i].centroid();
        }
        build(boxes.data(), centroids.data(), count);
    }

    // Any primitives given as boxes and centroids (also the TLAS). At most 2n - 1 nodes.
    void build(const AABB* boxes, const Point3f* centroids, uint32_t triCount){
        nodes = new BVHNode[2*triCount];
        nodes[0].firstTriIndex = 0;
        nodes[0].triCount      = triCount;
        nodeCount++;

        indices = new uint32_t[triCount];
        for(int i=0; i<triCount; i++) indices[i] = i;

        subDivide(nodes[0], boxes, centroids, triCount);
    }

    static float surfaceArea(const AABB& box) {
        Vector3f e = box.max - box.min;
        return 2.f * (e.x * e.y + e.y * e.z + e.z * e.x);
    }

    // Cheapest split over BINS centroid bins per axis, or infinity if none.
    //     cost = N_left * area(left) + N_right * area(right)
    float findBestSplit(const BVHNode& node, const AABB* boxes, const Point3f* centroids, int& bestAxis, float& bestPos) const {
        constexpr int BINS = 12;
        const uint32_t first = node.firstTriIndex, last = node.firstTriIndex + node.triCount;
        float bestCost = infinity();

        for (int axis = 0; axis < 3; axis++) {
            // Centroid range along this axis
            float cmin = infinity(), cmax = -infinity();
            for (uint32_t i = first; i < last; i++) {
                float c = centroids[indices[i]][axis];
                cmin = fminf(cmin, c);
                cmax = fmaxf(cmax, c);
            }
            if (cmin == cmax) continue;

            // Count and bound the triangles in each bin
            AABB     binBox[BINS];
            uint32_t binCount[BINS] = {};
            const float scale = BINS / (cmax - cmin);
            for (uint32_t i = first; i < last; i++) {
                const AABB& box = boxes[indices[i]];
                int b = std::min(BINS - 1, (int)((centroids[indices[i]][axis] - cmin) * scale));
                binCount[b]++;
                binBox[b].expand(box.min);
                binBox[b].expand(box.max);
            }

            // Count and area on each side of the plane after bin i
            float    leftArea[BINS - 1], rightArea[BINS - 1];
            uint32_t leftCount[BINS - 1], rightCount[BINS - 1];
            AABB     leftBox, rightBox;
            uint32_t leftSum = 0, rightSum = 0;
            for (int i = 0; i < BINS - 1; i++) {
                leftSum += binCount[i];
                leftCount[i] = leftSum;
                if (binCount[i]) {
                    leftBox.expand(binBox[i].min);
                    leftBox.expand(binBox[i].max);
                }
                leftArea[i] = surfaceArea(leftBox);

                const int j = BINS - 1 - i;
                rightSum += binCount[j];
                rightCount[j - 1] = rightSum;
                if (binCount[j]) {
                    rightBox.expand(binBox[j].min);
                    rightBox.expand(binBox[j].max);
                }
                rightArea[j - 1] = surfaceArea(rightBox);
            }

            for (int i = 0; i < BINS - 1; i++) {
                if (leftCount[i] == 0 || rightCount[i] == 0) continue;
                float cost = leftCount[i] * leftArea[i] + rightCount[i] * rightArea[i];
                if (cost < bestCost) {
                    bestCost = cost;
                    bestAxis = axis;
                    bestPos  = cmin + (i + 1) / scale;
                }
            }
        }
        return bestCost;
    }

    void subDivide(BVHNode &node, const AABB* boxes, const Point3f* centroids, uint32_t triCount){

        // Bound the node's triangles
        for(int i=node.firstTriIndex; i< node.firstTriIndex + node.triCount; i++){
            node.aabb.expand(boxes[indices[i]].min);
            node.aabb.expand(boxes[indices[i]].max);
        }

        if(node.triCount <= 2) return;

        // Stay a leaf if splitting costs more than N * area(node)
        int axis = 0;
        float splitPos = 0.f;
        float splitCost = findBestSplit(node, boxes, centroids, axis, splitPos);
        if (splitCost >= node.triCount * surfaceArea(node.aabb)) return;

        // Move triangles left of the plane to the front
        uint32_t left = node.firstTriIndex;

        uint32_t leftCount = 0;
        for(int i=node.firstTriIndex; i< node.firstTriIndex + node.triCount; i++){
            if(centroids[indices[i]][axis] < splitPos){
                std::swap(indices[left], indices[i]);
                left++;
                leftCount++;
            }
        }

        if (leftCount == 0 || leftCount == node.triCount) return;

        uint32_t leftNodeIndex = nodeCount++;
        uint32_t rightNodeIndex = nodeCount++;

        nodes[leftNodeIndex].firstTriIndex = node.firstTriIndex;
        nodes[leftNodeIndex].triCount = leftCount;

        nodes[rightNodeIndex].firstTriIndex = left;
        nodes[rightNodeIndex].triCount = node.triCount - leftCount;

        subDivide(nodes[leftNodeIndex], boxes, centroids, triCount);
        subDivide(nodes[rightNodeIndex], boxes, centroids, triCount);

        node.triCount = 0;
        node.leftNode = leftNodeIndex;
    }

    // Closest hit, or false. `boxes` are the triangles; rec.prim_id is the hit triangle's index.
    HD bool intersect(const Ray& ray, float tmin, float tmax, const Triangle* boxes, SurfaceInteraction& rec, bool use_vertex_normals, TraversalStats* stats = nullptr) const {
        if (nodeCount == 0) return false;

        uint32_t stack[64];
        stack[0] = 0;
        int stackCount = 1;

        bool hit = false;
        SurfaceInteraction candidate;
        float closest = tmax;

        while(stackCount){
            if(stats) stats->nodeVisits += 1;

            BVHNode node = nodes[stack[--stackCount]];
            if(nodes[stack[stackCount]].aabb.intersect(ray, ray.mint, ray.maxt)){
                if (nodes[stack[stackCount ]].isLeaf()){

                    for(int i=node.firstTriIndex; i<node.firstTriIndex + node.triCount; i++){
                        if(boxes[indices[i]].intersect(ray, tmin, closest, candidate, use_vertex_normals)){
                            hit = true;
                            rec = candidate;
                            closest = rec.t;
                            rec.prim_id = indices[i];

                            if(stats) stats->triTests += 1;

                        };
                    }
                }
                else{
                    stack[stackCount++] = node.leftNode;
                    stack[stackCount++] = node.leftNode + 1;
                }
            }
        }

        return hit;
    }

};

} // namespace futaba
