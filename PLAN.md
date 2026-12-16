# PLAN.md — План реализации доработок EMC Router

## Правила работы агента

1. Каждый этап — отдельный блок работы. Следующий этап начинать только
   после приёмки текущего (все критерии выполнены).
2. Для каждой задачи давать полные листинги изменяемых файлов, либо
   точные указания: имя файла + что заменить (контекст «было/стало»).
   Если файл большой и меняется 1–2 строки — указывать функцию/блок,
   а не весь файл.
3. После каждого этапа — команды сборки и проверки (полностью, из
   корня проекта) + ожидаемый вывод.
4. Не менять API существующих функций без явного указания. Обратная
   совместимость CLI (./emc_router input.json output.json) сохраняется
   на всех этапах.
5. Если задача неоднозначна — задать уточняющий вопрос, не додумывать.
6. Все новые параметры имеют значения по умолчанию, чтобы старые
   команды запуска продолжали работать.

## Архитектура (кратко)

- C++17, CMake, nlohmann/json (локально в third_party/).
- Python 3.10+ для KiCad I/O и визуализации.
- Пайплайн:
  .kicad_pcb -> kicad_parser.py -> parsed.json
  -> to_router_json.py -> router_input.json
  -> C++ emc_router -> output.result.json
  -> kicad_writer.py -> .kicad_pcb
  -> gerber_export.py -> Gerber.
- Ядро: Grid (2 слоя), AStar (weighted, 4-связность + via),
  EMCMap (Gamma), HistoryMap (штрафы), Router (MST, сглаживание 45),
  ParallelRouter (декомпозиция), NetManager (сегменты).
- Параметры: RouterParams из data/emc_config.json, переопределяются CLI.

## Этапы

### Этап 1. CLI + JSON-конфиг (IO9, IO10) — ЗАВЕРШЁН
- [x] include/config.h, src/config.cpp
- [x] --input/--output/--config/--threads/--zones/--lambda2/--max-iter/--verbose/--help
- [x] data/emc_config.json (пример)
- [x] Обратная совместимость позиционных аргументов
- Критерии: --help работает; CLI переопределяет config; битый config ->
  ошибка с кодом 1; отсутствие config -> дефолты.

### Этап 2. ЭМС-модель (E2, E3, E4, E5, E6) — ПОЧТИ ЗАВЕРШЁН
- [x] E2: NetClass (HF/LF/PWR), k_type(i,j), автоклассификация в Python
  (GND/VCC/... -> PWR, CLK/USB/... -> HF).
- [x] E3: dir_sign, при противоположных токах dir_factor = 1.5.
- [x] E4: HistoryMap штрафует explored упавших цепей.
- [x] E5: calibration_mode (auto/manual), рост lambda2.
- [x] E6: r_emc, k_c, k_type из emc_config.json.
- [x] Диагональные сегменты в EMCMap::addSegment (H, V, D+, D-).
- [x] w_cells через реальный grid_step_mm.
- [ ] Осталось: убедиться, что при calibration_mode="auto" и
  gamma_max > threshold итерации меняют lambda2 и пути. Если нет —
  диагностика (см. раздел «Диагностика Этапа 2»).
- Критерии: gamma_max > 0 в итерационном режиме; при lambda2=500
  длина путей растёт; net_class есть в router_input.json.

### Этап 3. A*: L_крит, via-разрежение, порядок цепей (A5, A6, A13)
- [ ] A5 — мягкое ограничение L_крит:
  - В AStar состояние (Point, Direction) (или run_len в доп. карте).
  - При продолжении хода run_len++, иначе 1.
  - Если run_len > L_crit_cells — штраф lambda_L * (run_len - L_crit_cells)^2.
  - lambda_L в AStarConfig (дефолт 0.5), L_crit_cells в RouterParams (20).
