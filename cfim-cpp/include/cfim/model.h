// cfim/model.h — the NAAP model over a fixed chain DAG  Z -> X -> Y  (general parent lists).
//
// Mechanism class TRANSPORT (SPECS §5.1′ C2′):    v_i = g_i(pa_i) + s_i(pa_i) * u_i
//   * s_i = SMIN + softplus(raw)  > 0  ⇒ strictly monotone in u_i with orientation
//     independent of parents — the Thm 7.1′ identification regime HOLDS BY CONSTRUCTION
//     (T-2′ verifies numerically).
//   * analytic inversion u_i = (v_i - g_i)/s_i  ⇒ the full-evidence posterior is exact
//     (C1a), |det J| = Π s_i exactly (IF-1, T-2′), and the Phase-I likelihood is exact
//     change-of-variables (§6.1′) — no ELBO, no sampling.
#pragma once
#include "cfim/mlp.h"
#include "cfim/rng.h"
#include <vector>
#include <string>
#include <cmath>
#include <cstdio>

namespace cfim {

inline constexpr double kPI_M = 3.14159265358979323846;

inline double softplus(double r) {
    return (r > 20.0) ? r : std::log1p(std::exp(-std::fabs(r))) + std::max(r, 0.0);
}
inline double sigmoid(double r) { return 1.0 / (1.0 + std::exp(-r)); }

struct Mechanism {
    std::vector<int> parents;
    bool is_root = false;
    MLP gnet, snet;                       // non-root
    double root_c = 0.0, root_sraw = 0.0; // root: v = c + s*u
    // root scalar optimizer state
    double d_c = 0, d_sraw = 0, m_c = 0, v_c = 0, m_s = 0, v_s = 0;
    double adam_root_t = 0;
    // caches (single-threaded engine)
    mutable std::vector<double> hg, hs;
    mutable double last_s = 1.0, last_raw = 0.0;

    static constexpr double SMIN = 0.05;  // ∂f/∂u ≥ SMIN  (T-2′: c > 0)

    void init(const std::vector<int>& pa, int hid_g, int hid_s, uint64_t seed) {
        parents = pa;
        is_root = pa.empty();
        if (!is_root) {
            gnet.init(static_cast<int>(pa.size()) * FEAT, hid_g, seed + 1);
            snet.init(static_cast<int>(pa.size()) * FEAT, hid_s, seed * 2654435761ULL + 7);
            snet.b2[0] = 0.4615;           // softplus(0.4615)=0.95 → s ≈ 1.0 at init
            hg.assign(hid_g, 0.0);
            hs.assign(hid_s, 0.0);
        } else {
            root_c = 0.0;
            root_sraw = 0.4615;
        }
    }

    // generic feature expansion of parents: [p_1..p_k, p_1^2..p_k^2]  (polynomial basis;
    // keeps extrapolation well-behaved; monotonicity in u is unaffected — class TRANSPORT)
    static constexpr int FEAT = 2;
    void feats(const double* pa, double* fe) const {
        int k = (int)parents.size();
        for (int i = 0; i < k; ++i) { fe[i] = pa[i]; fe[k + i] = pa[i] * pa[i]; }
    }
    double g(const double* pa) const {
        if (is_root) return root_c;
        double fe[8];
        feats(pa, fe);
        return gnet.forward(fe, hg.data());
    }
    double s(const double* pa) const {
        if (is_root) { last_s = SMIN + softplus(root_sraw); last_raw = root_sraw; return last_s; }
        double fe[8];
        feats(pa, fe);
        double raw = snet.forward(fe, hs.data());
        last_raw = raw;
        last_s = SMIN + softplus(raw);
        return last_s;
    }
    double f(const double* pa, double u) const { return g(pa) + s(pa) * u; }
    double u_from(double v, const double* pa) const {
        double sv = s(pa);
        return (v - g(pa)) / sv;
    }
    // single-parent convenience (feature expansion handled internally)
    double g1(double p) const { double pa[1] = {p}; return g(pa); }
    double s1(double p) const { double pa[1] = {p}; return s(pa); }
    double f1(double p, double u) const { double pa[1] = {p}; return f(pa, u); }
    double u_from1(double v, double p) const { double pa[1] = {p}; return u_from(v, pa); }

