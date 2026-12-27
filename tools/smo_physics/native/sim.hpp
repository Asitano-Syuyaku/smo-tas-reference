#pragma once
#include "cappy.hpp"

namespace smo {
struct Controller {
    V2 stick, raw;
    int keys, motion;
    enum { Jump = 3, Throw = 12, Squat = 48 };
};
struct SpinInput {
    V2 record[70]{};
    int count = 0, cursor = 0, timer = 0;
    SMO_HD void update(V2 v) {
        record[cursor] = v;
        if (count < 70) ++count;
        float area = 0;
        for (int i = 0, j = cursor; i < count; ++i) {
            const int k = j ? j-1 : 69;
            if (i >= 30 && std::fabs(area) >= 5 && dot(unit(record[j]),unit(v)) > .7f) {
                timer = 31, count = 0;
                break;
            }
            area += (record[k].x*record[j].z - record[k].z*record[j].x)*.5f;
            j = k;
        }
        cursor = (cursor+1)%70;
        if (timer) --timer;
    }
};

struct Box { V3 lo, hi; };
struct Physics {
    Shapes normal, small, cap;
    const Player::Joint* joints;
    int jointCount;
    const uint32_t* counts;
    const Box* boxes = nullptr;
    int ground = 0, meshes = 0, regions = 0;
    // Mario and the cap can occupy different grids of the same mesh.
    SMO_HD bool select(V3 p, Part* parts, int count) const {
        if (!boxes) return true;
        float margin = -1;
        int region = -1;
        for (int i = 0; i < regions; ++i) {
            const Box& b = boxes[i];
            float inside = 1.e9f;
            for (int k = 0; k < 3; ++k) inside = least(inside,least(p[k]-b.lo[k],b.hi[k]-p[k]));
            if (inside >= 0 && inside > margin) margin = inside, region = i;
        }
        if (region < 0) return false;
        for (int i = 0; i < count; ++i)
            if (parts[i].mesh == ground || parts[i].mesh >= meshes)
                parts[i].mesh = region ? meshes + region - 1 : ground;
        return true;
    }
};

struct Sim {
    enum Reason { Ok, Gesture, Motion, Skew, Launch, Edge, Floor, Return, Ground, Spin, Vault, Wall, Outside, Full, Chain, Curve };
    enum Mode { Normal, Spinning, SpinAir, Pounding, Waiting, DiveStop, Resting, Squatting };
    Player m;
    Cappy cap;
    // Unobserved cap motion may be irrelevant to a verified Mario-only transition.
    Cappy::Issue unobserved = Cappy::Known;
    SpinInput spin;
    WallInput wall;
    Mode mode = Normal;
    Reason reason = Ok;
    int keys = 0, pending = 0, delay = 0, order = 0;
    int throwAge = -1, caught = 11, buffer = 0, gesture = 0, rollMotion = 0, vertical = 0;
    bool ability = true, motionThrow = false, air = true;
    V3 aim, top;
    V2 swing;
    SMO_HD void beginThrow(int motion, bool airborne) {
        // Count the last launched throw (including RC) at the trigger, before step zero.
        order = caught <= 10 && cap.chain < 3 ? cap.chain+1 : 1;
        caught = 11;
        air = airborne;
        vertical = motion == 2 ? -1 : motion == 8 ? 1 : 0;
        swing = direction(motion);
        motionThrow = motion != 0;
        throwAge = -1;
        buffer = 0;
    }
    SMO_HD static V2 direction(int motion) {
        if (motion == 3 || motion == 5) return {1, motion == 3 ? 1.f : -1.f};
        if (motion == 6 || motion == 7) return {-1, motion == 6 ? 1.f : -1.f};
        return {};
    }
    SMO_HD bool fail(Reason r) { reason = r; return false; }
    SMO_HD static int action(Action a) { return int(a)+1; }

