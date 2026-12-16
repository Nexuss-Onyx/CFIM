// cfim/mlp.h — tiny MLP (1 hidden layer, tanh) with analytic gradients and Adam.
// Purpose: the mechanism networks g(pa) and s(pa) of the NAAP TRANSPORT class (SPECS §5.1′ C2′).
// Gradients are verified against central finite differences by cfim_selftest (M0 gate).
#pragma once
#include "cfim/rng.h"
#include <vector>
#include <cmath>
#include <string>
#include <cstdio>

namespace cfim {

struct MLP {
    int in = 0, hid = 0;
    // parameters: W1 (hid*in), b1 (hid), W2 (hid), b2 (1)   [out == 1]
    std::vector<double> W1, b1, W2, b2;
    // gradients (mirrors)
    std::vector<double> dW1, db1, dW2, db2;
    // Adam moments (mirrors)
    std::vector<double> mW1, vW1, mb1, vb1, mW2, vW2, mb2, vb2;
    int adam_t = 0;

    MLP() = default;
    MLP(int in_, int hid_, uint64_t seed) { init(in_, hid_, seed); }

    void init(int in_, int hid_, uint64_t seed) {
        in = in_; hid = hid_;
        RNG rng(seed);
        W1.resize(static_cast<size_t>(hid) * in);
        b1.assign(hid, 0.0);
        W2.assign(hid, 0.0);
        b2.assign(1, 0.0);
        double lim1 = std::sqrt(1.0 / std::max(1, in));
        for (auto& w : W1) w = (rng.uniform() * 2.0 - 1.0) * lim1;
        double lim2 = std::sqrt(1.0 / std::max(1, hid));
        for (auto& w : W2) w = (rng.uniform() * 2.0 - 1.0) * lim2;
        dW1.assign(W1.size(), 0.0); db1.assign(b1.size(), 0.0);
        dW2.assign(W2.size(), 0.0); db2.assign(b2.size(), 0.0);
        mW1 = dW1; vW1 = dW1; mb1 = db1; vb1 = db1;
        mW2 = dW2; vW2 = dW2; mb2 = db2; vb2 = db2;
    }

    int n_params() const { return static_cast<int>(W1.size() + b1.size() + W2.size() + b2.size()); }

    // forward; hcache (size hid) receives hidden activations for backward
    double forward(const double* x, double* hcache) const {
        for (int h = 0; h < hid; ++h) {
            double a = b1[h];
            const double* wrow = &W1[static_cast<size_t>(h) * in];
            for (int i = 0; i < in; ++i) a += wrow[i] * x[i];
            hcache[h] = std::tanh(a);
        }
        double y = b2[0];
        for (int h = 0; h < hid; ++h) y += W2[h] * hcache[h];
        return y;
    }
    // backward: accumulate dL/d(out) into parameter grads
    void backward(const double* x, const double* hcache, double dL_dout) {
        for (int h = 0; h < hid; ++h) dW2[h] += dL_dout * hcache[h];
        db2[0] += dL_dout;
        for (int h = 0; h < hid; ++h) {
            double dh = dL_dout * W2[h] * (1.0 - hcache[h] * hcache[h]); // tanh'
            double* wrow = &dW1[static_cast<size_t>(h) * in];
            for (int i = 0; i < in; ++i) wrow[i] += dh * x[i];
            db1[h] += dh;
        }
    }

    void zero_grads() {
        std::fill(dW1.begin(), dW1.end(), 0.0);
        std::fill(db1.begin(), db1.end(), 0.0);
        std::fill(dW2.begin(), dW2.end(), 0.0);
        std::fill(db2.begin(), db2.end(), 0.0);
    }

    void adam_step(double lr) {
        ++adam_t;
        double bc1 = 1.0 - std::pow(0.9, adam_t);
        double bc2 = 1.0 - std::pow(0.999, adam_t);
        auto upd = [&](std::vector<double>& p, std::vector<double>& m, std::vector<double>& v,
                       const std::vector<double>& g) {
            for (size_t i = 0; i < p.size(); ++i) {
                m[i] = 0.9 * m[i] + 0.1 * g[i];
                v[i] = 0.999 * v[i] + 0.001 * g[i] * g[i];
                p[i] -= lr * (m[i] / bc1) / (std::sqrt(v[i] / bc2) + 1e-8);
            }
        };
        upd(W1, mW1, vW1, dW1);
        upd(b1, mb1, vb1, db1);
        upd(W2, mW2, vW2, dW2);
        upd(b2, mb2, vb2, db2);
        zero_grads();
    }

    // serialization (text, space-separated)
    void save(std::string& out) const {
        char buf[32];
        auto app = [&](double p) { std::snprintf(buf, sizeof buf, "%.17g ", p); out += buf; };
        std::snprintf(buf, sizeof buf, "%d %d ", in, hid); out += buf;
        for (double p : W1) app(p);
        for (double p : b1) app(p);
        for (double p : W2) app(p);
        for (double p : b2) app(p);
    }
    void load(const std::string& in, size_t& pos) {
        auto rd = [&]() {
            double v = std::atof(&in[pos]);
            while (pos < in.size() && in[pos] != ' ') ++pos;
            if (pos < in.size()) ++pos;
            return v;
        };
        this->in = static_cast<int>(rd());
        hid = static_cast<int>(rd());
        auto rdn = [&](std::vector<double>& v, size_t n) {
            v.clear(); v.reserve(n);
            for (size_t i = 0; i < n; ++i) v.push_back(rd());
        };
        rdn(W1, static_cast<size_t>(hid) * this->in);
        rdn(b1, hid);
        rdn(W2, hid);
        rdn(b2, 1);
        dW1.assign(W1.size(), 0.0); db1.assign(b1.size(), 0.0);
        dW2.assign(W2.size(), 0.0); db2.assign(b2.size(), 0.0);
        mW1 = dW1; vW1 = dW1; mb1 = db1; vb1 = db1;
        mW2 = dW2; vW2 = dW2; mb2 = db2; vb2 = db2;
    }
};

} // namespace cfim