    // ---- Phase-I NLL backward: NLL_i = u^2/2 + log s (+const), u = (v-g)/s
    //      dNLL/dg = -u/s ;  dNLL/ds = (1-u^2)/s ;  ds/draw = sigmoid(raw)
    //      (caches last_s/last_raw must come from the same (pa) evaluation that produced u)
    void nll_backward(const double* pa, double u) {
        if (is_root) {
            (void)pa;
            d_c += -u / last_s;
            d_sraw += (1.0 - u * u) / last_s * sigmoid(root_sraw);
        } else {
            double fe[8];
            feats(pa, fe);
            gnet.backward(fe, hg.data(), -u / last_s);
            double ds = (1.0 - u * u) / last_s;
            snet.backward(fe, hs.data(), ds * sigmoid(last_raw));
        }
    }

    // ---- Phase-II particle backward: particle y = g + s*u (u given, fixed draw)
    //      dL/dg_out = dL/dy ;  dL/ds_out = dL/dy * u
    void particle_backward(const double* pa, double u, double dL_dy) {
        if (is_root) {
            (void)pa;
            d_c += dL_dy;
            d_sraw += dL_dy * u * sigmoid(root_sraw);
        } else {
            double fe[8];
            feats(pa, fe);
            gnet.backward(fe, hg.data(), dL_dy);
            snet.backward(fe, hs.data(), dL_dy * u * sigmoid(last_raw));
        }
    }

    void zero_grads() {
        d_c = d_sraw = 0.0;
        if (!is_root) { gnet.zero_grads(); snet.zero_grads(); }
    }

    void adam_step(double lr) {
        ++adam_root_t;
        auto step = [&](double& p, double& g, double& m, double& v) {
            if (g == 0.0) return;
            m = 0.9 * m + 0.1 * g;
            v = 0.999 * v + 0.001 * g * g;
            double mh = m / (1.0 - std::pow(0.9, adam_root_t));
            double vh = v / (1.0 - std::pow(0.999, adam_root_t));
            p -= lr * mh / (std::sqrt(vh) + 1e-8);
            g = 0.0;
        };
        step(root_c, d_c, m_c, v_c);
        step(root_sraw, d_sraw, m_s, v_s);
        if (!is_root) { gnet.adam_step(lr); snet.adam_step(lr); }
    }

    void save(std::string& out) const {
        char buf[64];
        std::snprintf(buf, sizeof buf, "node parents %zu root %d ", parents.size(), is_root ? 1 : 0);
        out += buf;
        for (int p : parents) { std::snprintf(buf, sizeof buf, "%d ", p); out += buf; }
        if (is_root) {
            std::snprintf(buf, sizeof buf, "sc %.17g sraw %.17g ", root_c, root_sraw);
            out += buf;
        } else {
            out += "gnet ";
            std::string s; gnet.save(s); out += s;
            out += "snet ";
            s.clear(); snet.save(s); out += s;
        }
        out += "\n";
    }
};

struct NaapModel {
    int nvars = 0;
    std::vector<Mechanism> mech;          // mech[i]: mechanism of variable i (topological order)
    double loaded_cert = 0.0;             // measured full-mode error bound (from the gates)

    static NaapModel make_chain(int hid_g, int hid_s, uint64_t seed) {
        NaapModel m;
        m.nvars = 3;
        m.mech.resize(3);
        m.mech[0].init({}, hid_g, hid_s, seed + 101);
        m.mech[1].init({0}, hid_g, hid_s, seed + 102);
        m.mech[2].init({1}, hid_g, hid_s, seed + 103);
        return m;
    }

    void gather_pa(int i, const double* state, double* pa_buf) const {
        for (size_t p = 0; p < mech[i].parents.size(); ++p)
            pa_buf[p] = state[mech[i].parents[p]];
    }

    // forward with interventions: ivar[i] = NaN → no intervention; else state[i] = ivar[i]
    void forward(const double* u, const double* ivar, double* out) const {
        double pa[2];
        for (int i = 0; i < nvars; ++i) {
            if (!std::isnan(ivar[i])) { out[i] = ivar[i]; continue; }   // (A3) cut
            gather_pa(i, out, pa);
            out[i] = mech[i].f(pa, u[i]);
        }
    }

    // exact abduction (full evidence) — triangular solve in topological order
    void inverse(const double* x, double* u) const {
        double pa[2];
        for (int i = 0; i < nvars; ++i) {
            gather_pa(i, x, pa);           // factual parent values
            u[i] = mech[i].u_from(x[i], pa);
        }
    }