    // Action requests are private to this frame update. The caller supplies only the pad.
    SMO_HD bool step(const Physics& c, const Mesh* meshes, Part* parts, int count, Controller in, Collider& solver, Collider& capSolver, bool frozen = false, bool cutscene = false) {
        if (reason != Ok) return false;
        if (in.motion < 0) return fail(Gesture);
        const Surroundings env{meshes,parts,count};
        if (!c.select(m.p,parts,count)) return fail(Outside);
        const int edge = in.keys & ~keys;
        const bool jump = (in.keys & Controller::Jump), down = (in.keys & Controller::Squat);
        const bool held = in.keys & Controller::Throw, press = edge & Controller::Throw;
        const bool tap = jump && !(keys & Controller::Jump);
        const bool roll = m.action == Action::Roll;
        const bool shake = (roll || (m.action == Action::Dive && m.landed && down)) && (in.motion || press);
        const Pad pad{in.stick,jump,shake};
        spin.update(in.raw);
        if (caught < 11) ++caught;
        if (buffer) --buffer;
        const bool squat = keys & Controller::Squat;
        keys = in.keys;
        if (frozen) return true;
        const Action old = m.action;
        const bool supported = m.body.ground.depth >= 0;
        if (supported && old != Action::Dive) ability = true;
        int move = pending;
        pending = 0;
        if (delay && !--delay) buffer = 10;
        if (buffer && cap.state == Cappy::Catch && caught && !supported && !move) pending = action(Action::CT), buffer = 0;
        if (!move && mode == Normal && m.landed && old <= Action::CRJ && spin.timer && !jump)
            move = Player::LandToSpin, mode = Spinning;
        else if (mode == Spinning) {
            // Sustained GroundSpin has no measured ground controller yet.
            if (!tap) return fail(Spin);
            move = Player::GroundSpin, pending = Player::SpinJumpOff, mode = SpinAir;
        } else if (mode == SpinAir && move == Player::SpinPound) mode = Pounding;
        else if (mode == Pounding) {
            // Only the impact update of SpinPound is modeled.
            if (!supported) return fail(Spin);
            move = Player::WaitFirst, mode = Waiting;
        } else if (mode == Waiting) {
            move = cutscene || tap ? Player::Rest : Player::Wait;
            if (tap && !cutscene) pending = action(Action::GroundPoundJump), mode = Normal;
        } else if (mode == DiveStop) {
            move = Player::Stop, mode = Resting;
        } else if (mode == Resting || mode == Squatting) {
            // Only the stationary crouch and its roll have measured ground motion.
            if (tap || (!down && (press || length(in.stick)))) return fail(Ground);
            if (down && press && length(in.stick)) move = Player::RollStart, mode = Normal;
            else if (down && length(in.stick)) move = Player::Turn180, mode = Squatting;
            else move = Player::Stop, mode = Resting;
        } else if (!move && old == Action::Dive && m.landed && !down) {
            move = Player::DiveLand, mode = DiveStop;
        } else if (!move && supported && (old == Action::Still || old == Action::Run) && down && press)
            move = Player::SquatRoll;
        else if (!move && mode == Normal && old == Action::Still && supported) {
            if (press || in.motion) return fail(Ground);
            if (tap) { m.start(Action::FJ); m.landed = false; }
            else if (length(in.stick) && !down) return fail(Ground);
            else move = Player::Wait;
        }
        if (!move && !roll && mode == Normal && old != Action::SpinGround && old != Action::Dive) {
            if (down && !squat && !supported) {
                if (old == Action::CT && m.age < Cappy::delay(order,true,motionThrow)) return fail(Launch);
                pending = action(Action::Still);
            } else if (old == Action::Still && !supported && press) pending = action(Action::Dive);
            else if (old != Action::CT && old != Action::Still && !delay && !buffer && !pending && (in.motion || press)) {
                if (in.motion && (in.motion < 3 || in.motion > 7)) return fail(Gesture);
                if (supported) return fail(Ground);
                gesture = in.motion;
                if (gesture) delay = 1;
                else if (cap.state == Cappy::Catch) pending = action(Action::CT);
                else buffer = 10;
            }
        }
        if (move == action(Action::Still) && press) pending = action(Action::Dive);
        if (mode == SpinAir && down && !squat) pending = Player::SpinPound;
        if (move == action(Action::CT)) {
            if (unobserved != Cappy::Known) return fail(Return);
            if (old == Action::TJ) {
                if (m.age < 1 || m.age > c.jointCount) return fail(Skew);
                m.joint = c.joints[m.age-1];
                if (m.joint.c < -1) return fail(Skew);  // missing animation sample
            } else {
                // No sampled root for an inverted non-Jump3 pose.
                if (m.pose.up().y < .5f) return fail(Skew);
                m.joint = {};
            }
            if (!length(in.stick)) return fail(Launch);
            aim = unit(V3{in.stick.x,0,in.stick.z});
            top = {0,1,0};
            throwAge = 0;
        }
        if (pending == action(Action::CT)) beginThrow(gesture,true);
        if (old == Action::SpinGround && supported) top = m.body.groundNormal;
        if (move > 100) m.scripted(move,pad,env,c.normal,c.small,solver);
        else if (!m.step(pad,env,c.normal,solver,move,&c.small,&wall)) return fail(Motion);
        if (solver.status != Status::Fine) return fail(solver.status == Status::Full ? Full : Outside);
        if (roll && m.action == Action::SpinGround) {
            if (cap.state != Cappy::Catch) return fail(Return);
            beginThrow(rollMotion,false);
        }
        if (shake) rollMotion = in.motion;
        if (old == Action::SpinGround && m.action == Action::SpinGround && m.age == 1) {
            aim = V3{in.stick.x,0,in.stick.z};
            if (nearZero(aim)) aim = m.pose.front();
            aim = unit(aim);
            throwAge = 0;
        }
        if (m.action == Action::Run) ability = true;
        const CapTerrain terrain{env,c.counts};
        const bool rolling = m.action == Action::Roll || move == Player::RollStart;
        const V3 head = m.p + m.pose.up()*(rolling ? 50.f : 110.f);
        if (unobserved != Cappy::Known) {
            // Mario can finish a dive without another cap interaction.
            if (pending == action(Action::CT) || delay || buffer || (ability && held)) return fail(Return);
            return true;
        }
        if (throwAge >= 0) {
            const int frame = Cappy::delay(order,air,motionThrow);
            if (throwAge++ == frame) {
                if (!air) aim = unit(verticalize(top,aim));
                const V3 rest = air ? Cappy::remaining(m.skew,frame) : V3{};
                if (!c.select(m.p-rest+top*70+aim*150,parts,count)) return fail(Outside);
                cap.launch(terrain,c.cap,capSolver,m.p,rest,
                           aim,order,false,false,vertical,top);
                cap.swing(swing);
                throwAge = -1;
            }
        } else if (cap.state != Cappy::Catch) {
            if (!c.select(cap.body.position,parts,count)) return fail(Outside);
            cap.advance(terrain,c.cap,capSolver,held,head);
            if (cap.state == Cappy::Catch) caught = 0;
        }
        if (capSolver.status != Status::Fine) return fail(capSolver.status == Status::Full ? Full : Outside);
        if (!ability && (cap.issue != Cappy::Known || cap.state == Cappy::Blocked)) {
            unobserved = cap.issue == Cappy::Known ? Cappy::Collision : cap.issue;
            return true;
        }
        if (cap.issue != Cappy::Known) return fail(cap.issue == Cappy::Seam ? Edge :
            cap.issue == Cappy::Tilt ? Floor : cap.issue == Cappy::ReturnPath ? Return : Launch);
        if (cap.state == Cappy::Blocked) return fail(Return);
        if (cap.state != Cappy::Catch && cap.state != Cappy::Trample) {
            const auto hit = sensors(m.p,cap.body.position);
            const bool squatBody = length(m.p + m.pose.up()*40.f - cap.body.position) < 140;
            const bool touch = rolling ? squatBody || length(head-cap.body.position)<130 : hit.touch();
            const bool attack = m.action == Action::CT && m.age <= 23;
            if (cap.state == Cappy::ThrowStay && held && rolling && squatBody && ability) {
                pending = action(Action::Vault);
                cap.trample();
            } else if (cap.state == Cappy::ThrowStay && !rolling &&
                       hit.bounce(held,ability,m.jumped,m.body.ground.depth >= 0,attack,false)) {
                pending = action(m.action == Action::Dive ? Action::CapBounce : Action::CatchBounce);
                cap.trample();
                ability = false;
            } else if (touch && !(held && attack) && cap.catchAt(m.p,held,false)) {
                caught = 0;
            } else if (move == Player::RollStart) return fail(Vault);
        }
        return true;
    }
};
}  // namespace smo
