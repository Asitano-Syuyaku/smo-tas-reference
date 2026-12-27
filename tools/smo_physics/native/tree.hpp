#pragma once
// The three leaves of the Lost Kingdom race tree (obj1184): wind, Mario's weight, and his jumps.
#include "player.hpp"

namespace smo {
/// One leaf, with LunaKit's Fix Leaf Wind: the gusts follow from the seed.
struct Leaf1 {
    float angle = 0, speed = 0, kick = 0;
    uint32_t draws = 0;

    SMO_HD static uint32_t mix(uint32_t x) {
        x ^= x >> 16, x *= 0x85ebca6bu;
        x ^= x >> 13, x *= 0xc2b2ae35u;
        return x ^ (x >> 16);
    }
    /// distance: from the leaf's joint to Mario's, or -1 without contact.
    SMO_HD void tick(uint32_t seed, uint32_t index, float distance = -1, bool jump = false, bool load = true) {
        if (distance >= 0) {
            if (load) speed -= (distance + 100.f) * .12f / 800.f;
            if (jump) {
                kick = distance / 700.f;
                return;  // a jump stops the leaf, and its wind, for this frame
            }
        }
        speed -= 3.2f * kick;
        kick = 0;
        speed -= .01f * angle;
        if (float(mix(seed + 0xC8AFDC84u + (8 * draws++ + index) * 0x9e3779b9u) >> 9) / 8388608.f < .05f) speed -= .05f;
        angle = .92f * angle + speed;
    }
    /// Joint turned about its own Z axis, then through PartsModel's pose in degrees, as in 1.3.0.
    /// The joint matrices were read from the game at angle 0. JointLocalAxisRotator uses fused
    /// multiply-adds, and the skeleton then scales the second column.
    SMO_HD static M34 matrix(int index, float degrees, V3 origin = {2908.99536f,1077.27502f,8166.51025f}) {
        constexpr float joint[3][9] = {
            {0.456048191f, -0.21495156f, -0.863606274f, 0.519342303f, 0.852306008f, 0.0621123239f, 0.722705722f, -0.476833493f, 0.500326037f},
            {-0.763897121f, 0.639263332f, 0.0883370638f, 0.64279741f, 0.765861809f, 0.0163428448f, -0.057206668f, 0.0692671239f, -0.9959566f},
            {0.395079762f, -0.172261089f, 0.902351379f, 0.559441507f, 0.824228227f, -0.0875951126f, -0.728654325f, 0.539419889f, 0.422006041f}};
        constexpr float scale[] = {1, .99999994f, .99999994f};
        const float half = degrees * kRad * .5f, c = cosf_(half), s = sinf_(half);
        const float c2 = c + c, a = 1.f - s * (s + s), b = c2 * s;
        float m[3][3];
        for (int i = 0; i < 3; ++i) {
            const float* j = joint[index] + 3 * i;
            m[i][0] = std::fma(j[1], b, j[0] * a), m[i][1] = std::fma(j[1], a, j[0] * -b) * scale[index], m[i][2] = j[2];
        }
        for (int k = 0; k < 3; ++k) {
            const float n = 1.f / std::sqrt(m[0][k] * m[0][k] + m[1][k] * m[1][k] + m[2][k] * m[2][k]);
            for (int i = 0; i < 3; ++i) m[i][k] *= n;
        }
        constexpr float deg = 57.295776f;
        const float x = atan2Game(m[2][1], m[2][2]) * deg * kRad, y = asinGame(-m[2][0]) * deg * kRad;
        const float z = atan2Game(m[1][0], m[0][0]) * deg * kRad;
        const float p = sinf_(x), q = sinf_(y), r = sinf_(z), u = cosf_(x), v = cosf_(y), w = cosf_(z);
        return {{{v * w, p * q * w - r * u, p * r + q * (u * w), origin.x},
                 {r * v, p * q * r + u * w, q * (r * u) - p * w, origin.y},
                 {-q, p * v, u * v, origin.z}}};
    }

private:
    /// The game's libm in binary32.
    SMO_HD static float asinGame(float x) {
        const auto tail = [](float z) {
            return z * (1.6666586697e-01f + z * (-4.2743422091e-02f + z * -8.6563630030e-03f)) / (1.f + z * -7.0662963390e-01f);
        };
        const float a = std::fabs(x);
        if (a < .5f) return x + x * tail(x * x);
        const float z = (1.f - a) * .5f;
        const double s = std::sqrt(double(z));
        const float r = float(1.570796326794896558 - 2 * (s + s * double(tail(z))));
        return x < 0 ? -r : r;
    }
};

/// Fixed parts first, then the three leaves.
struct Grove {
    static constexpr int kFixed = 3, kParts = kFixed + 3;
    Part parts[kParts];
    int fixed = 0;
    Leaf1 leaves[3];
    uint32_t seed = 1;
    int last = -1;  // the leaf last stood on, for a jump just after leaving it

