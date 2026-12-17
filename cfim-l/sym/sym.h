#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <cfim/rng.h>

namespace cfiml::sym {

// Each string is a separate document; merges never cross document boundaries.
using Corpus = std::vector<std::string>;
using Merge = std::pair<uint32_t, uint32_t>;

struct Tokenizer {
    static Tokenizer train(const Corpus&, int vocab);
    // Load an ordered merge table. IDs are assigned consecutively from 256.
    static Tokenizer from_merges(const std::vector<Merge>&);
    std::vector<uint32_t> encode(std::string_view) const;
    std::string decode(const std::vector<uint32_t>&) const;
    int vocab_size() const { return static_cast<int>(bytes_.size()); }
    const std::vector<Merge>& merges() const { return merges_; }

private:
    Tokenizer();
    void append(Merge);
    std::vector<Merge> merges_;
    std::vector<std::string> bytes_;
};

struct Codebook {
    Codebook(int V, int d);
    // Explicit parameter storage, also usable for synthetic codebooks.
    Codebook(int V, int d, std::vector<double> values);
    const double* row(uint32_t tok) const;
    double* row(uint32_t tok);
    int d() const { return d_; }
    int size() const { return size_; }

private:
    int size_, d_;
    std::vector<double> values_;
};

struct Dequant {
    static void embed(const Codebook&, uint32_t tok, const double* v, double h, double* z);
    static void sample(const Codebook&, uint32_t tok, cfim::RNG&, double h, double* z);
};

struct Quant {
    static uint32_t nearest(const Codebook&, const double* z);
};

struct Statistics {
    std::vector<uint64_t> frequencies;
    uint64_t bytes = 0, tokens = 0;
    double bits_per_token = 0; // empirical unigram entropy
};
Statistics measure(const Tokenizer&, const Corpus&);

} // namespace cfiml::sym
