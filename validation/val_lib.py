"""
val_lib.py — Shared machinery for the CFIM-SPEC v1.0 line-by-line mathematical audit.

Everything here is deliberately implemented from first principles (no black boxes)
so that the audit's numbers are independently verifiable.
"""
import numpy as np
from scipy import stats

rng_global = np.random.default_rng(20261201)

# ----------------------------------------------------------------------------
# Metrics
# ----------------------------------------------------------------------------

def w1_exact_1d(x, y):
    """Exact Wasserstein-1 between two empirical 1D samples (equal size not required):
    W1 = integral |F_x - F_y| d(level-set); for equal-weight samples via sorting."""
    xs = np.sort(np.asarray(x, dtype=float))
    ys = np.sort(np.asarray(y, dtype=float))
    # Merge quantile approach: evaluate both ECDFs on the union of points.
    allv = np.concatenate([xs, ys])
    allv.sort()
    Fx = np.searchsorted(xs, allv, side="right") / len(xs)
    Fy = np.searchsorted(ys, allv, side="right") / len(ys)
    # integrate |Fx-Fy| over dyadic intervals
    dt = np.diff(allv)
    return float(np.sum(np.abs(Fx[:-1] - Fy[:-1]) * dt))


def w1_weighted_cdf(vals, wa, vals2, wb, ngrid=20001, lo=None, hi=None):
    """W1 between two discrete weighted distributions (arbitrary weights) in 1D."""
    lo = min(vals.min(), vals2.min()) if lo is None else lo
    hi = max(vals.max(), vals2.max()) if hi is None else hi
    g = np.linspace(lo, hi, ngrid)
    ca = np.cumsum(np.histogram(vals, bins=g, weights=wa)[0])
    cb = np.cumsum(np.histogram(vals2, bins=g, weights=wb)[0])
    ca = ca / max(ca[-1], 1e-300)
    cb = cb / max(cb[-1], 1e-300)
    dg = np.diff(g)
    return float(np.sum(np.abs(ca[:-1] - cb[:-1]) * dg))


def rbf_kernel(x, y, bw):
    x = np.asarray(x, dtype=float).ravel()
    y = np.asarray(y, dtype=float).ravel()
    return np.exp(-0.5 * ((x[:, None] - y[None, :]) ** 2) / bw ** 2)


def mmd2_unbiased(x, y, bw):
    """Unbiased MMD^2 estimator, 1D data, RBF kernel."""
    Kxx = rbf_kernel(x, x, bw)
    Kyy = rbf_kernel(y, y, bw)
    Kxy = rbf_kernel(x, y, bw)
    n, m = len(x), len(y)
    t1 = (Kxx.sum() - np.trace(Kxx)) / (n * (n - 1))
    t2 = (Kyy.sum() - np.trace(Kyy)) / (m * (m - 1))
    return float(t1 + t2 - 2.0 * Kxy.mean())


def median_bw(x):
    x = np.asarray(x, dtype=float)
    d = np.abs(x[:, None] - x[None, :])
    d = d[d > 0]
    return float(np.median(d)) if d.size else 1.0


def hsic_1d(x, y, n_perm=0, rng=None):
    """HSIC (RBF, median heuristic) between two 1D samples."""
    rng = rng or rng_global
    x = np.asarray(x, dtype=float).ravel()
    y = np.asarray(y, dtype=float).ravel()
    K = rbf_kernel(x, x, median_bw(x))
    L = rbf_kernel(y, y, median_bw(y))
    n = len(x)
    H = np.eye(n) - 1.0 / n
    KH = K @ H
    LH = L @ H
    stat = float(np.sum(KH * LH.T) / (n * n))
    return stat


def sinkhorn_w1_entropic(a_vals, b_vals, eps, iters=300):
    """Entropic-regularized OT cost with cost |x-y| between two equal-weight
    empirical 1D samples. Returns the *entropic transport cost* (biased high
    relative to true W1) and the debiased Sinkhorn divergence."""
    a = np.sort(np.asarray(a_vals, dtype=float))
    b = np.sort(np.asarray(b_vals, dtype=float))
    n, m = len(a), len(b)
    wa = np.full(n, 1.0 / n)
    wb = np.full(m, 1.0 / m)
    C = np.abs(a[:, None] - b[None, :])
    Kk = np.exp(-C / eps)
    u = np.ones(n)
    v = np.ones(m)
    for _ in range(iters):
        u = wa / (Kk @ v)
        v = wb / (Kk.T @ u)
    P = (u[:, None]) * Kk * v[None, :]
    cost = float((P * C).sum())

    def self_cost(vals):
        w = np.full(len(vals), 1.0 / len(vals))
        Cs = np.abs(vals[:, None] - vals[None, :])
        Ks = np.exp(-Cs / eps)
        us = np.ones(len(vals))
        vs = np.ones(len(vals))
        for _ in range(iters):
            us = w / (Ks @ vs)
            vs = w / (Ks.T @ us)
        Ps = (us[:, None]) * Ks * vs[None, :]
        return float((Ps * Cs).sum())

    debiased = cost - 0.5 * self_cost(a) - 0.5 * self_cost(b)
    return cost, debiased


# ----------------------------------------------------------------------------
# Half-normal helpers (used by the identifiability witness constructions)
# ----------------------------------------------------------------------------

def q_halfnorm(p):
    """Quantile of |Z|, Z~N(0,1): F(x)=2Phi(x)-1  =>  Q(p)=Phi^{-1}((p+1)/2)."""
    return stats.norm.ppf((np.asarray(p, dtype=float) + 1.0) / 2.0)


# ----------------------------------------------------------------------------
# Reporting
# ----------------------------------------------------------------------------

class Report:
    def __init__(self, path):
        self.lines = []
        self.path = path

    def add(self, s=""):
        self.lines.append(s)
        print(s)

    def kv(self, k, v):
        self.add(f"- **{k}**: {v}")

    def save(self):
        with open(self.path, "w") as f:
            f.write("\n".join(self.lines) + "\n")


def norm_pdf(x):
    return np.exp(-0.5 * x ** 2) / np.sqrt(2 * np.pi)
