import csv
from argparse import ArgumentParser
from pathlib import Path

import matplotlib
matplotlib.use('Agg')
matplotlib.rcParams['svg.hashsalt'] ='motifs'
import matplotlib.pyplot as plt

root=Path(__file__).resolve().parent
parser=ArgumentParser(description='Plot the motif profiles from a results directory.')
parser.add_argument(
    'results_dir', nargs='?', type=Path, default=root / 'results',
    help='Results directory; defaults to results/ beside this script.'
)
results=parser.parse_args().results_dir.expanduser().resolve()


def read_parameters(path):
    params={}
    for line in path.read_text().splitlines():
        if '=' in line:
            key, _, rest=line.partition('=')
            params[key.strip()]=rest.rsplit('=',1)[-1].strip()
    return params


params=read_parameters(results/'parameters.txt')
R = params['R']
dept_a = params['Department A']
dept_b = params['Department B']
samples = params['Random networks']

with (results / 'statistics.csv').open() as f:
    rows = list(csv.DictReader(f))

z_a = [float(r['z']) for r in rows if r['department_label'] == 'A']
z_b = [float(r['z']) for r in rows if r['department_label'] == 'B']
codes = [r['canonical_code'] for r in rows if r['department_label'] == 'A']
classes = list(range(1, 14))

fig, ax = plt.subplots(figsize=(12, 6))
width = 0.4
ax.bar([c - width / 2 for c in classes], z_a, width, label=f'A: Department {dept_a}', color='#2364aa')
ax.bar([c + width / 2 for c in classes], z_b, width, label=f'B: Department {dept_b}', color='#e48b31')

ax.axhline(2, color='#555555', linestyle='--', linewidth=1, label='Z = ±2 threshold')
ax.axhline(-2, color='#555555', linestyle='--', linewidth=1)
ax.axhline(0, color='#333333', linewidth=0.7)

ax.set_xticks(classes)
ax.set_xticklabels([f'{c}\n({code})' for c, code in zip(classes, codes)])
ax.set_xlabel('Triad class (canonical code)')
ax.set_ylabel('Z-score')
ax.set_title(f'R = {R}: Motif profiles of departments {dept_a} and {dept_b} ({samples} random networks each)')
ax.legend(frameon=False)
ax.spines[['top', 'right']].set_visible(False)

fig.tight_layout()
fig.savefig(results / 'motif_profiles.png', dpi=180)
fig.savefig(results / 'motif_profiles.svg', metadata={'Date': None})
plt.close(fig)
print(f'Chart for R = {R} saved in {results}')
