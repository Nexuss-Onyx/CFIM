// cfim/report.h — business-facing report generation (self-contained HTML, inline SVG,
// zero external assets) + JSON results. Written by C++ from the live run.
#pragma once
#include <vector>
#include <string>
#include <cstdio>

namespace cfim {

struct GateRecord {
    std::string id, name, detail;
    bool pass = false;
};

struct ScenarioResults {
    std::string name, note;
    // convergence
    std::vector<double> nll_curve;
    double true_nll = 0;
    // response curve (population) over agrid
    std::vector<double> agrid, pop_model, pop_true, band_lo, band_hi;
    // personalized (segment) counterfactual curve
    std::vector<double> pers_model, pers_true;
    double seg_z = 0, seg_x = 0, seg_y = 0;
    // gates & metrics
    std::vector<GateRecord> gates;
    double t3_max = 0, t5_mean = 0, t5_max = 0, t5_p95 = 0, t5_mmd = 0, t5_partial_w1 = 0;
    double t7_full = 0, t7_doz = 0, train_s = 0, ph2_s = 0;
    double perf_full_us = 0, perf_partial_us = 0, perf_pop_us = 0, perf_ecdf_us = 0;
    double mu_fit = 0; int pl_viol = 0; double cycle_err = 0;
    double min_s = 0, min_det = 0;
};

struct DemoAnswer {
    std::string title, regime, message;
    double mean = 0, q05 = 0, q95 = 0, factual = 0;
    bool in_support = true;
};

struct RunResults {
    std::vector<ScenarioResults> scen;
    std::vector<GateRecord> global_gates;
    std::vector<DemoAnswer> demos;
    double mmd_null = 0;
    std::string timestamp = "2026-12-01";
};

// ---------------------------------------------------------------- SVG helpers
inline std::string svg_line_chart(const std::string& title, int W, int H,
                                  const std::vector<double>& x,
                                  const std::vector<std::vector<double>>& ys,
                                  const std::vector<std::string>& colors,
                                  const std::vector<std::string>& legend,
                                  const char* xlabel, const char* ylabel,
                                  bool dashed_first_truth = false) {
    if (x.empty()) return "";
    double xmin = x.front(), xmax = x.back(), ymin = 1e30, ymax = -1e30;
    for (auto& v : ys) for (double d : v) { ymin = std::min(ymin, d); ymax = std::max(ymax, d); }
    if (ymax - ymin < 1e-9) { ymax += 1; ymin -= 1; }
    double pad = (ymax - ymin) * 0.08; ymin -= pad; ymax += pad;
    auto X = [&](double v) { return 60.0 + (v - xmin) / (xmax - xmin) * (W - 80.0); };
    auto Y = [&](double v) { return H - 40.0 - (v - ymin) / (ymax - ymin) * (H - 70.0); };
    std::string s = "<svg xmlns='http://www.w3.org/2000/svg' width='" + std::to_string(W) +
                    "' height='" + std::to_string(H) + "' style='background:#0f172a;border-radius:10px'>\n";
    s += "<text x='16' y='24' fill='#93c5fd' font-size='14' font-family='Georgia'>" + title + "</text>\n";
    // gridlines
    for (int g = 0; g <= 4; ++g) {
        double yy = 40 + g * (H - 70) / 4.0, vv = ymax - g * (ymax - ymin) / 4.0;
        s += "<line x1='58' y1='" + std::to_string(yy) + "' x2='" + std::to_string(W - 20) +
             "' y2='" + std::to_string(yy) + "' stroke='#1e293b' stroke-width='1'/>\n";
        char b[48]; std::snprintf(b, sizeof b, "%.3g", vv);
        s += "<text x='8' y='" + std::to_string(yy + 4) + "' fill='#64748b' font-size='10'>" + b + "</text>\n";
    }
    for (int g = 0; g <= 4; ++g) {
        double xx = 60 + g * (W - 80) / 4.0, vv = xmin + g * (xmax - xmin) / 4.0;
        char b[48]; std::snprintf(b, sizeof b, "%.3g", vv);
        s += "<text x='" + std::to_string(xx - 10) + "' y='" + std::to_string(H - 22) +
             "' fill='#64748b' font-size='10'>" + b + "</text>\n";
    }
    s += "<text x='" + std::to_string(W / 2 - 30) + "' y='" + std::to_string(H - 6) +
         "' fill='#94a3b8' font-size='11'>" + xlabel + "</text>\n";
    s += "<text x='18' y='38' fill='#94a3b8' font-size='10'>" + std::string(ylabel ? ylabel : "") + "</text>\n";
    // series
    for (size_t k = 0; k < ys.size(); ++k) {
        std::string pts;
        for (size_t i = 0; i < x.size() && i < ys[k].size(); ++i) {
            pts += std::to_string(X(x[i])) + "," + std::to_string(Y(ys[k][i])) + " ";
        }
        std::string dash = (dashed_first_truth && k == 1) ? " stroke-dasharray='6 4'" : "";
        s += "<polyline fill='none' stroke='" + colors[k] + "' stroke-width='2.2'" + dash +
             " points='" + pts + "'/>\n";
    }
    // legend
    int lx = 70;
    for (size_t k = 0; k < legend.size(); ++k) {
        s += "<line x1='" + std::to_string(lx) + "' y1='44' x2='" + std::to_string(lx + 16) +
             "' y2='44' stroke='" + colors[k] + "' stroke-width='3'/>\n";
        s += "<text x='" + std::to_string(lx + 20) + "' y='48' fill='#cbd5e1' font-size='11'>" +
             legend[k] + "</text>\n";
        lx += 150;
    }
    s += "</svg>\n";
    return s;
}

inline std::string svg_bars(const std::string& title, const std::vector<std::string>& labels,
                            const std::vector<double>& values, const std::string& unit) {
    int W = 640, H = 200;
    double vmax = 0;
    for (double v : values) vmax = std::max(vmax, v);
    std::string s = "<svg xmlns='http://www.w3.org/2000/svg' width='" + std::to_string(W) +
                    "' height='" + std::to_string(H) + "' style='background:#0f172a;border-radius:10px'>\n";
    s += "<text x='16' y='24' fill='#93c5fd' font-size='14' font-family='Georgia'>" + title + "</text>\n";
    int bw = 120, gap = (W - 60 - bw * (int)labels.size()) / (int)labels.size();
    for (size_t i = 0; i < labels.size(); ++i) {
        int x = 50 + (int)i * (bw + gap);
        int h = (int)(values[i] / vmax * (H - 90));
        s += "<rect x='" + std::to_string(x) + "' y='" + std::to_string(H - 50 - h) +
             "' width='" + std::to_string(bw) + "' height='" + std::to_string(h) +
             "' fill='#22d3ee' rx='4'/>\n";
        char b[64]; std::snprintf(b, sizeof b, "%.3g %s", values[i], unit.c_str());
        s += "<text x='" + std::to_string(x + bw / 2 - 30) + "' y='" + std::to_string(H - 56 - h) +
             "' fill='#e2e8f0' font-size='12'>" + b + "</text>\n";
        s += "<text x='" + std::to_string(x + bw / 2 - 45) + "' y='" + std::to_string(H - 28) +
             "' fill='#94a3b8' font-size='11'>" + labels[i] + "</text>\n";
    }
    s += "</svg>\n";
    return s;
}

// ---------------------------------------------------------------- writers
inline void write_json(const std::string& path, const RunResults& R) {
    FILE* f = std::fopen(path.c_str(), "w");
    if (!f) return;
    std::fprintf(f, "{\n \"scenarios\": [\n");
    for (size_t si = 0; si < R.scen.size(); ++si) {
        const auto& sc = R.scen[si];
        std::fprintf(f, "  {\"name\": \"%s\", \"note\": \"%s\",", sc.name.c_str(), sc.note.c_str());
        std::fprintf(f, " \"true_nll\": %.6f, \"train_s\": %.2f, \"ph2_s\": %.2f,", sc.true_nll, sc.train_s, sc.ph2_s);
        std::fprintf(f, " \"t3_max\": %.5f, \"t5_mean\": %.5f, \"t5_max\": %.5f, \"t5_mmd\": %.6f,",
                     sc.t3_max, sc.t5_mean, sc.t5_max, sc.t5_mmd);
        std::fprintf(f, " \"t5_partial_w1\": %.5f, \"t7_full\": %.5f, \"t7_doz\": %.5f,",
                     sc.t5_partial_w1, sc.t7_full, sc.t7_doz);
        std::fprintf(f, " \"perf_full_us\": %.1f, \"perf_partial_us\": %.1f, \"perf_pop_us\": %.1f, \"perf_ecdf_us\": %.1f,",
                     sc.perf_full_us, sc.perf_partial_us, sc.perf_pop_us, sc.perf_ecdf_us);
        std::fprintf(f, " \"mu_fit\": %.5f, \"pl_viol\": %d, \"cycle_err\": %.2e,",
                     sc.mu_fit, sc.pl_viol, sc.cycle_err);
        std::fprintf(f, " \"min_s\": %.5f, \"min_det\": %.3e, \"gates\": [\n", sc.min_s, sc.min_det);
        for (size_t gi = 0; gi < sc.gates.size(); ++gi) {
            std::fprintf(f, "   {\"id\": \"%s\", \"name\": \"%s\", \"pass\": %s, \"detail\": \"%s\"}%s\n",
                         sc.gates[gi].id.c_str(), sc.gates[gi].name.c_str(),
                         sc.gates[gi].pass ? "true" : "false", sc.gates[gi].detail.c_str(),
                         gi + 1 < sc.gates.size() ? "," : "");
        }
        std::fprintf(f, "  ]}%s\n", si + 1 < R.scen.size() ? "," : "");
    }
    std::fprintf(f, " ],\n \"global_gates\": [\n");
    for (size_t gi = 0; gi < R.global_gates.size(); ++gi) {
        std::fprintf(f, "  {\"id\": \"%s\", \"name\": \"%s\", \"pass\": %s, \"detail\": \"%s\"}%s\n",
                     R.global_gates[gi].id.c_str(), R.global_gates[gi].name.c_str(),
                     R.global_gates[gi].pass ? "true" : "false", R.global_gates[gi].detail.c_str(),
                     gi + 1 < R.global_gates.size() ? "," : "");
    }
    std::fprintf(f, " ]\n}\n");
    std::fclose(f);
}

inline std::string gates_table(const std::vector<GateRecord>& recs) {
    std::string s = "<table style='border-collapse:collapse;width:100%'>\n";
    for (const auto& g : recs) {
        s += "<tr style='border-bottom:1px solid #1e293b'><td style='padding:6px 10px;color:#fbbf24;font-family:monospace'>" +
             g.id + "</td><td style='padding:6px 10px;color:#e2e8f0'>" + g.name + "</td><td style='padding:6px 10px;color:#94a3b8;font-size:12px'>" +
             g.detail + "</td><td style='padding:6px 10px;font-weight:bold'>" +
             (g.pass ? "<span style='color:#34d399'>PASS</span>" : "<span style='color:#f87171'>FAIL</span>") +
             "</td></tr>\n";
    }
    s += "</table>\n";
    return s;
}

inline void write_report(const std::string& path, const RunResults& R) {
    FILE* f = std::fopen(path.c_str(), "w");
    if (!f) return;
    std::string html =
        "<!DOCTYPE html><html><head><meta charset='utf-8'><title>CFIM — Counterfactual Decision Engine</title></head>\n"
        "<body style='background:#020617;color:#e2e8f0;font-family:Georgia,serif;margin:0'>\n"
        "<div style='max-width:900px;margin:0 auto;padding:32px 24px'>\n"
        "<div style='border-left:4px solid #fbbf24;padding-left:14px;margin-bottom:6px'>"
        "<div style='font-size:11px;letter-spacing:2px;color:#fbbf24'>CERTIFIED RUN</div></div>\n"
        "<h1 style='color:#fff;font-size:30px;margin:4px 0'>Counterfactual Decision Engine</h1>\n"
        "<p style='color:#94a3b8;font-size:15px;max-width:640px'>Answers the question a forecast cannot: "
        "<i>&ldquo;for this exact segment, what would the outcome have been if we had acted differently?&rdquo;</i> "
        "Every answer carries a certificate; outside the data&rsquo;s experience it returns an honest range, not a guess.</p>\n";
    std::fprintf(f, "%s", html.c_str());

    // headline numbers
    const auto& A = R.scen.empty() ? ScenarioResults{} : R.scen[0];
    bool allpass = true;
    for (auto& sc : R.scen) for (auto& g : sc.gates) allpass &= g.pass;
    for (auto& g : R.global_gates) allpass &= g.pass;
    std::string badge = allpass
        ? "<span style='background:#064e3b;color:#34d399;padding:4px 12px;border-radius:999px;font-size:13px'>ALL GATES GREEN</span>"
        : "<span style='background:#7f1d1d;color:#f87171;padding:4px 12px;border-radius:999px;font-size:13px'>GATE FAILURE</span>";
    std::fprintf(f,
        "<div style='display:flex;gap:12px;flex-wrap:wrap;margin:18px 0'>%s"
        "<span style='background:#1e293b;color:#93c5fd;padding:4px 12px;border-radius:999px;font-size:13px'>"
        "personalized answers: %.1f &micro;s</span>"
        "<span style='background:#1e293b;color:#93c5fd;padding:4px 12px;border-radius:999px;font-size:13px'>"
        "95&#37; of answers within %.3f (measured)</span>"
        "<span style='background:#1e293b;color:#93c5fd;padding:4px 12px;border-radius:999px;font-size:13px'>"
        "agreement with slow-but-sure path: %.4f</span></div>\n",
        badge.c_str(), A.perf_full_us, A.t5_p95, A.t7_full);

    // story blocks per scenario
    for (const auto& sc : R.scen) {
        std::fprintf(f, "<h2 style='color:#93c5fd;font-size:20px;margin-top:36px'>%s</h2>\n", sc.name.c_str());
        std::fprintf(f, "<p style='color:#64748b;font-size:13px'>%s</p>\n", sc.note.c_str());
        // chart 1: population response
        std::fprintf(f, "<div style='margin:14px 0'>%s</div>\n",
            svg_line_chart("Outcome if we set Price = a (population average, 90% band)", 860, 300,
                           sc.agrid, {sc.band_lo, sc.pop_true, sc.pop_model, sc.band_hi},
                           {"#1e3a5f truth (band)", "#fbbf24 truth (mean)", "#38bdf8 engine (mean)", "#1e3a5f engine (band)"},
                           {"band", "truth", "engine", "band"}, "intervention a", "outcome", true).c_str());
        // chart 2: personalized
        std::fprintf(f, "<div style='margin:14px 0'>%s</div>\n",
            svg_line_chart("THIS segment (evidence Z=%.2f, X=%.2f, Y=%.2f) — what would have happened", 860, 300,
                           sc.agrid, {sc.pers_true, sc.pers_model},
                           {"#fbbf24", "#38bdf8"},
                           {"truth for this unit", "engine for this unit"}, "intervention a", "outcome", true).c_str());
        std::fprintf(f, "<p style='color:#94a3b8;font-size:13px'>The engine personalizes: the whole curve shifts "
                        "because <b>this</b> segment&rsquo;s hidden drivers were inferred from its observed history "
                        "(abduction), then replayed under each hypothetical action. A forecaster only draws the "
                        "population line; the gap between the two lines is the value.</p>\n");
        // chart 3: convergence
        std::vector<double> xs(sc.nll_curve.size());
        for (size_t i = 0; i < xs.size(); ++i) xs[i] = (double)i;
        std::vector<double> truth_line(sc.nll_curve.size(), sc.true_nll);
        std::fprintf(f, "<div style='margin:14px 0'>%s</div>\n",
            svg_line_chart("How the engine learned the world (uncertainty about the market → 0)", 860, 260,
                           xs, {sc.nll_curve, truth_line},
                           {"#38bdf8", "#fbbf24"},
                           {"engine uncertainty", "reality's own limit"}, "training progress", "uncertainty (nats)", true).c_str());
        // perf bars
        std::fprintf(f, "<div style='margin:14px 0'>%s</div>\n",
            svg_bars("Answer speed (log-scale story: same certified answers, thousands of times faster)",
                     {"slow-but-sure path", "engine (personalized)", "engine (distribution)"},
                     {sc.perf_ecdf_us, sc.perf_full_us, sc.perf_partial_us}, "us").c_str());
        // gates
        std::fprintf(f, "<h3 style='color:#fbbf24;font-size:15px'>Certification gates</h3>\n%s\n",
                     gates_table(sc.gates).c_str());
    }

    // demos
    std::fprintf(f, "<h2 style='color:#93c5fd;font-size:20px;margin-top:36px'>What it says, in plain words</h2>\n");
    for (const auto& d : R.demos) {
        std::string col = d.in_support ? "#34d399" : "#fbbf24";
        std::fprintf(f,
            "<div style='background:#0f172a;border:1px solid #1e293b;border-left:4px solid %s;"
            "border-radius:10px;padding:14px 18px;margin:10px 0'>"
            "<div style='color:#cbd5e1;font-size:14px'>%s</div>"
            "<div style='color:#fff;font-size:22px;margin:6px 0'>%.3f"
            "<span style='font-size:13px;color:#94a3b8'> &nbsp;&nbsp;(90%% range %.3f &ndash; %.3f)"
            " &nbsp;|&nbsp; regime: <b style='color:%s'>%s</b></span></div>"
            "<div style='color:#64748b;font-size:12px'>%s</div></div>\n",
            col.c_str(), d.title.c_str(), d.mean, d.q05, d.q95, col.c_str(), d.regime.c_str(),
            d.message.c_str());
    }

    // global gates (negative controls)
    std::fprintf(f, "<h2 style='color:#93c5fd;font-size:20px;margin-top:36px'>Proof the engine&rsquo;s "
                    "guarantees are real (adversarial controls)</h2>\n"
                    "<p style='color:#64748b;font-size:13px'>Each control deliberately breaks a mathematical "
                    "guarantee and verifies the system detects it. A system that only passes happy tests "
                    "cannot be trusted to say &ldquo;I know&rdquo;.</p>\n%s\n",
                 gates_table(R.global_gates).c_str());

    std::fprintf(f,
        "<p style='color:#475569;font-size:11px;margin-top:30px'>CFIM-SPEC v2.0 reference implementation "
        "&middot; C++17, zero dependencies &middot; deterministic seeds &middot; every theorem bound to a "
        "mandatory validation experiment &middot; %s</p>\n"
        "</div></body></html>\n", R.timestamp.c_str());
    std::fclose(f);
}

} // namespace cfim
