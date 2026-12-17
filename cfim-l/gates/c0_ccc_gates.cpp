// C0 CCC conformance gates. Dependency-free C++17.
// Build from the repository root:
//   g++ -std=c++17 -Wall -Wextra -Icfim-cpp/include cfim-l/gates/c0_ccc_gates.cpp -o cfim-l/gates/c0_ccc_gates
// Optional: --source <cfim-cpp directory> selects a scratch source tree for failure testing.
#include "cfim/api.h"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <chrono>
#include <cctype>
#include <vector>

namespace fs = std::filesystem;

namespace {

bool has_cert_line(const fs::path& checkpoint, double& certificate) {
    std::ifstream input(checkpoint);
    if (!input) return false;
    std::string line;
    bool found = false;
    while (std::getline(input, line)) {
        std::istringstream row(line);
        std::string label;
        double value = 0.0;
        std::string trailing;
        if (row >> label >> value && label == "cert" && !(row >> trailing)) {
            if (found) return false;
            found = true;
            certificate = value;
        }
    }
    return found && std::isfinite(certificate) && certificate > 0.0 && certificate <= 1.0;
}

bool load_checkpoint(const fs::path& checkpoint, double& certificate, std::string& why) {
    if (!has_cert_line(checkpoint, certificate)) {
        why = "missing, duplicate, malformed, or out-of-range cert line: " + checkpoint.string();
        return false;
    }
    std::vector<double> support_lo, support_hi;
    const cfim::NaapModel model = cfim::NaapModel::load(checkpoint.string(), support_lo, support_hi);
    if (model.nvars != 3 || model.mech.size() != 3 || support_lo.size() != 3 ||
        support_hi.size() != 3 || !std::isfinite(model.loaded_cert) ||
        model.loaded_cert <= 0.0 || model.loaded_cert > 1.0 ||
        std::fabs(model.loaded_cert - certificate) > 1e-12) {
        why = "checkpoint failed public NaapModel::load/certificate validation: " + checkpoint.string();
        return false;
    }
    return true;
}

bool read_file(const fs::path& path, std::string& contents) {
    std::ifstream input(path, std::ios::binary);
    if (!input) return false;
    std::ostringstream buffer;
    buffer << input.rdbuf();
    contents = buffer.str();
    return input.good() || input.eof();
}

std::size_t count_pass_lines(const std::string& output) {
    std::istringstream lines(output);
    std::string line;
    std::size_t count = 0;
    while (std::getline(lines, line)) {
        if (line.find("[PASS]") != std::string::npos) ++count;
    }
    return count;
}

bool has_all_c0_gate_ids(const std::string& output) {
    const std::vector<std::string> ids = {
        "T-1'", "T-2'", "T-3'", "T-5", "T-6'", "T-7'",
        "NC-1", "NC-2", "NC-3", "NC-4", "NC-5", "T-8'"
    };
    for (const auto& id : ids) {
        // Both SCM-A and SCM-B must report each of the six pipeline gates.
        const std::size_t minimum = id.rfind("T-", 0) == 0 && id != "T-8'" ? 2 : 1;
        std::size_t occurrences = 0;
        std::size_t position = 0;
        while ((position = output.find("[PASS] " + id, position)) != std::string::npos) {
            ++occurrences;
            position += id.size() + 7;
        }
        if (occurrences < minimum) return false;
    }
    return output.find("[FAIL]") == std::string::npos;
}

std::string quote(const fs::path& path) {
    // temp paths are generated from a fixed prefix and a clock tick; reject shell metacharacters
    // rather than attempting to support arbitrary paths in this shell invocation.
    const std::string value = path.string();
    for (const char c : value) {
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '/' || c == '.' || c == '_' || c == '-'))
            return "";
    }
    return "'" + value + "'";
}

void print_failure_log(const fs::path& path) {
    std::ifstream input(path);
    std::string line;
    std::vector<std::string> tail;
    while (std::getline(input, line)) {
        tail.push_back(line);
        if (tail.size() > 12) tail.erase(tail.begin());
    }
    for (const auto& entry : tail) std::cerr << "  " << entry << '\n';
}

} // namespace

