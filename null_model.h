#pragma once

#include <cassert>
#include <cmath>
#include <cstdint>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "data.h"

pair<vector<int>, vector<int>> degrees(const Graph& g) {
    vector<int> in(g.n), out(g.n);
    for (auto [a, b] : g.edges) {
        out[a]++;
        in[b]++;
    }
    return {in, out};
}

size_t random_index(mt19937& rng, size_t size) {
    uint64_t range = uint64_t(mt19937::max()) + 1;
    uint64_t limit = range - range % size;
    uint64_t x;
    do {
        x = rng();
    } while (x >= limit);
    return size_t(x % size);
}

Graph randomize(const Graph& original, long long attempts, mt19937& rng, long long& accepted) {
    Graph g = original;
    accepted = 0;
    if (g.edges.empty()) {
        return g;
    }

    for (long long t = 0; t < attempts; t++) {
        size_t i = random_index(rng, g.edges.size());
        size_t j = random_index(rng, g.edges.size());
        auto [a, b] = g.edges[i];
        auto [c, d] = g.edges[j];

        if (a == d || c == b || g.adj[a][d] || g.adj[c][b]) {
            continue;
        }

        g.adj[a][b] = false;
        g.adj[c][d] = false;
        g.adj[a][d] = true;
        g.adj[c][b] = true;
        g.edges[i] = {a, d};
        g.edges[j] = {c, b};
        accepted++;
    }

    assert(degrees(g) == degrees(original));
    assert(g.edges.size() == original.edges.size());
    set<pair<int, int>> uniqueEdges(g.edges.begin(), g.edges.end());
    assert(uniqueEdges.size() == g.edges.size());
    for (auto [a, b] : g.edges) {
        assert(a != b);
    }
    return g;
}

Graph randomize(const Graph& original, long long attempts, unsigned seed, long long& accepted) {
    mt19937 rng(seed);
    return randomize(original, attempts, rng, accepted);
}

struct Summary {
    double mean, sd, z;
};

Summary summarize(long long observed, const vector<long long>& values) {
    if (values.empty()) {
        throw invalid_argument("No null samples");
    }
    double mean = 0, var = 0;
    for (long long v : values) {
        mean += v;
    }
    mean /= values.size();
    for (long long v : values) {
        var += (v - mean) * (v - mean);
    }
    double sd = sqrt(var / values.size());
    double z = (sd == 0) ? 0 : (observed - mean) / sd;
    return {mean, sd, z};
}

string status(double z) {
    if (z > 2) return "motif";
    if (z < -2) return "anti-motif";
    return "neither";
}

void test_null_model() {
    assert(summarize(9, {2, 2, 2}).z == 0);
    Summary known = summarize(4, {0, 2});
    assert(known.mean == 1 && known.sd == 1 && known.z == 3);
    assert(status(2) == "neither" && status(-2) == "neither");
    assert(status(2.01) == "motif" && status(-2.01) == "anti-motif");

    long long accepted;
    Graph single(3);
    single.add(0, 1);
    assert(randomize(single, 100, 7u, accepted).edges == single.edges && accepted == 0);
    assert(randomize(single, 0, 7u, accepted).edges == single.edges && accepted == 0);

    Graph complete(4);
    for (int a = 0; a < 4; a++) {
        for (int b = 0; b < 4; b++) {
            complete.add(a, b);
        }
    }
    assert(randomize(complete, 100, 7u, accepted).edges == complete.edges && accepted == 0);

    Graph emptyGraph(3);
    assert(randomize(emptyGraph, 10, 7u, accepted).edges.empty());

    mt19937 rng(17);
    for (int test = 0; test < 100; test++) {
        Graph g(8);
        for (int a = 0; a < 8; a++) {
            for (int b = 0; b < 8; b++) {
                if (rng() % 4 == 0) g.add(a, b);
            }
        }
        Graph h = randomize(g, 500, unsigned(test), accepted);
        assert(degrees(h) == degrees(g));
        assert(h.edges.size() == g.edges.size());
    }
}
