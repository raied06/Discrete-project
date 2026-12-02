# Finding Network Motifs in an Email Network

CS1005 Discrete Structures, Fall 2026, Section B

## Group

| Member | Roll number | Tasks |
|---|---|---|
| Mahid Ali (leader) | 25i-0069 | T1, T2 |
| Syed Raied Hussain | 25i-0671 | T3, T4 |
| Abdul Ahad | 25i-2206 | T5, T6 |
| Ahmad Sarwar | 25i-0035 | T7, T8 |

We are row 13 on the registration sheet. R comes from the roll numbers, not the row number.

The submission archive is named **`i250069_B.zip`**, containing the project folder **`i250069_B/`**, using the leader's roll number (25i-0069) and section B.

## R and derived parameters

R = 0069 + 0671 + 2206 + 0035 = 69 + 671 + 2206 + 35 = **2981**

| Parameter | How we got it | Value |
|---|---|---|
| Pair number | 2981 mod 190 | **131** |
| Pair (i, j) | pair number 131 in the list (0,1), (0,2), ..., (18,19) | **(8, 16)** |
| Department A | top-20[8] | **15** |
| Department B | top-20[16] | **8** |
| Random networks | 20 + (2981 mod 31) = 20 + 5 | **25** |
| Swap attempts | (5 + (2981 mod 6)) x edges = 10 x edges | **A: 3570, B: 1340** |
| Random seed | R | **2981** |

| Department | Nodes | Edges | Swap attempts per random network |
|---|---:|---:|---:|
| A: 15 | 55 | 357 | 3570 |
| B: 8 | 19 | 134 | 1340 |

The same values are at the top of `main.cpp` and are written by the program to `results/parameters.txt`.

## Files and who wrote them

| File | Member | What it does |
|---|---|---|
| `main.cpp` | Mahid Ali, then each member added their step | R and the parameters at the top, `--test`, and the main run that calls every part in order |
| `data.h` | Mahid Ali | T1-T2: loading and cleaning the data, top-20 ranking, pair selection, department subgraphs |
| `triads.h` | Syed Raied Hussain | T3-T4: `triad_mask`, `canonical`, `triad_class`, `count_triads` |
| `check_with_networkx.py` | Syed Raied Hussain | T4 cross-check with `nx.triadic_census` (check only) |
| `null_model.h` | Abdul Ahad | T5-T6: `randomize`, degree checks, mean, SD and Z-scores |
| `plot_results.py` | Ahmad Sarwar | T7: the chart |
| `data/` | | The two original SNAP files and their checksums |
| `results/` | | Everything the program writes |

Each `.h` file has its own test function (`test_data`, `test_triads`, `test_null_model`), and `main.cpp --test` runs all of them.

## How to run

The core code is C++17 (`main.cpp` and the `.h` files next to it). The chart is drawn with Python and matplotlib (`plot_results.py`).

**Windows (Visual Studio):** open "x64 Native Tools Command Prompt for VS" in the project folder and run:

```bat
mkdir build
cl /std:c++17 /EHsc /O2 main.cpp /Fe:build\motifs.exe
build\motifs.exe --test
build\motifs.exe data results
py -m pip install -r requirements.txt
py plot_results.py
```

Or run `run_windows.bat`, which does the same through CMake. This option requires CMake 3.16 or newer, a C++17 compiler and Python with the `py` launcher available.

**Linux / macOS:**

```sh
mkdir -p build
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o build/motifs
./build/motifs --test
./build/motifs data results
python3 -m pip install -r requirements.txt
python3 plot_results.py
```

What each step does:

- `motifs --test` runs every member's self-tests (listed in each section below).
- `motifs data results` reads the dataset, prints the top-20 list with A and B marked, the parameter list and a table of the 13 counts and Z-scores for both departments, and writes all result files to `results/`.
- `plot_results.py` reads `results/` and saves the chart as `results/motif_profiles.png` and `.svg`.
- `python3 check_with_networkx.py` (optional, needs `pip install networkx`) cross-checks the T4 counts. It exits with code 0 when all counts match and code 1 if a mismatch is found.

