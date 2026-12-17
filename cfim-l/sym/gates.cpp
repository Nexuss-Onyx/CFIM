#include "sym.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <numeric>
#include <stdexcept>

using namespace cfiml::sym;
namespace {
constexpr std::array<std::string_view, 5> ids = {
    "G-C1-1", "G-C1-2", "G-C1-3", "G-C1-4", "G-C1-5"};
constexpr int vocab = 8192;
const char* artifact = "cfim-l/sym/corpus_stats.tsv";

struct Split { Corpus train, held; };
Split read_corpus() {
    std::vector<std::filesystem::path> paths;
    for (const auto& entry : std::filesystem::directory_iterator("data/books"))
        if (entry.is_regular_file() && entry.path().extension() == ".txt") paths.push_back(entry.path());
    std::sort(paths.begin(), paths.end());
    Split split;
    for (const auto& path : paths) {
        std::ifstream in(path, std::ios::binary);
        if (!in) throw std::runtime_error("cannot open " + path.string());
        std::string text{std::istreambuf_iterator<char>(in), {}};
        if (in.bad() || text.empty()) throw std::runtime_error("cannot read " + path.string());
        const auto name = path.filename();
        auto& part = name == "dracula.txt" || name == "a_dolls_house.txt" ? split.held : split.train;
        part.push_back(std::move(text));
    }
    return split;
}

uint64_t bytes(const Corpus& corpus) {
    uint64_t n = 0;
    for (const auto& doc : corpus) n += doc.size();
    return n;
}
uint64_t hash(const std::vector<Merge>& merges) {
    uint64_t h = 14695981039346656037ULL;
    for (auto [a, b] : merges) for (auto id : {a, b})
        for (int i = 0; i < 32; i += 8) { h ^= (id >> i) & 255; h *= 1099511628211ULL; }
    return h;
}

bool round_trip(const Split& split, const Tokenizer& t, bool corrupt) {
    auto merges = t.merges();
    if (corrupt && !merges.empty()) merges.front() = {0, 0};
    const auto decoder = Tokenizer::from_merges(merges);
    size_t mismatches = 0;
    for (const auto& doc : split.held) mismatches += decoder.decode(t.encode(doc)) != doc;
    std::string all_bytes;
    for (int i = 0; i < 256; ++i) all_bytes.push_back(static_cast<char>(i));
    mismatches += decoder.decode(t.encode(all_bytes)) != all_bytes;
    mismatches += !decoder.decode(t.encode("")).empty();
    std::cout << "train_bytes=" << bytes(split.train) << " held_bytes=" << bytes(split.held)
              << " train_docs=" << split.train.size() << " held_docs=" << split.held.size()
              << " vocab=" << t.vocab_size() << " mismatches=" << mismatches;
    return mismatches == 0 && bytes(split.held) >= 1048576 && t.vocab_size() == vocab;
}

bool determinism(const Split& split, const Tokenizer& t) {
    const auto repeat = Tokenizer::train(split.train, vocab);
    const std::string high(2, static_cast<char>(255));
    const auto tie = Tokenizer::train({high, "aa"}, 257);
    const auto overlapping = Tokenizer::train({"aaaaa"}, 257);
    const auto boundary = Tokenizer::train({"a", "b"}, 257);
    const bool probes = tie.merges() == std::vector<Merge>{{97,97}} &&
        overlapping.encode("aaaaa") == std::vector<uint32_t>{256,256,97} && boundary.merges().empty();
    const bool same = t.merges() == repeat.merges();
    std::cout << "merges=" << t.merges().size() << " identical=" << same << " probes=" << probes
              << " fnv1a64=" << std::hex << hash(t.merges()) << std::dec;
    return same && probes && t.vocab_size() == vocab;
}

bool lattice() {
    constexpr double h = 0.125;
    // Full Cartesian grid, spacing 2h: even the closed cube corners are strictly inside.
    std::vector<double> rows;
    for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j)
        for (int k = -1; k <= 1; ++k) { rows.push_back(2*h*i); rows.push_back(2*h*j); rows.push_back(2*h*k); }
    const Codebook grid(27, 3, rows);
    cfim::RNG rng(0xC103);
    int correct = 0, total = 0;
    for (uint32_t i = 0; i < 27; ++i) {
        double z[3];
        for (int m = 0; m < 8; ++m) {
            double v[]{m & 1 ? .5 : -.5, m & 2 ? .5 : -.5, m & 4 ? .5 : -.5};
            Dequant::embed(grid, i, v, h, z);
            ++total;
            correct += Quant::nearest(grid, z) == i;
        }
        for (int j = 0; j < 1024; ++j) {
            Dequant::sample(grid, i, rng, h, z);
            ++total;
            correct += Quant::nearest(grid, z) == i;
        }
    }
    const Codebook touching(2, 1, {0, h});
    const double midpoint = h / 2;
    const bool tie = Quant::nearest(touching, &midpoint) == 0;
    const Codebook init(vocab, 48), repeat(vocab, 48);
    double mean = 0;
    bool same = true;
    for (int i = 0; i < init.size(); ++i) {
        const auto* x = init.row(i);
        mean += std::sqrt(std::inner_product(x, x + init.d(), x, 0.0));
        same &= std::equal(x, x + init.d(), repeat.row(i));
    }
    mean /= init.size();
    std::cout << "correct=" << correct << '/' << total << " tie_lower=" << tie
              << " init_repeat=" << same << " mean_row_norm=" << mean << " seed=0xC103";
    return correct == total && tie && same && std::abs(mean - 1) < 1e-12;
}

