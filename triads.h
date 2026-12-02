#pragma once

#include <algorithm>
#include <array>
#include <cassert>
#include <random>
#include <set>
#include <vector>

#include "data.h"

const array<int, 13> codes = {3, 6, 7, 10, 11, 15, 21, 23, 25, 27, 30, 31, 63};
const int from[6] = {0, 0, 1, 1, 2, 2};
const int to[6] = {1, 2, 0, 2, 0, 1};

using Census = array<long long, 13>;

int canonical(int mask) {
    array<int, 3> p = {0, 1, 2};
    int best = 64;
    do {
        int value = 0;
        for (int k = 0; k < 6; k++) {
            int x = p[from[k]], y = p[to[k]];
            for (int j = 0; j < 6; j++) {
                if (from[j] == x && to[j] == y && (mask & (1 << j))) {
                    value |= 1 << k;
                }
            }
        }
        best = min(best, value);
    } while (next_permutation(p.begin(), p.end()));
    return best;
}

int triad_mask(const Graph& g, int a, int b, int c) {
    int v[3] = {a, b, c};
    int mask = 0;
    for (int k = 0; k < 6; k++) {
        if (g.adj[v[from[k]]][v[to[k]]]) {
            mask |= 1 << k;
        }
    }
    return mask;
}

int triad_class(const Graph& g, int a, int b, int c) {
    int code = canonical(triad_mask(g, a, b, c));
    for (int k = 0; k < 13; k++) {
        if (codes[k] == code) {
            return k + 1;
        }
    }
    return 0;
}

Census count_triads(const Graph& g) {
    Census counts{};
    for (int centre = 0; centre < g.n; centre++) {
        vector<int> neighbours;
        for (int v = 0; v < g.n; v++) {
            if (g.adj[centre][v] || g.adj[v][centre]) {
                neighbours.push_back(v);
            }
        }
        for (size_t i = 0; i < neighbours.size(); i++) {
            for (size_t j = i + 1; j < neighbours.size(); j++) {
                int a = neighbours[i], b = neighbours[j];
                bool linked = g.adj[a][b] || g.adj[b][a];
                if (linked && (a < centre || b < centre)) {
                    continue;
                }
                int k = triad_class(g, centre, a, b);
                assert(k > 0);
                counts[k - 1]++;
            }
        }
    }
    return counts;
}

Census brute_force_census(const Graph& g) {
    Census counts{};
    for (int a = 0; a < g.n; a++) {
        for (int b = a + 1; b < g.n; b++) {
            for (int c = b + 1; c < g.n; c++) {
                int k = triad_class(g, a, b, c);
                if (k > 0) {
                    counts[k - 1]++;
                }
            }
        }
    }
    return counts;
}

void test_triads() {
    set<int> allCodes, connectedCodes;
    for (int mask = 0; mask < 64; mask++) {
        Graph g(3);
        for (int k = 0; k < 6; k++) {
            if (mask & (1 << k)) g.add(from[k], to[k]);
        }
        int code = canonical(mask);
        allCodes.insert(code);
        if (triad_class(g, 0, 1, 2) > 0) connectedCodes.insert(code);
        assert(canonical(code) == code);
    }
    assert(allCodes.size() == 16);
    assert(connectedCodes.size() == 13);
    assert(equal(connectedCodes.begin(), connectedCodes.end(), codes.begin()));

    Graph hand(3);
    hand.add(0, 1);
    hand.add(0, 2);
    int orders[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
    int handMasks[6] = {3, 3, 12, 48, 12, 48};
    for (int o = 0; o < 6; o++) {
        int a = orders[o][0], b = orders[o][1], c = orders[o][2];
        assert(triad_mask(hand, a, b, c) == handMasks[o]);
        assert(canonical(handMasks[o]) == 3);
        assert(triad_class(hand, a, b, c) == 1);
    }

    for (int mask = 0; mask < 4096; mask++) {
        Graph g(4);
        int bit = 0;
        for (int a = 0; a < 4; a++) {
            for (int b = 0; b < 4; b++) {
                if (a == b) continue;
                if (mask & (1 << bit)) g.add(a, b);
                bit++;
            }
        }
        assert(count_triads(g) == brute_force_census(g));
    }

    mt19937 rng(17);
    for (int test = 0; test < 100; test++) {
        Graph g(8);
        for (int a = 0; a < 8; a++) {
            for (int b = 0; b < 8; b++) {
                if (rng() % 4 == 0) g.add(a, b);
            }
        }
        assert(count_triads(g) == brute_force_census(g));
    }
}
