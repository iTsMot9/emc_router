#pragma once

#include "types.h"
#include "grid.h"
#include <vector>
#include <functional>

/**
 * @brief Результат работы алгоритма A*
 * 
 * Содержит информацию о найденном пути или статусе неудачи.
 */
struct PathResult {
    std::vector<Point> path;  // Найденный путь (последовательность точек)
    bool found;               // Флаг: путь найден или нет
    double total_cost;        // Общая стоимость пути (сумма g_cost)
    int nodes_explored;       // Количество исследованных узлов

    /**
     * @brief Конструктор по умолчанию (путь не найден)
     */
    PathResult() : found(false), total_cost(0.0), nodes_explored(0) {}

    /**
     * @brief Конструктор с найденным путём
     * @param p Найденный путь
     * @param cost Общая стоимость
     * @param explored Количество исследованных узлов
     */
    PathResult(const std::vector<Point>& p, double cost, int explored)
        : path(p), found(true), total_cost(cost), nodes_explored(explored) {}
};

/**
 * @brief Класс алгоритма A* для поиска пути на сетке
 * 
 * Реализует модифицированный алгоритм A* с поддержкой:
 * - 4-связности (Манхэттенское движение)
 * - Эвристической функции (Манхэттенское расстояние)
 * - Учёта препятствий
 * - Возврата полного пути с информацией о стоимости
 */
class AStar {
public:
    /**
     * @brief Конструктор алгоритма A*
     * @param grid Указатель на сетку (не владеет памятью)
     */
    AStar(const Grid* grid);

    /**
     * @brief Поиск кратчайшего пути между двумя точками
     * 
     * @param start Стартовая точка
     * @param goal Конечная точка (цель)
     * @return PathResult Результат поиска (путь или статус неудачи)
     */
    PathResult findPath(Point start, Point goal);

    /**
     * @brief Получение списка всех исследованных узлов (для визуализации)
     * @return Вектор точек, которые были раскрыты алгоритмом
     */
    const std::vector<Point>& getExploredNodes() const { return explored_nodes_; }

private:
    const Grid* grid_;  // Указатель на сетку (не владеет памятью)
    
    /**
     * @brief Эвристическая функция (Манхэттенское расстояние)
     * @param a Первая точка
     * @param b Вторая точка
     * @return Манхэттенское расстояние
     */
    double heuristic(Point a, Point b) const;

    /**
     * @brief Восстановление пути от конечной точки к начальной
     * @param current Конечный узел (цель)
     * @return Вектор точек от старта до цели
     */
    std::vector<Point> reconstructPath(Node* current);

    /**
     * @brief Список всех исследованных узлов (для отладки и визуализации)
     */
    std::vector<Point> explored_nodes_;
};

