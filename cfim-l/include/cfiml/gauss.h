#pragma once
// cfiml/gauss.h — shared stable-form Gaussian log-density and logsumexp.
//
// Defined by the Architect (SPECS/C3-MECH.md §3.5 note and SPECS/C4-ROUTE.md §3.5, in the
// stable forms stated there) to remove the C3/C4 co-definition race in parallel swarms.
// Both components CONFORM to this header. Amending it requires an Architect note in this
// file — in writing, never silently.
#include <cmath>

namespace cfiml {

inline constexpr double LN2PI = 1.8378770664093454835606594728112;  // log(2*pi)

// log N_d(z; g, diag(s^2)) = -0.5*|| (z-g)/s ||^2  -  sum_k log s_k  -  (d/2) log(2*pi)
// Stable form per SPECS/C4-ROUTE.md §3.5. Requires s[k] > 0 (guaranteed by C3's softplus floor).
inline double gauss_logp(const double* z, const double* g, const double* s, int d) {
    double q = 0.0, ls = 0.0;
    for (int k = 0; k < d; ++k) {
        const double r = (z[k] - g[k]) / s[k];
        q += r * r;
        ls += std::log(s[k]);
    }
    return -0.5 * q - ls - 0.5 * static_cast<double>(d) * LN2PI;
}

// log-sum-exp with max-shift. n <= 0 returns -infinity (a degenerate mixture is impossible).
inline double logsumexp(const double* x, int n) {
    if (n <= 0) return -INFINITY;
    double m = x[0];
    for (int i = 1; i < n; ++i) m = std::max(m, x[i]);
    double s = 0.0;
    for (int i = 0; i < n; ++i) s += std::exp(x[i] - m);
    return m + std::log(s);
}

}  // namespace cfiml
