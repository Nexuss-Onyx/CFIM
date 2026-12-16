// cfim/rng.h — deterministic, platform-independent RNG.
// splitmix64 for uniforms (full 64-bit state, no modulo bias for doubles via 53-bit shift),
// Box–Muller for normals. Same seed => same stream on every platform (no libstdc++ dependence).
#pragma once
#include <cstdint>
#include <cmath>

namespace cfim {

inline constexpr double kPI  = 3.14159265358979323846;
inline constexpr double kTAU = 6.28318530717958647692;

class RNG {
public:
    explicit RNG(uint64_t seed) : s_(seed) {}

    // uniform in [0,1)
    double uniform() {
        uint64_t u = next64() >> 11;                       // 53 random bits
        return static_cast<double>(u) * (1.0 / 9007199254740992.0);
    }
    // standard normal (Box–Muller with cached second value)
    double normal() {
        if (has_cache_) { has_cache_ = false; return cache_; }
        double u1 = uniform(), u2 = uniform();
        if (u1 <= 0.0) u1 = 1e-300;                        // guard log(0)
        double r  = std::sqrt(-2.0 * std::log(u1));
        double th = kTAU * u2;
        cache_ = r * std::sin(th);
        has_cache_ = true;
        return r * std::cos(th);
    }
    uint64_t next64() {
        s_ += 0x9E3779B97F4A7C15ULL;
        uint64_t z = s_;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
    // uniform integer in [0,n) without modulo bias (Lemire's method: the RESULT is the
    // high 32 bits of (x * n); the low bits are only used for rejection testing)
    uint32_t next_int(uint32_t n) {
        uint64_t m = static_cast<uint64_t>(next64() >> 32) * n;
        uint32_t l = static_cast<uint32_t>(m);
        if (l < n) {
            uint32_t t = static_cast<uint32_t>((0x100000000ULL - n) % n);
            while (l < t) {
                m = static_cast<uint64_t>(next64() >> 32) * n;
                l = static_cast<uint32_t>(m);
            }
        }
        return static_cast<uint32_t>(m >> 32);
    }

private:
    uint64_t s_;
    double cache_ = 0.0;
    bool has_cache_ = false;
};

} // namespace cfim