bool dq() {
    constexpr int trials = 32768;
    constexpr double h = .125;
    constexpr std::array<double, 2> weight{.25, .75};
    const Codebook e(2, 1, {-1, 1});
    cfim::RNG rng(0xC104);
    std::array<int, 2> decoded{};
    // Each component has a piecewise constant density: the left half has
    // 1/2 and the right half 3/2 of its mean density. Cubes are disjoint.
    auto factor = [](double z, double center) { return z < center ? .5 : 1.5; };
    auto density = [&](double z) {
        double value = 0;
        for (uint32_t k = 0; k < 2; ++k) {
            const double center = e.row(k)[0];
            if (std::abs(z - center) <= h/2) value += weight[k]/h * factor(z, center);
        }
        return value;
    };
    for (int i = 0; i < trials; ++i) {
        const uint32_t label = rng.uniform() < weight[0] ? 0 : 1;
        double z;
        do { Dequant::sample(e, label, rng, h, &z); }
        while (1.5 * rng.uniform() >= factor(z, e.row(label)[0]));
        ++decoded[Quant::nearest(e, &z)];
    }
    bool pass = true;
    for (uint32_t token = 0; token < 2; ++token) {
        double n = 0, m2 = 0, j = 0;
        const double center = e.row(token)[0];
        for (int i = 0; i < trials; ++i) {
            double z;
            // Reflect a uniform draw into the opposite half. Exclude the
            // measure-zero midpoint, which can occur with a finite RNG.
            do { Dequant::sample(e, token, rng, h, &z); } while (z == center);
            const double p = density(z), q = density(2 * center - z);
            // The pair mean is constant almost surely for this toy density,
            // so its negative log is unbiased (unlike a general plug-in log).
            const double sample_n = -std::log((p + q) / 2);
            const double delta = sample_n - n;
            n += delta / (i + 1);
            m2 += delta * (sample_n - n);
            j += (-(std::log(p) + std::log(q)) / 2 - j) / (i + 1);
        }
        const double sd_n = std::sqrt(m2 / (trials - 1) / trials);
        const double analytic_n = -std::log(weight[token]/h);
        const double mass = h * std::exp(-n), freq = double(decoded[token]) / trials;
        const double sd_freq = std::sqrt(weight[token] * (1 - weight[token]) / trials);
        pass &= std::isfinite(j) && std::abs(n - analytic_n) < 1e-12 &&
                n <= j + 2 * sd_n && j > n &&
                std::abs(freq - mass) <= 2 * sd_freq;
        std::cout << " token=" << token << " N=" << n << " J=" << j << " SD(N)=" << sd_n
                  << " cube_mass=" << mass << " decode_frequency=" << freq
                  << " gap=" << freq - mass << " SD(gap)=" << sd_freq;
    }
    std::cout << " trials_per_token=" << trials << " decode_trials=" << trials << " seed=0xC104";
    return pass;
}

