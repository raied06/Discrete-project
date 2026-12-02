// R = 69 + 671 + 2206 + 35 = 2981, pair index = 2981 mod 190 = 131, top-20 indices = (8, 16)
// Department A = 15 (55 nodes, 357 edges), Department B = 8 (19 nodes, 134 edges)
// Random networks = 20 + (2981 mod 31) = 25, swap attempts = (5 + (2981 mod 6)) x edges = 10 x edges
// Swap attempts: A = 3570, B = 1340, random seed = 2981
#undef NDEBUG
#include <array>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "data.h"
#include "triads.h"
#include "null_model.h"

using namespace std;

const int R = 69 + 671 + 2206 + 35;
const int samples = 20 + R % 31;
const int multiplier = 5 + R % 6;

void self_test() {
    test_data();
    test_triads();
    test_null_model();
    cout << "All self-tests passed.\n";
}

int main(int argc, char** argv) {
    try {
        if (argc > 1 && string(argv[1]) == "--test") {
            self_test();
            return 0;
        }

        string dataDir = argc > 1 ? argv[1] : "data";
        string resultDir = argc > 2 ? argv[2] : "results";
        filesystem::create_directories(resultDir);

        Dataset dataset = load_dataset(dataDir);
        map<int, int> internal;
        vector<int> ranking = rank_departments(dataset, internal);
        auto [pi, pj] = pair_from_number(R % 190);

        ofstream parameters(resultDir + "/parameters.txt");
        ofstream rankFile(resultDir + "/top20.csv");
        if (!parameters || !rankFile) {
            throw runtime_error("Cannot write parameter files");
        }
        parameters << "Group sheet row: 13 (not R)\n"
                   << "Members: 25i-0069, 25i-0671, 25i-2206, 25i-0035\n"
                   << "R=69+671+2206+35=" << R << "\n"
                   << "Pair index=" << R % 190 << "\n"
                   << "Top-20 indices=" << pi << "," << pj << "\n"
                   << "Department A=" << ranking[pi] << "\n"
                   << "Department B=" << ranking[pj] << "\n"
                   << "Random networks=" << samples << "\n"
                   << "Swap multiplier=" << multiplier << "\n"
                   << "Seed=" << R << "\n"
                   << "Raw edges=" << dataset.raw << "\n"
                   << "Self-loops removed=" << dataset.loops << "\n"
                   << "Duplicate non-loop edges removed=" << dataset.duplicates << "\n"
                   << "Clean edges=" << dataset.clean.size() << "\n";

        rankFile << "rank_zero_based,department,nodes,internal_edges\n";
        cout << "Top-20 departments by internal edges (rank: department, internal edges)\n";
        for (int i = 0; i < 20; i++) {
            int d = ranking[i];
            rankFile << i << "," << d << "," << dataset.members.at(d).size() << "," << internal[d] << "\n";
            cout << setw(4) << i << ": " << setw(2) << d << ", " << setw(4) << internal[d];
            if (i == pi) cout << "  <- A";
            if (i == pj) cout << "  <- B";
            cout << "\n";
        }

        ofstream stats(resultDir + "/statistics.csv");
        ofstream randomCounts(resultDir + "/random_counts.csv");
        if (!stats || !randomCounts) {
            throw runtime_error("Cannot write statistics files");
        }
        stats << "department_label,department_id,class,canonical_code,observed,mean,population_sd,z,status\n";
        randomCounts << "department_label,sample,seed,attempts,accepted";
        for (int k = 1; k <= 13; k++) {
            randomCounts << ",class" << k;
        }
        randomCounts << "\n";
        stats << setprecision(12);

        mt19937 rng(R);
        array<array<double, 13>, 2> zBoth{};
        array<Census, 2> observedBoth{};

        for (int side = 0; side < 2; side++) {
            int d = ranking[side == 0 ? pi : pj];
            char name = side == 0 ? 'A' : 'B';

            map<int, int> local;
            Graph g = build_subgraph(dataset, d, local);
            write_subgraph_files(resultDir, name, dataset, local);

            long long attempts = multiplier * (long long)g.edges.size();
            parameters << name << " nodes=" << g.n << " edges=" << g.edges.size() << " attempts=" << attempts << "\n";

            Census observed = count_triads(g);
            observedBoth[side] = observed;

            vector<Census> nulls;
            for (int s = 0; s < samples; s++) {
                long long accepted;
                Graph randomGraph = randomize(g, attempts, rng, accepted);
                nulls.push_back(count_triads(randomGraph));
                randomCounts << name << "," << s + 1 << "," << R << "," << attempts << "," << accepted;
                for (long long count : nulls.back()) {
                    randomCounts << "," << count;
                }
                randomCounts << "\n";
            }

            for (int k = 0; k < 13; k++) {
                vector<long long> values;
                for (auto& census : nulls) {
                    values.push_back(census[k]);
                }
                Summary result = summarize(observed[k], values);
                zBoth[side][k] = result.z;
                stats << name << "," << d << "," << k + 1 << "," << codes[k] << "," << observed[k] << ","
                      << result.mean << "," << result.sd << "," << result.z << "," << status(result.z) << "\n";
            }

            cout << "Department " << name << " (" << d << "): " << g.n << " nodes, " << g.edges.size() << " edges";
            cout << "; " << samples << " random samples, degree checks passed";
            cout << "\n";
        }

        ofstream countsFile(resultDir + "/counts.csv");
        if (!countsFile) {
            throw runtime_error("Cannot write counts file");
        }
        countsFile << "class,canonical_code,count_A,count_B\n";
        for (int k = 0; k < 13; k++) {
            countsFile << k + 1 << "," << codes[k] << "," << observedBoth[0][k] << "," << observedBoth[1][k] << "\n";
        }

        parameters.close();
        ifstream printed(resultDir + "/parameters.txt");
        cout << printed.rdbuf();

        cout << "\nClass Code  Count A  Count B      Z A      Z B\n";
        for (int k = 0; k < 13; k++) {
            cout << setw(5) << k + 1 << setw(5) << codes[k]
                 << setw(9) << observedBoth[0][k] << setw(9) << observedBoth[1][k]
                 << fixed << setprecision(2) << setw(9) << zBoth[0][k] << setw(9) << zBoth[1][k]
                 << "  " << status(zBoth[0][k]) << " / " << status(zBoth[1][k]) << "\n";
        }
        cout << "Results written to " << resultDir << "\n";
        return 0;
    } catch (const exception& e) {
        cerr << e.what() << "\n";
        return 1;
    }
}
