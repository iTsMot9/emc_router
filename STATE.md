# STATE.md — Текущее состояние EMC Router

## Структура проекта

emc_router/
├── CMakeLists.txt
├── third_party/nlohmann/json.hpp
├── include/
│   ├── types.h           — Point(x,y,layer), Direction, Segment, Net, NetClass
│   ├── grid.h            — Grid (2 слоя, obstacles с net_id, getNeighbors)
│   ├── astar.h           — AStar (weighted, via, EMCMap/HistoryMap hooks)
│   ├── net.h             — NetManager (nets, segments, grid_step_mm)
│   ├── router.h          — Router (routeNet, routeAll, routeIterative)
│   ├── emc_model.h       — EMCConfig, EMCMap, HistoryMap
│   ├── parallel_router.h — ParallelRouter (декомпозиция, mutex)
│   ├── result_json.h     — ResultJSON::write
│   ├── io.h              — IO (cfg-формат, legacy)
│   └── config.h          — RouterParams, CliOptions, parseCli, printHelp
├── src/
│   ├── grid.cpp
│   ├── astar.cpp
│   ├── net.cpp
│   ├── router.cpp
│   ├── emc_model.cpp
│   ├── parallel_router.cpp
│   ├── result_json.cpp
│   ├── io.cpp
│   ├── config.cpp
│   └── main.cpp
├── python/
│   ├── kicad_parser.py       — .kicad_pcb -> parsed.json (с поворотами)
│   ├── to_router_json.py     — parsed.json -> router_input.json
│   ├── visualize_board.py    — parsed.json -> PNG (плата)
│   ├── visualize_result.py   — parsed.json + output.result.json -> PNG
│   ├── kicad_writer.py       — output.result.json -> .kicad_pcb (+ GND-зона)
│   ├── gerber_export.py      — output.result.json -> Gerber + drill
│   └── requirements.txt      — sexpdata, matplotlib
└── data/
    ├── input/Kursach.kicad_pcb
    ├── parsed/Kursach.parsed.json
    ├── router/router_input.json
    ├── router/output.result.json
    ├── output/Kursach_routed.kicad_pcb
    ├── output/gerber/
    ├── images/
    └── emc_config.json

## Пайплайн (полный)

