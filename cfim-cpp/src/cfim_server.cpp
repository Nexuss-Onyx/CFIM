// cfim_server.cpp — the shipped product: a dependency-free C++ HTTP server serving the
// Counterfactual Decision Engine. Load the certified checkpoint, answer live what-if
// queries from a self-contained single-page app (no CDN, no external assets: the
// preview sandbox must work offline).
//
//   GET /           → the interactive demo page
//   GET /api/cf?... → counterfactual answer (JSON) — the §10.2′ serving contract
//
// Business mapping: Z = MarketIndex, X = Price, Y = Revenue (the engine is agnostic).
#include "cfim/model.h"
#include "cfim/api.h"
#include "cfim/metrics.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <thread>
#include <csignal>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace cfim;

static NaapModel g_model;
static CfEngine g_engine;

// ------------------------------------------------------------------ JSON
static void json_answer(const CfAnswer& a, const CfQuery& q, std::string& out) {
    char buf[64];
    out += "{\"ok\":"; out += a.ok ? "true" : "false";
    auto num = [&](const char* k, double v) {
        std::snprintf(buf, sizeof buf, ",\"%s\":%.6f", k, v); out += buf;
    };
    num("mean", a.mean); num("sd", a.sd);
    num("q05", a.q05); num("q25", a.q25); num("q50", a.q50); num("q75", a.q75); num("q95", a.q95);
    num("hist_lo", a.hist_lo); num("hist_hi", a.hist_hi);
    num("factual_y", a.factual_y); num("latency_us", a.latency_us);
    num("cert", a.cert_full_err);
    out += ",\"n_particles\":" + std::to_string(a.n_particles);
    out += ",\"in_support\":"; out += a.in_support ? "true" : "false";
    out += ",\"mode\":" + std::to_string(static_cast<int>(q.mode));
    out += ",\"ivar\":" + std::to_string(q.ivar);
    out += ",\"hist\":[";
    for (size_t i = 0; i < a.hist.size(); ++i) {
        std::snprintf(buf, sizeof buf, "%s%.6f", i ? "," : "", a.hist[i]);
        out += buf;
    }
    out += "],\"regime\":\"" + a.regime + "\",\"message\":\"" + a.message + "\"}";
}

// ------------------------------------------------------------------ request parsing
static bool get_param(const std::string& qs, const char* key, double& out) {
    std::string k = std::string(key) + "=";
    size_t p = qs.find(k);
    if (p == std::string::npos) return false;
    out = std::atof(qs.c_str() + p + k.size());
    return true;
}

static void handle(int fd) {
    std::string req;
    char buf[2048];
    while (req.find("\r\n\r\n") == std::string::npos && req.size() < 16384) {
        ssize_t n = recv(fd, buf, sizeof buf, 0);
        if (n <= 0) break;
        req.append(buf, static_cast<size_t>(n));
    }
    // first line: GET /path?query HTTP/1.1
    size_t sp1 = req.find(' ');
    size_t sp2 = (sp1 == std::string::npos) ? std::string::npos : req.find(' ', sp1 + 1);
    std::string url = (sp1 == std::string::npos) ? "/"
        : req.substr(sp1 + 1, (sp2 == std::string::npos ? req.size() : sp2) - sp1 - 1);
    size_t qpos = url.find('?');
    std::string route = qpos == std::string::npos ? url : url.substr(0, qpos);
    std::string qs = qpos == std::string::npos ? "" : url.substr(qpos + 1);

    std::string body, ctype = "application/json";
    int status = 200;
    if (route == "/" || route == "/index.html") {
        extern const char* CFIM_PAGE_HTML;
        body = CFIM_PAGE_HTML;
        {
            char cb[32];
            std::snprintf(cb, sizeof cb, "%.3f", g_model.loaded_cert);
            size_t pos;
            while ((pos = body.find("%%CERT%%")) != std::string::npos) body.replace(pos, 8, cb);
        }
        ctype = "text/html; charset=utf-8";
    } else if (route == "/api/cf") {
        double mode = 0, z = 0.4, x = 0.75, y = 1.1, a = 1.8, ivar = 1;
        get_param(qs, "mode", mode);
        get_param(qs, "z", z); get_param(qs, "x", x); get_param(qs, "y", y);
        get_param(qs, "a", a); get_param(qs, "ivar", ivar);
        CfQuery q;
        q.mode = mode < 0.5 ? CfMode::FULL : (mode < 1.5 ? CfMode::PARTIAL : CfMode::POPULATION);
        q.z = z; q.x = x; q.y = y; q.ivar = (ivar < 0.5) ? 0 : 1; q.ival = a;
        CfAnswer ans = g_engine.counterfactual(q);
        json_answer(ans, q, body);
    } else {
        status = 404;
        body = "{\"ok\":false,\"message\":\"not found\"}";
    }
    char hdr[256];
    std::snprintf(hdr, sizeof hdr,
                  "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\n"
                  "Connection: close\r\nCache-Control: no-store\r\n\r\n",
                  status, status == 200 ? "OK" : "Not Found", ctype.c_str(), body.size());
    std::string resp = std::string(hdr) + body;
    size_t sent = 0;
    while (sent < resp.size()) {
        ssize_t n = send(fd, resp.data() + sent, resp.size() - sent, 0);
        if (n <= 0) break;
        sent += static_cast<size_t>(n);
    }
    close(fd);
}

int main(int argc, char** argv) {
    int port = argc > 1 ? std::atoi(argv[1]) : 8080;
    const char* ckpt = argc > 2 ? argv[2] : "checkpoints/model_scmA.txt";
    std::signal(SIGPIPE, SIG_IGN);

    std::vector<double> lo, hi;
    g_model = NaapModel::load(ckpt, lo, hi);
    if (g_model.nvars != 3) {
        std::fprintf(stderr, "failed to load checkpoint %s — run `bin/cfim_run` first\n", ckpt);
        return 1;
    }
    g_engine.init(&g_model, lo, hi, g_model.loaded_cert);
    std::printf("CFIM decision engine serving on 0.0.0.0:%d (checkpoint %s, certified |err| <= %.4f)\n",
                port, ckpt, g_model.loaded_cert);

    int s = socket(AF_INET, SOCK_STREAM, 0);
    int one = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(static_cast<uint16_t>(port));
    if (bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof addr) < 0) {
        std::perror("bind"); return 1;
    }
    listen(s, 64);
    while (true) {
        int fd = accept(s, nullptr, nullptr);
        if (fd < 0) continue;
        std::thread(handle, fd).detach();
    }
}
