// cfim/scm.h — ground-truth SCMs with EXACT counterfactual machinery.
// Implements Theorem 3.1′ (AAP) at machine precision for two reference models:
//   SCM-A (homoscedastic ANM):        Z=Uz; X=1.5 tanh(Z)+0.8 Ux; Y=0.5 X^2 + 0.6 Uy
//   SCM-B (heteroscedastic transport): same, but s_y(x)=0.5+0.3 sin(x)
// Full-evidence counterfactuals are pointwise-exact (abduction by analytic inversion).
// Partial-evidence (X hidden) laws are computed by quadrature over u_x — the E2-style
// exact reference the audit used.
#pragma once
#include "cfim/rng.h"
#include "cfim/metrics.h"
#include <vector>
#include <cmath>
#include <string>

namespace cfim {

struct GroundTruth {
    virtual ~GroundTruth() = default;
    virtual const char* name() const = 0;
    virtual std::string business_note() const = 0;

    virtual void sample(RNG& rng, double* out) const = 0;              // (Z, X, Y)
    virtual void sample_do_x(RNG& rng, double a, double* out) const = 0; // (Z, a, Y) interventional
    virtual void sample_do_z(RNG& rng, double znew, double* out) const = 0;

    // exact mechanisms (for validation and response curves)
    virtual double g_x(double z) const = 0;
    virtual double s_x(double z) const = 0;
    virtual double g_y(double x) const = 0;
    virtual double s_y(double x) const = 0;

    // exact counterfactuals, FULL evidence (z, x, y)
    virtual double cf_y_do_x_full(double z, double x, double y, double a) const = 0;
    virtual double cf_x_do_z_full(double z, double x, double znew) const = 0;
    virtual double cf_y_do_z_full(double z, double x, double y, double znew) const = 0;

    // exact counterfactual law, PARTIAL evidence (z, y; X hidden) under do(X:=a):
    // weighted particle set over u_x grid (quadrature)
    virtual void cf_y_do_x_partial(double z, double y, double a, int gridn,
                                   std::vector<double>& vals, std::vector<double>& w) const = 0;

    // population (evidence-free) law under do(X:=a): analytic quantile
    virtual double pop_qy_do_x(double a, double level) const = 0;
    double pop_ey_do_x(double a) const { return g_y(a); }

    // true negative log likelihood of an observation (for the convergence chart)
    virtual double nll(double z, double x, double y) const = 0;
};

// ---------------------------------------------------------------- SCM-A
struct ScmA : GroundTruth {
    const char* name() const override { return "SCM-A (ANM, homoscedastic)"; }
    std::string business_note() const override { return "steady-noise market"; }
    void sample(RNG& rng, double* o) const override {
        double uz = rng.normal(), ux = rng.normal(), uy = rng.normal();
        o[0] = uz; o[1] = 1.5 * std::tanh(uz) + 0.8 * ux; o[2] = 0.5 * o[1] * o[1] + 0.6 * uy;
    }
    void sample_do_x(RNG& rng, double a, double* o) const override {
        double uz = rng.normal(), uy = rng.normal();
        o[0] = uz; o[1] = a; o[2] = 0.5 * a * a + 0.6 * uy;
    }
    void sample_do_z(RNG& rng, double zn, double* o) const override {
        double ux = rng.normal(), uy = rng.normal();
        o[0] = zn; o[1] = 1.5 * std::tanh(zn) + 0.8 * ux; o[2] = 0.5 * o[1] * o[1] + 0.6 * uy;
    }
    double g_x(double z) const override { return 1.5 * std::tanh(z); }
    double s_x(double) const override { return 0.8; }
    double g_y(double x) const override { return 0.5 * x * x; }
    double s_y(double) const override { return 0.6; }

