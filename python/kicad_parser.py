#!/usr/bin/env python3
"""
Parse KiCad 7/8/9/10 .kicad_pcb files.
"""
import json
import sys
from pathlib import Path
from collections import defaultdict

try:
    import sexpdata
except ImportError:
    print("ERROR: sexpdata not installed. Run: pip install -r python/requirements.txt", file=sys.stderr)
    sys.exit(1)

def sym(x): return x.value() if isinstance(x, sexpdata.Symbol) else None
def is_list(x): return isinstance(x, list)
def head(node): return sym(node[0]) if is_list(node) and len(node) > 0 else None
def children(node, key): return [c for c in node if head(c) == key] if is_list(node) else []
def child(node, key): return next((c for c in children(node, key)), None)
def to_float(x): return float(x)
def to_str(x): return x.value() if isinstance(x, sexpdata.Symbol) else str(x)

def parse_general(tree):
    g = child(tree, 'general')
    if not g: return {}
    out = {}
    t = child(g, 'thickness')
    if t: out['thickness_mm'] = to_float(t[1])
    return out

def parse_layers(tree):
    layers_node = child(tree, 'layers')
    if not layers_node: return {}
    result = {}
    for layer in layers_node[1:]:
        if is_list(layer) and len(layer) >= 2:
            result[to_str(layer[1])] = {'num': layer[0], 'type': to_str(layer[2]) if len(layer) > 2 else ''}
    return result

def parse_copper_layers(tree):
    layers = parse_layers(tree)
    copper = [(info['num'], name) for name, info in layers.items() if info.get('type') == 'signal' and 'Cu' in name]
    copper.sort()
    return [name for _, name in copper]

def parse_setup_origin(tree):
    setup = child(tree, 'setup')
    if not setup: return [0.0, 0.0]
    aux = child(setup, 'aux_axis_origin')
    return [to_float(aux[1]), to_float(aux[2])] if aux else [0.0, 0.0]

def parse_pad(pad_node):
    if len(pad_node) < 4: return None
    at = child(pad_node, 'at')
    if not at: return None
    x, y = to_float(at[1]), to_float(at[2])
    size = child(pad_node, 'size')
    w = h = 0.0
    if size:
        w = to_float(size[1])
        h = to_float(size[2]) if len(size) > 2 else w
    drill_node = child(pad_node, 'drill')
    drill = None
    if drill_node and len(drill_node) > 1:
        try: drill = to_float(drill_node[1])
        except (ValueError, TypeError): pass
    net_node = child(pad_node, 'net')
    net = to_str(net_node[1]) if net_node and len(net_node) > 1 else None
    
    return {
        'number': to_str(pad_node[1]),
        'type': to_str(pad_node[2]),
        'shape': to_str(pad_node[3]),
        'x_mm': x, 'y_mm': y,
        'width_mm': w, 'height_mm': h, 'drill_mm': drill,
        'net': net
    }

import math  # добавьте в начало файла, если нет

def parse_footprint(fp_node):
    ref = value = ''
    for prop in children(fp_node, 'property'):
        if len(prop) >= 3:
            pname, pval = to_str(prop[1]), to_str(prop[2])
            if pname == 'Reference': ref = pval
            elif pname == 'Value': value = pval
            
    at = child(fp_node, 'at')
    fp_x = to_float(at[1]) if at else 0.0
    fp_y = to_float(at[2]) if at else 0.0
    fp_angle = to_float(at[3]) if len(at) > 3 else 0.0  # Угол поворота компонента
    
    theta = math.radians(fp_angle)
    cos_a = math.cos(theta)
    sin_a = math.sin(theta)
    
    pads = []
    for pad_node in children(fp_node, 'pad'):
        p = parse_pad(pad_node)
        if p:
            # Применяем поворот к локальным координатам пада и переносим в глобальные
            px, py = p['x_mm'], p['y_mm']
            p['x_mm'] = fp_x + px * cos_a + py * sin_a
            p['y_mm'] = fp_y - px * sin_a + py * cos_a
            p['footprint_ref'] = ref
            pads.append(p)
            
    # Парсим линии контура (SilkS / Courtyard) для визуализации
    fp_lines = []
    for line in children(fp_node, 'fp_line'):
        start = child(line, 'start')
        end = child(line, 'end')
        layer = child(line, 'layer')
        if start and end and layer:
            fp_lines.append({
                'x1_mm': to_float(start[1]), 'y1_mm': to_float(start[2]),
                'x2_mm': to_float(end[1]), 'y2_mm': to_float(end[2]),
                'layer': to_str(layer[1])
            })

    return {
        'ref': ref, 'value': value, 
        'x_mm': fp_x, 'y_mm': fp_y, 'angle': fp_angle,
        'pads': pads, 'lines': fp_lines
    }

def parse_segment(seg_node):
    start, end = child(seg_node, 'start'), child(seg_node, 'end')
    width, layer = child(seg_node, 'width'), child(seg_node, 'layer')
    net = child(seg_node, 'net')
    if not (start and end and width and layer): return None
    return {
        'x1_mm': to_float(start[1]), 'y1_mm': to_float(start[2]),
        'x2_mm': to_float(end[1]), 'y2_mm': to_float(end[2]),
        'width_mm': to_float(width[1]),
        'layer': to_str(layer[1]),
        'net': to_str(net[1]) if net else None
    }

def parse_via(via_node):
    at, size, drill, layers, net = (child(via_node, k) for k in ['at','size','drill','layers','net'])
    if not (at and size): return None
    return {
        'x_mm': to_float(at[1]), 'y_mm': to_float(at[2]),
        'size_mm': to_float(size[1]),
        'drill_mm': to_float(drill[1]) if drill else None,
        'layers': [to_str(l) for l in layers[1:]] if layers else [],
        'net': to_str(net[1]) if net else None
    }

