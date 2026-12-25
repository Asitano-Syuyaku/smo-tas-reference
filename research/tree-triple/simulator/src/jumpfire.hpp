#pragma once
// Offline SMO character colliders for the initial KFRCascade5 segment.
// See jumpfire-notes.md for the accuracy boundary. No log, frame index, trial
// name or pass/fail label is a parameter of this collision model.
#include "geom.hpp"
#include <cstdint>

namespace kfrjump {
using Vec = kfrgeo::Vec3;
struct Orientation { double w=1,x=0,y=0,z=0; }; // unit quaternion, world from body
Orientation yawPose(double yaw_degrees);
// Minimal up-tilt carrying a yaw in the transported horizontal frame.
Orientation upFacingPose(Vec up, double yaw_degrees);
Vec poseUp(Orientation);
Vec poseFront(Orientation);
// When target up is vertical (normal air update), slerp toward the desired
// orientation, then rebuild using interpolated up and projected desired front.
// This models the nondegenerate branch of rs::slerpUpFront.
Orientation airPose(Orientation previous, double desired_sky_yaw_degrees, double rate);
// Projected heading (as a watch would report), paired with an independently
// known up vector. Unlike upFacingPose(), does not assume a transported yaw.
Orientation projectedHeadingPose(Vec up, double projected_yaw_degrees);
constexpr bool regularLeg(float computed_depth){return computed_depth>=20.0f;}
enum class Form { Normal, Mini };
struct ContactState {
    int consecutive=0;
    Vec normal{0,1,0};
    std::uint32_t face=0, object=0;
    bool floor=false;
    bool lateral_block=false;
    // 前回の collide の形の組の大きさ（PlayerCollider +0x34）。0 = 不明（大きさの変化なしとして扱う）。
    float shape_size=0;
};
struct Diagnostics {
    unsigned samples=0, regular_legs=0, support_legs=0, sphere_contacts=0;
    unsigned projected_moves=0;
    bool prepass=false;
    double max_arrow_depth=-1;
    bool iteration_limit=false;
};
struct Step {
    Vec position{}, correction{};
    ContactState contact{};
    Diagnostics diagnostics{};
};
bool lands(const ContactState&, Vec pre_air_update_velocity, bool forceRun=false);
Vec oldGroundNormal(const ContactState&);
// Previous-post versus current-actor origin: if different by > 0.001, model
// the relocation pre-sweep at 0.99 x 30u and skip the duplicate start point
// in the main sweep. This overload covers fixed scale/static collision only.
Step sweepShifted(const kfrgeo::Mesh&, Vec previous_post, Vec current_actor, Vec requested_move,
                  Orientation previous_pose, Orientation current_pose, const ContactState&,
                  Form form=Form::Normal);
// A single step for a static scene; the full pose overload also rotates the
// feet and body/head spheres. The shorter overload explicitly assumes upright.
Step sweep(const kfrgeo::Mesh&, Vec start, Vec requested_move, Orientation previous,
           Orientation current, const ContactState&, Form form=Form::Normal);
Step sweep(const kfrgeo::Mesh&, Vec start, Vec requested_move, double previous_yaw,
           double current_yaw, const ContactState&, Form form=Form::Normal);
} // namespace kfrjump
