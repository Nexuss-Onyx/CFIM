#include "sym.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <queue>
#include <set>
#include <stdexcept>
#include <unordered_map>

namespace cfiml::sym {
namespace {
constexpr size_t end = std::numeric_limits<size_t>::max();
struct Node { uint32_t id; size_t prev, next; };
using Key = uint64_t;
Key key(uint32_t a, uint32_t b) { return (Key(a) << 32) | b; }
Merge pair_of(Key k) { return {static_cast<uint32_t>(k >> 32), static_cast<uint32_t>(k)}; }

void append_document(std::vector<Node>& nodes, std::string_view text) {
    for (size_t i = 0; i < text.size(); ++i) {
        const auto p = nodes.size();
        nodes.push_back({static_cast<unsigned char>(text[i]), i ? p - 1 : end,
                         i + 1 < text.size() ? p + 1 : end});
    }
}

void join(std::vector<Node>& nodes, size_t a, uint32_t id) {
    const auto b = nodes[a].next;
    auto& left = nodes[a];
    left.id = id;
    left.next = nodes[b].next;
    if (left.next != end) nodes[left.next].prev = a;
    nodes[b].prev = nodes[b].next = end;
}

size_t shape(int V, int d) {
    if (V <= 0 || d <= 0 || size_t(V) > std::vector<double>().max_size() / size_t(d))
        throw std::invalid_argument("invalid codebook shape");
    return size_t(V) * size_t(d);
}

// Bisection on the standard normal CDF. Called once per stratum, not per coordinate.
double normal_quantile(double p) {
    double lo = -10, hi = 10;
    for (int i = 0; i < 56; ++i) {
        const double mid = (lo + hi) / 2;
        if (0.5 * std::erfc(-mid / std::sqrt(2.0)) < p) lo = mid;
        else hi = mid;
    }
    return (lo + hi) / 2;
}
} // namespace

Tokenizer::Tokenizer() {
    for (int i = 0; i < 256; ++i) bytes_.emplace_back(1, static_cast<char>(i));
}

void Tokenizer::append(Merge m) {
    const auto [a, b] = m;
    if (a >= bytes_.size() || b >= bytes_.size()) throw std::invalid_argument("invalid merge");
    bytes_.push_back(bytes_[a] + bytes_[b]);
    merges_.push_back(m);
}

Tokenizer Tokenizer::from_merges(const std::vector<Merge>& merges) {
    Tokenizer t;
    std::set<Merge> seen;
    for (auto m : merges) {
        if (!seen.insert(m).second) throw std::invalid_argument("duplicate merge pair");
        t.append(m);
    }
    return t;
}

Tokenizer Tokenizer::train(const Corpus& corpus, int vocab) {
    if (vocab < 256) throw std::invalid_argument("vocab must include all bytes");
    Tokenizer t;
    std::vector<Node> nodes;
    for (const auto& doc : corpus) append_document(nodes, doc);
    // Ordered occurrence lists implement left-to-right, non-overlapping replacement.
    std::unordered_map<Key, std::set<size_t>> occurrences;
    auto at = [&](size_t p) { return key(nodes[p].id, nodes[nodes[p].next].id); };
    for (size_t i = 0; i < nodes.size(); ++i)
        if (nodes[i].next != end) occurrences[at(i)].insert(i);
    auto less = [&](Key x, Key y) {
        auto [a, b] = pair_of(x);
        auto [c, d] = pair_of(y);
        // basic_string<char>::compare orders by unsigned byte values.
        if (const int cmp = t.bytes_[a].compare(t.bytes_[c])) return cmp < 0;
        if (const int cmp = t.bytes_[b].compare(t.bytes_[d])) return cmp < 0;
        return x < y; // total order even for identical byte spellings
    };
    using Bucket = std::set<Key, decltype(less)>;
    std::map<size_t, Bucket> counts;
    auto add_count = [&](Key k, size_t n) {
        if (n) counts.try_emplace(n, less).first->second.insert(k);
    };
    for (const auto& entry : occurrences) add_count(entry.first, entry.second.size());
    auto update = [&](size_t p, bool add) {
        if (p == end || nodes[p].next == end) return;
        const auto k = at(p);
        auto& positions = occurrences[k];
        if (!positions.empty()) {
            auto bucket = counts.find(positions.size());
            bucket->second.erase(k);
            if (bucket->second.empty()) counts.erase(bucket);
        }
        if (add) positions.insert(p);
        else positions.erase(p);
        if (positions.empty()) occurrences.erase(k);
        else add_count(k, positions.size());
    };
    while (t.vocab_size() < vocab && !counts.empty()) {
        const Key k = *counts.rbegin()->second.begin();
        const auto id = static_cast<uint32_t>(t.vocab_size());
        t.append(pair_of(k));
        for (;;) {
            const auto it = occurrences.find(k);
            if (it == occurrences.end()) break;
            const auto a = *it->second.begin();
            const auto prev = nodes[a].prev, b = nodes[a].next;
            update(prev, false);
            update(a, false);
            update(b, false);
            join(nodes, a, id);
            update(prev, true);
            update(a, true);
        }
    }
    return t;
}

std::vector<uint32_t> Tokenizer::encode(std::string_view text) const {
    std::vector<Node> nodes;
    nodes.reserve(text.size());
    append_document(nodes, text);
    std::unordered_map<Key, uint32_t> ranks;
    for (size_t i = 0; i < merges_.size(); ++i)
        ranks.emplace(key(merges_[i].first, merges_[i].second), uint32_t(i + 256));
    using Hit = std::pair<uint32_t, size_t>;
    std::priority_queue<Hit, std::vector<Hit>, std::greater<Hit>> queue;
    auto rank = [&](size_t p) -> uint32_t {
        if (p == end || nodes[p].next == end) return 0;
        auto it = ranks.find(key(nodes[p].id, nodes[nodes[p].next].id));
        return it == ranks.end() ? 0 : it->second;
    };
    auto enqueue = [&](size_t p) { if (auto r = rank(p)) queue.emplace(r, p); };
    for (size_t p = 0; p < nodes.size(); ++p) enqueue(p);
    while (!queue.empty()) {
        const auto [r, p] = queue.top();
        queue.pop();
        if (rank(p) != r) continue;
        join(nodes, p, r);
        enqueue(nodes[p].prev);
        enqueue(p);
    }
    std::vector<uint32_t> out;
    for (size_t p = nodes.empty() ? end : 0; p != end; p = nodes[p].next)
        out.push_back(nodes[p].id);
    return out;
}

std::string Tokenizer::decode(const std::vector<uint32_t>& tokens) const {
    std::string out;
    for (auto id : tokens) out += bytes_.at(id);
    return out;
}

Codebook::Codebook(int V, int d) : size_(V), d_(d), values_(shape(V, d)) {
    std::vector<double> strata(V);
    std::vector<int> ranks(V);
    for (int i = 0; i < V; ++i) strata[i] = normal_quantile((i + 0.5) / V);
    cfim::RNG rng(0x433153594dULL);
    for (int j = 0; j < d; ++j) {
        for (int i = 0; i < V; ++i) ranks[i] = i;
        for (int i = V - 1; i > 0; --i) std::swap(ranks[i], ranks[rng.next_int(i + 1)]);
        for (int i = 0; i < V; ++i) row(i)[j] = V == 1 ? 1.0 : strata[ranks[i]];
    }
    double sum = 0;
    for (int i = 0; i < V; ++i) {
        double norm2 = 0;
        for (int j = 0; j < d; ++j) norm2 += row(i)[j] * row(i)[j];
        sum += std::sqrt(norm2);
    }
    for (auto& x : values_) x *= V / sum;
}

Codebook::Codebook(int V, int d, std::vector<double> values)
    : size_(V), d_(d), values_(std::move(values)) {
    if (values_.size() != shape(V, d)) throw std::invalid_argument("wrong codebook value count");
}
const double* Codebook::row(uint32_t tok) const {
    if (tok >= static_cast<uint32_t>(size_)) throw std::out_of_range("token id");
    return values_.data() + size_t(tok) * d_;
}
double* Codebook::row(uint32_t tok) {
    return const_cast<double*>(static_cast<const Codebook&>(*this).row(tok));
}

void Dequant::embed(const Codebook& e, uint32_t tok, const double* v, double h, double* z) {
    const auto* x = e.row(tok);
    for (int j = 0; j < e.d(); ++j) z[j] = x[j] + h * v[j];
}
void Dequant::sample(const Codebook& e, uint32_t tok, cfim::RNG& rng, double h, double* z) {
    for (int j = 0; j < e.d(); ++j) z[j] = rng.uniform() - 0.5;
    embed(e, tok, z, h, z);
}
uint32_t Quant::nearest(const Codebook& e, const double* z) {
    uint32_t best = 0;
    double minimum = std::numeric_limits<double>::infinity();
    for (int i = 0; i < e.size(); ++i) {
        double distance = 0;
        const auto* x = e.row(i);
        for (int j = 0; j < e.d(); ++j) {
            const double delta = z[j] - x[j];
            distance += delta * delta;
        }
        if (distance < minimum) { minimum = distance; best = i; }
    }
    return best;
}

Statistics measure(const Tokenizer& tokenizer, const Corpus& corpus) {
    Statistics s;
    s.frequencies.resize(tokenizer.vocab_size());
    for (const auto& doc : corpus) {
        s.bytes += doc.size();
        for (auto tok : tokenizer.encode(doc)) { ++s.tokens; ++s.frequencies[tok]; }
    }
    for (auto count : s.frequencies) if (count) {
        const double p = double(count) / s.tokens;
        s.bits_per_token -= p * std::log2(p);
    }
    return s;
}
} // namespace cfiml::sym
