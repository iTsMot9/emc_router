#!/usr/bin/env python3
"""
Visualize routing results from C++ router output.
Draws board outline, pads, and routed traces on F.Cu and B.Cu.
"""
import json
import sys
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Circle
import matplotlib.lines as mlines

def load_json(path):
    with open(path, encoding='utf-8') as f:
        return json.load(f)

def draw_result(parsed_data, result_data, out_path):
    fig, ax = plt.subplots(figsize=(14, 9))
    
    bbox = parsed_data['bbox_mm']
    grid_step = result_data['board'].get('grid_step_mm', 0.25)
    
    ax.set_xlim(bbox['x_min_mm'] - 2, bbox['x_max_mm'] + 2)
    ax.set_ylim(bbox['y_max_mm'] + 2, bbox['y_min_mm'] - 2)
    ax.set_aspect('equal')
    ax.set_title("Routing Result (Phase 2: EMC & Smoothing)")
    ax.grid(True, linestyle=':', alpha=0.3)

    # 1. Контур платы
    for e in parsed_data.get('edge_cuts', []):
        if e['type'] == 'line':
            ax.plot([e['x1_mm'], e['x2_mm']], [e['y1_mm'], e['y2_mm']], color='#2ecc71', linewidth=2, zorder=1)

    # 2. Пады
    for fp in parsed_data.get('footprints', []):
        for pad in fp['pads']:
            r = max(pad['width_mm'], pad['height_mm']) / 2.0
            if r == 0: r = 0.5
            color = '#e74c3c' if pad.get('net') else '#95a5a6'
            circ = Circle((pad['x_mm'], pad['y_mm']), r, facecolor=color, edgecolor='black', linewidth=0.5, alpha=0.5, zorder=2)
            ax.add_patch(circ)

    # 3. Трассы
    def to_mm(pt):
        x_mm = bbox['x_min_mm'] + pt[0] * grid_step
        y_mm = bbox['y_min_mm'] + pt[1] * grid_step
        return x_mm, y_mm, pt[2]

    # Создаем словарь ширин трасс
    net_widths = {}
    for n in result_data.get('nets', []):
        name = n.get('name', '')
        # Та же логика, что в to_router_json.py
        net_widths[n['id']] = 0.5 if ("GND" in name or "VCC" in name) else 0.25

    for net in result_data.get('nets', []):
        if not net.get('routed'): continue
        
        path = net.get('path', [])
        if not path: continue
        
        width_mm = net_widths.get(net['id'], 0.25)
        # Переводим мм в пункты для matplotlib (примерный коэффициент)
        lw = width_mm * 12.0 
        
        current_layer = path[0][2]
        segment_x = []
        segment_y = []
        
        for pt in path:
            x, y, layer = to_mm(pt)
            
            if layer != current_layer:
                if segment_x:
                    color = '#e67e22' if current_layer == 0 else '#8e44ad'
                    ax.plot(segment_x, segment_y, color=color, linewidth=lw, alpha=0.9, zorder=3, solid_capstyle='round')
                
                # Via
                ax.plot(x, y, marker='o', markersize=4 + lw, color='black', markeredgecolor='white', zorder=4)
                
                current_layer = layer
                segment_x = [x]
                segment_y = [y]
            else:
                segment_x.append(x)
                segment_y.append(y)
                
        if segment_x:
            color = '#e67e22' if current_layer == 0 else '#8e44ad'
            ax.plot(segment_x, segment_y, color=color, linewidth=lw, alpha=0.9, zorder=3, solid_capstyle='round')

    # Легенда
    leg = [
        mlines.Line2D([], [], color='#2ecc71', lw=2, label='Edge.Cuts'),
        mlines.Line2D([], [], color='#e74c3c', marker='o', linestyle='None', markersize=8, label='Pads'),
        mlines.Line2D([], [], color='#e67e22', lw=2, label='F.Cu (Top)'),
        mlines.Line2D([], [], color='#8e44ad', lw=2, label='B.Cu (Bottom)'),
        mlines.Line2D([], [], color='black', marker='o', linestyle='None', markersize=4, label='Via')
    ]
    ax.legend(handles=leg, loc='upper right')

    plt.tight_layout()
    fig.savefig(out_path, dpi=250, bbox_inches='tight')
    print(f"Saved: {out_path}")
    plt.close(fig)

def main():
    if len(sys.argv) < 4:
        print("Usage: python visualize_result.py parsed.json output.result.json output.png", file=sys.stderr)
        sys.exit(1)
        
    parsed = load_json(sys.argv[1])
    result = load_json(sys.argv[2])
    draw_result(parsed, result, sys.argv[3])

if __name__ == '__main__':
    main()