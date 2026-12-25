#pragma once
#include <array>
#include <cstdint>
#include <istream>
#include <optional>
#include <string>
#include <vector>

namespace kfr::input {
enum class StickMode { Normal, Absolute };

struct Sensor {
    // STAS CmdMotion payload. Independent left/right; unmodified frames are zero in this exporter.
    std::array<float, 3> accel{}, gyro{};
};
struct Pad {
    StickMode mode = StickMode::Normal;
    std::int16_t lx = 0, ly = 0;
    bool a=false, b=false, x=false, y=false, zl=false, plus=false;
    bool shake=false; // KFR motion pulse requested, NOT evidence the game accepted a gesture.
    Sensor left{}, right{};
    double strength() const; // raw stick magnitude normalized to 32767; unit-clamped.
    // Horizontal camera-up direction in game world degrees (0=+Z, 90=+X).
    // Normal requires a finite camera basis; Absolute ignores the camera, including NaN.
    // Nullopt if neutral or the Normal input's actual camera basis is unavailable.
    std::optional<double> heading(double normal_up_world_deg) const;
};
using Timeline=std::vector<Pad>; // [0] unused; [F] is script frame F, not shifted to align an observation.
void set_polar(Pad& pad, double strength, double raw_angle_deg);
// Positive duration rows contain a complete per-frame state, not a delta. /absStick changes only
// the following rows. Default enforces route: at least 412F, Normal 1..411, Absolute 412..end.
// Supports the fixed KFRCascade5 corpus, not the full TSV-TAS macro language. Throws on unknown
// commands/tokens rather than interpreting them as neutral. /speed changes no simulation time.
Timeline parse_stream(std::istream& source, bool strict_course=true);
Timeline parse_file(const std::string& path, bool strict_course=true);
} // namespace kfr::input
