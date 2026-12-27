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
    /// The last digits of the joint matrices were fitted to measured leaves: 87% of all elements
    /// match those exactly, and the others differ in the last binary digit.
    SMO_HD static M34 matrix(int index, float degrees) {
        constexpr float joint[3][9] = {
            {0.456048191f, -0.21495153f, -0.86360544f, 0.519342303f, 0.852306008f, 0.0621121824f, 0.722705722f, -0.476833493f, 0.500325561f},
            {-0.763899326f, 0.639266431f, 0.0883351043f, 0.642799199f, 0.765864074f, 0.0163424946f, -0.0572068319f, 0.0692673996f, -0.995960832f},
            {0.395079762f, -0.172261149f, 0.902351499f, 0.559441507f, 0.824228048f, -0.0875951499f, -0.728654325f, 0.53941977f, 0.4220061f}};
        const float half = degrees * kRad * .5f, c = cosf_(half), s = sinf_(half);
        const float c2 = c + c, a = 1.f - s * (s + s), b = c2 * s;
        float m[3][3];
        for (int i = 0; i < 3; ++i) {
            const float* j = joint[index] + 3 * i;
            m[i][0] = a * j[0] + b * j[1], m[i][1] = -b * j[0] + a * j[1], m[i][2] = j[2];
        }
        for (int k = 0; k < 3; ++k) {
            const float n = 1.f / std::sqrt(m[0][k] * m[0][k] + m[1][k] * m[1][k] + m[2][k] * m[2][k]);
            for (int i = 0; i < 3; ++i) m[i][k] *= n;
        }
        constexpr float deg = 57.295776f;
        const float x = atan2Game(m[2][1], m[2][2]) * deg * kRad, y = asinGame(-m[2][0]) * deg * kRad;
        const float z = atan2Game(m[1][0], m[0][0]) * deg * kRad;
        const float p = sinf_(x), q = sinf_(y), r = sinf_(z), u = cosf_(x), v = cosf_(y), w = cosf_(z);
        return {{{v * w, p * q * w - r * u, p * r + q * u * w, 2908.99536f},
                 {r * v, p * q * r + u * w, q * r * u - p * w, 1077.27502f},
                 {-q, p * v, u * v, 8166.51025f}}};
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
    SMO_HD static float atan2Game(float y, float x) {
        constexpr float high[] = {4.6364760399e-01f, 7.8539812565e-01f, 9.8279368877e-01f, 1.5707962513e+00f};
        constexpr float low[] = {5.0121582440e-09f, 3.7748947079e-08f, 3.4473217170e-08f, 7.5497894159e-08f};
        constexpr float pi = 3.1415927410f, rest = -8.7422776573e-08f;
        float q = std::fabs(y / x);
        int id = -1;
        if (q < .4375f) id = -1;
        else if (q < .6875f) id = 0, q = (2.f * q - 1.f) / (2.f + q);
        else if (q < 1.1875f) id = 1, q = (q - 1.f) / (q + 1.f);
        else if (q < 2.4375f) id = 2, q = (q - 1.5f) / (1.f + 1.5f * q);
        else id = 3, q = -1.f / q;
        const float z = q * q, w = z * z;
        const float even = z * (3.3333328366e-01f + w * (1.4253635705e-01f + w * 6.1687607318e-02f));
        const float odd = w * (-1.9999158382e-01f + w * -1.0648017377e-01f);
        const float t = id < 0 ? q - q * (even + odd) : high[id] - ((q * (even + odd) - low[id]) - q);
        if (x > 0) return y < 0 ? -t : t;
        return y < 0 ? (t - rest) - pi : pi - (t - rest);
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
    SMO_HD void place(bool first = false) {
        for (int i = 0; i < 3; ++i) {
            Part& part = parts[fixed + i];
            const M34 m = Leaf1::matrix(i, leaves[i].angle);
            if (first) part.place(part.mesh, m);
            else part.move(m);
        }
    }
    /// Call after the player each frame.
    SMO_HD void weigh(const Player& mario) {
        const int on = mario.body.ground.depth >= 0 ? mario.body.ground.part - fixed : -1;
        int leaf = on >= 0 ? on : -1;
        if (mario.body.ground.depth >= 0) last = leaf;
        else if (mario.action != Action::Run) last = -1;
        if (leaf < 0 && mario.relaunch) leaf = last;
        float distance = -1;
        if (leaf >= 0) distance = length(mario.p + mario.pose.up() * 75 - V3{2908.99536f, 1077.275f, 8166.51025f});
        for (int i = 0; i < 3; ++i) leaves[i].tick(seed, i, i == leaf ? distance : -1, mario.relaunch, on >= 0);
    }
};
}  // namespace smo