Kursach.kicad_pcb
  -> python/kicad_parser.py -> Kursach.parsed.json
  -> python/to_router_json.py -> router_input.json
  -> ./build/emc_router -> output.result.json
  -> python/kicad_writer.py -> Kursach_routed.kicad_pcb
  -> python/gerber_export.py -> data/output/gerber/*.gbr + *.drl
  -> python/visualize_result.py -> PNG

## Что реализовано

### C++ ядро
- Grid (2 слоя F.Cu/B.Cu): isPassable(p, net_id) — своя цепь проходит,
  чужая — нет. setObstacle(p, net_id), clearObstacle(p).
- AStar: weighted A*, 4-связность + via (20.0), closed_set + lazy
  deletion, came_from, explored_. stepCost: planar=1.0,
  via=via_cost, + lambda2 * emc.getGamma(to), + history.getPenalty(to).
- EMCMap: addSegment(seg, w_cells, net_class) — параллельные
  H/V/D+/D- сегменты, k_c(s/w), k_type(i,j), dir_factor=1.5,
  L_ref, r_emc. getGamma(p), getMaxGamma(), reset().
- HistoryMap: addPenalty, getPenalty, decay, reset.
- Router:
  - routeNet: MST (Прим), clear_cells падов, A* для каждого ребра,
    smoothPath (45+90, Брезенхем), markSegmentAsObstacle (3x3),
    commitRoute, emc.addSegment. При неудаче — Grid backup rollback,
    result.explored заполнен.
  - routeAll: сортировка по priority.
  - routeIterative(max_iter, params): цикл, history.decay(0.8),
    lambda2 растёт (auto: fails>0 x1.3, gamma_max>threshold x1.2;
    manual: fails>0 x1.5), лучший результат по (fails, gamma_max, len).
- ParallelRouter: 2 зоны (левая/правая по X), std::async,
  std::mutex на routeNet, crossing-цепи последовательно.
- NetManager: nets_, segments_, grid_step_mm, pathToSegments,
  totalWireLength, clearRoutes.
- ResultJSON: board, nets (с width_mm, routed, path),
  segments, metrics.
- config: RouterParams, loadFromFile (JSON), parseCli, printHelp.

### Python
- kicad_parser.py: парсинг .kicad_pcb (S-expr через sexpdata),
  footprint с учётом поворота, пады, сегменты, via, зоны, Edge.Cuts, bbox.
- to_router_json.py: авто-шаг сетки (0.25 мм), растеризация
  падов/сегментов (clearance 0.3 мм), clear_cells, net_class
  (PWR/HF/LF), width_mm (0.5 PWR / 0.25 сигнал).
- visualize_board.py: плата (контур, пады, контуры footprint).
- visualize_result.py: трассы F.Cu/B.Cu, via, разная толщина, легенда.
- kicad_writer.py: вставка (segment ...) и (via ...), GND-зона
  на B.Cu (полигон по bbox с margin 0.5 мм).
- gerber_export.py: базовый Gerber (F_Cu, B_Cu) + drill (via).
  Известные проблемы: ось Y не инвертирована (перевёрнуто), нет
  падов/маски/шелкографии/outline, drill только для via.

### Конфиг (data/emc_config.json)

{
  "planar_step_cost": 1.0,
  "via_cost": 20.0,
  "lambda2": 10.0,
  "lambda_L": 0.5,
  "L_crit_cells": 20,
  "L_ref": 20.0,
  "r_emc": 5,
  "k_c": [0.35, 0.15, 0.08, 0.05, 0.02],
  "k_type": [1.0, 0.5, 0.1, 0.3, 0.05, 0.0],
  "calibration_mode": "manual",
  "gamma_max_threshold": 1.0,
  "max_iterations": 5,
  "max_ripups": 3,
  "edge_margin_mm": 0.5,
  "clearance_mm": 0.3,
  "sort_strategy": "mixed",
  "num_threads": 2,
  "num_zones": 2,
  "halo_r": 5,
  "boundary_penalty": 5.0,
  "width_signal_mm": 0.25,
  "width_power_mm": 0.5
}

## Что работает (проверено)

- Парсинг KiCad 10 .kicad_pcb (Kursach: 80x45 мм, 21 footprint,
  12 nets, 42 pads, 4 segments, 0 zones, 0 vias).
- Визуализация платы (пады на местах, повороты учтены).
- Трассировка 12/12 цепей (parallel mode, 35-42 мс).
- Итерационный режим: [Iteration 1] routed 12/12 gamma_max=0.75645 len=1430.61
  (при r_emc=20, lambda2=50).
- Запись обратно в .kicad_pcb (открывается в KiCad, трассы видны,
  GND-зона на B.Cu).
- Gerber генерируется (открывается в KiCad Gerber Viewer, но перевёрнут).
- CLI: --help, --input/--output/--config/--threads/--zones/--lambda2/--max-iter/--verbose/--iterative.
- Конфиг из JSON, CLI переопределяет, битый конфиг -> ошибка.

## Что НЕ работает / известные проблемы

1. gamma_max = 0 при r_emc = 5 — на Kursach трассы далеко,
   параллельных пар нет. При r_emc = 20 gamma_max = 0.75645.
2. Итерации не меняют пути при calibration_mode = "manual" и
   fails = 0. При auto и gamma_max > threshold lambda2 должен
   расти — проверить (нужна печать lambda2 в логе).
3. Параллелизм без ускорения — mutex сериализует routeNet.
   Нужны локальные EMCMap/Grid (Этап 6).
4. Gerber перевёрнут по Y; нет падов, маски, шелкографии, outline;
   drill только для via (Этап 9).
5. L_крит не реализован (Этап 3, A5).
6. Via-разрежение не реализовано (Этап 3, A6).
7. Порядок цепей — только по priority (Этап 3, A13).
8. Rip-up & reroute не реализован (Этап 4, A4).
9. DRC-валидация отсутствует (Этап 5).
10. Полигоны как препятствия — не учитываются (Этап 8, A9).
11. Межзонные барьеры — не реализованы (Этап 8, A12).
12. Grid backup = grid_ — тяжёлая копия на каждую цепь (Этап 10, Q5).
13. Дубликаты сегментов в pathToSegments (Этап 10, Q1).
14. Юнит-тестов нет (Этап 10, Q6).
15. U-петли на цепях с 3+ пинами — MST внедрён, визуально не проверено.
16. kicad_writer.py: net-номера не объявлены в заголовке .kicad_pcb.

## Команды сборки и запуска

# Сборка
cd build && cmake .. && cmake --build . -j && cd ..

# Пайплайн
python python/kicad_parser.py data/input/Kursach.kicad_pcb data/parsed/Kursach.parsed.json
python python/to_router_json.py data/parsed/Kursach.parsed.json data/router/router_input.json
./build/emc_router --input data/router/router_input.json --output data/router/output.result.json --verbose
python python/visualize_result.py data/parsed/Kursach.parsed.json data/router/output.result.json data/images/Kursach_routed_emc.png
python python/kicad_writer.py data/input/Kursach.kicad_pcb data/parsed/Kursach.parsed.json data/router/output.result.json data/output/Kursach_routed.kicad_pcb
python python/gerber_export.py data/parsed/Kursach.parsed.json data/router/output.result.json data/output/gerber

# Итерационный режим
./build/emc_router --input data/router/router_input.json --output data/router/output.result.json --iterative --max-iter 5 --verbose

# CLI-переопределения
./build/emc_router --input ... --output ... --lambda2 25 --threads 4 --verbose

## Следующий шаг (по PLAN.md)

Этап 2 — закрыть остаток: убедиться, что при calibration_mode="auto"
и gamma_max > gamma_max_threshold итерации меняют lambda2 и пути.
Если нет — диагностика (счётчики в EMCMap, печать lambda2 в логе).
После этого — Этап 3 (A5 L_крит, A6 via-разрежение, A13 порядок цепей).