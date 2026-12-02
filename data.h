#pragma once

#include <algorithm>
#include <cassert>
#include <fstream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;

struct Graph {
    int n;
    vector<pair<int, int>> edges;
    vector<vector<bool>> adj;

    Graph(int size) : n(size), adj(size, vector<bool>(size, false)) {}

    void add(int a, int b) {
        if (a != b && !adj[a][b]) {
            adj[a][b] = true;
            edges.push_back({a, b});
        }
    }
};

struct Dataset {
    map<int, int> department;
    map<int, vector<int>> members;
    set<pair<int, int>> clean;
    long long raw = 0, loops = 0, duplicates = 0;
};

Dataset load_dataset(const string& dataDir) {
    ifstream labels(dataDir + "/email-Eu-core-department-labels.txt");
    ifstream input(dataDir + "/email-Eu-core.txt");
    if (!labels || !input) {
        throw runtime_error("Dataset missing: run from project root or provide data and results directories.");
    }

    Dataset dataset;
    int a, b;
    while (labels >> a >> b) {
        dataset.department[a] = b;
        dataset.members[b].push_back(a);
    }

    while (input >> a >> b) {
        dataset.raw++;
        if (a == b) {
            dataset.loops++;
            continue;
        }
        if (!dataset.department.count(a) || !dataset.department.count(b)) {
            throw runtime_error("Unlabelled node");
        }
        if (!dataset.clean.insert({a, b}).second) {
            dataset.duplicates++;
        }
    }
    return dataset;
}

vector<int> rank_departments(const Dataset& dataset, map<int, int>& internal) {
    internal.clear();
    for (auto& entry : dataset.members) {
        internal[entry.first] = 0;
    }
    for (auto [u, v] : dataset.clean) {
        int du = dataset.department.at(u), dv = dataset.department.at(v);
        if (du == dv) {
            internal[du]++;
        }
    }

    vector<int> ranking;
    for (auto& entry : dataset.members) {
        ranking.push_back(entry.first);
    }
    sort(ranking.begin(), ranking.end(), [&](int x, int y) {
        if (internal[x] != internal[y]) return internal[x] > internal[y];
        return x < y;
    });
    if (ranking.size() < 20) {
        throw runtime_error("Fewer than 20 departments");
    }
    return ranking;
}

pair<int, int> pair_from_number(int number) {
    int index = 0;
    for (int i = 0; i < 20; i++) {
        for (int j = i + 1; j < 20; j++) {
            if (index == number) return {i, j};
            index++;
        }
    }
    throw invalid_argument("Pair number must be between 0 and 189");
}

Graph build_subgraph(const Dataset& dataset, int dept, map<int, int>& local) {
    local.clear();
    for (int v : dataset.members.at(dept)) {
        int nextId = int(local.size());
        local[v] = nextId;
    }

    Graph g(int(local.size()));
    for (auto [u, v] : dataset.clean) {
        if (local.count(u) && local.count(v)) {
            g.add(local[u], local[v]);
        }
    }
    return g;
}

void write_subgraph_files(const string& resultDir, char name, const Dataset& dataset, const map<int, int>& local) {
    ofstream nodes(resultDir + "/nodes_" + name + ".csv");
    ofstream edges(resultDir + "/edges_" + name + ".txt");
    if (!nodes || !edges) {
        throw runtime_error("Cannot write department files");
    }

    nodes << "local_id,original_id\n";
    for (auto [original, id] : local) {
        nodes << id << "," << original << "\n";
    }
    for (auto [u, v] : dataset.clean) {
        if (local.count(u) && local.count(v)) {
            edges << u << " " << v << "\n";
        }
    }
}

void test_data() {
    assert(pair_from_number(0) == make_pair(0, 1));
    assert(pair_from_number(18) == make_pair(0, 19));
    assert(pair_from_number(19) == make_pair(1, 2));
    assert(pair_from_number(41) == make_pair(2, 7));
    assert(pair_from_number(189) == make_pair(18, 19));

    Graph g(3);
    g.add(0, 1);
    g.add(0, 1);
    g.add(1, 1);
    g.add(1, 0);
    assert(g.edges.size() == 2);
    assert(g.adj[0][1] && g.adj[1][0] && !g.adj[1][1]);

    Dataset fake;
    for (int d = 0; d < 21; d++) {
        for (int v : {2 * d, 2 * d + 1}) {
            fake.department[v] = d;
            fake.members[d].push_back(v);
        }
    }
    fake.clean = {{10, 11}, {11, 10}, {6, 7}, {7, 6}, {14, 15}, {0, 2}};
    map<int, int> internal;
    vector<int> ranking = rank_departments(fake, internal);
    assert(ranking[0] == 3 && ranking[1] == 5 && ranking[2] == 7);
    assert(ranking[3] == 0 && ranking[4] == 1);
    assert(internal[3] == 2 && internal[7] == 1 && internal[0] == 0);

    map<int, int> local;
    Graph sub = build_subgraph(fake, 5, local);
    assert(sub.n == 2 && sub.edges.size() == 2);
}
