#include <algorithm>
#include "check.hpp"
#include <cmath>
#include "core/model3d.hpp"
#include "core/orient.hpp"

static bool near(Vec3 a, Vec3 b, float eps = 1e-4f) {
    return std::fabs(a.x - b.x) < eps && std::fabs(a.y - b.y) < eps && std::fabs(a.z - b.z) < eps;
}
static Mat3 rotY(float deg) {  // turn around the vertical axis
    const float r = deg * 3.14159265f / 180, c = std::cos(r), s = std::sin(r);
    return Mat3{{c, 0, -s}, {0, 1, 0}, {s, 0, c}};
}

TEST(relative_orientation_is_identity_at_reference) {
    const Mat3 m = rotY(40);
    const Mat3 r = relativeTo(m, m);
    CHECK(near(r.x, {1, 0, 0}) && near(r.y, {0, 1, 0}) && near(r.z, {0, 0, 1}));
}

TEST(relative_orientation_keeps_the_turn_since_reference) {
    const Mat3 r = relativeTo(rotY(30), rotY(75));
    CHECK(near(r.x, rotY(45).x) && near(r.z, rotY(45).z));
}

TEST(orthonormalized_fixes_drifted_axes) {
    const Mat3 m = orthonormalized(Mat3{{2, 0.1f, 0}, {0, 1, 0.05f}, {0, 0, 3}});
    CHECK(std::fabs(dot(m.x, m.y)) < 1e-5f && std::fabs(dot(m.y, m.z)) < 1e-5f);
    CHECK(std::fabs(dot(m.x, m.x) - 1) < 1e-5f);
}

TEST(tilt_from_gravity_points_gravity_down) {
    // Lying flat: gravity along -y, nothing to rotate.
    const Mat3 flat = tiltFromGravity({0, -1, 0});
    CHECK(near(flat.y, {0, 1, 0}));
    // Any reading: after the tilt, the measured gravity points straight down.
    for (Vec3 g : {Vec3{1, 0, 0}, Vec3{0, -0.7f, 0.7f}, Vec3{0.3f, 0.2f, -0.9f}, Vec3{0, 1, 0}}) {
        const Vec3 down = apply(tiltFromGravity(g), normalized(g));
        CHECK(near(down, {0, -1, 0}, 1e-3f));
    }
}

TEST(projection_draws_only_front_faces_of_the_cube) {
    const Model& m = cubeModel();
    int body = 0;
    for (const Poly2& p : project(m, Mat3{}, 0, 0, 100)) if (p.decalOf < 0) ++body;
    CHECK(body >= 1 && body <= 3);  // a box shows at most 3 faces
}

TEST(motion_cube_is_a_cube) {
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    for (const Face& f : cubeModel().faces)
        for (const Vec3& p : f.pts) {
            const float v[3] = {p.x, p.y, p.z};
            for (int i = 0; i < 3; ++i) { lo[i] = std::min(lo[i], v[i]); hi[i] = std::max(hi[i], v[i]); }
        }
    CHECK_NEAR(hi[0] - lo[0], hi[1] - lo[1], 1e-4);
    CHECK_NEAR(hi[0] - lo[0], hi[2] - lo[2], 1e-4);
}

TEST(motion_axes_point_where_the_controller_turns) {
    // At rest X points right, Y up, Z toward the player (nearer).
    const AxisTip x = projectAxis(Mat3{}, 0, 0, 0, 100);
    const AxisTip y = projectAxis(Mat3{}, 1, 0, 0, 100);
    const AxisTip z = projectAxis(Mat3{}, 2, 0, 0, 100);
    CHECK(x.x > 50 && std::fabs(x.y) < 5);
    CHECK(y.y < -50);  // screen y grows downward
    CHECK(z.depth > 0);
    // Turned 90 degrees, X points away or toward the player instead of to the side.
    CHECK(std::fabs(projectAxis(rotY(90), 0, 0, 0, 100).x) < 5);
}

TEST(cube_faces_take_the_color_of_their_axis) {
    // Faces pointing along X wear the X color, and so on, so the axes are easy to tell apart.
    for (const Face& f : cubeModel().faces) {
        if (std::fabs(f.normal.x) > 0.5f) CHECK(f.part == Part::AxisX);
        if (std::fabs(f.normal.y) > 0.5f) CHECK(f.part == Part::AxisY);
        if (std::fabs(f.normal.z) > 0.5f) CHECK(f.part == Part::AxisZ);
    }
}
