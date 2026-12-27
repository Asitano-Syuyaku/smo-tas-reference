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

struct Physics {
    Shapes normal, small, cap;
    const Player::Joint* joints;
    int jointCount;
    const uint32_t* counts;
};

struct Sim {
    enum Reason { Ok, Gesture, Motion, Skew, Launch, Edge, Floor, Return, Ground, Spin, Vault, Wall, Outside, Full, Chain, Curve };
    enum Mode { Normal, Spinning, SpinAir, Pounding, Waiting, DiveStop, Turn, Squatting, Climbing };
    Player m;
    Cappy cap;
    // Unobserved cap motion may be irrelevant to a verified Mario-only transition.
    Cappy::Issue unobserved = Cappy::Known;
    SpinInput spin;
    WallInput wall;
    Mode mode = Normal;
    Reason reason = Ok;
    int keys = 0, pending = 0, delay = 0, order = 0, release = -1;
    int throwAge = -1, kick = 0;
    bool ability = true, heldRC = false, motionThrow = false, directional = false;
    V3 aim, wallNormal;
    SMO_HD bool fail(Reason r) { reason = r; return false; }
    SMO_HD static int action(Action a) { return int(a)+1; }

    // Press into a vertical wall for two updates, then kick. A new contact can interrupt.
    SMO_HD bool climb(const Physics& c, Surroundings env, Pad pad, bool jump, Collider& solver) {
        const V3 n = m.body.wall.depth >= 0 ? m.body.wall.normal : V3{};
        wall.update(pad.control, n);
        if (jump) {
            if (std::fabs(n.z) != 1 || n.y != 0) return fail(Wall);
            kick = 0, wallNormal = n;
        }
        if (kick < 2) {
            if (!kick) m.v = wallNormal * -15.f;
            m.v.x = (m.v.x * (1.f/15))*15;
        } else {
            m.v = {wallNormal.x*8.6f, (kick == 2 ? 23.f : m.v.y)-.95f, wallNormal.z*8.6f};
        }
        ++kick;
        const float d = wallNormal.z;
        m.pose.m = {{{d,0,0,0},{0,1,0,0},{0,0,d,0}}};
        solver.collide(m.body,env,c.normal,m.p,toQuat(m.pose.m),m.v);
        m.p = m.body.position;
        return true;
    }