Both Python scripts accept an optional results directory. If the C++ program writes to a custom directory, pass that same directory to the plotting and checking scripts:

```sh
./build/motifs data custom_results
python3 plot_results.py custom_results
python3 check_with_networkx.py custom_results
```

On Windows, use the corresponding `build\motifs.exe` or `build\Release\motifs.exe` command and replace `python3` with `py`. Explicit relative directory arguments are resolved from the current working directory. With no argument, each Python script uses `results/` beside the script.

`main.cpp` starts with `#undef NDEBUG`, so the `assert` checks run in every build, even a Release build.

## T1 and T2: Data, top-20 list and department subgraphs (Mahid Ali, `data.h`)

The dataset is SNAP email-Eu-core. Both files are in `data/`, uncompressed, with their SHA-256 checksums in `data/SHA256SUMS.txt`.

- https://snap.stanford.edu/data/email-Eu-core.txt.gz
- https://snap.stanford.edu/data/email-Eu-core-department-labels.txt.gz

`load_dataset` reads both files and cleans the edges. The edge file has 25,571 lines. We remove 642 self-loops. This file has no duplicate edges, but the code would remove them too. That leaves 24,929 directed edges.

`rank_departments` counts the internal edges of every department (both ends in the department) and sorts the departments, largest first, ties broken by the smaller department ID. There are no ties inside the top 20. The full list is in `results/top20.csv`. `pair_from_number(131)` walks the pairs (0,1), (0,2), ..., (18,19) and returns (8, 16). Ranks 8 and 16 are department 15 (357 internal edges) and department 8 (134 internal edges).

`build_subgraph` keeps all members of a department as nodes and only the edges with both ends inside the department. Five of the 55 members of department 15 have no internal edges. They stay in the graph as isolated nodes. They are never part of a connected triad and never get picked in a swap, so they do not change any result. All 19 members of department 8 have at least one internal edge. `write_subgraph_files` writes the node lists to `results/nodes_A.csv` and `results/nodes_B.csv` and the edges (with original node IDs) to `results/edges_A.txt` and `results/edges_B.txt`.

Tests in `test_data`:

- `pair_from_number` gives (0,1) for 0, (0,19) for 18, (1,2) for 19, (18,19) for 189, and (2,7) for 41, which is the worked example in the project statement (R = 6691);
- `Graph::add` ignores self-loops and repeated edges;
- on a small fake dataset with 21 departments, `rank_departments` counts internal edges correctly, ignores edges between departments and breaks a tie by the smaller ID;
- `build_subgraph` keeps only the edges inside the department.

## T3 and T4: Triad classification and counting (Syed Raied Hussain, `triads.h`)

We use the bit order from the project statement: bit 0 = 0->1, bit 1 = 0->2, bit 2 = 1->0, bit 3 = 1->2, bit 4 = 2->0, bit 5 = 2->1.

- `triad_mask(g, a, b, c)` gives the 6-bit number for the ordering (a, b, c). There are 2^6 = 64 possible numbers.
- `canonical(mask)` tries all 6 orderings of the three nodes and keeps the smallest number. The 64 masks fall into 16 groups this way.
- `triad_class(g, a, b, c)` looks up the canonical code in the list 3, 6, 7, 10, 11, 15, 21, 23, 25, 27, 30, 31, 63 and returns its position (class 1 to 13). The 3 remaining codes (0 = no edge, 1 = one edge, 5 = one mutual pair) are not connected, so it returns 0 for them.

**Hand example.** Take three people a, b, c where a emailed b and a emailed c, and nothing else.

