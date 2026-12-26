// Ported from First Person Model (c) tr7zw, MIT License.
#pragma once
namespace fpm {
// Body pull-back in blocks (Constants.java)
constexpr float kStand = 0.25f, kSneak = 0.27f, kVehicle = 0.20f;
constexpr float kSwimUp = 0.60f, kSwimDown = 0.50f;
constexpr float kPlayerRenderScale = 0.9375f; // verify on device
constexpr float toModelUnits(float blocks) { return blocks * 16.0f / kPlayerRenderScale; }

struct State { bool firstPerson, gliding, sleeping, riptide, swimTransition, scoping; };
constexpr bool isActive(const State& s) {
    return s.firstPerson && !s.gliding && !s.sleeping && !s.riptide
        && !s.swimTransition && !s.scoping;
}
struct Pose { bool swimming, sneaking, riding; float pitch; };
constexpr float bodyOffset(const Pose& p, float extra = 0.0f) {
    if (p.swimming) return p.pitch > 0 ? kSwimUp : kSwimDown;
    if (p.sneaking) return kSneak + extra;
    if (p.riding) return kVehicle + extra;
    return kStand + extra;
}
}
