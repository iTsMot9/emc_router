#include <iostream>
#include "types.h"

/**
 * @brief Точка входа в программу
 * 
 * На этом этапе просто тестируем базовые типы данных.
 */
int main() {
    std::cout << "=== EMC Router - Шаг 1.1 ===" << std::endl;
    std::cout << "Тестирование базовых типов данных\n" << std::endl;

    // Тест 1: Создание точек
    Point p1(10, 20);
    Point p2(15, 25);
    
    std::cout << "Точка 1: (" << p1.x << ", " << p1.y << ")" << std::endl;
    std::cout << "Точка 2: (" << p2.x << ", " << p2.y << ")" << std::endl;

    // Тест 2: Сравнение точек
    std::cout << "\nСравнение точек:" << std::endl;
    std::cout << "p1 == p2: " << (p1 == p2 ? "true" : "false") << std::endl;
    std::cout << "p1 != p2: " << (p1 != p2 ? "true" : "false") << std::endl;

    // Тест 3: Вычисление расстояний
    std::cout << "\nРасстояния между точками:" << std::endl;
    std::cout << "Манхэттенское расстояние: " << p1.manhattanDistance(p2) << std::endl;
    std::cout << "Евклидово расстояние: " << p1.euclideanDistance(p2) << std::endl;

    // Тест 4: Создание узла A*
    Point start(0, 0);
    Node node(start, 0.0, 10.0);
    
    std::cout << "\nУзел A*:" << std::endl;
    std::cout << "Позиция: (" << node.pos.x << ", " << node.pos.y << ")" << std::endl;
    std::cout << "g_cost: " << node.g_cost << std::endl;
    std::cout << "h_cost: " << node.h_cost << std::endl;
    std::cout << "f_cost: " << node.f_cost() << std::endl;

    std::cout << "\n=== Тестирование завершено успешно ===" << std::endl;

    return 0;
}

