#include "astar.h"
#include <iostream>

/**
 * @brief Конструктор алгоритма
 */
AStar::AStar(const Grid* grid) : grid_(grid), nodes_expanded_(0), path_length_(0) {
    if (grid == nullptr) {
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
 * @brief Восстановление пути от цели к старту
 */
std::vector<Point> AStar::reconstructPath(Node* current) {
    std::vector<Point> path;
    
    // Идём от текущего узла к старту через parent
    while (current != nullptr) {
        path.push_back(current->pos);
        current = current->parent;
    }
    
    // Переворачиваем путь, чтобы он шёл от старта к цели
    std::reverse(path.begin(), path.end());
    
    return path;
}

/**
 * @brief Очистка внутренних структур данных
 */
void AStar::clear() {
    nodes_expanded_ = 0;
    path_length_ = 0;
}

/**
 * @brief Поиск пути от старта до цели
 */
std::vector<Point> AStar::findPath(Point start, Point goal) {
    // Очистка статистики
    clear();

    // Проверка валидности точек
    if (!grid_->isInBounds(start) || !grid_->isInBounds(goal)) {
        std::cerr << "AStar: Start or goal is out of bounds\n";
        return {};
    }

    if (!grid_->isPassable(start) || !grid_->isPassable(goal)) {
        std::cerr << "AStar: Start or goal is not passable\n";
        return {};
    }

    // Если старт и цель совпадают
    if (start == goal) {
        return {start};
    }

    // Инициализация структур данных
    PriorityQueue open_set;  // Frontier (узлы для исследования)
    CostMap g_cost;          // Стоимость пути от старта до узла
    ParentMap came_from;     // Родительский узел для каждого узла
    ClosedSet closed_set;    // Уже обработанные узлы

    // Начальный узел
    g_cost[start] = 0.0;
    open_set.push({start, heuristic(start, goal)});

    // Хранилище для узлов (чтобы можно было обращаться по указателю)
    std::unordered_map<Point, Node, PointHash> node_storage;
    node_storage[start] = Node(start, 0.0, heuristic(start, goal));

    // Основной цикл алгоритма
    while (!open_set.empty()) {
        // Извлекаем узел с минимальным f_cost
        PriorityQueueNode current_pqn = open_set.top();
        open_set.pop();
        
        Point current_pos = current_pqn.pos;

        // Если достигли цели
        if (current_pos == goal) {
            // Восстанавливаем путь
            Node* current_node = &node_storage[current_pos];
            std::vector<Point> path = reconstructPath(current_node);
            
            path_length_ = static_cast<int>(path.size());
            return path;
        }

        // Пропускаем, если уже обработан
        if (closed_set.count(current_pos) > 0) {
            continue;
        }

        // Помечаем как обработанный
        closed_set.insert(current_pos);
        nodes_expanded_++;

        // Получаем текущий узел
        Node& current_node = node_storage[current_pos];

        // Исследуем всех соседей
        std::vector<Point> neighbors = grid_->getNeighbors(current_pos);
        
        for (const Point& neighbor_pos : neighbors) {
            // Пропускаем, если уже обработан
            if (closed_set.count(neighbor_pos) > 0) {
                continue;
            }

            // Вычисляем стоимость пути до соседа
            // В нашем случае каждый шаг стоит 1.0
            double tentative_g = g_cost[current_pos] + 1.0;

            // Если нашли лучший путь или это первый визит
            if (g_cost.find(neighbor_pos) == g_cost.end() || 
                tentative_g < g_cost[neighbor_pos]) {
                
                // Обновляем данные
                g_cost[neighbor_pos] = tentative_g;
                came_from[neighbor_pos] = current_pos;

                double h = heuristic(neighbor_pos, goal);
                double f = tentative_g + h;

                // Создаём узел
                Node* parent_node = &node_storage[current_pos];
                node_storage[neighbor_pos] = Node(neighbor_pos, tentative_g, h, parent_node);

                // Добавляем в очередь
                open_set.push({neighbor_pos, f});
            }
        }
    }

    // Путь не найден
    std::cerr << "AStar: No path found from (" << start.x << "," << start.y 
              << ") to (" << goal.x << "," << goal.y << ")\n";
    return {};
}

