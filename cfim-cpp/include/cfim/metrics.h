// cfim/metrics.h — exact / unbiased statistical kernels used by the certification gates.
//  - w1_sorted:        exact W1 between two equal-size 1-D empirical samples (sorting identity)
//  - w1_weighted:      W1 between two weighted 1-D discrete laws (weighted-CDF integral)
//  - mmd2_unbiased:    unbiased MMD^2 (RBF) — Sriperumbudur/Gretton estimator
//  - hsic:             HSIC with median-heuristic bandwidth
//  - normal CDF/invCDF: erfc-based Phi and Acklam+Newton Phi^{-1}
// All are covered by cfim_selftest with known analytic values.
#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <numeric>
#include <utility>

namespace cfim {

inline constexpr double kPI_ = 3.14159265358979323846;

inline double phi_std(double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); }

// Inverse standard normal CDF — Acklam's rational approximation + one Newton polish (erfc-based).
inline double phi_inv(double p) {
    if (p <= 0.0) return -40.0;
    if (p >= 1.0) return 40.0;
    // symmetry
    bool flip = p > 0.5;
    double q = flip ? 1.0 - p : p;
    double a[6] = {-3.969683028665376e+01, 2.209460984245205e+02, -2.759285104469687e+02,
                   1.383577518672690e+02, -3.066479806614716e+01, 2.506628277459239e+00};
    double b[5] = {-5.447609879822406e+01, 1.615858368580409e+02, -1.556989798598866e+02,
                   6.680131188771972e+01, -1.328068155288572e+01};
    double c[6] = {-7.784894002430293e-03, -3.223964580411365e-01, -2.400758277161838e+00,
                   -2.549732539343734e+00, 4.374664141464968e+00, 2.938163982698783e+00};
    double d[4] = {7.784695709041462e-03, 3.224671290700398e-01, 2.445134137142996e+00,
                   3.754408661907416e+00};
    double x;
    double plow = 0.02425;
    if (q < plow) {
        double qq = std::sqrt(-2.0 * std::log(q));
        x = (((((c[0]*qq+c[1])*qq+c[2])*qq+c[3])*qq+c[4])*qq+c[5]) /
            ((((d[0]*qq+d[1])*qq+d[2])*qq+d[3])*qq+1.0);
    } else {
        double r = q - 0.5, rr = r * r;
        x = (((((a[0]*rr+a[1])*rr+a[2])*rr+a[3])*rr+a[4])*rr+a[5]) * r /
            (((((b[0]*rr+b[1])*rr+b[2])*rr+b[3])*rr+b[4])*rr+1.0);
    }
    // Newton polish on Phi(x) = q  (use erfc directly)
    for (int it = 0; it < 2; ++it) {
        double e = phi_std(x) - q;
        double pdf = std::exp(-0.5 * x * x) / std::sqrt(2.0 * kPI_);
        if (pdf <= 0.0) break;
        x -= e / pdf;
    }
    return flip ? -x : x;
}

// exact W1 for equal-size samples (both sorted): mean of paired order-statistic gaps
inline double w1_sorted(std::vector<double> a, std::vector<double> b) {
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    size_t n = std::min(a.size(), b.size());
    double s = 0.0;
    for (size_t i = 0; i < n; ++i) s += std::fabs(a[i] - b[i]);
    return s / static_cast<double>(n);
}