| Ordering (x0, x1, x2) | Edges in position form | Bits set | Mask |
|---|---|---|---|
| (a, b, c) | 0->1, 0->2 | 0, 1 | 1 + 2 = 3 |
| (a, c, b) | 0->2, 0->1 | 1, 0 | 2 + 1 = 3 |
| (b, a, c) | 1->0, 1->2 | 2, 3 | 4 + 8 = 12 |
| (b, c, a) | 2->0, 2->1 | 4, 5 | 16 + 32 = 48 |
| (c, a, b) | 1->2, 1->0 | 3, 2 | 8 + 4 = 12 |
| (c, b, a) | 2->1, 2->0 | 5, 4 | 32 + 16 = 48 |

The smallest mask is 3, which is the first code in the list, so this triad is **class 1** (one sender, two receivers).

**Counting.** `count_triads` does not loop over all C(n, 3) triples. In every connected triad at least one node is linked to the other two. So for every node (the centre) we list its neighbours, ignoring direction, and look at each pair (a, b) of them:

- if a and b are not linked, the centre is the only node linked to both, so the triad is found exactly once;
- if a and b are linked (a triangle), all three nodes would find it, so we only count it when the centre is the smallest of the three.

This way every connected triad is counted exactly once. `brute_force_census`, which does loop over all triples, is only used inside the tests to check the fast version.

### Triad counts (T4)

These are also written to `results/counts.csv`.

| Class | Code | Count A (dept 15) | Count B (dept 8) |
|---:|---:|---:|---:|
| 1 | 3 | 232 | 50 |
| 2 | 6 | 176 | 8 |
| 3 | 7 | 602 | 106 |
| 4 | 10 | 200 | 2 |
| 5 | 11 | 45 | 15 |
| 6 | 15 | 52 | 24 |
| 7 | 21 | 434 | 4 |
| 8 | 23 | 485 | 105 |
| 9 | 25 | 1 | 0 |
| 10 | 27 | 73 | 4 |
| 11 | 30 | 52 | 6 |
| 12 | 31 | 242 | 71 |
| 13 | 63 | 145 | 71 |

To double-check these counts we used `nx.triadic_census` in `check_with_networkx.py`. This is only a check and is not used for any result. networkx names the 16 triad types differently (for example "021D") and in a different order, so the script first maps each networkx type to our class number. All 26 counts match.

Tests in `test_triads`:

- all 64 masks give exactly 16 canonical codes, and the 13 connected ones are exactly the 13 codes from the statement;
- the hand example above: the mask for each of the 6 orderings, the canonical code 3 and class 1;
- `count_triads` gives the same 13 counts as `brute_force_census` on all 4,096 directed graphs with 4 nodes and on 100 random graphs with 8 nodes.

## T5 and T6: Random networks and Z-scores (Abdul Ahad, `null_model.h`)

`randomize(original, attempts, seed, accepted)` makes one random network:

1. Start from a copy of the original department graph. Every random network starts from the original, never from the previous random network.
2. For each attempt, pick two edges (a, b) and (c, d) at random (both picks are independent, so the same edge can come up twice) and try to replace them with (a, d) and (c, b).
3. Reject the attempt if a = d, c = b, (a, d) already exists or (c, b) already exists. Rejected attempts still count.
4. At the end, `assert` that every node has the same in-degree and out-degree as before, that the number of edges is the same, and that there are no duplicate edges or self-loops.

Why the degrees never change: a loses the edge to b and gains one to d, so its out-degree is the same. The same goes for c. b loses an incoming edge from a and gains one from c, and the same goes for d. So every in-degree and out-degree stays the same.

Random numbers: `main.cpp` makes one `mt19937` generator seeded with 2981 and uses it for the 25 networks of department A, then the 25 networks of department B. Edge indices are taken straight from the generator's output (`random_index`) instead of `uniform_int_distribution`. That distribution is allowed to give different numbers with different compilers (g++ and Visual Studio), and we wanted the same results on every machine. Running the program twice gives exactly the same result files.

