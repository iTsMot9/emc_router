#!/usr/bin/env python3
import json, sys, math
from pathlib import Path

def main():
    if len(sys.argv) < 3:
        print("Usage: python to_router_json.py input.parsed.json output_router_input.json", file=sys.stderr)
        sys.exit(1)

    inp, out = sys.argv[1], sys.argv[2]
    with open(inp, encoding='utf-8') as f:
        data = json.load(f)

    bbox = data['bbox_mm']
    board_w, board_h = bbox['width_mm'], bbox['height_mm']

    target_cells = 400
    step = max(board_w, board_h) / target_cells
    standard_steps = [0.05, 0.1, 0.127, 0.15, 0.2, 0.25, 0.3, 0.5, 1.0]
    grid_step = min(standard_steps, key=lambda x: abs(x - step))
    if grid_step < step:
        grid_step = next((s for s in standard_steps if s >= step), standard_steps[-1])

    cols, rows = int(math.ceil(board_w / grid_step)), int(math.ceil(board_h / grid_step))
    print(f"Grid: {cols}x{rows} cells, step: {grid_step} mm")

    clearance_mm = 0.3
    clearance_cells = max(1, int(math.ceil(clearance_mm / grid_step)))

    obstacles = set()

    def add_obs(x_mm, y_mm, r_mm, layer):
        cx = max(0, min(cols - 1, int(round((x_mm - bbox['x_min_mm']) / grid_step))))
        cy = max(0, min(rows - 1, int(round((y_mm - bbox['y_min_mm']) / grid_step))))
        r_cells = int(math.ceil(r_mm / grid_step)) + clearance_cells + 1
        for dy in range(-r_cells, r_cells + 1):
            for dx in range(-r_cells, r_cells + 1):
                if dx*dx + dy*dy <= r_cells*r_cells:
                    nx, ny = cx + dx, cy + dy
                    if 0 <= nx < cols and 0 <= ny < rows:
                        obstacles.add((nx, ny, layer))

    for fp in data['footprints']:
        for pad in fp['pads']:
            r_mm = max(pad['width_mm'], pad['height_mm']) / 2.0
            add_obs(pad['x_mm'], pad['y_mm'], r_mm, 0)
            add_obs(pad['x_mm'], pad['y_mm'], r_mm, 1)

    for seg in data['existing_segments']:
        layer = 0 if seg['layer'] == 'F.Cu' else 1
        length = math.hypot(seg['x2_mm']-seg['x1_mm'], seg['y2_mm']-seg['y1_mm'])
        steps = int(math.ceil(length / (grid_step/2)))
        for i in range(steps + 1):
            t = i / max(1, steps)
            x = seg['x1_mm'] + (seg['x2_mm']-seg['x1_mm'])*t
            y = seg['y1_mm'] + (seg['y2_mm']-seg['y1_mm'])*t
            add_obs(x, y, seg['width_mm']/2.0, layer)

    nets_out = []
    net_id_map, net_counter = {}, 0

    for net in data['nets']:
        net_name = net['name']
        if net_name not in net_id_map:
            net_id_map[net_name] = net_counter
            net_counter += 1

        pins, clear_cells = [], set()
        for fp in data['footprints']:
            for pad in fp['pads']:
                if pad.get('net') == net_name:
                    px = max(0, min(cols - 1, int(round((pad['x_mm'] - bbox['x_min_mm']) / grid_step))))
                    py = max(0, min(rows - 1, int(round((pad['y_mm'] - bbox['y_min_mm']) / grid_step))))
                    pins.append([px, py, 0])

                    r_mm = max(pad['width_mm'], pad['height_mm']) / 2.0
                    r_cells = int(math.ceil(r_mm / grid_step)) + clearance_cells + 2
                    for dy in range(-r_cells, r_cells + 1):
                        for dx in range(-r_cells, r_cells + 1):
                            if dx*dx + dy*dy <= r_cells*r_cells:
                                nx, ny = px + dx, py + dy
                                if 0 <= nx < cols and 0 <= ny < rows:
                                    clear_cells.add((nx, ny, 0))
                                    clear_cells.add((nx, ny, 1))

        if len(pins) >= 2:
            up = net_name.upper()
            is_power = any(kw in up for kw in ["GND", "VCC", "+5V", "+3V", "VDD", "PWR"])
            is_hf = any(kw in up for kw in ["CLK", "USB", "DATA", "TX", "RX", "SPI", "I2C"])
            if is_power:
                net_class = "PWR"
            elif is_hf:
                net_class = "HF"
            else:
                net_class = "LF"
            width = 0.5 if is_power else 0.25

            nets_out.append({
                "id": net_id_map[net_name],
                "name": net_name,
                "priority": 1,
                "width_mm": width,
                "net_class": net_class,
                "pins": pins,
                "clear_cells": [list(x) for x in clear_cells]
            })

    with open(out, 'w', encoding='utf-8') as f:
        json.dump({
            "board": {"width": cols, "height": rows, "layers": 2, "grid_step_mm": grid_step},
            "obstacles": [list(x) for x in obstacles],
            "nets": nets_out
        }, f, indent=2)

    print(f"  Obstacles : {len(obstacles)}\n  Nets      : {len(nets_out)}")

if __name__ == '__main__':
    main()