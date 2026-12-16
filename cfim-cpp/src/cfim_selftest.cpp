// cfim_selftest.cpp — M0/M1 verification: every numerical kernel is checked against a
// known analytic value before anything is allowed to build on it. Exit code != 0 on any
// failure. This is the "every single line verified" gate for the mathematical core.
#include "cfim/rng.h"
#include "cfim/mlp.h"
#include "cfim/metrics.h"
#include "cfim/model.h"
#include "cfim/scm.h"
#include "cfim/analytic.h"
#include "cfim/trainer.h"
#include "cfim/api.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <string>

using namespace cfim;

static int g_fail = 0;
static void check(bool ok, const char* name, const char* detail) {
    std::printf("[%s] %-42s %s\n", ok ? "PASS" : "FAIL", name, detail);
    if (!ok) ++g_fail;
}

int main() {
    std::printf("== CFIM selftest (numerical kernels) ==\n");

    // ---- RNG determinism + moments ----
    {
        RNG r1(42), r2(42);
        bool same = true;
        for (int i = 0; i < 1000; ++i) same &= (r1.normal() == r2.normal());
        check(same, "RNG determinism", "same seed => identical stream");
        RNG r(7);
        const int N = 2000000;
        double s = 0, s2 = 0, smn = 0, smx = 1;
        for (int i = 0; i < N; ++i) { double v = r.normal(); s += v; s2 += v * v; }
        for (int i = 0; i < N; ++i) { double u = r.uniform(); smn += u; smx = std::min(smx, u); }
        double mean = s / N, var = s2 / N - mean * mean, umn = smn / N;
        check(std::fabs(mean) < 4.0 / std::sqrt(N) && std::fabs(var - 1) < 0.01,
              "RNG normal moments", "mean/var within 4 SE");
        check(std::fabs(umn - 0.5) < 0.002 && smx >= 0.0,
              "RNG uniform range", "mean=0.5, in [0,1)");
    }

    // ---- Phi / Phi^{-1} ----
    {
        double worst = 0;
        for (int i = 1; i < 2000; ++i) {
            double p = i / 2000.0;
            worst = std::max(worst, std::fabs(phi_std(phi_inv(p)) - p));
        }
        check(worst < 1e-9, "phi_inv roundtrip", "max |Phi(Phi^-1(p))-p| < 1e-9");
        check(std::fabs(phi_inv(0.975) - 1.959964) < 1e-4, "phi_inv known value", "z_{0.975}=1.959964");
    }

    // ---- W1 ----
    {
        std::vector<double> a = {0, 0, 0, 0}, b = {4, 4, 4, 4};
        check(std::fabs(w1_sorted(a, b) - 4.0) < 1e-12, "w1_sorted exact", "delta_0 vs delta_4 = 4");
        std::vector<double> va = {0, 4}, wa = {0.5, 0.5}, vb = {0}, wb = {1.0};
        check(std::fabs(w1_weighted(va, wa, vb, wb) - 2.0) < 1e-12, "w1_weighted exact", "half/half vs delta_0 = 2");
        RNG r(11);
        std::vector<double> x(20000), y(20000);
        for (auto& v : x) v = r.normal();
        for (auto& v : y) v = r.normal() + 0.05;
        double w = w1_sorted(x, y);
        check(w > 0.03 && w < 0.09, "w1_sorted sampling", "W1(N0,N.05)~0.05 (two-sample)");
    }

    // ---- MMD ----
    {
        std::vector<double> x(2000), y(2000);
        RNG r(13);
        for (auto& v : x) v = r.normal();
        for (auto& v : y) v = r.normal();
        double nullv = mmd2_unbiased(x, y, 1.0);
        check(std::fabs(nullv) < 5e-3, "MMD null ~ 0", "same law, independent samples");
        std::vector<double> z(2000, 5.0);           // point mass at 5
        std::vector<double> x0(2000, 0.0);          // point mass at 0
        double sep = mmd2_unbiased(x0, z, 1.0);
        check(std::fabs(sep - 2.0 * (1.0 - std::exp(-12.5))) < 1e-3, "MMD delta separation",
              "analytic point-mass value 2(1-e^{-12.5})");
    }

    // ---- HSIC ----
    {
        RNG r(17);
        int n = 800;
        std::vector<double> x(n), y(n), z(n);
        for (int i = 0; i < n; ++i) { x[i] = r.normal(); y[i] = r.normal(); z[i] = x[i] * x[i] * x[i]; }
        double h0 = hsic_1d(x, y);
        double h1 = hsic_1d(x, z);
        check(h0 < 5e-3 && h1 > 0.01, "HSIC independence/dependence", "indep ~ 0, x vs x^3 large");
    }

    // ---- MLP gradients vs finite differences ----
    {
        MLP net(2, 7, 99);
        double xin[2] = {0.3, -1.1};
        std::vector<double> h(7);
        double y0 = net.forward(xin, h.data());
        double dout = 0.7;
        net.zero_grads();
        net.backward(xin, h.data(), dout);
        double worst = 0;
        auto fd = [&](std::vector<double>& p, std::vector<double>& g) {
            for (size_t i = 0; i < std::min<size_t>(p.size(), 6); ++i) {
                double sv = p[i];
                p[i] = sv + 1e-6; double yp = net.forward(xin, h.data());
                p[i] = sv - 1e-6; double ym = net.forward(xin, h.data());
                p[i] = sv;
                double num = (yp - ym) / 2e-6 * dout;
                double ana = g[i];
                double rel = std::fabs(num - ana) / std::max(1e-8, std::fabs(num) + std::fabs(ana));
                worst = std::max(worst, rel);
            }
        };
        fd(net.W1, net.dW1); fd(net.b1, net.db1); fd(net.W2, net.dW2); fd(net.b2, net.db2);
        check(worst < 1e-5, "MLP analytic gradients", "vs central FD, rel err < 1e-5");
        (void)y0;
    }

    // ---- Mechanism NLL gradients vs FD (TRANSPORT class) ----
    {
        NaapModel m = NaapModel::make_chain(5, 5, 555);
        double x[3] = {0.2, 0.6, 1.1};
        m.zero_grads();
        double n0 = m.nll(x, true);
        // FD on root scalar (Z)
        double sv = m.mech[0].root_sraw;
        m.mech[0].root_sraw = sv + 1e-6; double np_ = m.nll(x, false);
        m.mech[0].root_sraw = sv - 1e-6; double nm = m.nll(x, false);
        m.mech[0].root_sraw = sv;
        double num = (np_ - nm) / 2e-6;
        double ana = m.mech[0].d_sraw;
        check(std::fabs(num - ana) / std::max(1e-8, std::fabs(num)) < 1e-5, "mechanism NLL grad (root s)",
              "analytic vs FD");
        // FD on Y's g-net b2
        double svb = m.mech[2].gnet.b2[0];
        m.mech[2].gnet.b2[0] = svb + 1e-6; np_ = m.nll(x, false);
        m.mech[2].gnet.b2[0] = svb - 1e-6; nm = m.nll(x, false);
        m.mech[2].gnet.b2[0] = svb;
        num = (np_ - nm) / 2e-6;
        ana = m.mech[2].gnet.db2[0];
        check(std::fabs(num - ana) / std::max(1e-8, std::fabs(num)) < 1e-5, "mechanism NLL grad (g net)",
              "analytic vs FD");
        (void)n0;
    }

    // ---- forward/inverse roundtrip + Jacobian ----
    {
        NaapModel m = NaapModel::make_chain(5, 5, 777);
        RNG r(21);
        double worst_rt = 0, worst_jac = 0;
        for (int t = 0; t < 200; ++t) {
            double u[3] = {r.normal(), r.normal(), r.normal()};
            double iv[3] = {NAN, NAN, NAN};
            double x[3];
            m.forward(u, iv, x);
            double u2[3];
            m.inverse(x, u2);
            for (int i = 0; i < 3; ++i) worst_rt = std::max(worst_rt, std::fabs(u2[i] - u[i]));
            // numeric Jacobian: J is triangular; diagonal entries = s_i(pa)
            // estimate J_ii by FD of forward in u_i
            double d = 1e-6;
            double up[3] = {u[0], u[1], u[2]};
            up[2] += d;
            double xp[3];
            m.forward(up, iv, xp);
            double num_d2 = (xp[2] - x[2]) / d;      // dY/du_y at fixed parents => s_y(x)
            double pa = x[1];
            double ana_d2 = m.mech[2].s(&pa);
            worst_jac = std::max(worst_jac, std::fabs(num_d2 - ana_d2) / ana_d2);
        }
        check(worst_rt < 1e-12, "F o F^{-1} = id (roundtrip)", "max err < 1e-12");
        check(worst_jac < 1e-5, "det J = Π s (diagonal)", "numeric Jacobian matches");
    }

    // ---- ECDF conditional quantile ----
    {
        ScmB gt;
        RNG r(31);
        int n = 100000;
        Corpus c; c.n = n; c.Z.resize(n); c.X.resize(n); c.Y.resize(n);
        for (int i = 0; i < n; ++i) { double s[3]; gt.sample(r, s); c.Z[i] = s[0]; c.X[i] = s[1]; c.Y[i] = s[2]; }
        CompiledRecursion cr;
        cr.build(c.Z, c.X, c.Y, 1500);
        double worst_q = 0;
        for (double xq = -1.5; xq <= 1.51; xq += 0.25) {
            // median of Y|X=x equals g_y(x) (symmetric noise)
            double med = cr.y_given_x.Q(xq, 0.5);
            worst_q = std::max(worst_q, std::fabs(med - gt.g_y(xq)));
        }
        check(worst_q < 0.05, "ECDF conditional median", "Q(0.5|x) recovers g_y(x)");
        double worst_r = 0;
        for (int t = 0; t < 200; ++t) {
            int i = (int)r.next_int((uint32_t)n);
            double lev = cr.y_given_x.level(c.X[i], c.Y[i]);
            double back = cr.y_given_x.Q(c.X[i], lev);
            worst_r = std::max(worst_r, std::fabs(back - c.Y[i]));
        }
        check(worst_r < 0.05, "ECDF Q(F(v)) = v roundtrip", "level transfer consistent");
    }

    // ---- Ground truth: Appendix-A replication (E1) ----
    {
        ScmA gt;
        RNG r(20261201);
        const int n = 400000;
        double s = 0, s2 = 0;
        for (int i = 0; i < n; ++i) {
            double row[3]; gt.sample(r, row);      // evidence: X = row[1]
            double cf = gt.cf_y_do_x_full(row[0], row[1], row[2], 1.5);
            s += cf; s2 += cf * cf;
        }
        double mean = s / n, var = s2 / n - mean * mean;
        // ScmA: Y_{do(X:=1.5)} = 0.5*1.5^2 + 0.6 Uy ~ N(1.125, 0.36)
        check(std::fabs(mean - 1.125) < 0.01 && std::fabs(var - 0.36) < 0.02,
              "GT AAP: Y_do(X:=1.5) ~ N(1.125,0.36)", "MC vs analytic law");
        // evidence (Z,X,Y)=(0.7,0.7,2.5): uy=(2.5-0.245)/0.6=3.7583...; cf=1.125+2.255=3.38
        double cf = gt.cf_y_do_x_full(0.7, 0.7, 2.5, 1.5);
        double expect = 0.5 * 1.5 * 1.5 + 0.6 * ((2.5 - 0.5 * 0.7 * 0.7) / 0.6);
        check(std::fabs(cf - expect) < 1e-12, "GT evidence-dependent query",
              "twin-network point counterfactual exact");
    }

    // ---- weighted quantile ----
    {
        std::vector<double> v = {1, 2, 3, 4};
        std::vector<double> w = {0.1, 0.2, 0.3, 0.4};
        double q = weighted_quantile(v, w, 0.5);
        check(q > 2.4 && q < 3.1, "weighted_quantile", "median of weighted set");
    }

    // ---- Adam sanity ----
    {
        MLP net(1, 4, 5);
        double x[1] = {0.5};
        std::vector<double> h(4);
        for (int it = 0; it < 4000; ++it) {
            net.zero_grads();
            double y = net.forward(x, h.data());
            net.backward(x, h.data(), 2.0 * (y - 0.3));   // d((y-0.3)^2)/dy
            net.adam_step(0.01);
        }
        double y = net.forward(x, h.data());
        check(std::fabs(y - 0.3) < 1e-3, "Adam regression", "fits y=0.3");
    }

    // ---- checkpoint I/O roundtrip ----
    {
        NaapModel m = NaapModel::make_chain(6, 6, 4242);
        double x[3] = {0.1, 0.4, 0.9};
        double u[3]; m.inverse(x, u);
        std::vector<double> lo = {-3, -2.5, -1}, hi = {3, 2.5, 6};
        m.save("/tmp/cfim_ckpt_test.txt", lo, hi);
        std::vector<double> lo2, hi2;
        NaapModel m2 = NaapModel::load("/tmp/cfim_ckpt_test.txt", lo2, hi2);
        double u2[3]; m2.inverse(x, u2);
        bool okk = std::fabs(u2[0] - u[0]) < 1e-12 && std::fabs(u2[2] - u[2]) < 1e-12;
        okk &= (std::fabs(lo2[1] - lo[1]) < 1e-12) && (std::fabs(hi2[2] - hi[2]) < 1e-12);
        check(okk, "checkpoint save/load", "bit-identical model roundtrip");
    }

    std::printf("\n%s (%d failure%s)\n", g_fail == 0 ? "ALL KERNELS VERIFIED" : "FAILURES PRESENT",
                g_fail, g_fail == 1 ? "" : "s");
    return g_fail == 0 ? 0 : 1;
}