- [ ] A6 — via-разрежение:
  - Карта via_count_ (в Grid или EMCMap). При markSegmentAsObstacle
    для via увеличивать счётчик в радиусе 3x3.
  - В AStar::stepCost для via: cost += via_cost + 5.0 * via_count.
  - Сброс via_count_ при grid_ = base_grid в итерациях.
- [ ] A13 — порядок цепей:
  - В Router::routeAll сортировать по priority, затем по числу пинов
    (убыв.), затем по длине манхэттена между крайними пинами (убыв.).
    Стратегия sort_strategy из RouterParams (priority|pins|length|mixed,
    дефолт mixed).
- Критерии: L_crit_cells=10 -> больше поворотов; via распределяются;
  sort_strategy=length меняет порядок.

### Этап 4. Router: MST, отступ от края, rip-up & reroute (A1, A2, A4)
- [ ] A1 — проверить/доделать MST (алгоритм Прима) в routeNet.
- [ ] A2 — отступ от края:
  - В to_router_json.py добавить «стенку» по периметру bbox
    с edge_margin_mm (дефолт 0.5).
  - В Router::routeNet не очищать ячейки у края.
- [ ] A4 — rip-up & reroute:
  - В routeIterative: если fails > 0, найти конфликтующую цепь,
    откатить её (удалить сегменты из nm_, очистить grid_),
    перетрассировать сначала упавшую, потом конфликтующую.
  - max_ripups из RouterParams (дефолт 3).
  - Rollback через Grid backup при неудаче.
- Критерии: цепь с 4 пинами -> 3 ребра MST; трасса не ближе
  edge_margin_mm к Edge.Cuts; rip-up перетрассирует конфликт.

### Этап 5. DRC-валидация (V1, V2, V3, V4, V5)
- [ ] V1 — проверка зазора после smoothPath; при нарушении откатить
  сглаживание для сегмента.
- [ ] V2 — пересечение трасс разных цепей (2D-отрезки).
- [ ] V3 — трасса на паде чужой цепи.
- [ ] V4 — связность всех пинов цепи (граф по сегментам). Если нет —
  RouteResult.success = false.
- [ ] V5 — DRCReport (структура, сериализация в output.result.json
  в секцию "drc", сводка в лог).
- Критерии: на корректной трассировке drc.violations пуст; искусственное
  нарушение -> violation в JSON; цепь с 3 пинами, где 1 не соединён ->
  success=false, violation disconnected_pin.

### Этап 6. Параллелизм: локальные карты, Halo, K зон (P1, P2, P3, P4, P7)
- [ ] P1 — локальные EMCMap/Grid на поток (убрать mutex
  из горячего пути).
- [ ] P2 — Halo-зоны (halo_r из RouterParams, дефолт 5). Поток
  читает Grid в halo-области соседей (только чтение).
- [ ] P3 — детерминированное слияние (сортировка результатов по net_id).
- [ ] P4 — num_zones зон (дефолт 2; сетка sqrt(K)xsqrt(K) или полосы).
- [ ] P7 — std::shared_mutex для emc_ (shared на чтение Gamma, unique
  на запись addSegment), барьер между итерациями.
- Критерии: threads=4, zones=4 на 200x200 — время меньше
  последовательной версии; повторный запуск даёт идентичный
  output.result.json; TSan: 0 data races.

### Этап 7. Итерации: сходимость, лучший результат, перетрассировка (I1, I2, I3, I4)
- [ ] I1 — реальная логика (проверить на плате, где с первого раза
  fails>0).
- [ ] I2 — критерий сходимости: fails==0 И gamma_max < threshold
  И delta_length < 5%.
- [ ] I3 — лучший результат по (fails, gamma_max, total_length).
- [ ] I4 — перетрассировка только конфликтных цепей
  (Router::routeSubset(std::vector<int> net_ids)).
- Критерии: на плате с узким местом итерация 1 -> fails>0, итерация 2 ->
  fails меньше; gamma_max убывает или стабилизируется; total_wire_length
  не растёт бесконечно.

