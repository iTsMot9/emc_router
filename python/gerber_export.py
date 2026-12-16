#!/usr/bin/env python3
"""
Генератор Gerber-файлов (RS-274X) из output.result.json.
Не требует установки KiCad или сторонних CAD.
"""
import json
import sys
import math
from pathlib import Path

def to_gerber_coord(val_mm):
    """Конвертация мм в целочисленный формат Gerber (4.6, умножаем на 1e6)"""
    return int(round(val_mm * 1000000))

def main():
    if len(sys.argv) < 4:
        print("Usage: python gerber_export.py parsed.json output.result.json output_dir", file=sys.stderr)
        sys.exit(1)
        
    parsed_file = sys.argv[1]
    result_file = sys.argv[2]
    out_dir = Path(sys.argv[3])
    out_dir.mkdir(parents=True, exist_ok=True)

    with open(parsed_file, 'r', encoding='utf-8') as f: parsed = json.load(f)
    with open(result_file, 'r', encoding='utf-8') as f: result = json.load(f)

    bbox = parsed['bbox_mm']
    grid_step = result['board'].get('grid_step_mm', 0.25)
    
    def to_mm(pt):
        x_mm = bbox['x_min_mm'] + pt[0] * grid_step
        y_mm = bbox['y_min_mm'] + pt[1] * grid_step
        return x_mm, y_mm

    layers = {0: "F_Cu", 1: "B_Cu"}
    gerber_data = {0: [], 1: []}
    drill_data = []

    # 1. Собираем данные по слоям
    for net in result.get('nets', []):
        if not net.get('routed'): continue
        width = net.get('width_mm', 0.25)
        path = net.get('path', [])
        
        for i in range(len(path) - 1):
            p1, p2 = path[i], path[i+1]
            x1, y1 = to_mm(p1)
            x2, y2 = to_mm(p2)
            
            if p1[2] != p2[2]:
                # Это Via
                drill_data.append((x1, y1))
            else:
                # Это дорожка
                layer = p1[2]
                gerber_data[layer].append((x1, y1, x2, y2, width))

    # 2. Функция генерации файла слоя
    def write_gerber(layer_idx, filename):
        lines = []
        lines.append("G04 EMC Router Generated Gerber*")
        lines.append("%FSLAX46Y46*%")
        lines.append("%MOMM*%")
        
        # Определяем апертуры (толщины дорожек)
        apertures = set(w for _, _, _, _, w in gerber_data[layer_idx])
        ap_dict = {}
        for i, w in enumerate(apertures):
            d_code = 10 + i
            ap_dict[w] = d_code
            lines.append(f"%ADD{d_code}C,{w:.4f}*%")
            
        lines.append("G01*")
        
        for x1, y1, x2, y2, w in gerber_data[layer_idx]:
            d_code = ap_dict[w]
            lines.append(f"D{d_code}*")
            lines.append(f"X{to_gerber_coord(x1)}Y{to_gerber_coord(y1)}D02*")
            lines.append(f"X{to_gerber_coord(x2)}Y{to_gerber_coord(y2)}D01*")
            
        lines.append("M02*")
        
        filepath = out_dir / f"Kursach_{filename}.gbr"
        filepath.write_text("\n".join(lines))
        print(f"Saved Gerber: {filepath}")

    # 3. Записываем Gerber для F.Cu и B.Cu
    write_gerber(0, "F_Cu")
    write_gerber(1, "B_Cu")

    # 4. Генерация файла сверловки (Excellon / Drill)
    drill_lines = []
    drill_lines.append("M48")
    drill_lines.append("FMAT,2")
    drill_lines.append("METRIC")
    drill_lines.append("T1C0.300") # Диаметр сверла 0.3 мм
    drill_lines.append("%")
    drill_lines.append("G90")
    drill_lines.append("G05")
    drill_lines.append("T1")
    
    # Убираем дубликаты отверстий
    unique_drills = list(set((round(x, 3), round(y, 3)) for x, y in drill_data))
    for x, y in unique_drills:
        drill_lines.append(f"X{x:.3f}Y{y:.3f}")
        
    drill_lines.append("T0")
    drill_lines.append("M30")
    
    drill_path = out_dir / "Kursach_PTH.drl"
    drill_path.write_text("\n".join(drill_lines))
    print(f"Saved Drill: {drill_path}")

if __name__ == '__main__':
    main()