int main(int argc, char** argv) {
    fs::path repo = fs::current_path();
    fs::path source = repo / "cfim-cpp";
    if (argc == 3 && std::string(argv[1]) == "--source") {
        source = fs::absolute(argv[2]);
    } else if (argc != 1) {
        std::cerr << "usage: c0_ccc_gates [--source <cfim-cpp-directory>]\n";
        return 2;
    }

    bool all_pass = true;

    // Run the frozen pipeline from an isolated copy: make run writes reports/results and
    // checkpoints, so the read-only C0 source tree must not be dirtied by its own gate.
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path scratch = fs::temp_directory_path() / ("cfiml-c0-" + std::to_string(stamp));
    const fs::path scratch_cpp = scratch / "cfim-cpp";
    const fs::path run_log = scratch / "make-run.log";
    int make_status = -1;
    bool pipeline_ok = false;
    std::string pipeline_detail;
    try {
        if (!fs::is_regular_file(source / "Makefile")) {
            pipeline_detail = "C0 source directory has no Makefile: " + source.string();
        } else {
            fs::create_directories(scratch);
            fs::copy(source, scratch_cpp, fs::copy_options::recursive);
            const std::string quoted_cpp = quote(scratch_cpp);
            const std::string quoted_log = quote(run_log);
            if (quoted_cpp.empty() || quoted_log.empty()) {
                pipeline_detail = "unsafe temporary path for make invocation";
            } else {
                const std::string command = "make -C " + quoted_cpp + " run > " + quoted_log + " 2>&1";
                make_status = std::system(command.c_str());
                std::string output;
                const bool log_ok = read_file(run_log, output);
                const bool ship = output.find("SHIP DECISION: GO") != std::string::npos;
                const std::size_t passes = count_pass_lines(output);
                const bool gate_ids = has_all_c0_gate_ids(output);
                pipeline_ok = make_status == 0 && log_ok && ship && passes == 18 && gate_ids;
                if (!pipeline_ok) {
                    std::ostringstream detail;
                    detail << "make status=" << make_status << ", log=" << (log_ok ? "read" : "missing")
                           << ", SHIP DECISION: GO=" << (ship ? "yes" : "no")
                           << ", [PASS] count=" << passes << " (required 18)"
                           << ", gate identifiers/no failures=" << (gate_ids ? "valid" : "invalid");
                    pipeline_detail = detail.str();
                }
            }
        }
    } catch (const std::exception& error) {
        pipeline_detail = std::string("pipeline exception: ") + error.what();
    }
    if (pipeline_ok) {
        std::cout << "[PASS] G-C0-1 — make run exit 0; SHIP DECISION: GO; 18/18 PASS\n";
    } else {
        all_pass = false;
        std::cout << "[FAIL] G-C0-1 — " << pipeline_detail << '\n';
        if (fs::exists(run_log)) print_failure_log(run_log);
    }
    std::error_code cleanup_error;
    fs::remove_all(scratch, cleanup_error);

    double cert_a = 0.0, cert_b = 0.0;
    std::string checkpoint_error;
    const bool checkpoint_a_ok = load_checkpoint(repo / "cfim-cpp/checkpoints/model_scmA.txt", cert_a, checkpoint_error);
    const bool checkpoint_b_ok = load_checkpoint(repo / "cfim-cpp/checkpoints/model_scmB.txt", cert_b, checkpoint_error);
    if (checkpoint_a_ok && checkpoint_b_ok) {
        std::cout << "[PASS] G-C0-2 — both checkpoints load; cert A=" << cert_a
                  << ", B=" << cert_b << " (0 < cert <= 1)\n";
    } else {
        all_pass = false;
        std::cout << "[FAIL] G-C0-2 — " << checkpoint_error << '\n';
    }

    return all_pass ? 0 : 1;
}