### Этап 8. Полигоны и зоны как препятствия (A9, A12)
- [ ] A9 — в to_router_json.py растеризовать existing_zones в
  zones с net_id; в C++ читать zones и помечать ячейки как
  препятствия с net_id зоны (своя цепь может проходить). GND-полигон
  не блокирует GND-цепи.
- [ ] A12 — межзонные барьеры: boundary_penalty за приближение к
  границе зоны (радиус R_boundary = 3), zone_id_ в Grid.
- Критерии: плата с существующей зоной GND на B.Cu — трассы обходят
  (кроме GND); boundary_penalty=5.0 — трассы не прижимаются к границам.

### Этап 9. Gerber: корректный экспорт (IO1, IO3, IO4, IO5)
- [ ] IO1 — инверсия оси Y (y_gerber = bbox['y_max_mm'] - y_pcb),
  проверить в KiCad Gerber Viewer, что плата не перевёрнута.
- [ ] IO4 — Kursach-Edge_Cuts.gbr (линии контура из edge_cuts).
- [ ] IO3 — F_Mask, B_Mask (flash-апертуры падов + margin 0.1 мм),
  F_Silkscreen (линии F.SilkS из footprints[].lines).
- [ ] IO5 — drill: все THT-пады (drill_mm > 0) + via; разные
  диаметры -> разные T-коды.
- Критерии: KiCad Gerber Viewer — плата не перевёрнута, видны пады,
  маска, шелкография, контур, все отверстия; онлайн-вьювер принимает
  архив; число отверстий = THT-пады + via.

### Этап 10. Качество кода и рефакторинг (Q1, Q5, Q6)
- [ ] Q1 — дедупликация сегментов в pathToSegments; при
  full_path.insert проверять, что первая точка не дублирует последнюю.
- [ ] Q5 — убрать Grid backup = grid_; заменить на журнал изменений
  или snapshot()/restore().
- [ ] Q6 — юнит-тесты Catch2 (tests/test_astar.cpp, test_emc.cpp,
  test_router.cpp), enable_testing(), add_test().
- Критерии: ctest 100% зелёный; замер производительности до/после Q5;
  pathToSegments не дублирует.

## Порядок выполнения

Этап 1 (CLI+config) — ЗАВЕРШЁН
   |
Этап 2 (EMC) — осталось: авто-калибровка + диагностика
   |
Этап 3 (A*: L_крит, via, порядок)
   |
Этап 4 (Router: MST, edge, rip-up)
   |
Этап 5 (DRC)
   |
Этап 6 (Параллелизм)
   |
Этап 7 (Итерации)
   |
Этап 8 (Полигоны, барьеры)
   |
Этап 9 (Gerber) — можно параллельно с 6-7
   |
Этап 10 (Рефакторинг, тесты)

## Диагностика Этапа 2 (если gamma_max не реагирует на lambda2)

1. Проверить, что lambda2 растёт (печать lambda2 в лог итерации).
2. Проверить, что EMCMap::addSegment вызывается (счётчики
   total_segments_added, total_parallel_hits).
3. Если parallel_hits == 0 — увеличить r_emc (например, до 20).
4. Если parallel_hits > 0, но пути не меняются — на плате нет
   альтернативных маршрутов (нужна более плотная плата).

## Команды запуска (из корня проекта)

# Сборка
cd build && cmake .. && cmake --build . -j && cd ..

# Пайплайн
python python/to_router_json.py data/parsed/Kursach.parsed.json data/router/router_input.json
./build/emc_router --input data/router/router_input.json --output data/router/output.result.json --verbose
./build/emc_router --input data/router/router_input.json --output data/router/output.result.json --iterative --max-iter 5 --verbose
python python/visualize_result.py data/parsed/Kursach.parsed.json data/router/output.result.json data/images/Kursach_routed_emc.png

## Что НЕ делаем (отложено)

- Дифференциальные пары, межзонные виртуальные барьеры — если останется время.
- Тест на сложной плате — когда будет готова.
- Сравнение с эталоном.
- Документация/диплом (вне scope кода).