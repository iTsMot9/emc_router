#include "astar.h"
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <iostream>

/**
 * @brief Конструктор алгоритма A*
 */
AStar::AStar(const Grid* grid) : grid_(grid) {
    if (!grid_) {
        throw std::invalid_argument("Grid pointer cannot be null");
    }
}

/**
 * @brief Эвристическая функция (Манхэттенское расстояние)
 */
double AStar::heuristic(Point a, Point b) const {
    return static_cast<double>(a.manhattanDistance(b));
}

/**
 * @brief Восстановление пути от конечной точки к начальной
 */
std::vector<Point> AStar::reconstructPath(Node* current) {
    std::vector<Point> path;
    
    // Идём от конечного узла к начальному через указатели parent
    while (current != nullptr) {
        path.push_back(current->pos);
        current = current->parent;
    }
    
    // Путь получается от цели к старту, поэтому разворачиваем его
    std::reverse(path.begin(), path.end());
    
    return path;
}

/**
 * @brief Поиск кратчайшего пути между двумя точками
 */
PathResult AStar::findPath(Point start, Point goal) {
    // Очищаем список исследованных узлов
    explored_nodes_.clear();

    // Проверка валидности входных данных
    if (!grid_->isInBounds(start) || !grid_->isInBounds(goal)) {
        std::cerr << "Error: Start or goal point is out of bounds\n";
        return PathResult();
    }

    if (!grid_->isPassable(start) || !grid_->isPassable(goal)) {
        std::cerr << "Error: Start or goal point is not passable\n";
        return PathResult();
    }

    // Приоритетная очередь (min-heap) для хранения открытых узлов
    // Используем std::greater<Node> для получения min-heap вместо max-heap
    auto cmp = [](const Node* left, const Node* right) {
        return left->f_cost() > right->f_cost();
    };
    std::priority_queue<Node*, std::vector<Node*>, decltype(cmp)> open_set(cmp);

    // Хеш-таблица для хранения всех созданных узлов (для освобождения памяти)
    std::unordered_map<Point, Node*, PointHash> all_nodes;

    // Хеш-таблица для хранения стоимости g_cost для каждой точки
    std::unordered_map<Point, double, PointHash> g_costs;

    // Множество для быстрого поиска точек в открытом списке
    std::unordered_set<Point, PointHash> open_set_set;

    // Создаём стартовый узел
    Node* start_node = new Node(start, 0.0, heuristic(start, goal));
    all_nodes[start] = start_node;
    g_costs[start] = 0.0;
    open_set.push(start_node);
    open_set_set.insert(start);

    int nodes_explored = 0;

    // Основной цикл алгоритма A*
    while (!open_set.empty()) {
        // Извлекаем узел с минимальной f_cost
        Node* current = open_set.top();
        open_set.pop();
        open_set_set.erase(current->pos);

        nodes_explored++;
        explored_nodes_.push_back(current->pos);

        // Проверка: достигли ли мы цели?
        if (current->pos == goal) {
            // Восстанавливаем путь
            std::vector<Point> path = reconstructPath(current);
            double total_cost = current->g_cost;

            // Освобождаем память
            for (auto& pair : all_nodes) {
                delete pair.second;
            }

            return PathResult(path, total_cost, nodes_explored);
        }

        // Раскрываем текущий узел: рассматриваем всех соседей
        std::vector<Point> neighbors = grid_->getNeighbors(current->pos);

        for (const Point& neighbor_pos : neighbors) {
            // Вычисляем стоимость перехода (1.0 для каждого шага)
            double tentative_g = current->g_cost + 1.0;

            // Проверяем, есть ли уже этот сосед в g_costs
            bool in_g_costs = (g_costs.find(neighbor_pos) != g_costs.end());

            // Если соседа нет в g_costs или найден лучший путь
            if (!in_g_costs || tentative_g < g_costs[neighbor_pos]) {
                // Запоминаем лучшую стоимость
                g_costs[neighbor_pos] = tentative_g;

                // Создаём новый узел для соседа
                double h = heuristic(neighbor_pos, goal);
                Node* neighbor_node = new Node(neighbor_pos, tentative_g, h, current);
                
                // Сохраняем узел в all_nodes (для освобождения памяти)
                // Если узел уже существовал, удаляем старый
                if (all_nodes.find(neighbor_pos) != all_nodes.end()) {
                    delete all_nodes[neighbor_pos];
                }
                all_nodes[neighbor_pos] = neighbor_node;

                // Добавляем соседа в открытую очередь
                open_set.push(neighbor_node);
                open_set_set.insert(neighbor_pos);
            }
        }
    }

    // Путь не найден
    // Освобождаем память
    for (auto& pair : all_nodes) {
        delete pair.second;
    }

    return PathResult();
}

