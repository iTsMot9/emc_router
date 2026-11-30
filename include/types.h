#pragma once

#include <cmath>
#include <functional>
#include <limits>

// ============================================================================
// Базовые типы данных для алгоритма трассировки
// ============================================================================

/**
 * @brief Точка на дискретной сетке печатной платы
 * 
 * Представляет координаты ячейки в двумерной сетке.
 * Используется для хранения позиций контактов, препятствий, 
 * узлов графа и маршрутов.
 */
struct Point {
    int x;  // Координата по горизонтали (столбец сетки)
    int y;  // Координата по вертикали (строка сетки)

    /**
     * @brief Конструктор по умолчанию (создаёт точку (0, 0))
     */
    Point() : x(0), y(0) {}

    /**
     * @brief Конструктор с заданными координатами
     * @param x_coord Координата по X
     * @param y_coord Координата по Y
     */
    Point(int x_coord, int y_coord) : x(x_coord), y(y_coord) {}

    /**
     * @brief Оператор сравнения на равенство
     */
    bool operator==(const Point& other) const {
        return x == other.x && y == other.y;
    }

    /**
     * @brief Оператор сравнения на неравенство
     */
    bool operator!=(const Point& other) const {
        return !(*this == other);
    }

    /**
     * @brief Оператор "меньше" для упорядочивания (нужен для std::set)
     */
    bool operator<(const Point& other) const {
        if (y != other.y) return y < other.y;
        return x < other.x;
    }

    /**
     * @brief Вычисление Манхэттенского расстояния до другой точки
     * @param other Другая точка
     * @return Манхэттенское расстояние |x1-x2| + |y1-y2|
     */
    int manhattanDistance(const Point& other) const {
        return std::abs(x - other.x) + std::abs(y - other.y);
    }

    /**
     * @brief Вычисление Евклидова расстояния до другой точки
     * @param other Другая точка
     * @return Евклидово расстояние sqrt((x1-x2)^2 + (y1-y2)^2)
     */
    double euclideanDistance(const Point& other) const {
        int dx = x - other.x;
        int dy = y - other.y;
        return std::sqrt(dx * dx + dy * dy);
    }
};

/**
 * @brief Хеш-функция для Point
 * 
 * Необходима для использования Point в качестве ключа 
 * в std::unordered_map и std::unordered_set.
 */
struct PointHash {
    std::size_t operator()(const Point& p) const {
        // Комбинируем хеши координат
        std::size_t h1 = std::hash<int>()(p.x);
        std::size_t h2 = std::hash<int>()(p.y);
        // Используем операцию " XOR с битовым сдвигом" для лучшего распределения
        return h1 ^ (h2 << 1);
    }
};

/**
 * @brief Направление движения на сетке
 * 
 * Используется для хранения информации о том, 
 * в каком направлении был сделан шаг при трассировке.
 */
enum class Direction {
    UP,     // Вверх (y - 1)
    DOWN,   // Вниз (y + 1)
    LEFT,   // Влево (x - 1)
    RIGHT,  // Вправо (x + 1)
    NONE    // Нет направления (для стартовой точки)
};

/**
 * @brief Узел графа для алгоритма A*
 * 
 * Представляет вершину в графе поиска пути.
 * Содержит информацию о позиции, стоимости пути и родителе 
 * для восстановления маршрута.
 */
struct Node {
    Point pos;              // Позиция узла на сетке
    double g_cost;          // Стоимость пути от старта до этого узла
    double h_cost;          // Эвристическая оценка оставшегося пути до цели
    Node* parent;           // Указатель на родительский узел (для восстановления пути)
    Direction direction;    // Направление, из которого пришли в этот узел

    /**
     * @brief Конструктор по умолчанию
     * 
     * Необходим для использования Node в STL-контейнерах
     * (например, std::unordered_map::operator[]).
     * Инициализирует все поля значениями по умолчанию.
     */
    Node() 
        : pos(0, 0), 
          g_cost(0.0), 
          h_cost(0.0), 
          parent(nullptr), 
          direction(Direction::NONE) {}

    /**
     * @brief Конструктор узла с параметрами
     * @param position Позиция на сетке
     * @param g Стоимость от старта
     * @param h Эвристика до цели
     * @param par Указатель на родителя (по умолчанию nullptr)
     * @param dir Направление движения (по умолчанию NONE)
     */
    Node(Point position, double g, double h, Node* par = nullptr, Direction dir = Direction::NONE)
        : pos(position), g_cost(g), h_cost(h), parent(par), direction(dir) {}

    /**
     * @brief Полная стоимость узла f = g + h
     * @return Сумма накопленной стоимости и эвристики
     */
    double f_cost() const {
        return g_cost + h_cost;
    }

    /**
     * @brief Оператор сравнения для приоритетной очереди (min-heap)
     */
    bool operator>(const Node& other) const {
        return f_cost() > other.f_cost();
    }
};
/**
 * @brief Константы для алгоритма
 */
namespace Constants {
    constexpr double INF = std::numeric_limits<double>::infinity();  // Бесконечность
    constexpr double EPSILON = 1e-9;                                  // Точность сравнения
    constexpr int DEFAULT_GRID_WIDTH = 100;                          // Ширина сетки по умолчанию
    constexpr int DEFAULT_GRID_HEIGHT = 100;                         // Высота сетки по умолчанию
}

