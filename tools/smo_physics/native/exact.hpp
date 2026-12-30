#pragma once
#include "find.hpp"
#include <memory>
#include <unordered_set>
#include <vector>

namespace smo {
struct Axes { int x, y; };

// Walk the cells touched by ls(radius; angle), whose axes truncate toward
// zero. In quadrant 0 the next crossing is either x dropping below the
// current integer or y reaching the next integer. A corner on the circle
// belongs to the larger pair, even when there is no interval of angles.
inline std::vector<Axes> arc(double radius, double from, double to) {
    std::vector<Axes> cells;
    if (!(radius > 0 && radius <= 1 && from >= 0 && from <= 360 && to >= 0 && to <= 360))
        return cells;
    const double r = 32767*radius;
    // An off-axis cell belongs to one quadrant. Only cells on an axis
    // and the two ends of a nearly complete arc can repeat.
    std::unordered_set<uint32_t> axes;
    const auto quarter = [&](int q, double low, double high) {
        const auto point = [&](double angle) {
            const double a = angle*(3.14159265358979323846/180);
            const int x = int(r*std::fabs(std::cos(a))), y = int(r*std::fabs(std::sin(a)));
            return q&1 ? Axes{y,x} : Axes{x,y};
        };
        auto [x,y] = point(low);
        const auto [endX,endY] = point(high);
        for (;;) {
            const int a = q == 0 ? x : q == 1 ? -y : q == 2 ? -x : y;
            const int b = q == 0 ? y : q == 1 ? x : q == 2 ? -y : -x;
            const uint32_t key = (uint32_t(uint16_t(a)) << 16) | uint16_t(b);
            if (a && b) {
                if (cells.empty() || cells.front().x != a || cells.front().y != b) cells.push_back({a,b});
            } else if (axes.insert(key).second) cells.push_back({a,b});
            if (x == endX && y == endY) break;
            if (x == endX || (y < endY && std::fma(r,r,-double(x*x+(y+1)*(y+1))) >= 0)) ++y;
            else --x;
        }
    };
    const auto range = [&](double lo, double hi) {
        for (int q = 0; q < 4; ++q) {
            const double a = q*90, b = a+90;
            if (lo <= b && hi >= a) quarter(q,lo < a ? a : lo,hi > b ? b : hi);
        }
    };
    if (from > to) {
        range(from,360);
        range(0,to);
    } else range(from,to);
    return cells;
}

struct ExactResult {
    Score score;
    long long frames = 0, distance = 0;
    int index = -1, supported = 0;

    SMO_HD void consider(const Score& s, int i, long long d) {
        if (i < 0 || s.reason) {
            if (index < 0 && !score.reason) score = s;
            return;
        }
        if (index < 0 || s.cost < score.cost ||
            (s.cost == score.cost && (d < distance || (d == distance && i < index)))) {
            score = s;
            distance = d;
            index = i;
        }
    }
};

struct ExactPrefix {
    Progress saved;
    Score earlyScore;
    int restart = -1;
    long long frames = 0;
    bool ended = false;
};

// Replay the shared prefix before `first` once and keep the latest safe checkpoint.
inline ExactPrefix prepareExact(const Task& t, int first) {
    ExactPrefix prefix;
    auto e = std::make_unique<Experiment>();
    e->at = t.count;
    e->frames = 0;
    e->begin(t, true);
    while (e->segment < first) {
        if (e->frame(t, t.original, false)) {
            prefix.earlyScore = e->state.score;
            prefix.frames = e->frames;
            prefix.ended = true;
            return prefix;
        }
        if (e->state.canResume()) {
            prefix.saved = e->state;
            prefix.restart = e->segment;
        }
    }
    prefix.frames = e->frames;
    return prefix;
}

// Evaluate a strided slice of exact integer sticks from a shared checkpoint,
// reading the immutable original segments directly without a per-lane copy.
SMO_HD inline ExactResult exactLanePrepared(const Task& t, Experiment& e, const Progress& saved, int restart,
                                            int first, int end, int lane, int stride, int count,
                                            const Axes* cells = nullptr) {
    ExactResult best;
    e.frames = 0;
    e.saved = saved;
    e.at = restart;
    e.exactFirst = first;
    e.exactEnd = end;
    const int span = end - first;
    long long origX[16], origY[16];
    const bool cached = span <= 16;
    if (cached) {
        for (int k = 0; k < span; ++k) {
            const V2 v = t.pads[first + k].raw;
            origX[k] = static_cast<long long>(std::round(v.x * 32767.f));
            origY[k] = static_cast<long long>(std::round(v.z * 32767.f));
        }
    }
    for (int i = lane; i < count; i += stride) {
        long long rx, ry;
        if (cells) {
            rx = cells[i].x;
            ry = cells[i].y;
        } else {
            const V2 raw = t.pads[t.count + i].raw;
            rx = static_cast<long long>(std::round(raw.x * 32767.f));
            ry = static_cast<long long>(std::round(raw.z * 32767.f));
        }
        long long distance = 0;
        if (cached) {
            for (int k = 0; k < span; ++k) {
                const long long x = rx - origX[k], y = ry - origY[k];
                distance += x * x + y * y;
            }
        } else {
            for (int j = first; j < end; ++j) {
                const V2 v = t.pads[j].raw;
                const long long x = rx - static_cast<long long>(std::round(v.x * 32767.f));
                const long long y = ry - static_cast<long long>(std::round(v.z * 32767.f));
                distance += x * x + y * y;
            }
        }
        e.exactStick = t.count + i;
        const Score s = e.run(t, t.original, restart < 0, false);
        if (!s.reason) ++best.supported;
        best.consider(s, i, distance);
    }
    e.exactFirst = e.exactEnd = 0;
    best.frames = e.frames;
    return best;
}

// Each worker keeps a single input buffer and its own safe restart point.
// Only the integer stick varies. Keep the recorded buttons and motion.
SMO_HD inline ExactResult exactLane(const Task& t, Experiment& e, Segment* gene,
                                   int first, int end, int lane, int stride, int count) {
    ExactResult best;
    for (int j = 0; j < t.count; ++j) gene[j] = t.original[j];
    e.at = t.count;
    e.frames = 0;
    e.begin(t,true);
    int restart = -1;
    while (e.segment < first) {
        if (e.frame(t,gene,false)) {
            best.score = e.state.score;
            return best;  // ended before the requested input
        }
        if (e.state.canResume()) {
            e.saved = e.state;
            restart = e.segment;
        }
    }
    e.at = restart;
    for (int i = lane; i < count; i += stride) {
        const V2 raw = t.pads[t.count+i].raw;
        long long distance = 0;
        for (int j = first; j < end; ++j) {
            gene[j].stick = t.count+i;
            const V2 v = t.pads[j].raw;
            const long long x = std::round(raw.x*32767.f)-std::round(v.x*32767.f);
            const long long y = std::round(raw.z*32767.f)-std::round(v.z*32767.f);
            distance += x*x + y*y;
        }
        const Score s = e.run(t,gene,restart < 0,false);
        if (!s.reason) ++best.supported;
        best.consider(s,i,distance);
    }
    best.frames = e.frames;
    return best;
}
}  // namespace smo
