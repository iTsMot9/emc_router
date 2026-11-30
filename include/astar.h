#pragma once

#include "types.h"
#include "grid.h"
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <queue>
#include <functional>
#include <algorithm>

/**
 * @brief Класс реализации алгоритма A* для поиска пути на сетке
 * 
 * Алгоритм A* находит кратчайший путь от стартовой точки до конечной
 * с учётом препятствий на сетке. Использует эвристику (Манхэттенское расстояние)
 * для ускорения поиска.
 * 
 * Особенности реализации:
 * - Использует приоритетную очередь (min-heap) для выбора следующего узла
 * - Хранит g_cost в хеш-таблице для быстрого доступа
 * - Восстанавливает путь через указатели parent
 * - Поддерживает 4-связность (Манхэттенское движение)
 */
class AStar {
public:
    /**
     * @brief Конструктор алгоритма
     * @param grid Указатель на сетку для поиска пути
     */
    explicit AStar(const Grid* grid);

    /**
     * @brief Поиск пути от старта до цели
     * 
     * Выполняет алгоритм A* для поиска кратчайшего пути
     * от start до goal на сетке.
     * 
     * @param start Стартовая точка
     * @param goal Конечная точка
     * @return Вектор точек, представляющих путь (от start до goal включительно)
     *         Пустой вектор, если путь не найден
     */
    std::vector<Point> findPath(Point start, Point goal);

    /**
     * @brief Получение статистики последнего поиска
     * @return Количество узлов, обработанных алгоритмом
     */
    int getNodesExpanded() const { return nodes_expanded_; }

    /**
     * @brief Получение длины последнего найденного пути
     * @return Количество точек в пути (0, если путь не найден)
     */
    int getPathLength() const { return path_length_; }

    /**
     * @brief Очистка внутренних структур данных
     * 
     * Вызывается автоматически в начале каждого поиска,
     * но может быть вызвана вручную для освобождения памяти.
     */
    void clear();

private:
    const Grid* grid_;  ///< Указатель на сетку (не владеет)
    
    int nodes_expanded_;  ///< Количество обработанных узлов
    int path_length_;     ///< Длина найденного пути

    /**
     * @brief Эвристическая функция (Манхэттенское расстояние)
     * @param a Первая точка
     * @param b Вторая точка
     * @return Манхэттенское расстояние
     */
    double heuristic(Point a, Point b) const;

    /**
     * @brief Восстановление пути от цели к старту
     * @param current Узел цели
     * @return Вектор точек от старта до цели
     */
    std::vector<Point> reconstructPath(Node* current);

    /**
     * @brief Структура для хранения узла в приоритетной очереди
     */
    struct PriorityQueueNode {
        Point pos;
        double f_cost;

        bool operator>(const PriorityQueueNode& other) const {
            return f_cost > other.f_cost;
        }
    };

    /**
     * @brief Приоритетная очередь (min-heap) для хранения frontier
     */
    using PriorityQueue = std::priority_queue<
        PriorityQueueNode,
        std::vector<PriorityQueueNode>,
        std::greater<PriorityQueueNode>
    >;

    /**
     * @brief Хеш-таблица для хранения g_cost
     */
    using CostMap = std::unordered_map<Point, double, PointHash>;

    /**
     * @brief Хеш-таблица для хранения parent
     */
    using ParentMap = std::unordered_map<Point, Point, PointHash>;

    /**
     * @brief Хеш-множество для хранения закрытых узлов
     */
    using ClosedSet = std::unordered_set<Point, PointHash>;
};