    // Action requests are private to this frame update. The caller supplies only the pad.
    SMO_HD bool step(const Physics& c, Surroundings env, Controller in, Collider& solver, Collider& capSolver, bool frozen = false, bool cutscene = false) {
        if (reason != Ok) return false;
        if (in.motion < 0) return fail(Gesture);
        const int edge = in.keys & ~keys;
        const bool jump = (in.keys & Controller::Jump), down = (in.keys & Controller::Squat);
        const bool held = in.keys & Controller::Throw, press = edge & Controller::Throw;
        const bool tap = jump && !(keys & Controller::Jump);
        const bool roll = m.action == Action::Roll;
        const bool shake = roll && (in.motion || press);
        const Pad pad{in.stick,jump,shake};
        spin.update(in.raw);
        if (release >= 0) ++release;
        if (!held && (keys & Controller::Throw) && heldRC) release = 0, heldRC = false;
        const bool squat = keys & Controller::Squat;
        keys = in.keys;
        if (frozen) return true;
        const Action old = m.action;
        const bool supported = m.body.ground.depth >= 0;
        if (supported && old != Action::Dive) ability = true;
        if (cap.state == Cappy::Trample && ++cap.age >= 15) {
            cap.recall();
            unobserved = Cappy::ReturnPath;
        }
        int move = pending;
        pending = 0;
        if (delay && !--delay) move = action(Action::CT);
        if (!move && mode == Normal && m.landed && old == Action::FJ && spin.timer && !jump)
            move = Player::LandToSpin, mode = Spinning;
        else if (mode == Spinning) {
            if (!tap) return fail(Spin);
            move = Player::GroundSpin, pending = Player::SpinJumpOff, mode = SpinAir;
        } else if (mode == SpinAir && move == Player::SpinPound) mode = Pounding;
        else if (mode == Pounding) {
            if (!supported) return fail(Spin);
            move = Player::WaitFirst, mode = Waiting;
        } else if (mode == Waiting) {
            move = cutscene || tap ? Player::Rest : Player::Wait;
            if (tap && !cutscene) pending = action(Action::GroundPoundJump), mode = Normal;
        } else if (mode == DiveStop) {
            move = Player::Stop, mode = Turn;
        } else if (mode == Turn) {
            if (!down || !length(in.stick)) return fail(Ground);
            move = Player::Turn180, mode = Squatting;
        } else if (mode == Squatting) {
            if (!down || !press) return fail(Ground);
            move = Player::RollStart, mode = Normal;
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
            else if (old != Action::CT && old != Action::Still && !delay && (in.motion || press)) {
                if (in.motion && in.motion < 3) return fail(Gesture);
                if (supported) return fail(Ground);
                directional = in.motion == 3;
                motionThrow = in.motion >= 3;
                delay = motionThrow ? 2 : 1;
                if (old == Action::Vault) {
                    // A buffered throw cannot start until the cap is caught.
                    if (cap.state != Cappy::Catch) return fail(Return);
                    order = 3;
                } else if (old == Action::TJ && order == 2) {
                    // Measured late releases: the next accepted input is a third throw.
                    if (release < 0 || m.age < 35 || m.age > 40 || (m.age-release != 4 && m.age-release != 5)) return fail(Chain);
                    order = 3;
                } else if (old == Action::GroundPoundJump || (old == Action::TJ && order == 1)) order = 2;
                else order = 1;
            }
        }
        if (move == action(Action::Still) && press) pending = action(Action::Dive);
        if (mode == SpinAir && down && !squat) pending = Player::SpinPound;
        if (old == Action::CapBounce && tap && m.body.wallFace && m.v.y == 0 && std::fabs(m.body.wall.normal.z) == 1)
            mode = Climbing;
        if (mode == Climbing) {
            if (in.motion >= 3) delay = 2, motionThrow = true, directional = in.motion == 3, order = 1;
            if (move != action(Action::CT)) {
                if (!climb(c,env,pad,tap,solver)) return false;
                return solver.status == Status::Fine || fail(solver.status == Status::Full ? Full : Outside);
            }
            mode = Normal;
            const V3 p = m.p, v = m.v;
            const M34 pose = m.pose.m;
            m = Player{};
            m.p = m.body.position = p, m.pose.m = pose, m.body.pose = toQuat(pose), m.v = v;
            m.start(Action::Fall);
            m.walks = true;
        }
        if (move == action(Action::CT)) {
            if (old == Action::TJ) {
                if (m.age < 1 || m.age > c.jointCount) return fail(Skew);
                m.joint = c.joints[m.age-1];
                if (m.joint.c < .5f && (m.age-1 < 36 || m.age-1 > 41)) return fail(Skew);
            } else if (old != Action::WallJump && old != Action::GroundPoundJump && old != Action::Vault
                       && old != Action::CapBounce && old != Action::Fall) return fail(Skew);
            if (!length(in.stick)) return fail(Launch);
            aim = unit(V3{in.stick.x,0,in.stick.z});
            // Only Mario's wall kick to CT has been verified after a trample.
            if (!ability && old != Action::WallJump && old != Action::Fall) return fail(Return);
            cap = Cappy{};
            if (ability) throwAge = 0;
            else {
                unobserved = directional ? Cappy::Swing : Cappy::ReturnPath;
                throwAge = -1;
            }
        }
        if (move > 100) m.scripted(move,pad,env,c.normal,c.small,solver);
        else if (!m.step(pad,env,c.normal,solver,move,&c.small,&wall)) return fail(Motion);
        if (solver.status != Status::Fine) return fail(solver.status == Status::Full ? Full : Outside);
        if (roll && m.action == Action::SpinGround) {
            order = order == 1 && release >= 0 && held ? 2 : 1;
            heldRC = true, release = -1;
            unobserved = Cappy::ReturnPath;
        }
        if (m.action == Action::Run) ability = true;
        const CapTerrain terrain{env,c.counts};
        if (throwAge >= 0 && ability) {
            const int frame = Cappy::delay(order,true,motionThrow);
            if (throwAge == frame) {
                cap.launch(terrain,c.cap,capSolver,m.p,Cappy::remaining(m.skew,frame),aim,order);
                unobserved = Cappy::Known;
            }
            else if (throwAge > frame) {
                // ThrowStart is straight. addCurveOffset first displaces the second Throw step.
                if (directional && cap.age && cap.state == Cappy::Flying) {
                    cap.issue = Cappy::Swing;
                    return fail(Curve);
                }
                cap.advance(terrain,c.cap,capSolver,held);
            }
            if (capSolver.status != Status::Fine) return fail(capSolver.status == Status::Full ? Full : Outside);
            if (cap.state == Cappy::Blocked) return fail(Return);
            ++throwAge;
            if (cap.issue != Cappy::Known) return fail(cap.issue == Cappy::Seam ? Edge :
                cap.issue == Cappy::Tilt ? Floor : cap.issue == Cappy::ReturnPath ? Return : Launch);
            if (move == Player::RollStart) {
                // The SquatBody distance threshold has not been established.
                return fail(Vault);
            } else if (cap.state == Cappy::ThrowStay) {
                const auto hit = sensors(m.p,cap.body.position);
                if (hit.bounce(held,ability,m.jumped,m.body.ground.depth >= 0,
                               m.action == Action::CT && m.age <= 23,m.action == Action::Roll)) {
                    pending = action(m.action == Action::Dive ? Action::CapBounce : Action::CatchBounce);
                    cap.trample();
                    ability = false, throwAge = -1;
                } else if (!held && hit.touch() && cap.catchAt(m.p,held,false)) {
                    throwAge = -1;
                }
            }
        }
        return true;
    }
};
}  // namespace smo
