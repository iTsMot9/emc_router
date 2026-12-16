#!/usr/bin/env python3
"""
Visualize a parsed KiCad board from .parsed.json.

Draws:
  - Edge.Cuts board outline (green)
  - Pads as circles (red = net, grey = no net)
  - Existing segments as blue lines
  - Optional: net labels on pads

Usage:
    python visualize_board.py Kursach.parsed.json [output.png/svg]
"""
import json
import sys
from pathlib import Path

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Circle, Rectangle
import matplotlib.patheffects as pe


def load_board(path):
    with open(path, encoding='utf-8') as f:
        return json.load(f)


def draw_board(data, out_path):
    fig, ax = plt.subplots(figsize=(12, 8))
    bbox = data.get('bbox_mm')
    if bbox:
        ax.set_xlim(bbox['x_min_mm'] - 2, bbox['x_max_mm'] + 2)
        ax.set_ylim(bbox['y_max_mm'] + 2, bbox['y_min_mm'] - 2)
    ax.set_aspect('equal')
    ax.grid(True, linestyle=':', alpha=0.3)

    # 1. Edge.Cuts
    for e in data.get('edge_cuts', []):
        if e['type'] == 'line':
            ax.plot([e['x1_mm'], e['x2_mm']], [e['y1_mm'], e['y2_mm']], color='#2ecc71', linewidth=2, zorder=1)

    # 2. Существующие дорожки
    for seg in data.get('existing_segments', []):
        ax.plot([seg['x1_mm'], seg['x2_mm']], [seg['y1_mm'], seg['y2_mm']], color='#3498db', linewidth=max(1, seg['width_mm']*3), alpha=0.8, zorder=2)

    # 3. Контуры компонентов (Footprint Lines)
    for fp in data.get('footprints', []):
        for line in fp.get('lines', []):
            if line['layer'] in ('F.SilkS', 'F.Fab', 'F.CrtYd'):
                ax.plot([line['x1_mm'], line['x2_mm']], [line['y1_mm'], line['y2_mm']], 
                        color='#f39c12', linewidth=0.8, alpha=0.6, zorder=2)

    # 4. Пады
    for fp in data.get('footprints', []):
        for pad in fp['pads']:
            x, y = pad['x_mm'], pad['y_mm']
            r = max(pad['width_mm'], pad['height_mm']) / 2.0
            if r == 0: r = 0.5 # Страховка
            color = '#e74c3c' if pad.get('net') else '#95a5a6'
            circ = Circle((x, y), r, facecolor=color, edgecolor='black', linewidth=0.5, alpha=0.8, zorder=3)
            ax.add_patch(circ)
            if r > 0.5:
                ax.text(x, y, pad['number'], ha='center', va='center', fontsize=6, color='white', weight='bold', zorder=4)

    # 5. Ссылки компонентов
    for fp in data.get('footprints', []):
        if fp['ref']:
            ax.text(fp['x_mm'], fp['y_mm'] - 1.5, fp['ref'], ha='center', va='top', fontsize=7, color='black',
                    bbox=dict(boxstyle='round,pad=0.1', fc='yellow', alpha=0.5, ec='none'), zorder=5)

    plt.tight_layout()
    fig.savefig(out_path, dpi=200, bbox_inches='tight')
    print(f"Saved: {out_path}")
    plt.close(fig)

def main():
    if len(sys.argv) < 2:
        print("Usage: python visualize_board.py input.parsed.json [output.png]", file=sys.stderr)
        sys.exit(1)
    inp = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else str(Path(inp).with_suffix('.png'))

    data = load_board(inp)
    draw_board(data, out)


if __name__ == '__main__':
    main()