    // log |det J| of the u→v map at factual x (triangular ⇒ product of s_i)
    double log_det_jac(const double* x) const {
        double pa[2], acc = 0.0;
        for (int i = 0; i < nvars; ++i) {
            gather_pa(i, x, pa);
            acc += std::log(mech[i].s(pa));
        }
        return acc;
    }
    double det_jac(const double* x) const { return std::exp(log_det_jac(x)); }

    // exact change-of-variables NLL of one observation + (optional) gradients
    double nll(const double* x, bool do_backward) {
        double pa[2], acc = 0.0, u[3];
        for (int i = 0; i < nvars; ++i) {
            gather_pa(i, x, pa);
            double sv = mech[i].s(pa);
            double gv = mech[i].g(pa);
            u[i] = (x[i] - gv) / sv;
            acc += 0.5 * u[i] * u[i] + 0.5 * std::log(2.0 * kPI_M) + std::log(sv);
            if (do_backward) mech[i].nll_backward(pa, u[i]);
        }
        return acc;
    }

    void zero_grads() { for (auto& m : mech) m.zero_grads(); }
    void adam_step(double lr) { for (auto& m : mech) m.adam_step(lr); }

    // checkpoint I/O (text)
    void save(const std::string& path, const std::vector<double>& support_lo,
              const std::vector<double>& support_hi, double cert = 0.0) const {
        FILE* f = std::fopen(path.c_str(), "w");
        if (!f) return;
        std::fprintf(f, "CFIMCKPT1\nnvars %d\n", nvars);
        for (int i = 0; i < nvars; ++i) {
            std::string s;
            mech[i].save(s);
            std::fprintf(f, "%s", s.c_str());
        }
        for (double v : support_lo) std::fprintf(f, "%.17g ", v);
        std::fprintf(f, "\n");
        for (double v : support_hi) std::fprintf(f, "%.17g ", v);
        std::fprintf(f, "\n");
        std::fprintf(f, "cert %.17g\n", cert);
        std::fclose(f);
    }
    static NaapModel load(const std::string& path, std::vector<double>& support_lo,
                          std::vector<double>& support_hi) {
        FILE* f = std::fopen(path.c_str(), "r");
        NaapModel m;
        if (!f) return m;
        std::fscanf(f, "CFIMCKPT1 nvars %d", &m.nvars);
        m.mech.resize(m.nvars);
        for (int i = 0; i < m.nvars; ++i) {
            size_t npa; int is_root;
            std::fscanf(f, " node parents %zu root %d", &npa, &is_root);
            std::vector<int> pa(npa);
            for (auto& p : pa) std::fscanf(f, "%d", &p);
            m.mech[i].parents = pa;
            m.mech[i].is_root = is_root != 0;
            if (m.mech[i].is_root) {
                std::fscanf(f, " sc %lf sraw %lf", &m.mech[i].root_c, &m.mech[i].root_sraw);
            } else {
                char tag[8];
                std::fscanf(f, " %7s", tag);
                std::string blob;
                // read rest of the line
                int c;
                while ((c = std::fgetc(f)) != EOF && c != '\n') blob.push_back(static_cast<char>(c));
                size_t pos = 0;
                m.mech[i].gnet.load(blob, pos);
                // skip the "snet " tag at start of remainder? — we wrote gnet and snet on the
                // SAME line separated by "snet " text; reconstruct:
                // blob currently holds " <gnet numbers> snet <snet numbers>"
                size_t snet_tag = blob.find("snet", 1);
                std::string gpart = blob.substr(1, snet_tag - 1);
                std::string spart = blob.substr(snet_tag + 5);
                size_t p1 = 0, p2 = 0;
                m.mech[i].gnet.load(gpart, p1);
                m.mech[i].snet.load(spart, p2);
                int hid = m.mech[i].gnet.hid;
                m.mech[i].hg.assign(hid, 0.0);
                m.mech[i].hs.assign(hid, 0.0);
            }
        }
        support_lo.assign(m.nvars, 0.0);
        support_hi.assign(m.nvars, 0.0);
        for (auto& v : support_lo) std::fscanf(f, "%lf", &v);
        for (auto& v : support_hi) std::fscanf(f, "%lf", &v);
        double cert = 0.0;
        std::fscanf(f, " cert %lf", &cert);
        m.loaded_cert = cert;
        std::fclose(f);
        return m;
    }
};

} // namespace cfim
