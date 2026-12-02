import csv
from argparse import ArgumentParser
from itertools import permutations
from pathlib import Path

import networkx as nx

root = Path(__file__).resolve().parent
parser = ArgumentParser(description='Check the T4 counts in a results directory with NetworkX.')
parser.add_argument(
    'results_dir', nargs='?', type=Path, default=root / 'results',
    help='Results directory; defaults to results/ beside this script.'
)
results = parser.parse_args().results_dir.expanduser().resolve()

EDGES = [(0, 1), (0, 2), (1, 0), (1, 2), (2, 0), (2, 1)]
CODES = [3, 6, 7, 10, 11, 15, 21, 23, 25, 27, 30, 31, 63]


def canonical(mask):
    best = 64
    for p in permutations(range(3)):
        value = 0
        for k, (u, w) in enumerate(EDGES):
            if mask >> k & 1:
                value |= 1 << EDGES.index((p[u], p[w]))
        best = min(best, value)
    return best


def nx_name_to_class():
    mapping = {}
    for mask in range(64):
        g = nx.DiGraph()
        g.add_nodes_from(range(3))
        g.add_edges_from(e for k, e in enumerate(EDGES) if mask >> k & 1)
        census = nx.triadic_census(g)
        name = next(n for n, c in census.items() if c == 1)
        code = canonical(mask)
        if code in CODES:
            mapping[name] = CODES.index(code) + 1
    return mapping


print('networkx is used here only to double-check our T4 counts, not to produce any result.')

mapping = nx_name_to_class()
with open(results / 'counts.csv') as f:
    rows = list(csv.DictReader(f))

all_match = True
for label in 'AB':
    with open(results / f'nodes_{label}.csv') as f:
        nodes = {int(r['original_id']) for r in csv.DictReader(f)}
    with open(results / f'edges_{label}.txt') as f:
        edges = [tuple(map(int, line.split())) for line in f if line.strip()]

    g = nx.DiGraph()
    g.add_nodes_from(nodes)
    g.add_edges_from(edges)
    census = nx.triadic_census(g)

    ours = {int(r['class']): int(r[f'count_{label}']) for r in rows}
    for name, cls in sorted(mapping.items(), key=lambda item: item[1]):
        if census[name] != ours[cls]:
            all_match = False
            print(f'Mismatch in department {label}, class {cls} ({name}): networkx {census[name]}, ours {ours[cls]}')

print('All T4 counts match networkx.' if all_match else 'Some counts do not match.')
raise SystemExit(0 if all_match else 1)
