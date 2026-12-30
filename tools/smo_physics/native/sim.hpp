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
    int count = 0, cursor = 0, timer = 0, positive = 0, negative = 0;
    // Bound every partial sum of the last 69 edges, without changing the order of the
    // actual spin test. A gap of 1/64 is much larger than 69 binary32 additions near 5.
    static constexpr int threshold = 5*64;
    SMO_HD void edge(V2 a, V2 b, int sign) {
        const float area = (a.x*b.z - a.z*b.x)*.5f;
        if (area == 0) return;
        const float units = std::fabs(area)*64;
        const int upper = units < threshold ? int(units)+1 : threshold;
        (area > 0 ? positive : negative) += sign*upper;
    }
    SMO_HD void update(V2 v) {
        const int next = cursor == 69 ? 0 : cursor+1;
        if (count == 70) edge(record[cursor], record[next], -1);
        if (count) edge(record[cursor ? cursor-1 : 69], v, 1);
        record[cursor] = v;
        if (count < 70) ++count;
        if (count > 30 && (positive >= threshold || negative >= threshold) && length(v) >= .001f) {
            const V2 uv = unit(v);
            float area = 0;
            for (int i = 0, j = cursor; i < count; ++i) {
                if (i >= 30 && std::fabs(area) >= 5 && dot(unit(record[j]), uv) > .7f) {
                    timer = 31, count = positive = negative = 0;
                    break;
                }
                const int k = j ? j-1 : 69;
                area += (record[k].x*record[j].z - record[k].z*record[j].x)*.5f;
                j = k;
            }
        }
        cursor = next;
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
    SMO_HD int selectRegion(V3 p) const {
        if (!boxes) return 0;
        float margin = -1;
        int region = -1;
        for (int i = 0; i < regions; ++i) {
            const Box& b = boxes[i];
            const float x0 = p.x - b.lo.x, x1 = b.hi.x - p.x;
            if (!(x0 >= 0 && x1 >= 0)) continue;
            float inside = least(1.e9f, least(x0, x1));
            if (!(inside > margin)) continue;
            const float y0 = p.y - b.lo.y, y1 = b.hi.y - p.y;
            if (!(y0 >= 0 && y1 >= 0)) continue;
            inside = least(inside, least(y0, y1));
            if (!(inside > margin)) continue;
            const float z0 = p.z - b.lo.z, z1 = b.hi.z - p.z;
            if (!(z0 >= 0 && z1 >= 0)) continue;
            inside = least(inside, least(z0, z1));
            if (inside > margin) margin = inside, region = i;
        }
        return region;
    }
    SMO_HD bool select(V3 p, Part* parts, int count) const {
        if (!boxes) return true;
        const int region = selectRegion(p);
        if (region < 0) return false;
        for (int i = 0; i < count; ++i)
            if (parts[i].mesh == ground || parts[i].mesh >= meshes)
                parts[i].mesh = region ? meshes + region - 1 : ground;
        return true;
    }
    SMO_HD bool select(V3 p, Surroundings& env) const {
        if (!boxes) return true;
        const int region = selectRegion(p);
        if (region < 0) return false;
        env.groundBase = ground;
        env.groundLimit = meshes;
        env.groundMesh = region ? meshes + region - 1 : ground;
        return true;
    }
};