On average department 15 accepts 675 of its 3570 attempts (18.9%) and department 8 accepts 50 of its 1340 (3.7%). Department 8 is dense (39% of all possible edges exist), so most proposed edges already exist and get rejected. `results/random_counts.csv` has the accepted count and all 13 class counts for every random network.

`summarize` takes the 25 random counts of one class and gives the mean, the population standard deviation (divide by 25) and Z = (real count - mean) / SD, with Z = 0 if SD = 0. `status` calls a class a motif if Z > 2 and an anti-motif if Z < -2.

### Z-scores (T6)

| Class | Code | Mean A | SD A | Z A | Mean B | SD B | Z B |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 3 | 378.88 | 27.68 | -5.31 (anti-motif) | 66.16 | 4.31 | -3.75 (anti-motif) |
| 2 | 6 | 504.76 | 52.63 | -6.25 (anti-motif) | 26.52 | 5.00 | -3.70 (anti-motif) |
| 3 | 7 | 630.60 | 18.00 | -1.59 | 103.24 | 8.30 | 0.33 |
| 4 | 10 | 328.56 | 25.43 | -5.06 (anti-motif) | 6.12 | 2.60 | -1.59 |
| 5 | 11 | 123.36 | 20.55 | -3.81 (anti-motif) | 16.32 | 4.45 | -0.30 |
| 6 | 15 | 83.60 | 9.50 | -3.33 (anti-motif) | 34.76 | 4.23 | -2.55 (anti-motif) |
| 7 | 21 | 476.88 | 20.11 | -2.13 (anti-motif) | 24.76 | 6.65 | -3.12 (anti-motif) |
| 8 | 23 | 231.52 | 29.96 | **8.46 (motif)** | 69.68 | 9.42 | **3.75 (motif)** |
| 9 | 25 | 28.04 | 8.13 | -3.33 (anti-motif) | 2.72 | 1.76 | -1.55 |
| 10 | 27 | 151.12 | 13.14 | -5.95 (anti-motif) | 21.76 | 6.29 | -2.82 (anti-motif) |
| 11 | 30 | 87.64 | 7.60 | -4.69 (anti-motif) | 5.28 | 2.25 | 0.32 |
| 12 | 31 | 237.52 | 11.52 | 0.39 | 90.76 | 6.13 | -3.22 (anti-motif) |
| 13 | 63 | 88.88 | 12.06 | **4.65 (motif)** | 51.84 | 4.64 | **4.13 (motif)** |

Full precision values are in `results/statistics.csv`.

Tests in `test_null_model`:

- Z-scores: SD = 0 gives Z = 0; counts {0, 2} with real count 4 give mean 1, SD 1 and Z 3 (population SD); Z = 2 and Z = -2 are not motifs, Z = 2.01 and -2.01 are;
- `randomize` changes nothing with a single edge, with 0 attempts, with a complete graph (every swap is rejected) and with an empty graph;
- on 100 random graphs with 8 nodes, every in- and out-degree and the number of edges stay the same after 500 attempts.

## T7: Chart (Ahmad Sarwar, `plot_results.py`)

`plot_results.py` reads R, the two department IDs and the number of random networks from `parameters.txt`, and the Z-scores from `statistics.csv`, in the selected results directory (`results/` by default). The title therefore uses the parameters from the same directory as the plotted data. The x-axis is class 1 to 13 (canonical code underneath), with two bars per class (A and B) and dashed lines at Z = 2 and Z = -2.

![R = 2981 motif profiles](results/motif_profiles.png)

## T8: How the two departments communicate differently (Ahmad Sarwar)