bool statistics(const Split& split, const Tokenizer& t) {
    auto corpus = split.train;
    corpus.insert(corpus.end(), split.held.begin(), split.held.end());
    const auto s = measure(t, corpus);
    std::ofstream out(artifact);
    out << std::setprecision(17) << "bytes\t" << s.bytes << "\ntokens\t" << s.tokens
        << "\nbits_per_token\t" << s.bits_per_token << "\ntoken_id\tfrequency\n";
    for (size_t i = 0; i < s.frequencies.size(); ++i) out << i << '\t' << s.frequencies[i] << '\n';
    out.close();
    if (!out) throw std::runtime_error("cannot write statistics artifact");
    std::ifstream in(artifact);
    std::string label;
    uint64_t recorded_bytes = 0, recorded_tokens = 0;
    double bits = 0;
    bool ok = (in >> label >> recorded_bytes) && label == "bytes";
    ok = ok && (in >> label >> recorded_tokens) && label == "tokens";
    ok = ok && (in >> label >> bits) && label == "bits_per_token";
    ok = ok && (in >> label) && label == "token_id" && (in >> label) && label == "frequency";
    uint64_t sum = 0, weighted_bytes = 0;
    double entropy = 0;
    for (uint32_t i = 0; i < s.frequencies.size() && ok; ++i) {
        uint32_t id;
        uint64_t count;
        ok = (in >> id >> count) && id == i && count == s.frequencies[i];
        if (ok && count) {
            sum += count;
            weighted_bytes += count * t.decode({id}).size();
            entropy += count * std::log2(double(s.tokens) / count);
        }
    }
    uint64_t expected_tokens = 0;
    for (const auto& doc : corpus) expected_tokens += t.encode(doc).size();
    std::cout << "corpus_bytes=" << bytes(corpus) << " weighted_bytes=" << weighted_bytes
              << " tokens=" << expected_tokens << " frequency_sum=" << sum
              << " bits/token=" << bits << " artifact=" << artifact;
    return ok && !(in >> label) && in.eof() && sum > 0 && sum == recorded_tokens &&
           sum == expected_tokens && weighted_bytes == recorded_bytes && recorded_bytes == bytes(corpus)
           && std::abs(bits - entropy / sum) < 1e-12;
}
} // namespace

int main(int argc, char** argv) {
    const std::string_view arg = argc == 2 ? argv[1] : "";
    const bool corrupt = arg == "--corrupt-merge";
    if (argc > 2 || (argc == 2 && !corrupt && std::find(ids.begin(), ids.end(), arg) == ids.end())) {
        std::cerr << "usage: sym_gates [G-C1-1..G-C1-5 | --corrupt-merge]\n";
        return 2;
    }
    std::cout << std::setprecision(17) << std::boolalpha;
    auto run = [&](size_t gate) { return arg.empty() || arg == ids[gate] || (corrupt && gate == 0); };
    bool all = true;
    auto check = [&](size_t gate, auto fn) {
        std::cout << ids[gate] << ' ';
        bool pass = false;
        try { pass = fn(); }
        catch (const std::exception& e) { std::cout << "error=" << e.what(); }
        std::cout << (pass ? " [PASS]\n" : " [FAIL]\n");
        all &= pass;
    };
    try {
        if (run(0) || run(1) || run(4)) {
            const auto split = read_corpus();
            const auto tokenizer = Tokenizer::train(split.train, vocab);
            if (run(0)) check(0, [&] { return round_trip(split, tokenizer, corrupt); });
            if (run(1)) check(1, [&] { return determinism(split, tokenizer); });
            if (run(2)) check(2, lattice);
            if (run(3)) check(3, dq);
            if (run(4)) check(4, [&] { return statistics(split, tokenizer); });
        } else {
            if (run(2)) check(2, lattice);
            if (run(3)) check(3, dq);
        }
    } catch (const std::exception& e) {
        std::cerr << "C1 corpus setup failed: " << e.what() << '\n';
        return 1;
    }
    return all ? 0 : 1;
}
