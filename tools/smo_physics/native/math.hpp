#pragma once
// Binary32 helpers. Build without FP contraction: every product and sum rounds.
// The same source runs on the CPU and in CUDA kernels.
#include <cmath>
#include <cstdint>

#ifdef __CUDACC__
#define SMO_HD __host__ __device__
#define SMO_INLINE __forceinline__
#define SMO_NOINLINE __noinline__
#define SMO_NO_OCTREE
#else
#define SMO_HD
#define SMO_NOINLINE
#ifdef __GNUC__
#define SMO_INLINE __attribute__((always_inline)) inline
#else
#define SMO_INLINE inline
#endif
#endif

namespace smo {
SMO_HD inline float least(float a, float b) { return b < a ? b : a; }
SMO_HD inline float most(float a, float b) { return a < b ? b : a; }
struct V3 {
    float x = 0, y = 0, z = 0;
    SMO_HD float& operator[](int i) { return i == 0 ? x : i == 1 ? y : z; }
    SMO_HD float operator[](int i) const { return i == 0 ? x : i == 1 ? y : z; }
};
SMO_HD inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
SMO_HD inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
SMO_HD inline V3 operator*(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
SMO_HD inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
SMO_HD inline float length(V3 a) { return std::sqrt(dot(a, a)); }
SMO_HD inline V3 cross(V3 a, V3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
// Correctly rounded results, as the game's sinf and cosf gave in every comparison.
SMO_HD inline float sinf_(float x) { return float(std::sin(double(x))); }
SMO_HD inline float cosf_(float x) { return float(std::cos(double(x))); }
/// The game's acosf (msun): a binary32 polynomial, not always correctly rounded.
SMO_HD inline float acosf_(float x) {
    const auto tail = [](float z) {
        return z * (1.6666586697e-01f + z * (-4.2743422091e-02f + z * -8.6563630030e-03f)) / (1.f + z * -7.0662963390e-01f);
    };
    constexpr float high = 1.5707962513e+00f, low = 7.5497894159e-08f;
    const float a = std::fabs(x);
    if (a >= 1) return x > 0 ? 0.f : 3.14159274f;
    if (a < .5f) return high - (x - (low - x * tail(x * x)));
    const float z = (1.f - a) * .5f, s = std::sqrt(z);
    if (x < 0) return 2.f * (high - (s + (tail(z) * s - low)));
    union { float f; uint32_t i; } head{s};
    head.i &= 0xfffff000u;
    const float c = (z - head.f * head.f) / (s + head.f);
    return 2.f * (head.f + (tail(z) * s + c));
}
/// The game's atan2f (msun): a binary32 polynomial after range reduction.
SMO_HD inline float atan2Game(float y, float x) {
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
SMO_HD inline float atan2f_(float y, float x) { return float(std::atan2(double(y), double(x))); }
SMO_HD inline bool nearZero(float x, float eps = .001f) { return std::fabs(x) < eps; }
SMO_HD inline bool nearZero(V3 a, float eps = .001f) { return dot(a, a) < eps * eps; }
/// al::normalize
SMO_HD inline void normalize(V3& a) {
    const float n = length(a);
    if (n > 0) a = a * (1.f / n);
}
/// al::tryNormalizeOrZero
SMO_HD inline bool tryNormalize(V3& a) {
    if (dot(a, a) < 1.0000001e-06f) {
        a = {};
        return false;
    }
    normalize(a);
    return true;
}
/// al::verticalizeVec: remove the part of v along the unit vector n.
SMO_HD inline V3 verticalize(V3 n, V3 v) { return v - n * dot(n, v); }
SMO_HD inline V3 parallelize(V3 n, V3 v) { return n * dot(n, v); }

struct Quat { float x = 0, y = 0, z = 0, w = 1; };

/// Row-major 3x4.
struct M34 {
    float m[3][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}};
    SMO_HD V3 rotate(V3 v) const {
        return {v.x * m[0][0] + v.y * m[0][1] + v.z * m[0][2],
                v.x * m[1][0] + v.y * m[1][1] + v.z * m[1][2],
                v.x * m[2][0] + v.y * m[2][1] + v.z * m[2][2]};
    }
    SMO_HD V3 apply(V3 v) const { return rotate(v) + V3{m[0][3], m[1][3], m[2][3]}; }
    SMO_HD V3 scale() const {
        V3 r;
        for (int k = 0; k < 3; ++k)
            r[k] = std::sqrt(m[0][k] * m[0][k] + m[1][k] * m[1][k] + m[2][k] * m[2][k]);
        return r;
    }
    SMO_HD bool operator==(const M34& o) const {
        for (int i = 0; i < 3; ++i)
            for (int k = 0; k < 4; ++k)
                if (m[i][k] != o.m[i][k]) return false;
        return true;
    }
    SMO_HD M34 inverse() const {
        const float a = m[0][0], b = m[0][1], c = m[0][2], d = m[1][0], e = m[1][1], f = m[1][2];
        const float g = m[2][0], h = m[2][1], i = m[2][2], x = m[0][3], y = m[1][3], z = m[2][3];
        const float A = e * i - h * f, B = f * g - i * d, C = h * d - e * g;
        const float s = 1.f / (a * A + b * B + c * C);
        const float r01 = (i * b - h * c) * s, r10 = (i * d - f * g) * s;
        const float r12 = (a * f - d * c) * s, r21 = (a * h - b * g) * s;
        const float r00 = A * s, r11 = (a * i - g * c) * s, r02 = (f * b - e * c) * s;
        const float r20 = C * s, r22 = (a * e - b * d) * s;
        return {{{r00, -r01, r02, (y * r01 - r00 * x) - r02 * z},
                 {-r10, r11, -r12, (r10 * x - r11 * y) + z * r12},
                 {r20, -r21, r22, (y * r21 - r20 * x) - r22 * z}}};
    }
};

SMO_HD inline Quat toQuat(const M34& a) {
    const auto& m = a.m;
    const float s = m[0][0] + m[1][1], i = m[2][2], w = (s + i + 1.f) * .25f;
    const float x = w - (m[1][1] + i) * .5f, y = w - (m[0][0] + i) * .5f, z = w - s * .5f;
    int k = x <= y ? 2 : 1;
    float top = x <= y ? y : x;
    if (x < w) {
        k = w <= y ? 2 : 0;
        top = w <= y ? y : w;
    }
    if (top <= z) k = 3;
    const float yz = m[2][1] - m[1][2], xz = m[0][2] - m[2][0], xy = m[1][0] - m[0][1];
    const float r = std::sqrt(k == 1 ? x : k == 2 ? y : k == 3 ? z : w), f = .25f / r;
    if (k == 1) return {r, f * (m[0][1] + m[1][0]), f * (m[0][2] + m[2][0]), f * yz};
    if (k == 2) return {f * (m[1][0] + m[0][1]), r, f * (m[1][2] + m[2][1]), f * xz};
    if (k == 3) return {f * (m[2][0] + m[0][2]), f * (m[2][1] + m[1][2]), r, f * xy};
    return {f * yz, f * xz, f * xy, r};
}

SMO_HD inline M34 toMatrix(Quat q, V3 t = {}) {
    const float w2 = q.w + q.w, x2 = q.x + q.x, y2 = q.y + q.y, z2 = q.z + q.z;
    const float yy = q.y * y2, zz = q.z * z2, yz = y2 * q.z, xx = 1.f - q.x * x2;
    return {{{1.f - yy - zz, q.y * x2 - q.z * w2, q.z * x2 + q.y * w2, t.x},
             {q.y * x2 + q.z * w2, xx - zz, yz - q.x * w2, t.y},
             {q.z * x2 - q.y * w2, yz + q.x * w2, xx - yy, t.z}}};
}

/// sead slerp, unnormalized.
SMO_HD inline Quat slerp(Quat a, Quat b, float t) {
    float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    d = least(1.f, most(-1.f, d));
    const float angle = acosf_(std::fabs(d)), s = sinf_(angle);
    float u;
    if (std::fabs(s) >= 1.1920929e-07f) {
        u = 1.f / s * sinf_(angle - angle * t);
        t = 1.f / s * sinf_(angle * t);
    } else {
        u = 1.f - t;
    }
    if (d < 0) t = -t;
    return {u * a.x + t * b.x, u * a.y + t * b.y, u * a.z + t * b.z, u * a.w + t * b.w};
}

constexpr float kRad = 0.017453292f;
}  // namespace smo
