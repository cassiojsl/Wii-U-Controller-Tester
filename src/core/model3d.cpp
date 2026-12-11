#include "core/model3d.hpp"
#include <algorithm>
#include <cmath>
#include "core/orient.hpp"

namespace {
// Box centered at the origin with half sizes h. Each face is tagged with its axis.
void addBox(Model& m, Vec3 h) {
    const float x = h.x, y = h.y, z = h.z;
    m.faces.push_back({{{x, -y, -z}, {x, y, -z}, {x, y, z}, {x, -y, z}}, {1, 0, 0}, Part::AxisX, -1});
    m.faces.push_back({{{-x, -y, z}, {-x, y, z}, {-x, y, -z}, {-x, -y, -z}}, {-1, 0, 0}, Part::AxisX, -1});
    m.faces.push_back({{{-x, y, -z}, {-x, y, z}, {x, y, z}, {x, y, -z}}, {0, 1, 0}, Part::AxisY, -1});
    m.faces.push_back({{{-x, -y, z}, {-x, -y, -z}, {x, -y, -z}, {x, -y, z}}, {0, -1, 0}, Part::AxisY, -1});
    m.faces.push_back({{{-x, -y, z}, {x, -y, z}, {x, y, z}, {-x, y, z}}, {0, 0, 1}, Part::AxisZ, -1});
    m.faces.push_back({{{x, -y, -z}, {-x, -y, -z}, {-x, y, -z}, {x, y, -z}}, {0, 0, -1}, Part::AxisZ, -1});
}

// Seen from slightly above, so the top of the cube shows.
const Mat3 kView = {{1, 0, 0}, {0, 0.906f, 0.423f}, {0, -0.423f, 0.906f}};
const Vec3 kLight = normalized({-0.35f, 0.75f, 0.55f});
constexpr float kEye = 7;  // distance to the camera, for a little perspective
}  // namespace

const Model& cubeModel() {
    static const Model cube = [] {
        Model m;
        addBox(m, {0.55f, 0.55f, 0.55f});
        return m;
    }();
    return cube;
}

AxisTip projectAxis(const Mat3& rot, int axis, float cx, float cy, float s) {
    constexpr float kLength = 1.15f;  // a little past the cube's corners
    const Vec3 dir = axis == 0 ? Vec3{kLength, 0, 0} : axis == 1 ? Vec3{0, kLength, 0} : Vec3{0, 0, kLength};
    const Vec3 w = apply(mul(kView, rot), dir);
    const float k = kEye / (kEye - w.z);
    return {cx + w.x * s * k, cy - w.y * s * k, w.z};
}

std::vector<Poly2> project(const Model& m, const Mat3& rot, float cx, float cy, float s) {
    const Mat3 r = mul(kView, rot);
    std::vector<bool> shown(m.faces.size(), false);
    std::vector<Poly2> out;
    auto emit = [&](int i) {
        const Face& f = m.faces[i];
        const Vec3 n = apply(r, f.normal);
        if (n.z <= 1e-3f) return;  // turned away
        if (f.decalOf >= 0 && !shown[f.decalOf]) return;
        shown[i] = true;
        Poly2 p{};
        p.part = f.part;
        p.decalOf = f.decalOf;
        p.shade = 0.55f + 0.45f * std::fmax(0.f, dot(n, kLight));
        for (const Vec3& v : f.pts) {
            if (p.n == Poly2::kMaxPts) break;
            const Vec3 w = apply(r, v);
            const float k = kEye / (kEye - w.z);
            p.x[p.n] = cx + w.x * s * k;
            p.y[p.n] = cy - w.y * s * k;
            ++p.n;
        }
        out.push_back(p);
    };
    // The body is a convex box: its visible sides never overlap, so no sorting is needed.
    for (int i = 0; i < (int)m.faces.size(); ++i) if (m.faces[i].decalOf < 0) emit(i);
    for (int i = 0; i < (int)m.faces.size(); ++i) if (m.faces[i].decalOf >= 0) emit(i);
    return out;
}