    SMO_HD void wind(int frames) { for (int f = 0; f < frames; ++f) for (int i = 0; i < 3; ++i) leaves[i].tick(seed, i); }
    /// Call before the player each frame. first: do not remember an earlier pose.
    SMO_HD void place(bool first = false, V3 origin = {2908.99536f,1077.27502f,8166.51025f}) {
        for (int i = 0; i < 3; ++i) {
            Part& part = parts[fixed + i];
            const M34 m = Leaf1::matrix(i, leaves[i].angle, origin);
            if (first) part.place(part.mesh, m);
            else part.move(m);
        }
    }
    /// Call after the player each frame.
    SMO_HD void weigh(const Player& mario, V3 origin = {2908.99536f,1077.275f,8166.51025f}) {
        const int on = mario.body.ground.depth >= 0 ? mario.body.ground.part - fixed : -1;
        int leaf = on >= 0 ? on : -1;
        if (mario.body.ground.depth >= 0) last = leaf;
        else if (mario.action != Action::Run) last = -1;
        if (leaf < 0 && mario.relaunch) leaf = last;
        float distance = -1;
        if (leaf >= 0) distance = length(mario.p + mario.pose.up() * 75 - origin);
        for (int i = 0; i < 3; ++i) leaves[i].tick(seed, i, i == leaf ? distance : -1, mario.relaunch, on >= 0);
    }
};

/// Compact 3-leaf tree state without duplicating fixed parts (used by Live).
struct TreeLeaves {
    Part parts[3];
    int fixed = 0;
    Leaf1 leaves[3];
    float prevAngle[3] = {0, 0, 0};
    uint32_t seed = 1;
    int last = -1;
    uint8_t activeMask = 7;
    bool built = false;

    SMO_HD void wind(int frames) { for (int f = 0; f < frames; ++f) for (int i = 0; i < 3; ++i) leaves[i].tick(seed, i); }
    SMO_HD void snapshotPrev() {
        for (int i = 0; i < 3; ++i) prevAngle[i] = leaves[i].angle;
        built = false;
    }
    SMO_HD void skipFrame() {
        for (int i = 0; i < 3; ++i) {
            prevAngle[i] = leaves[i].angle;
            parts[i].active = false;
        }
        built = false;
    }
    SMO_HD void place(V3 origin = {2908.99536f,1077.27502f,8166.51025f}) {
        if (!built) {
            for (int i = 0; i < 3; ++i) {
                parts[i].active = ((activeMask >> i) & 1) != 0;
                parts[i].place(parts[i].mesh, Leaf1::matrix(i, prevAngle[i], origin));
            }
            built = true;
        }
        for (int i = 0; i < 3; ++i) {
            parts[i].move(Leaf1::matrix(i, leaves[i].angle, origin));
            prevAngle[i] = leaves[i].angle;
        }
    }
    SMO_HD void weigh(const Player& mario, V3 origin = {2908.99536f,1077.275f,8166.51025f}) {
        const int on = mario.body.ground.depth >= 0 ? mario.body.ground.part - fixed : -1;
        int leaf = on >= 0 ? on : -1;
        if (mario.body.ground.depth >= 0) last = leaf;
        else if (mario.action != Action::Run) last = -1;
        if (leaf < 0 && mario.relaunch) leaf = last;
        float distance = -1;
        if (leaf >= 0) distance = length(mario.p + mario.pose.up() * 75 - origin);
        for (int i = 0; i < 3; ++i) leaves[i].tick(seed, i, i == leaf ? distance : -1, mario.relaunch, on >= 0);
    }
};
}  // namespace smo
