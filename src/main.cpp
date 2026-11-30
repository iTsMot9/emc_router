#include <iostream>
#include <iomanip>
#include <algorithm>
#include "types.h"
#include <set>
#include "grid.h"
#include "astar.h"
#include "io.h"

/**
 * @brief Вывод сетки с путём в консоль
 */
void printGridWithPath(const Grid& grid, const std::vector<Point>& path, 
                       Point start, Point goal,
                       const std::vector<Point>& explored = {}) {
    std::cout << "\nGrid with path:\n";
    
    // Множества для быстрого поиска
    std::set<Point> path_set(path.begin(), path.end());
    std::set<Point> explored_set(explored.begin(), explored.end());
    
    // Верхняя граница
    std::cout << "  ";
    for (int x = 0; x < grid.getWidth(); ++x) {
        std::cout << "--";
    }
    std::cout << "-\n";
    
    // Вывод строк
    for (int y = 0; y < grid.getHeight(); ++y) {
        std::cout << std::setw(2) << y << "|";
        for (int x = 0; x < grid.getWidth(); ++x) {
            Point p(x, y);
            
            if (p == start) {
                std::cout << "S ";
            } else if (p == goal) {
                std::cout << "G ";
            } else if (path_set.count(p) > 0) {
                std::cout << "* ";
            } else if (explored_set.count(p) > 0) {
                std::cout << "o ";
            } else if (!grid.isPassable(p)) {
                std::cout << "# ";
            } else {
                std::cout << ". ";
            }
        }
        std::cout << "|\n";
    }
    
    // Нижняя граница
    std::cout << "  ";
    for (int x = 0; x < grid.getWidth(); ++x) {
        std::cout << "--";
    }
    std::cout << "-\n";
    
    // Номера столбцов
    if (grid.getWidth() <= 25) {
        std::cout << "  ";
        for (int x = 0; x < grid.getWidth(); ++x) {
            std::cout << (x % 10) << " ";
        }
        std::cout << "\n";
    }
    
    std::cout << "\nLegend: S=Start, G=Goal, *=Path, o=Explored, #=Obstacle, .=Free\n";
}

/**
 * @brief Выполнение трассировки для заданной конфигурации
 */
void runPathfinding(const std::string& name, const BoardConfig& config,
                    const std::string& result_file = "",
                    const std::string& viz_file = "") {
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << name << "\n";
    std::cout << std::string(60, '=') << "\n";
    std::cout << "Grid: " << config.width << "x" << config.height << "\n";
    std::cout << "Start: (" << config.start.x << "," << config.start.y << ")\n";
    std::cout << "Goal:  (" << config.goal.x << "," << config.goal.y << ")\n";
    std::cout << "Obstacles: " << config.obstacles.size() << "\n";

    // Создаём сетку
    Grid grid(config.width, config.height);
    for (const auto& obs : config.obstacles) {
        if (grid.isInBounds(obs)) {
            grid.setObstacle(obs);
        } else {
            std::cerr << "Warning: obstacle (" << obs.x << "," << obs.y 
                      << ") is out of bounds, skipping\n";
        }
    }

    // Запускаем A*
    AStar astar(&grid);
    PathResult result = astar.findPath(config.start, config.goal);

    // Вывод статистики
    if (result.found) {
        std::cout << "\n✓ Path found!\n";
        std::cout << "  Path length:    " << result.path.size() << " points\n";
        std::cout << "  Total cost:     " << result.total_cost << "\n";
        std::cout << "  Nodes explored: " << result.nodes_explored << "\n";
        
        // Визуализация в консоли
        printGridWithPath(grid, result.path, config.start, config.goal, 
                          astar.getExploredNodes());
    } else {
        std::cout << "\n✗ Path NOT found!\n";
        std::cout << "  Nodes explored: " << result.nodes_explored << "\n";
    }

    // Сохранение результата в файл
    if (!result_file.empty()) {
        try {
            IO::saveResult(result_file, result, config, astar.getExploredNodes());
        } catch (const std::exception& e) {
            std::cerr << "Error saving result: " << e.what() << "\n";
        }
    }

    // Сохранение визуализации в файл
    if (!viz_file.empty() && result.found) {
        try {
            IO::saveGridVisualization(viz_file, grid, result.path, 
                                      config.start, config.goal, 
                                      astar.getExploredNodes());
        } catch (const std::exception& e) {
            std::cerr << "Error saving visualization: " << e.what() << "\n";
        }
    }
}

/**
 * @brief Точка входа в программу
 */
int main(int argc, char* argv[]) {
    std::cout << "=== EMC Router - Шаг 1.4 ===" << std::endl;
    std::cout << "Ввод-вывод конфигурации и сохранение результатов\n" << std::endl;

    try {
        // Тест 1: Загрузка конфигурации из файла
        std::cout << "Тест 1: Загрузка конфигурации из файла" << std::endl;
        std::string config_file = "../data/test_wall.cfg";
        
        try {
            BoardConfig loaded_config = IO::loadConfig(config_file);
            std::cout << "Конфигурация загружена из " << config_file << "\n";
            runPathfinding("Test 1: Loaded from file", loaded_config,
                          "../data/test_wall.result",
                          "../data/test_wall.viz");
        } catch (const std::exception& e) {
            std::cerr << "Warning: could not load " << config_file 
                      << " (" << e.what() << "), using built-in config\n";
            
            // Используем встроенную конфигурацию
            BoardConfig builtin_config = IO::createTestConfigWall();
            runPathfinding("Test 1: Built-in wall config", builtin_config,
                          "../data/test_wall.result",
                          "../data/test_wall.viz");
        }

        // Тест 2: Встроенная конфигурация "лабиринт"
        std::cout << "\n\nТест 2: Встроенная конфигурация 'лабиринт'" << std::endl;
        BoardConfig maze_config = IO::createTestConfigMaze();
        runPathfinding("Test 2: Maze", maze_config,
                      "../data/test_maze.result",
                      "../data/test_maze.viz");

        // Тест 3: Простая конфигурация (пустая сетка)
        std::cout << "\n\nТест 3: Пустая сетка" << std::endl;
        BoardConfig empty_config;
        empty_config.width = 15;
        empty_config.height = 15;
        empty_config.start = Point(0, 0);
        empty_config.goal = Point(14, 14);
        runPathfinding("Test 3: Empty grid", empty_config,
                      "../data/test_empty.result",
                      "../data/test_empty.viz");

        // Тест 4: Недостижимая цель
        std::cout << "\n\nТест 4: Недостижимая цель" << std::endl;
        BoardConfig unreachable_config;
        unreachable_config.width = 10;
        unreachable_config.height = 10;
        unreachable_config.start = Point(2, 5);
        unreachable_config.goal = Point(7, 5);
        // Полная стена
        for (int y = 0; y < 10; ++y) {
            unreachable_config.obstacles.push_back(Point(5, y));
        }
        runPathfinding("Test 4: Unreachable goal", unreachable_config,
                      "../data/test_unreachable.result",
                      "");  // Визуализацию не сохраняем

        std::cout << "\n" << std::string(60, '=') << "\n";
        std::cout << "=== Все тесты завершены ===" << std::endl;
        std::cout << "Результаты сохранены в папку data/\n" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "\nКритическая ошибка: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}