// W1 between weighted discrete laws on the line: integral |F_P - F_Q| over merged support
inline double w1_weighted(const std::vector<double>& va, const std::vector<double>& wa,
                          const std::vector<double>& vb, const std::vector<double>& wb) {
    std::vector<std::pair<double, double>> A(va.size()), B(vb.size());
    for (size_t i = 0; i < va.size(); ++i) A[i] = {va[i], wa[i]};
    for (size_t i = 0; i < vb.size(); ++i) B[i] = {vb[i], wb[i]};
    std::sort(A.begin(), A.end());
    std::sort(B.begin(), B.end());
    double zA = std::accumulate(wa.begin(), wa.end(), 0.0);
    double zB = std::accumulate(wb.begin(), wb.end(), 0.0);
    size_t i = 0, j = 0;
    double cA = 0.0, cB = 0.0, prev = 0.0, integral = 0.0;
    bool first = true;
    while (i < A.size() || j < B.size()) {
        double t;
        if (i < A.size() && (j >= B.size() || A[i].first < B[j].first)) {
            t = A[i].first;
        } else {
            t = B[j].first;
        }
        if (first) { prev = t; first = false; }
        else integral += std::fabs(cA - cB) * (t - prev);   // pre-event CDFs over [prev, t)
        if (i < A.size() && t == A[i].first) { cA += A[i].second / zA; ++i; }
        if (j < B.size() && t == B[j].first) { cB += B[j].second / zB; ++j; }
        prev = t;
    }
    return integral;
}

inline double rbf(double x, double y, double bw) {
    double d = x - y;
    return std::exp(-0.5 * d * d / (bw * bw));
}

inline double median_bw_1d(const std::vector<double>& x) {
    std::vector<double> d;
    d.reserve(x.size() * x.size() / 8);
    // subsample pairwise distances for median heuristic when large
    size_t n = x.size();
    size_t stride = 1;
    size_t cap = 20000;
    if (n * n / 2 > cap * 4) stride = n / 64 + 1;
    for (size_t i = 0; i < n; i += stride)
        for (size_t j = i + 1; j < std::min(n, i + 64); ++j)
            if (x[i] != x[j]) d.push_back(std::fabs(x[i] - x[j]));
    if (d.empty()) return 1.0;
    std::nth_element(d.begin(), d.begin() + d.size() / 2, d.end());
    return d[d.size() / 2];
}

// unbiased MMD^2 estimator, 1-D, RBF
inline double mmd2_unbiased(const std::vector<double>& X, const std::vector<double>& Y, double bw) {
    const size_t n = X.size(), m = Y.size();
    double sxx = 0.0, syy = 0.0, sxy = 0.0;
    for (size_t i = 0; i < n; ++i)
        for (size_t j = i + 1; j < n; ++j) sxx += 2.0 * rbf(X[i], X[j], bw);
    for (size_t i = 0; i < m; ++i)
        for (size_t j = i + 1; j < m; ++j) syy += 2.0 * rbf(Y[i], Y[j], bw);
    for (size_t i = 0; i < n; ++i)
        for (size_t j = 0; j < m; ++j) sxy += rbf(X[i], Y[j], bw);
    sxx /= static_cast<double>(n * (n - 1));
    syy /= static_cast<double>(m * (m - 1));
    sxy /= static_cast<double>(n * m);
    return sxx + syy - 2.0 * sxy;
}

// HSIC (empirical, biased V-statistic form) with median heuristic, 1-D.
// Streaming implementation: O(n^2) time, O(n) memory.
inline double hsic_1d(const std::vector<double>& x, const std::vector<double>& y) {
    size_t n = x.size();
    double bx = median_bw_1d(x), by = median_bw_1d(y);
    std::vector<double> ck(n, 0.0), cl(n, 0.0);
    double gK = 0.0, gL = 0.0;
    for (size_t i = 0; i < n; ++i)
        for (size_t j = 0; j < n; ++j) {
            ck[i] += rbf(x[i], x[j], bx);
            cl[i] += rbf(y[i], y[j], by);
        }
    for (size_t i = 0; i < n; ++i) { gK += ck[i]; gL += cl[i]; }
    double stat = 0.0;
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < n; ++j) {
            // centered: K_ij - rowmean_i - rowmean_j + globalmean
            double Kc = rbf(x[i], x[j], bx) - ck[i] / n - ck[j] / n + gK / (n * n);
            double Lc = rbf(y[i], y[j], by) - cl[i] / n - cl[j] / n + gL / (n * n);
            stat += Kc * Lc;
        }
    }
    return stat / (n * n);
}

} // namespace cfim