struct Sim {
    enum Reason { Ok, Gesture, Motion, Skew, Launch, Edge, Floor, Return, Ground, Spin, Vault, Wall, Outside, Full, Chain, Curve,
                  DiveEdge, SlideExit, PopExit, DamageExit, PoundLand, Ceiling, Slope, Input, RollExit, Ledge };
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
    int hand = 0;  // Spinthrow, see Cappy::hand
    int throwAge = -1, caught = 11, buffer = 0, gesture = 0, rollMotion = 0, vertical = 0, motionBefore = 0, quiet = 99;
    bool muted = false;   // the swing being held began too soon after another
    bool ducked = false;  // the last frame was already spent in Run or Wait with crouch held
    bool hipDrop = false, canPop = true, ability = true, motionThrow = false, air = true;
    V3 aim, top;
    V2 swing, lens;
    SMO_HD void beginThrow(int motion, bool airborne) {
        if (motion > 10) { reason = Gesture; return; }  // one hand straight to the side: known for calling Cappy only
        // Count the last launched throw (including RC) at the trigger, before step zero.
        order = caught <= 10 && cap.chain < 3 ? cap.chain+1 : 1;
        caught = 11;
        air = airborne;
        vertical = motion == 2 ? -1 : motion == 8 ? 1 : 0;
        hand = motion == 9 ? -1 : motion == 10 ? 1 : 0;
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

    // Validate the previous contact before applying any displacement for this frame.
    SMO_HD bool contact(Action old) {
        const bool floor = m.body.ground.depth >= 0;
        const bool wallHit = m.body.wall.depth >= 0;
        if (floor && m.body.groundNormal.y < .5f) return fail(Slope);
        if (m.body.ceiling.depth >= 0 && !(wallHit && (old == Action::CatchBounce || old == Action::WallSlide)))
            return fail(Ceiling);
        if (wallHit) {
            switch (old) {
            case Action::Dive: case Action::WallSlide: case Action::WallJump:
            case Action::CatchBounce: case Action::CapBounce: case Action::CapCatchPop:
            case Action::Damage: case Action::Fall: case Action::CT: case Action::FJ:
            case Action::SJ: case Action::TJ: case Action::SpinJump: case Action::CRJ:
            case Action::Vault: case Action::GroundPoundJump:
                break;
            default: return fail(Wall);
            }
        }
        if (m.landed && old > Action::CRJ && old != Action::Dive && old != Action::Still
            && old != Action::CapCatchPop && old != Action::Damage) return fail(Ground);
        return true;
    }

    // Action requests are private to this frame update. The caller supplies only the pad.
    SMO_HD bool step(const Physics& c, const Mesh* meshes, Part* parts, int count, Controller in, Collider& solver, Collider& capSolver, bool frozen = false, bool cutscene = false, bool locked = false) {
        Surroundings env{meshes,parts,count};
        return step(c,env,in,solver,capSolver,frozen,cutscene,locked);
    }
    SMO_HD SMO_NOINLINE bool step(const Physics& c, Surroundings env, Controller in, Collider& solver, Collider& capSolver, bool frozen = false, bool cutscene = false, bool locked = false) {
        if (reason != Ok) return false;
        if (in.motion < 0) return fail(Gesture);
        if (!c.select(m.p,env)) return fail(Outside);
        const int edge = in.keys & ~keys;
        const bool jump = (in.keys & Controller::Jump), down = (in.keys & Controller::Squat);
        const bool held = in.keys & Controller::Throw, press = edge & Controller::Throw;
        const bool tap = !locked && (edge & Controller::Jump);  // B pressed as A is released counts
        if (tap) m.jumpHeld = false;
        const bool roll = m.action == Action::Roll;
        const bool shake = (roll || (m.action == Action::Dive && m.landed && down)) && (in.motion || press);
        // A swing that starts two still frames after another is not seen, one after seven is. Between them the limit
        // is a guess: here a swing needs four still frames before it.
        if (in.motion && !motionBefore) muted = quiet < 4;
#ifdef SMO_MARGIN
        // Searches keep to what the game is known to read: one frame, and six still ones before it.
        if (in.motion && (motionBefore || quiet < 6)) return fail(Gesture);
#endif
        const Pad pad{in.stick,jump,shake && in.motion && !muted,shake && press};
        spin.update(in.raw);
        if (caught < 11) ++caught;
        m.handy = caught <= 10;
        if (buffer) --buffer;
        const bool squat = keys & Controller::Squat;
        keys = in.keys;
        // One frame of a throwing swing is known. In a longer one the throw starts later than its first frame.
        const bool heldSwing = motionBefore >= 2 && in.motion >= 2;
        // Cappy, too, sees a swing on the frame after it.
        const V2 seen = !motionBefore || in.motion || muted ? V2{} : motionBefore == 2 ? V2{0,-1} : motionBefore == 11 ? V2{1,0} :
            motionBefore == 12 ? V2{-1,0} : motionBefore == 5 || motionBefore == 7 ? V2{0,-1} : V2{0,1};
        // The camera from the raw stick and its direction in the world.
        if (length(in.raw) > .5f && length(in.stick) > .5f) {
            const float k = 1/(in.raw.x*in.raw.x + in.raw.z*in.raw.z);
            lens = {(in.raw.x*in.stick.x + in.raw.z*in.stick.z)*k, (in.raw.x*in.stick.z - in.raw.z*in.stick.x)*k};
        }
        quiet = in.motion ? 0 : quiet < 99 ? quiet+1 : quiet;
        motionBefore = in.motion;
        if (frozen) return true;
        if (heldSwing && !cutscene) return fail(Gesture);
        const Action old = m.action;
        if (!contact(old)) return false;
        const bool supported = m.body.ground.depth >= 0;
        const bool crouch = down && !squat;
        const bool ready = ducked;
        ducked = down && supported && (old == Action::Run || old == Action::Still);
        if (!cutscene) {
            if (old == Action::Dive && mode == Normal && !m.landed && in.motion) return fail(Input);
            if (old == Action::WallSlide && (press || in.motion || crouch)) return fail(Input);
            if (old == Action::SpinGround && (in.motion || crouch)) return fail(Input);
            if (old == Action::CT && in.motion) return fail(Input);
            if (old == Action::Still && in.motion) return fail(Input);
            if (old == Action::Run && ((in.motion && down) || (press && !down && !delay))) return fail(Input);
            if (old == Action::Run && down && (tap || !supported || (squat && !press))) return fail(Ground);
            if (old == Action::Run && !length(in.stick) && !press && !tap && !m.relaunch)
                return fail(Ground);  // braking to Wait
            if (old == Action::Still && mode == Normal && !supported && !hipDrop) return fail(Ground);
            if (old == Action::Still && mode == Normal && down && tap && supported) return fail(Input);
            if (old == Action::Still && hipDrop && tap) return fail(Input);
            if (roll && !down && !tap && !m.buffered) return fail(RollExit);
            if ((mode == SpinAir || old == Action::SpinJump) && (press || in.motion || tap)) return fail(Spin);
            if (mode == Waiting && (!supported || in.motion || crouch || length(in.stick) || (press && cap.state == Cappy::Catch))) return fail(Ground);
            if (mode == DiveStop && (!supported || press || in.motion || tap || down)) return fail(Ground);
            if (mode == Resting || mode == Squatting) {
                if (in.motion || (press && !length(in.stick))) return fail(Ground);
            }
        }
        if (supported && old != Action::Dive) ability = true;
        int move = pending;
        pending = 0;
        // Crouch on the very frame of a landing: the landing wins and there is no ground pound.
        if (move == action(Action::Still) && old <= Action::CRJ && m.landed) move = 0;
        if (!move && old == Action::Dive && m.diveBonk()) move = action(Action::Damage);
        if (old == Action::Damage || move == action(Action::Damage)) {
            if (supported || length(in.stick) || tap || press || in.motion || down) return fail(DamageExit);
        }
        if (old == Action::CapCatchPop || move == action(Action::CapCatchPop)) {
            // The animation exit and the interrupt judge are not verified.
            if (supported || (old == Action::CapCatchPop && m.age >= 31)) return fail(PopExit);
            if (down || in.motion) return fail(Input);
        }
        if (delay && !--delay) buffer = 10;
        const bool sweep = buffer && cap.state == Cappy::Catch && old == Action::Run && supported && !move && !down;
        if (sweep) buffer = 0;
        else if (buffer && old == Action::Run) return fail(Ground);  // off the edge it becomes a throw in the air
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
            if (tap) pending = action(Action::GroundPoundJump), mode = Normal;
        } else if (mode == DiveStop) {
            move = Player::Stop, mode = Resting;
        } else if (mode == Resting || mode == Squatting) {
            // Only the stationary crouch and its roll have measured ground motion.
            if (tap || (!down && (press || length(in.stick)))) return fail(Ground);
            if (down && press && length(in.stick)) move = Player::RollStart, mode = Normal;
            else if (down && length(in.stick)) move = Player::Turn180, mode = Squatting;
            else move = Player::Stop, mode = Resting;
        } else if (!move && old == Action::Dive && m.landed) {
            // The flat stop cannot carry momentum across a lip or follow a slope.
            if (m.body.wall.depth >= 0 || m.v.y > 0) return fail(DiveEdge);
            if (down) {
                if (length(V2{m.v.x,m.v.z}) < 14.5f) return fail(Ground);
            } else {
                if (m.body.groundNormal.y < 1) return fail(DiveEdge);
                move = Player::DiveLand, mode = DiveStop;
            }
        } else if (!move && old == Action::Still && m.landed) {
            return fail(PoundLand);
        } else if (!move && supported && (old == Action::Still || old == Action::Run) && down && press) {
            // The first frame of Run only turns into the crouch. Y or X on it throws Cappy.
            if (old == Action::Run && !ready) return fail(Ground);
            move = Player::SquatRoll;
        }
        else if (!move && mode == Normal && old == Action::Still && supported) {
            if (press || in.motion) return fail(Ground);
            if (tap) { m.start(Action::FJ); m.landed = false; }
            else if (length(in.stick) && !down) return fail(Ground);
            else move = Player::Wait;
        }
        if (!move && !roll && mode == Normal && old != Action::SpinGround && old != Action::Dive
            && old != Action::CapCatchPop && old != Action::Damage) {
            if (crouch && !supported && old != Action::Still) {
                // SpinAir ignores an early trigger. Holding ZL does not retrigger it.
                if (old != Action::CT || m.age >= Cappy::delay(order,true,motionThrow))
                    pending = action(Action::Still);
            } else if (old == Action::Still && !supported && press) pending = action(Action::Dive);
            else if (old != Action::CT && old != Action::Still && !delay && !buffer && !pending && !sweep && (in.motion || press)) {
                // One hand straight up, down or to the side calls a Cappy that is out. As a throw it is unknown.
                const bool calls = cap.state != Cappy::Catch && (in.motion == 1 || in.motion > 10);
                if (in.motion && (in.motion < 3 || in.motion > 7) && !calls) return fail(Gesture);
                // A swing on the frame of a landing is remembered and becomes a throw out of the first running frame.
                if (supported && (press || !(old == Action::Run || (old <= Action::CRJ && m.landed)))) return fail(Ground);
                gesture = in.motion;
                if (gesture) delay = 1;
                else if (cap.state == Cappy::Catch) pending = action(Action::CT);
                else buffer = 10;
            }
        }
        if (move && move <= 100) hipDrop = move == action(Action::Still);
        if (move == action(Action::Still) && press) pending = action(Action::Dive);
        if (mode == SpinAir && crouch) pending = Player::SpinPound;
        // cancelPoseInterpole still acts on step 20. Which age that is has not been measured.
        if (old == Action::CT && move == action(Action::Still) && m.leaning && (m.age == 20 || m.age == 21)) return fail(Skew);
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
        if (pending == action(Action::CT)) {
            if (gesture == 1) return fail(Gesture);
            beginThrow(gesture,true);
        }
        if (old == Action::SpinGround && supported) top = m.body.groundNormal;
        // HipDropStart steps 0..24, then terminal speed from the first Fall step.
        if (!move && hipDrop && !supported && m.age >= 25) m.v.y = -45;
        if (move > 100) m.scripted(move,pad,env,c.normal,c.small,solver);
        // The frame that turns a run into a crouch already moves with the small shapes.
        else if (!m.step(pad,env,!move && old == Action::Run && down && supported ? c.small : c.normal,solver,move,&c.small,&wall)) return fail(Motion);
        if (solver.status != Status::Fine) return fail(solver.status == Status::Full ? Full : Outside);
        if (m.ledge) return fail(Ledge);
        if (m.returned) return fail(Input);  // Cap Return Jump from the ground: 22 up instead of the FJ, SJ or TJ
        if (roll && m.action == Action::Roll && m.buffered && supported && !m.swung)
            return fail(RollExit);  // no model for Roll Jump without a throw
        if (old == Action::WallSlide && m.action == Action::Fall) return fail(SlideExit);
        if (m.action == Action::WallSlide || m.landed) canPop = true;
        if (m.action == Action::CapCatchPop) canPop = false;
        // Y or X makes it a throw by button unless a swing came on this frame or the one before.
        if (roll && press && quiet > 1) rollMotion = 0;
        if (roll && m.action == Action::SpinGround) {
            if (cap.state != Cappy::Catch) return fail(Return);
            beginThrow(rollMotion,false);
            m.span = order != 1 ? 0 : !rollMotion ? 24 : rollMotion == 1 || (rollMotion >= 3 && rollMotion <= 7) ? 19
                : rollMotion == 2 || rollMotion == 8 ? 28 : 0;
            m.wait = uint8_t(Cappy::delay(order,false,rollMotion != 0)+1);  // a first throw with Y takes longer
        }
        if (sweep) {
            if (m.action != Action::Run) return fail(Ground);
            m.groundThrow();
            beginThrow(gesture,false);
            m.wait = uint8_t(Cappy::delay(order,false,true)+1);
            m.span = order == 1 && gesture >= 3 && gesture <= 7 ? 19 : 0;  // the length of one hand's first throw
        }
        if (shake) rollMotion = in.motion;
        if (old == Action::SpinGround && m.action == Action::SpinGround && m.age == 1) {
            aim = V3{in.stick.x,0,in.stick.z};
            if (nearZero(aim)) aim = m.pose.front();
            aim = unit(aim);
            throwAge = 0;
        }
        if (m.action == Action::Run) ability = true;
        const bool rolling = m.action == Action::Roll || move == Player::RollStart;
        const V3 head = m.p + m.pose.up()*(rolling ? 50.f : 110.f);
        if (move == Player::RollStart && cap.state != Cappy::ThrowStay) return fail(Vault);
        if (unobserved != Cappy::Known) {
            // Mario can finish a dive without another cap interaction.
            if (pending == action(Action::CT) || delay || buffer || (ability && held) || tap) return fail(Return);
            return true;
        }
        if (throwAge >= 0) {
            const int frame = Cappy::delay(order,air,motionThrow);
            if (throwAge++ == frame) {
                if (!air) aim = unit(verticalize(top,aim));
                const V3 rest = air ? Cappy::remaining(m.skew,frame) : V3{};
                if (!c.select(m.p-rest+top*70+aim*150,env)) return fail(Outside);
                const CapTerrain capEnv{env,c.counts};
                if (hand) cap.launchSpiral(capEnv,c.cap,capSolver,m.p,rest,aim,top,hand), cap.chain = order;
                else {
                    cap.launch(capEnv,c.cap,capSolver,m.p,rest,
                               aim,order,false,false,vertical,top);
                    cap.swing(swing);
                }
                throwAge = -1;
            }
        } else if (cap.state != Cappy::Catch) {
            if (!c.select(cap.body.position,env)) return fail(Outside);
            const CapTerrain capEnv{env,c.counts};
            if (cap.state == Cappy::Spiral) cap.orbit(capEnv,c.cap,capSolver,m.p);
            else cap.advance(capEnv,c.cap,capSolver,held,head,seen,length(in.stick) >= .1f,lens);
            if (cap.state == Cappy::Catch) caught = 0;
        }
        if (capSolver.status != Status::Fine) return fail(capSolver.status == Status::Full ? Full : Outside);
        if (!ability && (cap.issue != Cappy::Known || cap.state == Cappy::Blocked)) {
            unobserved = cap.issue == Cappy::Known ? Cappy::Collision : cap.issue;
            return true;
        }
        if (cap.issue != Cappy::Known) return fail(cap.issue == Cappy::Seam ? Edge :
            cap.issue == Cappy::Tilt ? Floor : cap.issue == Cappy::ReturnPath ? Return : Launch);
        if (cap.state == Cappy::Blocked) {
            // An obstructed launch followed by GP leaves the cap equipped.
            if (pending != action(Action::Still)) return fail(Return);
            cap.state = Cappy::Catch;
            cap.body.position = m.p;
            caught = 0;
        }
        if (cap.state != Cappy::Catch && cap.state != Cappy::Trample) {
            const auto hit = sensors(m.p,cap.body.position);
            const bool squatBody = length(m.p + m.pose.up()*40.f - cap.body.position) < 140;
            const bool touch = rolling ? squatBody || length(head-cap.body.position)<130 : hit.touch();
            // A ground pound chosen on this frame already ends the throw. Cappy answers from the frame after he stopped.
            const bool attack = m.action == Action::CT && m.age <= 23 && pending != action(Action::Still);
            const bool stopped = cap.state == Cappy::ThrowStay && !cap.age;
#ifdef SMO_MARGIN
            // For searching: the edge of the trample range came out differently in the game once, 0.3 inside it.
            if (!stopped && cap.state == Cappy::ThrowStay && !rolling && !hit.touch() && hit.gap < SMO_MARGIN
                && hit.bounce(held,ability,m.jumped,m.body.ground.depth >= 0,attack,false)) return fail(Return);
#endif
            if (stopped) {}
            else if (cap.state == Cappy::ThrowStay && held && rolling && squatBody && ability) {
                pending = action(Action::Vault);
                cap.trample();
            } else if (cap.state == Cappy::ThrowStay && !rolling &&
                       hit.bounce(held,ability,m.jumped,m.body.ground.depth >= 0,attack,false)) {
                // A dive that has been chosen but has not moved yet counts as one. Measured: vY 21, not 24.
                pending = action(m.action == Action::Dive || pending == action(Action::Dive) ? Action::CapBounce : Action::CatchBounce);
                cap.trample();
                ability = false;
            }
            else if (move == Player::RollStart) return fail(Vault);
            else if (touch && !(held && attack) && cap.catchAt(m.p,held,false)) caught = 0;
        }
        // A wall slide takes priority, including a buffered kick on its entry.
        if (tap && canPop && caught <= 10 && cap.state == Cappy::Catch && m.body.ground.depth < 0
            && m.action != Action::WallSlide && !move && !pending && mode == Normal && !roll
            && old != Action::Still && old != Action::Dive && old != Action::SpinGround) {
            pending = action(Action::CapCatchPop);
        }
        return true;
    }
};
}  // namespace smo
