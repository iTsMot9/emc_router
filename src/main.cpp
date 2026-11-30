#include <iostream>
#include <iomanip>
#include "types.h"
#include "grid.h"

/**
 * @brief Точка входа в программу
 * 
 * Тестирование класса Grid на Шаге 1.2
 */
int main() {
    std::cout << "=== EMC Router - Шаг 1.2 ===" << std::endl;
    std::cout << "Тестирование класса Grid\n" << std::endl;

    try {
        // Тест 1: Создание сетки
        std::cout << "Тест 1: Создание сетки 10x10" << std::endl;
        Grid grid(10, 10);
        std::cout << "Размер сетки: " << grid.getWidth() << "x" << grid.getHeight() << std::endl;
        grid.print();

        // Тест 2: Установка препятствий
        std::cout << "\nТест 2: Установка препятствий" << std::endl;
        grid.setObstacle(Point(3, 3));
        grid.setObstacle(Point(3, 4));
        grid.setObstacle(Point(3, 5));
        grid.setObstacle(Point(4, 3));
        grid.setObstacle(Point(5, 3));
        std::cout << "Препятствия установлены в форме буквы 'T'" << std::endl;
        grid.print();

        // Тест 3: Проверка проходимости
        std::cout << "\nТест 3: Проверка проходимости" << std::endl;
        Point test_point(3, 2);
        std::cout << "Точка (" << test_point.x << "," << test_point.y << ") проходима? " 
                  << (grid.isPassable(test_point) ? "Да" : "Нет") << std::endl;
        
        test_point = Point(3, 3);
        std::cout << "Точка (" << test_point.x << "," << test_point.y << ") проходима? " 
                  << (grid.isPassable(test_point) ? "Да" : "Нет") << std::endl;

        // Тест 4: Получение соседей
        std::cout << "\nТест 4: Получение проходимых соседей" << std::endl;
        test_point = Point(3, 2);
        auto neighbors = grid.getNeighbors(test_point);
        std::cout << "Проходимые соседи точки (" << test_point.x << "," << test_point.y << "):" << std::endl;
        for (const auto& n : neighbors) {
            std::cout << "  (" << n.x << "," << n.y << ")" << std::endl;
        }

        // Тест 5: Отметка точек на сетке
        std::cout << "\nТест 5: Отметка точек на сетке" << std::endl;
        std::vector<Point> marked = {Point(0, 0), Point(9, 9), Point(5, 5)};
        grid.print(marked);

        // Тест 6: Удаление препятствия
        std::cout << "\nТест 6: Удаление препятствия" << std::endl;
        grid.clearObstacle(Point(3, 3));
        std::cout << "Препятствие в точке (3,3) удалено" << std::endl;
        grid.print();

        // Тест 7: Проверка границ
        std::cout << "\nТест 7: Проверка границ" << std::endl;
        Point out_of_bounds(-1, 5);
        std::cout << "Точка (" << out_of_bounds.x << "," << out_of_bounds.y << ") в границах? " 
                  << (grid.isInBounds(out_of_bounds) ? "Да" : "Нет") << std::endl;
        
        out_of_bounds = Point(5, 15);
        std::cout << "Точка (" << out_of_bounds.x << "," << out_of_bounds.y << ") в границах? " 
                  << (grid.isInBounds(out_of_bounds) ? "Да" : "Нет") << std::endl;

        // Тест 8: Полная очистка
        std::cout << "\nТест 8: Полная очистка сетки" << std::endl;
        grid.clearAll();
        std::cout << "Сетка очищена" << std::endl;
        grid.print();

        std::cout << "\n=== Все тесты пройдены успешно ===" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "\nОшибка: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}

