#!/usr/bin/env python3
"""
Injects routed traces and a GND polygon into a .kicad_pcb file.
"""
import json
import sys
import uuid
from pathlib import Path

def main():
    if len(sys.argv) < 5:
        print("Usage: python kicad_writer.py input.kicad_pcb parsed.json output.result.json output.kicad_pcb", file=sys.stderr)
        sys.exit(1)
        
    in_pcb = sys.argv[1]
    parsed_json = sys.argv[2]
    result_json = sys.argv[3]
    out_pcb = sys.argv[4]

    print(f"Reading {in_pcb}...")
    with open(in_pcb, 'r', encoding='utf-8') as f:
        pcb_text = f.read()

    with open(parsed_json, 'r', encoding='utf-8') as f:
        parsed = json.load(f)
    with open(result_json, 'r', encoding='utf-8') as f:
        result = json.load(f)

    bbox = parsed['bbox_mm']
    grid_step = result['board'].get('grid_step_mm', 0.25)
    
    def to_mm(pt):
        x_mm = bbox['x_min_mm'] + pt[0] * grid_step
        y_mm = bbox['y_min_mm'] + pt[1] * grid_step
        return x_mm, y_mm

    new_items = []
    
    # 1. Генерируем трассы и via
    for net in result.get('nets', []):
        if not net.get('routed'): continue
        
        net_name = net.get('name', '')
        width = net.get('width_mm', 0.25)
        path = net.get('path', [])
        
        if not path: continue

        for i in range(len(path) - 1):
            p1, p2 = path[i], path[i+1]
            x1, y1 = to_mm(p1)
            x2, y2 = to_mm(p2)
            uid = str(uuid.uuid4())
            
            if p1[2] != p2[2]:
                new_items.append(
                    f'  (via (at {x1:.4f} {y1:.4f}) (size 0.6) (drill 0.3) '
                    f'(layers "F.Cu" "B.Cu") (net "{net_name}") (uuid "{uid}"))'
                )
            else:
                layer_name = "F.Cu" if p1[2] == 0 else "B.Cu"
                new_items.append(
                    f'  (segment (start {x1:.4f} {y1:.4f}) (end {x2:.4f} {y2:.4f}) '
                    f'(width {width}) (layer "{layer_name}") (net "{net_name}") (uuid "{uid}"))'
                )

    # 2. Генерируем GND-полигон на слое B.Cu
    print("Generating GND polygon on B.Cu...")
    x_min, x_max = bbox['x_min_mm'], bbox['x_max_mm']
    y_min, y_max = bbox['y_min_mm'], bbox['y_max_mm']
    
    # Отступаем от края платы на 0.5 мм (clearance)
    margin = 0.5
    gx1, gy1 = x_min + margin, y_min + margin
    gx2, gy2 = x_max - margin, y_max - margin

    zone_uuid = str(uuid.uuid4())
    
    gnd_zone = f'''  (zone (net 0) (net_name "GND") (layer "B.Cu") (uuid "{zone_uuid}")
    (hatch edge 0.5)
    (connect_pads (clearance 0.2))
    (min_thickness 0.25)
    (fill yes (thermal_gap 0.3) (thermal_bridge_width 0.3))
    (polygon
      (pts
        (xy {gx1:.4f} {gy1:.4f})
        (xy {gx2:.4f} {gy1:.4f})
        (xy {gx2:.4f} {gy2:.4f})
        (xy {gx1:.4f} {gy2:.4f})
      )
    )
  )'''
    
    new_items.append(gnd_zone)

    print(f"Generated {len(new_items)} items (traces + vias + GND zone).")

    # Вставляем перед закрывающей скобкой
    last_paren_idx = pcb_text.rfind(')')
    if last_paren_idx == -1:
        print("Error: Could not find closing parenthesis in PCB file.")
        sys.exit(1)

    out_text = pcb_text[:last_paren_idx] + "\n".join(new_items) + "\n" + pcb_text[last_paren_idx:]

    with open(out_pcb, 'w', encoding='utf-8') as f:
        f.write(out_text)

    print(f"Successfully saved: {out_pcb}")

if __name__ == '__main__':
    main()