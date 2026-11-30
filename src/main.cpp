#include <iostream>
#include <iomanip>
#include "types.h"
#include "grid.h"
#include "astar.h"

/**
 * @brief Точка входа в программу
 * 
 * Тестирование алгоритма A* на Шаге 1.3
 */
int main() {
    std::cout << "=== EMC Router - Шаг 1.3 ===" << std::endl;
    std::cout << "Тестирование алгоритма A*\n" << std::endl;

    try {
        // Создаём сетку 20x20
        Grid grid(20, 20);
        
        // Тест 1: Простой путь без препятствий
        std::cout << "Тест 1: Простой путь без препятствий" << std::endl;
        Point start1(0, 0);
        Point goal1(19, 19);
        
        AStar astar1(&grid);
        std::vector<Point> path1 = astar1.findPath(start1, goal1);
        
        std::cout << "Путь от (" << start1.x << "," << start1.y 
                  << ") до (" << goal1.x << "," << goal1.y << ")" << std::endl;
        std::cout << "Длина пути: " << path1.size() << " точек" << std::endl;
        std::cout << "Обработано узлов: " << astar1.getNodesExpanded() << std::endl;
        
        if (!path1.empty()) {
            grid.print(path1);
        }

        // Тест 2: Путь с препятствиями
        std::cout << "\n\nТест 2: Путь с препятствиями (стена)" << std::endl;
        Grid grid2(20, 20);
        
        // Создаём стену с проходом
        for (int y = 0; y < 15; ++y) {
            grid2.setObstacle(Point(10, y));
        }
        
        Point start2(5, 10);
        Point goal2(15, 10);
        
        AStar astar2(&grid2);
        std::vector<Point> path2 = astar2.findPath(start2, goal2);
        
        std::cout << "Путь от (" << start2.x << "," << start2.y 
                  << ") до (" << goal2.x << "," << goal2.y << ")" << std::endl;
        std::cout << "Длина пути: " << path2.size() << " точек" << std::endl;
        std::cout << "Обработано узлов: " << astar2.getNodesExpanded() << std::endl;
        
        if (!path2.empty()) {
            // Отмечаем старт и цель
            std::vector<Point> marked = {start2, goal2};
            grid2.print(path2);
        }

        // Тест 3: Путь вокруг препятствия
        std::cout << "\n\nТест 3: Путь вокруг прямоугольного препятствия" << std::endl;
        Grid grid3(20, 20);
        
        // Создаём прямоугольное препятствие
        for (int x = 5; x <= 10; ++x) {
            for (int y = 5; y <= 10; ++y) {
                grid3.setObstacle(Point(x, y));
            }
        }
        
        Point start3(2, 7);
        Point goal3(15, 7);
        
        AStar astar3(&grid3);
        std::vector<Point> path3 = astar3.findPath(start3, goal3);
        
        std::cout << "Путь от (" << start3.x << "," << start3.y 
                  << ") до (" << goal3.x << "," << goal3.y << ")" << std::endl;
        std::cout << "Длина пути: " << path3.size() << " точек" << std::endl;
        std::cout << "Обработано узлов: " << astar3.getNodesExpanded() << std::endl;
        
        if (!path3.empty()) {
            grid3.print(path3);
        }

        // Тест 4: Путь не найден (цель заблокирована)
        std::cout << "\n\nТест 4: Путь не найден (цель заблокирована)" << std::endl;
        Grid grid4(10, 10);
        
        // Окружаем цель препятствиями
        grid4.setObstacle(Point(7, 6));
        grid4.setObstacle(Point(7, 8));
        grid4.setObstacle(Point(6, 7));
        grid4.setObstacle(Point(8, 7));
        
        Point start4(2, 2);
        Point goal4(7, 7);
        
        AStar astar4(&grid4);
        std::vector<Point> path4 = astar4.findPath(start4, goal4);
        
        std::cout << "Путь от (" << start4.x << "," << start4.y 
                  << ") до (" << goal4.x << "," << goal4.y << ")" << std::endl;
        std::cout << "Длина пути: " << path4.size() << " точек" << std::endl;
        
        if (path4.empty()) {
            std::cout << "Путь не найден (как и ожидалось)" << std::endl;
        }
        
        grid4.print();

        // Тест 5: Сложный лабиринт
        std::cout << "\n\nТест 5: Сложный лабиринт" << std::endl;
        Grid grid5(30, 20);
        
        // Создаём лабиринт
        for (int x = 5; x < 25; ++x) {
            grid5.setObstacle(Point(x, 5));
        }
        for (int y = 5; y < 15; ++y) {
            grid5.setObstacle(Point(15, y));
        }
        for (int x = 5; x < 20; ++x) {
            grid5.setObstacle(Point(x, 15));
        }
        // Проходы
        grid5.clearObstacle(Point(10, 5));
        grid5.clearObstacle(Point(20, 15));
        
        Point start5(2, 10);
        Point goal5(27, 10);
        
        AStar astar5(&grid5);
        std::vector<Point> path5 = astar5.findPath(start5, goal5);
        
        std::cout << "Путь от (" << start5.x << "," << start5.y 
                  << ") до (" << goal5.x << "," << goal5.y << ")" << std::endl;
        std::cout << "Длина пути: " << path5.size() << " точек" << std::endl;
        std::cout << "Обработано узлов: " << astar5.getNodesExpanded() << std::endl;
        
        if (!path5.empty()) {
            grid5.print(path5);
        }

        std::cout << "\n=== Все тесты завершены ===" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "\nОшибка: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}

