// cfim/api.h — the serving contract (SPECS §10.2′).
//
//   counterfactual(x, a)  →  distribution + regime + certificate, within latency budget.
//
// Three query modes:
//   FULL       full evidence (z, x, y)  → personalized POINT answer (exact abduction, C1a)
//   PARTIAL    evidence (z, y), X hidden → personalized DISTRIBUTION (model quadrature —
//              the E2-style posterior, now with the LEARNED mechanisms)
//   POPULATION no evidence               → P(Y | do(a)) distribution
//
// Error taxonomy: E-1 (input violation), E-2 (Jacobian degeneracy),
// E-4b (out-of-support intervention → extrapolation envelope, flagged, never silently).
#pragma once
#include "cfim/model.h"
#include "cfim/metrics.h"
#include <vector>
#include <string>
#include <cmath>
#include <chrono>
#include <algorithm>

namespace cfim {

enum class CfMode { FULL, PARTIAL, POPULATION };

struct CfQuery {
    CfMode mode = CfMode::FULL;
    double z = 0, x = 0, y = 0;    // evidence
    int ivar = 1;                  // 1 = do(X:=·), 0 = do(Z:=·)
    double ival = 0;               // intervention value
};

struct CfAnswer {
    bool ok = false;
    std::string regime, message;
    double mean = 0, sd = 0;
    double q05 = 0, q25 = 0, q50 = 0, q75 = 0, q95 = 0;
    std::vector<double> hist;      // 40 bins, normalized (weights sum 1)
    double hist_lo = 0, hist_hi = 0;
    double factual_y = 0;
    bool in_support = true;
    double latency_us = 0;
    int n_particles = 0;
    double cert_full_err = 0;      // measured full-evidence error bound (from T-5/T-7′)
};

inline double weighted_quantile(std::vector<double> v, std::vector<double> w, double q) {
    std::vector<std::pair<double, double>> p(v.size());
    for (size_t i = 0; i < v.size(); ++i) p[i] = {v[i], w[i]};
    std::sort(p.begin(), p.end());
    double W = 0;
    for (auto& t : p) W += t.second;
    double target = q * W, c = 0;
    for (size_t i = 0; i < p.size(); ++i) {
        if (c + p[i].second >= target) {
            if (i == 0) return p[0].first;
            double frac = (target - c) / p[i].second;
            return p[i - 1].first + frac * (p[i].first - p[i - 1].first);
        }
        c += p[i].second;
    }
    return p.back().first;
}

class CfEngine {
public:
    const NaapModel* model = nullptr;
    std::vector<double> sup_lo, sup_hi;    // per-variable factual support from corpus
    double cert_full_err = 0;              // measured bound for FULL mode (from gates)

    void init(const NaapModel* m, const std::vector<double>& lo, const std::vector<double>& hi,
              double cert) {
        model = m; sup_lo = lo; sup_hi = hi; cert_full_err = cert;
    }

