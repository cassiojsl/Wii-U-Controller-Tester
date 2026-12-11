#include "core/orient.hpp"
#include <cmath>

float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

Vec3 normalized(Vec3 v) {
    const float len = std::sqrt(dot(v, v));
    return len > 1e-6f ? Vec3{v.x / len, v.y / len, v.z / len} : Vec3{};
}

Vec3 apply(const Mat3& m, Vec3 v) {
    return {m.x.x * v.x + m.y.x * v.y + m.z.x * v.z,
            m.x.y * v.x + m.y.y * v.y + m.z.y * v.z,
            m.x.z * v.x + m.y.z * v.y + m.z.z * v.z};
}

Mat3 mul(const Mat3& a, const Mat3& b) { return {apply(a, b.x), apply(a, b.y), apply(a, b.z)}; }

Mat3 transpose(const Mat3& m) {
    return {{m.x.x, m.y.x, m.z.x}, {m.x.y, m.y.y, m.z.y}, {m.x.z, m.y.z, m.z.z}};
}

Mat3 orthonormalized(const Mat3& m) {
    const Vec3 x = normalized(m.x);
    const Vec3 z = normalized(cross(x, m.y));
    if (dot(x, x) == 0 || dot(z, z) == 0) return Mat3{};  // broken reading
    return {x, cross(z, x), z};
}

Mat3 relativeTo(const Mat3& ref, const Mat3& cur) { return mul(transpose(ref), cur); }

Mat3 tiltFromGravity(Vec3 accel) {
    const Vec3 a = normalized(accel), down{0, -1, 0};
    if (dot(a, a) == 0) return Mat3{};
    const float c = dot(a, down);
    if (c < -0.9999f) return Mat3{{-1, 0, 0}, {0, -1, 0}, {0, 0, 1}};  // upside down: half turn
    // Rodrigues: R = I + [v]x + [v]x^2 / (1 + c), with v = a x down.
    const Vec3 v = cross(a, down);
    const float k = 1 / (1 + c);
    return {{1 - k * (v.y * v.y + v.z * v.z), v.z + k * v.x * v.y, -v.y + k * v.x * v.z},
            {-v.z + k * v.x * v.y, 1 - k * (v.x * v.x + v.z * v.z), v.x + k * v.y * v.z},
            {v.y + k * v.x * v.z, -v.x + k * v.y * v.z, 1 - k * (v.x * v.x + v.y * v.y)}};
}
