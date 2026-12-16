// cfim/analytic.h — the CERTIFIED COMPARATOR: nonparametric conditional-quantile recursion.
//
// This is Theorem 7.1′ compiled from data (no neural parameters): for scalar-noise
// monotone mechanisms the counterfactual is
//      V_i^a = Q_{v_i | pa^a} ( F_{v_i | pa} (V_i) )
// with F, Q the conditional CDF / quantile of the observational law. We estimate them
// from the corpus by k-nearest-neighbour kernel weighting (Gaussian kernel, bandwidth =
// distance to the k-th neighbour). This path is O(k log n) per node — accurate but slow
// relative to the amortized NAAP forward; T-7′ certifies that the two agree.
#pragma once
#include <vector>
#include <algorithm>
#include <cmath>
#include <cassert>

namespace cfim {

struct CondEcdf {
    std::vector<double> pa, val;   // corpus, sorted by pa
    int k = 96;

    void build(const std::vector<double>& pa_in, const std::vector<double>& val_in, int k_) {
        k = k_;
        std::vector<std::pair<double, double>> tmp(pa_in.size());
        for (size_t i = 0; i < pa_in.size(); ++i) tmp[i] = {pa_in[i], val_in[i]};
        std::sort(tmp.begin(), tmp.end());
        pa.resize(tmp.size()); val.resize(tmp.size());
        for (size_t i = 0; i < tmp.size(); ++i) { pa[i] = tmp[i].first; val[i] = tmp[i].second; }
    }

    // window: k nearest corpus points in pa-space; Gaussian weights, h = farthest distance
    void window(double q, std::vector<int>& idx, std::vector<double>& w) const {
        size_t n = pa.size();
        auto it = std::lower_bound(pa.begin(), pa.end(), q);
        size_t hi = static_cast<size_t>(it - pa.begin());
        size_t lo = hi;
        idx.clear();
        while (idx.size() < (size_t)k && (lo > 0 || hi < n)) {
            if (lo > 0 && (hi >= n || std::fabs(pa[lo - 1] - q) <= std::fabs(pa[hi] - q))) { idx.push_back(static_cast<int>(lo - 1)); --lo; }
            else { idx.push_back(static_cast<int>(hi)); ++hi; }
        }
        double h = 1e-9;
        for (int i : idx) h = std::max(h, std::fabs(pa[i] - q));
        w.resize(idx.size());
        for (size_t j = 0; j < idx.size(); ++j) {
            double d = pa[idx[j]] - q;
            w[j] = std::exp(-0.5 * d * d / (h * h));
        }
    }

    // F(t | pa=q) = P(v <= t | pa ≈ q)
    double F(double q, double t) const {
        thread_local std::vector<int> idx;
        thread_local std::vector<double> w;
        window(q, idx, w);
        double sw = 0.0, acc = 0.0;
        for (size_t j = 0; j < idx.size(); ++j) {
            sw += w[j];
            if (val[idx[j]] <= t) acc += w[j];
        }
        return acc / sw;
    }
    double level(double q, double v) const { return F(q, v); }

    // weighted quantile with linear interpolation inside the straddling mass
    double Q(double q, double lev) const {
        thread_local std::vector<int> idx;
        thread_local std::vector<double> w;
        window(q, idx, w);
        std::vector<std::pair<double, double>> pts(idx.size());
        for (size_t j = 0; j < idx.size(); ++j) pts[j] = {val[idx[j]], w[j]};
        std::sort(pts.begin(), pts.end());
        double W = 0.0;
        for (auto& p : pts) W += p.second;
        double target = lev * W, c = 0.0;
        for (size_t j = 0; j < pts.size(); ++j) {
            if (c + pts[j].second >= target) {
                if (j == 0) return pts[0].first;
                double frac = (target - c) / pts[j].second;
                return pts[j - 1].first + frac * (pts[j].first - pts[j - 1].first);
            }
            c += pts[j].second;
        }
        return pts.back().first;
    }
};

// The full compiled recursion on the chain Z -> X -> Y (the T-7′ comparator).
struct CompiledRecursion {
    CondEcdf x_given_z, y_given_x;

    void build(const std::vector<double>& Z, const std::vector<double>& X,
               const std::vector<double>& Y, int k) {
        x_given_z.build(Z, X, k);
        y_given_x.build(X, Y, k);
    }
    // full evidence (z, x, y)
    double y_do_x(double, double x, double y, double a) const {
        return y_given_x.Q(a, y_given_x.level(x, y));
    }
    double x_do_z(double z, double x, double) const {
        return x_given_z.Q(z, x_given_z.level(z, x));
    }
    double y_do_z(double z, double x, double y, double znew) const {
        double lx = x_given_z.level(z, x);
        double xa = x_given_z.Q(znew, lx);
        double ly = y_given_x.level(x, y);
        return y_given_x.Q(xa, ly);
    }
};

} // namespace cfim