    double cf_y_do_x_full(double, double x, double y, double a) const override {
        double uy = (y - g_y(x)) / s_y(x);              // exact abduction
        return g_y(a) + s_y(a) * uy;                    // action + prediction
    }
    double cf_x_do_z_full(double z, double x, double znew) const override {
        double ux = (x - g_x(z)) / s_x(z);
        return g_x(znew) + s_x(znew) * ux;
    }
    double cf_y_do_z_full(double z, double x, double y, double znew) const override {
        double ux = (x - g_x(z)) / s_x(z);
        double xa = g_x(znew) + s_x(znew) * ux;
        double uy = (y - g_y(x)) / s_y(x);
        return g_y(xa) + s_y(xa) * uy;
    }
    void cf_y_do_x_partial(double z, double y, double a, int gridn,
                           std::vector<double>& vals, std::vector<double>& w) const override {
        vals.clear(); w.clear();
        double lo = -5.0, hi = 5.0, du = (hi - lo) / (gridn - 1);
        for (int i = 0; i < gridn; ++i) {
            double ux = lo + i * du;
            double X = g_x(z) + s_x(z) * ux;
            double sy = s_y(X);
            double uy = (y - g_y(X)) / sy;
            double prior = std::exp(-0.5 * ux * ux) / std::sqrt(2.0 * kPI);
            double lik = std::exp(-0.5 * uy * uy) / (std::sqrt(2.0 * kPI) * sy);
            vals.push_back(g_y(a) + s_y(a) * uy);
            w.push_back(prior * lik);
        }
    }
    double pop_qy_do_x(double a, double level) const override {
        return g_y(a) + s_y(a) * phi_inv(level);
    }
    double nll(double z, double x, double y) const override {
        double ux = (x - g_x(z)) / s_x(z);
        double uy = (y - g_y(x)) / s_y(x);
        auto n1 = [](double u) { return 0.5 * u * u + 0.5 * std::log(2.0 * kPI); };
        return n1(z) + n1(ux) + std::log(s_x(z)) + n1(uy) + std::log(s_y(x));
    }
};

// ---------------------------------------------------------------- SCM-B
struct ScmB : GroundTruth {
    const char* name() const override { return "SCM-B (transport, heteroscedastic)"; }
    std::string business_note() const override { return "volatility rises with price"; }
    void sample(RNG& rng, double* o) const override {
        double uz = rng.normal(), ux = rng.normal(), uy = rng.normal();
        o[0] = uz; o[1] = 1.5 * std::tanh(uz) + 0.8 * ux;
        o[2] = 0.5 * o[1] * o[1] + (0.5 + 0.3 * std::sin(o[1])) * uy;
    }
    void sample_do_x(RNG& rng, double a, double* o) const override {
        double uz = rng.normal(), uy = rng.normal();
        o[0] = uz; o[1] = a; o[2] = 0.5 * a * a + (0.5 + 0.3 * std::sin(a)) * uy;
    }
    void sample_do_z(RNG& rng, double zn, double* o) const override {
        double ux = rng.normal(), uy = rng.normal();
        o[0] = zn; o[1] = 1.5 * std::tanh(zn) + 0.8 * ux;
        o[2] = 0.5 * o[1] * o[1] + (0.5 + 0.3 * std::sin(o[1])) * uy;
    }
    double g_x(double z) const override { return 1.5 * std::tanh(z); }
    double s_x(double) const override { return 0.8; }
    double g_y(double x) const override { return 0.5 * x * x; }
    double s_y(double x) const override { return 0.5 + 0.3 * std::sin(x); }

    double cf_y_do_x_full(double, double x, double y, double a) const override {
        double uy = (y - g_y(x)) / s_y(x);
        return g_y(a) + s_y(a) * uy;
    }
    double cf_x_do_z_full(double z, double x, double znew) const override {
        double ux = (x - g_x(z)) / s_x(z);
        return g_x(znew) + s_x(znew) * ux;
    }
    double cf_y_do_z_full(double z, double x, double y, double znew) const override {
        double ux = (x - g_x(z)) / s_x(z);
        double xa = g_x(znew) + s_x(znew) * ux;
        double uy = (y - g_y(x)) / s_y(x);
        return g_y(xa) + s_y(xa) * uy;
    }
    void cf_y_do_x_partial(double z, double y, double a, int gridn,
                           std::vector<double>& vals, std::vector<double>& w) const override {
        vals.clear(); w.clear();
        double lo = -5.0, hi = 5.0, du = (hi - lo) / (gridn - 1);
        for (int i = 0; i < gridn; ++i) {
            double ux = lo + i * du;
            double X = g_x(z) + s_x(z) * ux;
            double sy = s_y(X);
            double uy = (y - g_y(X)) / sy;
            double prior = std::exp(-0.5 * ux * ux) / std::sqrt(2.0 * kPI);
            double lik = std::exp(-0.5 * uy * uy) / (std::sqrt(2.0 * kPI) * sy);
            vals.push_back(g_y(a) + s_y(a) * uy);
            w.push_back(prior * lik);
        }
    }
    double pop_qy_do_x(double a, double level) const override {
        return g_y(a) + s_y(a) * phi_inv(level);
    }
    double nll(double z, double x, double y) const override {
        double ux = (x - g_x(z)) / s_x(z);
        double uy = (y - g_y(x)) / s_y(x);
        auto n1 = [](double u) { return 0.5 * u * u + 0.5 * std::log(2.0 * kPI); };
        return n1(z) + n1(ux) + std::log(s_x(z)) + n1(uy) + std::log(s_y(x));
    }
};

} // namespace cfim