Both departments have two motif classes: Class 8 (code 23), where one person exchanges emails in both directions with two colleagues who have no email link between them, and Class 13 (code 63), where all three pairs exchange emails in both directions. Department 15 (55 people, 357 edges) shows stronger standardized enrichment of Class 8 (Z = 8.46) than Class 13 (Z = 4.65), which is consistent with a greater role for open, reciprocal groups centred on one person. Department 8 (19 people, 134 edges) shows slightly stronger standardized enrichment of Class 13 (Z = 4.13) than Class 8 (Z = 3.75), suggesting relatively more emphasis on fully reciprocal three-person groups within its motif profile. Class 12, a triangle missing one directed edge, is an anti-motif in department 8 (Z = -3.22) but not in department 15 (Z = 0.39). These are descriptive comparisons with each department's own degree-preserving null model; the differences between Z-scores have not themselves been tested for significance. Enrichment does not mean a pattern is the most common: department 8 has 71 fully reciprocal triangles among 466 connected triads (15.2%), while the most frequent class in both departments is Class 3 (602 in A and 106 in B), which is not significant under the required Z-score rule (Z = -1.59 and 0.33). The profiles therefore suggest different local communication patterns, but do not prove an overall management structure or that conversations close into triangles over time. The null model preserves in- and out-degrees, but not reciprocity, so the high fraction of edges with a reverse edge (65.5% in A and 76.1% in B) may contribute to the motif signals. These conclusions are based on the prescribed 25 random networks per department; no claim about relative uncertainty follows from department size alone.

## Contributions

| Member | Roll number | What they did |
|---|---|---|
| Mahid Ali (leader) | 25i-0069 | T1-T2 (`data.h` and the first version of `main.cpp`): reading and cleaning the data (self-loops, duplicates), counting internal edges and building the top-20 list, working out R and all parameters, pair selection, building the two department subgraphs, the parameter, top-20, node and edge output files, `test_data`, the run instructions and build files. |
| Syed Raied Hussain | 25i-0671 | T3-T4 (`triads.h`, `check_with_networkx.py`): the 6-bit encoding, `triad_mask`, `canonical` and `triad_class`, the hand example, `count_triads` and the rule that stops double counting, `brute_force_census` and `test_triads`, the networkx check, `counts.csv` and the T4 table. |
| Abdul Ahad | 25i-2206 | T5-T6 (`null_model.h`): `randomize` with the swap and rejection rules, the degree `assert` checks, the seeded random number stream, mean, population SD and Z-scores, the motif and anti-motif thresholds, `test_null_model`, `statistics.csv`, `random_counts.csv`, the T6 table and the printed results table. |
| Ahmad Sarwar | 25i-0035 | T7-T8 (`plot_results.py`): the chart with R in the title, reading the motif profiles, the comparison of the two departments. |

## Submission

- Submit **`i250069_B.zip`** with **`i250069_B/`** as its enclosing project folder, including all source files, dataset files, results and this README.
- Submit the accessible group GitHub repository link separately in Classroom. The repository may be public or shared with the instructor. Its submitted commit must contain the same project files as the ZIP, and each member's actual work must be visible in their own commits.
- Submit the unlisted YouTube link for the 4-8 minute presentation. Every member should be visible on webcam, speak approximately equally and be ready to explain the code. Cover the problem, null model, code run, classification and swaps, results, T8 comparison, and why degree preservation matters.
- Put R = 2981 and all derived parameters from the table above on the first slide, including both department IDs and swap-attempt counts.
- Put exactly one final commit hash in the private Classroom submission comment. Repository access, video upload and the private comment are separate submission steps.

## References

- R. Milo, S. Shen-Orr, S. Itzkovitz, N. Kashtan, D. Chklovskii, U. Alon. Network Motifs: Simple Building Blocks of Complex Networks. Science 298(5594), 824-827, 2002. DOI 10.1126/science.298.5594.824
- Dataset: SNAP email-Eu-core, https://snap.stanford.edu/data/email-Eu-core.html
- H. Yin, A. R. Benson, J. Leskovec, D. F. Gleich. Local Higher-order Graph Clustering. KDD 2017.
- J. Leskovec, J. Kleinberg, C. Faloutsos. Graph Evolution: Densification and Shrinking Diameters. ACM TKDD 1(1), 2007.
