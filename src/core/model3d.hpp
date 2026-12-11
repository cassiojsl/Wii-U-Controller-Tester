#pragma once
#include <cstdint>
#include <vector>
#include "core/snapshot.hpp"

// The motion view: a cube with X/Y/Z axes that turns with the controller.
// Axes: x right, y up, z toward the player. Seen from slightly above, with a little perspective.

enum class Part { AxisX, AxisY, AxisZ };  // the axis a face points along

struct Face {
    std::vector<Vec3> pts;  // convex, in order around the edge
    Vec3 normal;
    Part part;
    int decalOf;            // -1: side of the body; else the body face it sits on
};
struct Model { std::vector<Face> faces; };

const Model& cubeModel();  // the axes are drawn through it

// A face on screen, ready to fill. Drawn in the order returned.
struct Poly2 {
    static constexpr int kMaxPts = 16;
    float x[kMaxPts], y[kMaxPts];
    int n;
    Part part;
    float shade;  // 0..1 light on this face
    int decalOf;
};

// Turns the model by `rot` and projects it around (cx, cy).
// Faces turned away are skipped; decals come after the body faces they sit on.
std::vector<Poly2> project(const Model& m, const Mat3& rot, float cx, float cy, float scale);

// Tip of one axis (0 = X, 1 = Y, 2 = Z) of the turned controller, on screen.
struct AxisTip {
    float x, y;
    float depth;  // above 0: points toward the player
};
AxisTip projectAxis(const Mat3& rot, int axis, float cx, float cy, float scale);
