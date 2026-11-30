#include "grid.h"
#include <algorithm>
#include <iomanip> 

/**
 * @brief Конструктор сетки
 */
Grid::Grid(int width, int height) : width_(width), height_(height) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("Grid dimensions must be positive");
    }
    
    // Инициализируем сетку нулями (все ячейки свободны)
    data_.assign(height, std::vector<int>(width, 0));
}

/**
 * @brief Проверка границ
 */
bool Grid::isInBounds(Point p) const {
    return p.x >= 0 && p.x < width_ && p.y >= 0 && p.y < height_;
}

/**
 * @brief Проверка проходимости
 */
bool Grid::isPassable(Point p) const {
    if (!isInBounds(p)) {
        return false;
    }
    return data_[p.y][p.x] == 0;
}

/**
 * @brief Установка препятствия
 */
void Grid::setObstacle(Point p) {
    if (!isInBounds(p)) {
        throw std::out_of_range("Point is out of grid bounds");
    }
    data_[p.y][p.x] = 1;
}

/**
 * @brief Удаление препятствия
 */
void Grid::clearObstacle(Point p) {
    if (!isInBounds(p)) {
        throw std::out_of_range("Point is out of grid bounds");
    }
    data_[p.y][p.x] = 0;
}

/**
 * @brief Получение проходимых соседей
 */
std::vector<Point> Grid::getNeighbors(Point p) const {
    std::vector<Point> neighbors;
    
    // 4-связность: вверх, вниз, влево, вправо
    // Порядок важен для детерминированности алгоритма
    const int dx[] = {0, 0, -1, 1};  // LEFT, RIGHT, UP, DOWN
    const int dy[] = {-1, 1, 0, 0};  // UP, DOWN, LEFT, RIGHT

    for (int i = 0; i < 4; ++i) {
        Point next_p(p.x + dx[i], p.y + dy[i]);
        if (isPassable(next_p)) {
            neighbors.push_back(next_p);
        }
    }
    
    return neighbors;
}

/**
 * @brief Получение всех соседей (включая непроходимые)
 */
std::vector<Point> Grid::getAllNeighbors(Point p) const {
    std::vector<Point> neighbors;
    
    const int dx[] = {0, 0, -1, 1};
    const int dy[] = {-1, 1, 0, 0};

    for (int i = 0; i < 4; ++i) {
        Point next_p(p.x + dx[i], p.y + dy[i]);
        if (isInBounds(next_p)) {
            neighbors.push_back(next_p);
        }
    }
    
    return neighbors;
}

/**
 * @brief Полная очистка сетки
 */
void Grid::clearAll() {
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            data_[y][x] = 0;
        }
    }
}

/**
 * @brief Вывод сетки в консоль
 */
void Grid::print(const std::vector<Point>& marked_points) const {
    // Создаём множество отмеченных точек для быстрого поиска
    std::vector<Point> marked = marked_points;
    
    std::cout << "\nGrid (" << width_ << "x" << height_ << "):\n";
    
    // Верхняя граница
    std::cout << "  ";
    for (int x = 0; x < width_; ++x) {
        std::cout << "--";
    }
    std::cout << "-\n";
    
    // Вывод строк
    for (int y = 0; y < height_; ++y) {
        std::cout << std::setw(2) << y << "|";
        for (int x = 0; x < width_; ++x) {
            Point p(x, y);
            
            // Проверяем, отмечена ли точка
            bool is_marked = std::find(marked.begin(), marked.end(), p) != marked.end();
            
            if (is_marked) {
                std::cout << "* ";
            } else if (data_[y][x] == 1) {
                std::cout << "# ";
            } else {
                std::cout << ". ";
            }
        }
        std::cout << "|\n";
    }
    
    // Нижняя граница
    std::cout << "  ";
    for (int x = 0; x < width_; ++x) {
        std::cout << "--";
    }
    std::cout << "-\n";
    
    // Номера столбцов (для маленьких сеток)
    if (width_ <= 20) {
        std::cout << "  ";
        for (int x = 0; x < width_; ++x) {
            std::cout << x % 10 << " ";
        }
        std::cout << "\n";
    }
}