    CfAnswer counterfactual(const CfQuery& q) const {
        auto t0 = std::chrono::steady_clock::now();
        CfAnswer a;
        // ---------- E-1: input validation ----------
        if (!model) { a.regime = "E-1"; a.message = "engine not initialized"; return a; }
        auto finite = [](double v) { return std::isfinite(v); };
        if (!finite(q.ival) || (q.mode != CfMode::POPULATION && !finite(q.z)) ||
            (q.mode == CfMode::FULL && (!finite(q.x) || !finite(q.y))) ||
            (q.mode == CfMode::PARTIAL && !finite(q.y)) || (q.ivar != 0 && q.ivar != 1)) {
            a.regime = "E-1"; a.message = "input violation: non-finite or malformed query";
            return a;
        }
        // evidence support validation (E-1): the posterior is only defined inside the
        // factual support the model was trained on
        if (q.mode != CfMode::POPULATION) {
            if (q.z < sup_lo[0] || q.z > sup_hi[0]) {
                a.regime = "E-1"; a.message = "input violation: evidence Z outside data support";
                return a;
            }
            if (q.mode == CfMode::FULL && (q.x < sup_lo[1] || q.x > sup_hi[1])) {
                a.regime = "E-1"; a.message = "input violation: evidence X outside data support";
                return a;
            }
            if ((q.mode == CfMode::FULL || q.mode == CfMode::PARTIAL) &&
                (q.y < sup_lo[2] || q.y > sup_hi[2])) {
                a.regime = "E-1"; a.message = "input violation: evidence Y outside data support";
                return a;
            }
        }
        const double* xev = nullptr;
        double rowbuf[3] = {q.z, q.x, q.y};
        if (q.mode == CfMode::FULL) {
            xev = rowbuf;
            // ---------- E-2: Jacobian degeneracy ----------
            if (model->det_jac(xev) < 1e-8) {
                a.regime = "E-2"; a.message = "Jacobian degeneracy at evidence (T-2' alert)";
                return a;
            }
        }
        // ---------- support / E-4b ----------
        int iv = q.ivar;
        a.in_support = (q.ival >= sup_lo[iv]) && (q.ival <= sup_hi[iv]);
        a.regime = a.in_support ? "POINT" : "E-4b EXTRAPOLATION";
        a.message = a.in_support
            ? "identified regime: point answer certified"
            : "intervention outside factual support: envelope under declared smoothness assumptions";

        std::vector<double> vals, wts;
        if (q.mode == CfMode::FULL) {
            double u[3];
            model->inverse(xev, u);
            if (iv == 1) {
                double v = model->mech[2].f1(q.ival, u[2]);
                vals.push_back(v); wts.push_back(1.0);
                a.factual_y = q.y;
            } else {
                double ivar[3] = {q.ival, NAN, NAN};
                double out[3];
                model->forward(u, ivar, out);        // X, Y recomputed from abducted causes
                vals.push_back(out[2]); wts.push_back(1.0);
                a.factual_y = q.y;
            }
            a.n_particles = 1;
        } else if (q.mode == CfMode::PARTIAL) {
            // quadrature over u_x: posterior ∝ φ(u_x) · φ(u_y(u_x)) / s_y(X(u_x))
            const int G = 601;
            double lo = -5.0, hi = 5.0, du = (hi - lo) / (G - 1);
            double gx = model->mech[1].g1(q.z), sx = model->mech[1].s1(q.z);
            for (int i = 0; i < G; ++i) {
                double ux = lo + i * du;
                double X = gx + sx * ux;
                double sy = model->mech[2].s1(X);
                double uy = (q.y - model->mech[2].g1(X)) / sy;
                double prior = std::exp(-0.5 * ux * ux) / std::sqrt(2.0 * kPI_);
                double lik = std::exp(-0.5 * uy * uy) / (std::sqrt(2.0 * kPI_) * sy);
                if (iv == 1) {
                    vals.push_back(model->mech[2].f1(q.ival, uy));
                } else {
                    double Xn = model->mech[1].f1(q.ival, ux);
                    vals.push_back(model->mech[2].f1(Xn, uy));
                }
                wts.push_back(prior * lik);
            }
            a.n_particles = G;
            a.factual_y = q.y;
        } else { // POPULATION
            const int N = 2048;
            for (int i = 0; i < N; ++i) {
                double u = phi_inv((i + 0.5) / N);       // stratified, deterministic
                if (iv == 1) {
                    vals.push_back(model->mech[2].f1(q.ival, u));
                } else {
                    double Xn = model->mech[1].f1(q.ival, u);
                    double u2 = phi_inv((i + 0.1913) / N);  // second (quasi-independent) stratum
                    vals.push_back(model->mech[2].f1(Xn, u2));
                }
                wts.push_back(1.0 / N);
            }
            a.n_particles = N;
        }
        // ---------- weighted summary ----------
        double W = 0, m1 = 0, m2 = 0;
        for (size_t i = 0; i < vals.size(); ++i) {
            W += wts[i]; m1 += wts[i] * vals[i];
        }
        m1 /= W;
        for (size_t i = 0; i < vals.size(); ++i) m2 += wts[i] * (vals[i] - m1) * (vals[i] - m1);
        m2 /= W;
        a.mean = m1; a.sd = std::sqrt(std::max(0.0, m2));
        a.q05 = weighted_quantile(vals, wts, 0.05);
        a.q25 = weighted_quantile(vals, wts, 0.25);
        a.q50 = weighted_quantile(vals, wts, 0.50);
        a.q75 = weighted_quantile(vals, wts, 0.75);
        a.q95 = weighted_quantile(vals, wts, 0.95);
        // ---------- histogram (40 bins over central mass) ----------
        int nb = 40;
        a.hist_lo = std::min(a.q05, a.mean - 4 * a.sd) - 0.05 * (a.q95 - a.q05 + 1e-9);
        a.hist_hi = std::max(a.q95, a.mean + 4 * a.sd) + 0.05 * (a.q95 - a.q05 + 1e-9);
        if (!(a.hist_hi > a.hist_lo)) { a.hist_hi = a.hist_lo + 1e-6; }
        a.hist.assign(nb, 0.0);
        double bw = (a.hist_hi - a.hist_lo) / nb;
        for (size_t i = 0; i < vals.size(); ++i) {
            if (vals[i] < a.hist_lo || vals[i] >= a.hist_hi) continue;
            int b = static_cast<int>((vals[i] - a.hist_lo) / bw);
            if (b >= 0 && b < nb) a.hist[b] += wts[i] / W;
        }
        a.latency_us = std::chrono::duration<double, std::micro>(
                           std::chrono::steady_clock::now() - t0).count();
        a.ok = true;
        if (q.mode == CfMode::FULL) {
            a.cert_full_err = cert_full_err;
            if (a.in_support)
                a.message += " | certified |error| ≤ " + std::to_string(cert_full_err);
        }
        return a;
    }
};

} // namespace cfim
