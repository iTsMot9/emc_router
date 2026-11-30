#pragma once

#include "types.h"
#include "grid.h"
#include "astar.h"
#include <string>
#include <vector>
#include <stdexcept>

/**
 * @brief Конфигурация задачи трассировки
 * 
 * Содержит все данные, необходимые для запуска алгоритма A*:
 * размеры сетки, стартовую и конечную точки, список препятствий.
 */
struct BoardConfig {
    int width;                           ///< Ширина сетки
    int height;                          ///< Высота сетки
    Point start;                         ///< Стартовая точка
    Point goal;                          ///< Конечная точка
    std::vector<Point> obstacles;        ///< Список препятствий

    /**
     * @brief Конструктор по умолчанию
     */
    BoardConfig() : width(0), height(0) {}

    /**
     * @brief Конструктор с параметрами
     */
    BoardConfig(int w, int h, Point s, Point g, const std::vector<Point>& obs = {})
        : width(w), height(h), start(s), goal(g), obstacles(obs) {}
};

/**
 * @brief Модуль ввода-вывода для работы с файлами конфигурации и результатов
 * 
 * Предоставляет функции для:
 * - Загрузки конфигурации платы из текстового файла
 * - Сохранения результатов трассировки в текстовый файл
 * - Валидации входных данных
 */
namespace IO {

    /**
     * @brief Загрузка конфигурации платы из файла
     * 
     * Формат файла:
     *   GRID <width> <height>
     *   START <x> <y>
     *   GOAL <x> <y>
     *   OBSTACLES
     *   <x1> <y1>
     *   <x2> <y2>
     *   ...
     *   END_OBSTACLES
     * 
     * Строки, начинающиеся с '#', считаются комментариями и игнорируются.
     * Пустые строки также игнорируются.
     * 
     * @param filename Путь к файлу конфигурации
     * @return Загруженная конфигурация
     * @throws std::runtime_error Если файл не найден или имеет неверный формат
     */
    BoardConfig loadConfig(const std::string& filename);

    /**
     * @brief Сохранение результатов трассировки в файл
     * 
     * Формат файла:
     *   STATUS FOUND|NOT_FOUND
     *   PATH_LENGTH <n>
     *   TOTAL_COST <cost>
     *   NODES_EXPLORED <n>
     *   GRID_SIZE <width> <height>
     *   PATH
     *   <x1> <y1>
     *   ...
     *   END_PATH
     *   EXPLORED
     *   <x1> <y1>
     *   ...
     *   END_EXPLORED
     * 
     * @param filename Путь к файлу результата
     * @param result Результат работы алгоритма A*
     * @param config Конфигурация платы (для сохранения размеров и препятствий)
     * @param explored Список исследованных узлов
     * @throws std::runtime_error Если не удалось открыть файл для записи
     */
    void saveResult(const std::string& filename,
                    const PathResult& result,
                    const BoardConfig& config,
                    const std::vector<Point>& explored);

    /**
     * @brief Сохранение сетки с путём в текстовый файл (для визуализации)
     * 
     * Создаёт текстовый файл, где каждая строка представляет строку сетки,
     * а символы обозначают:
     *   '.' - свободная ячейка
     *   '#' - препятствие
     *   '*' - путь
     *   'S' - старт
     *   'G' - цель
     *   'o' - исследованный узел (не в пути)
     * 
     * @param filename Путь к файлу
     * @param grid Сетка
     * @param path Найденный путь
     * @param start Стартовая точка
     * @param goal Конечная точка
     * @param explored Исследованные узлы (опционально)
     */
    void saveGridVisualization(const std::string& filename,
                               const Grid& grid,
                               const std::vector<Point>& path,
                               Point start,
                               Point goal,
                               const std::vector<Point>& explored = {});

    /**
     * @brief Создание тестовой конфигурации "стена с проходом"
     * @return Конфигурация для демонстрации
     */
    BoardConfig createTestConfigWall();

    /**
     * @brief Создание тестовой конфигурации "лабиринт"
     * @return Конфигурация для демонстрации
     */
    BoardConfig createTestConfigMaze();

} // namespace IO