def parse_gr_line(node):
    start, end, layer = child(node, 'start'), child(node, 'end'), child(node, 'layer')
    if not (start and end and layer): return None
    return {'type': 'line', 'x1_mm': to_float(start[1]), 'y1_mm': to_float(start[2]),
            'x2_mm': to_float(end[1]), 'y2_mm': to_float(end[2]), 'layer': to_str(layer[1])}

def parse_gr_arc(node):
    start, mid, end, layer = (child(node, k) for k in ['start','mid','end','layer'])
    if not (start and mid and end and layer): return None
    return {'type': 'arc', 'x1_mm': to_float(start[1]), 'y1_mm': to_float(start[2]),
            'xm_mm': to_float(mid[1]), 'ym_mm': to_float(mid[2]),
            'x2_mm': to_float(end[1]), 'y2_mm': to_float(end[2]), 'layer': to_str(layer[1])}

def parse_edge_cuts(tree):
    result = []
    for node in tree:
        if is_list(node):
            h = head(node)
            if h == 'gr_line':
                g = parse_gr_line(node)
                if g and g['layer'] == 'Edge.Cuts': result.append(g)
            elif h == 'gr_arc':
                g = parse_gr_arc(node)
                if g and g['layer'] == 'Edge.Cuts': result.append(g)
    return result

def parse_zone(zone_node):
    layer, net = child(zone_node, 'layer'), (child(zone_node, 'net_name') or child(zone_node, 'net'))
    polygon = child(zone_node, 'polygon')
    pts = []
    if polygon:
        pts_node = child(polygon, 'pts')
        if pts_node:
            for pt in children(pts_node, 'xy'):
                if len(pt) >= 3: pts.append([to_float(pt[1]), to_float(pt[2])])
    return {'layer': to_str(layer[1]) if layer else None,
            'net': to_str(net[1]) if net else None, 'points': pts}

def parse_kicad_pcb(path):
    text = Path(path).read_text(encoding='utf-8')
    tree = sexpdata.loads(text)
    if head(tree) != 'kicad_pcb': raise ValueError(f"Not a kicad_pcb file: root = {head(tree)}")

    footprints = [parse_footprint(fp) for fp in children(tree, 'footprint')]
    segments = [g for g in (parse_segment(s) for s in children(tree, 'segment')) if g]
    vias = [g for g in (parse_via(v) for v in children(tree, 'via')) if g]
    zones = [parse_zone(z) for z in children(tree, 'zone')]
    edge = parse_edge_cuts(tree)

    net_to_pads = defaultdict(list)
    for fp in footprints:
        for pad in fp['pads']:
            if pad['net']:
                pad_id = f"{fp['ref']}.{pad['number']}"
                pad['id'] = pad_id
                net_to_pads[pad['net']].append(pad_id)
            else:
                pad['id'] = f"{fp['ref']}.{pad['number']}"

    nets = [{'name': name, 'pad_ids': ids} for name, ids in net_to_pads.items()]

    return {
        'board': {
            'thickness_mm': parse_general(tree).get('thickness_mm', 0.0),
            'copper_layers': parse_copper_layers(tree),
            'origin_mm': parse_setup_origin(tree),
        },
        'edge_cuts': edge, 'footprints': footprints, 'nets': nets,
        'existing_segments': segments, 'existing_vias': vias, 'existing_zones': zones,
    }

def compute_bbox(result):
    xs, ys = [], []
    for e in result['edge_cuts']:
        if 'x1_mm' in e:
            xs += [e['x1_mm'], e['x2_mm']]; ys += [e['y1_mm'], e['y2_mm']]
        if 'xm_mm' in e:
            xs.append(e['xm_mm']); ys.append(e['ym_mm'])
    if not xs:
        for fp in result['footprints']:
            for p in fp['pads']:
                xs.append(p['x_mm']); ys.append(p['y_mm'])
        if xs:
            xs = [min(xs) - 5, max(xs) + 5]; ys = [min(ys) - 5, max(ys) + 5]
    if xs:
        return {
            'x_min_mm': min(xs), 'x_max_mm': max(xs),
            'y_min_mm': min(ys), 'y_max_mm': max(ys),
            'width_mm': max(xs) - min(xs), 'height_mm': max(ys) - min(ys)
        }
    return None

def main():
    if len(sys.argv) < 2:
        print("Usage: python kicad_parser.py input.kicad_pcb [output.json]", file=sys.stderr)
        sys.exit(1)
    inp = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else str(Path(inp).with_suffix('.parsed.json'))

    print(f"Parsing {inp} ...")
    result = parse_kicad_pcb(inp)
    result['bbox_mm'] = compute_bbox(result)

    b, bbox = result['board'], result['bbox_mm'] or {}
    print(f"  Copper layers : {b['copper_layers']}")
    print(f"  Footprints    : {len(result['footprints'])}")
    print(f"  Nets          : {len(result['nets'])}")
    print(f"  Pads (total)  : {sum(len(fp['pads']) for fp in result['footprints'])}")
    print(f"  Edge.Cuts     : {len(result['edge_cuts'])} items")
    print(f"  Segments      : {len(result['existing_segments'])}")
    print(f"  Vias          : {len(result['existing_vias'])}")
    print(f"  Zones         : {len(result['existing_zones'])}")
    if bbox:
        print(f"  Board bbox    : {bbox['width_mm']:.2f} x {bbox['height_mm']:.2f} mm")

    Path(out).write_text(json.dumps(result, indent=2, ensure_ascii=False), encoding='utf-8')
    print(f"\nSaved: {out}")

if __name__ == '__main__':
    main()