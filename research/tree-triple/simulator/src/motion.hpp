#pragma once
#include "geom.hpp"
#include "input.hpp"
#include "jumpfire.hpp"
#include <cstdint>
#include <array>

namespace kfr::motion {
using Vec = kfrgeo::Vec3;
enum class Phase { Wait, Squat, Rolling, SpinCap, Jump, Run, Fall };
struct Profile {
    // Scenario-5 PlayerStartObjNoLink obj2744. No sampled trajectory is loaded.
    int start_frame = 297;
    Vec position{13900.0, 588.4940795898438, 5700.0};
    double facing = 225.;
    // Countdown camera obj2903 yaw. Initial yaw for the horizontal follow approximation.
    double normal_up_world_deg = 225.;
};
struct State {
    int frame=0;
    Phase phase=Phase::Wait;
    Vec p{},v{},correction{};
    double follow_yaw=0., view_yaw=0.;
    double facing=0., omega=0., smoothed_turn=0.,hill=0.;
    bool has_prev_stick=false,grounded=false,jumpfire=false,landed=false,qt=false,rock=false;
    // No module can certify an exact game trajectory from a static prediction.
    bool physical_valid=false;
    kfrjump::ContactState contacts{};
    kfrjump::Orientation pose{};
    double last_turn_sign=0.;std::array<double,5> turn_history{};
    Vec prev_stick{},prev_plane{0,1,0};
    Vec old_n{0,1,0}, remembered_n{0,1,0}, axis{0,0,1};
    double cap=14.,jump_power=0., last_land_heading=0.; 
    bool extend=false, countable=true,last_was_triple=false, rolling_hop=false, pivot=false, rc_motion=false;
    int phase_age=0, jump_stage=0, chain=0, chain_age=0,off_floor_steps=0,jump_buffer=0,cap_buffer=0, air_steps=0;
    int roll_age=0,roll_tier=0,press_gap=0,charged_gap=0, pivot_age=0;
    double pivot_target=0.;
};
State initial(const Profile&);
void step(State&,const kfrgeo::Mesh&,const kfr::input::Pad& current,const kfr::input::Pad& previous,const Profile&);
const char* state_name(const State&);
}
