#pragma once
#include "core/snapshot.hpp"

// Small 3D math for the motion view. A Mat3 holds where the controller's
// x, y and z axes point (one column each).
float dot(Vec3 a, Vec3 b);
Vec3 cross(Vec3 a, Vec3 b);
Vec3 normalized(Vec3 v);  // zero stays zero
Vec3 apply(const Mat3& m, Vec3 v);
Mat3 mul(const Mat3& a, const Mat3& b);
Mat3 transpose(const Mat3& m);
Mat3 orthonormalized(const Mat3& m);  // sensor matrices drift: make the axes square again

// Orientation since `ref` was taken (what "Recenter" saves).
Mat3 relativeTo(const Mat3& ref, const Mat3& cur);

// Tilt only, from the accelerometer: the smallest turn that makes the
// measured gravity point straight down (-y). Turning flat on a table can't be seen.
Mat3 tiltFromGravity(Vec3 accel);
