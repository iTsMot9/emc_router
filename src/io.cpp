#include "io.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <set>
#include <iomanip>

namespace IO {

/**
 * @brief Удаление пробелов в начале и конце строки
 */
static std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

/**
 * @brief Проверка, является ли строка комментарием или пустой
 */
static bool isCommentOrEmpty(const std::string& line) {
    std::string trimmed = trim(line);
    return trimmed.empty() || trimmed[0] == '#';
}

/**
 * @brief Загрузка конфигурации платы из файла
 */
BoardConfig loadConfig(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open config file: " + filename);
    }

    BoardConfig config;
    bool has_grid = false, has_start = false, has_goal = false;
    bool in_obstacles = false;
    std::string line;
    int line_number = 0;

    while (std::getline(file, line)) {
        line_number++;
        
        // Пропускаем комментарии и пустые строки
        if (isCommentOrEmpty(line)) {
            continue;
        }

        std::istringstream iss(line);
        std::string keyword;
        iss >> keyword;

        if (keyword == "GRID") {
            if (!(iss >> config.width >> config.height)) {
                throw std::runtime_error("Invalid GRID format at line " + 
                                         std::to_string(line_number));
            }
            has_grid = true;
        } 
        else if (keyword == "START") {
            if (!(iss >> config.start.x >> config.start.y)) {
                throw std::runtime_error("Invalid START format at line " + 
                                         std::to_string(line_number));
            }
            has_start = true;
        } 
        else if (keyword == "GOAL") {
            if (!(iss >> config.goal.x >> config.goal.y)) {
                throw std::runtime_error("Invalid GOAL format at line " + 
                                         std::to_string(line_number));
            }
            has_goal = true;
        } 
        else if (keyword == "OBSTACLES") {
            in_obstacles = true;
        } 
        else if (keyword == "END_OBSTACLES") {
            in_obstacles = false;
        } 
        else if (in_obstacles) {
            // Парсим координаты препятствия
            int x, y;
            std::istringstream obstacle_iss(line);
            if (obstacle_iss >> x >> y) {
                config.obstacles.push_back(Point(x, y));
            } else {
                throw std::runtime_error("Invalid obstacle format at line " + 
                                         std::to_string(line_number));
            }
        } 
        else {
            std::cerr << "Warning: unknown keyword '" << keyword 
                      << "' at line " << line_number << "\n";
        }
    }

    // Проверка обязательных полей
    if (!has_grid) {
        throw std::runtime_error("Missing GRID in config file");
    }
    if (!has_start) {
        throw std::runtime_error("Missing START in config file");
    }
    if (!has_goal) {
        throw std::runtime_error("Missing GOAL in config file");
    }

    return config;
}

/**
 * @brief Сохранение результатов трассировки в файл
 */
void saveResult(const std::string& filename,
                const PathResult& result,
                const BoardConfig& config,
                const std::vector<Point>& explored) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open result file for writing: " + filename);
    }

    // Статус
    file << "STATUS " << (result.found ? "FOUND" : "NOT_FOUND") << "\n";
    
    // Основная статистика
    file << "PATH_LENGTH " << result.path.size() << "\n";
    file << std::fixed << std::setprecision(6);
    file << "TOTAL_COST " << result.total_cost << "\n";
    file << "NODES_EXPLORED " << result.nodes_explored << "\n";
    
    // Размеры сетки
    file << "GRID_SIZE " << config.width << " " << config.height << "\n";
    
    // Стартовая и конечная точки
    file << "START " << config.start.x << " " << config.start.y << "\n";
    file << "GOAL " << config.goal.x << " " << config.goal.y << "\n";
    
    // Препятствия
    file << "OBSTACLES\n";
    for (const auto& obs : config.obstacles) {
        file << obs.x << " " << obs.y << "\n";
    }
    file << "END_OBSTACLES\n";
    
    // Путь
    file << "PATH\n";
    if (result.found) {
        for (const auto& p : result.path) {
            file << p.x << " " << p.y << "\n";
        }
    }
    file << "END_PATH\n";
    
    // Исследованные узлы
    file << "EXPLORED\n";
    for (const auto& p : explored) {
        file << p.x << " " << p.y << "\n";
    }
    file << "END_EXPLORED\n";

    file.close();
    std::cout << "Result saved to: " << filename << "\n";
}

/**
 * @brief Сохранение сетки с путём в текстовый файл
 */
void saveGridVisualization(const std::string& filename,
                           const Grid& grid,
                           const std::vector<Point>& path,
                           Point start,
                           Point goal,
                           const std::vector<Point>& explored) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open visualization file: " + filename);
    }

    // Создаём множества для быстрого поиска
    std::set<Point> path_set(path.begin(), path.end());
    std::set<Point> explored_set(explored.begin(), explored.end());

    int width = grid.getWidth();
    int height = grid.getHeight();

    // Заголовок
    file << "# Grid visualization\n";
    file << "# S=Start, G=Goal, *=Path, o=Explored, #=Obstacle, .=Free\n";
    file << "# Size: " << width << "x" << height << "\n\n";

    // Верхняя граница с номерами столбцов
    file << "   ";
    for (int x = 0; x < width; ++x) {
        file << (x % 10) << " ";
    }
    file << "\n";

    file << "  ";
    for (int x = 0; x < width; ++x) {
        file << "--";
    }
    file << "-\n";

    // Строки сетки
    for (int y = 0; y < height; ++y) {
        file << std::setw(2) << y << "|";
        for (int x = 0; x < width; ++x) {
            Point p(x, y);
            
            if (p == start) {
                file << "S ";
            } else if (p == goal) {
                file << "G ";
            } else if (path_set.count(p) > 0) {
                file << "* ";
            } else if (explored_set.count(p) > 0) {
                file << "o ";
            } else if (!grid.isPassable(p)) {
                file << "# ";
            } else {
                file << ". ";
            }
        }
        file << "|\n";
    }

    // Нижняя граница
    file << "  ";
    for (int x = 0; x < width; ++x) {
        file << "--";
    }
    file << "-\n";

    file.close();
    std::cout << "Visualization saved to: " << filename << "\n";
}

/**
 * @brief Создание тестовой конфигурации "стена с проходом"
 */
BoardConfig createTestConfigWall() {
    BoardConfig config;
    config.width = 20;
    config.height = 15;
    config.start = Point(2, 2);
    config.goal = Point(17, 12);
    
    // Вертикальная стена с проходом
    for (int y = 0; y < 15; ++y) {
        if (y != 7) {  // Проход на y=7
            config.obstacles.push_back(Point(10, y));
        }
    }
    
    // Дополнительные препятствия
    config.obstacles.push_back(Point(5, 5));
    config.obstacles.push_back(Point(5, 6));
    config.obstacles.push_back(Point(15, 10));
    config.obstacles.push_back(Point(15, 11));
    
    return config;
}

/**
 * @brief Создание тестовой конфигурации "лабиринт"
 */
BoardConfig createTestConfigMaze() {
    BoardConfig config;
    config.width = 25;
    config.height = 20;
    config.start = Point(1, 1);
    config.goal = Point(23, 18);
    
    // Горизонтальные стены
    for (int x = 3; x < 22; ++x) {
        config.obstacles.push_back(Point(x, 5));
        config.obstacles.push_back(Point(x, 10));
        config.obstacles.push_back(Point(x, 15));
    }
    
    // Проходы в горизонтальных стенах
    config.obstacles.erase(
        std::remove(config.obstacles.begin(), config.obstacles.end(), Point(8, 5)),
        config.obstacles.end()
    );
    config.obstacles.erase(
        std::remove(config.obstacles.begin(), config.obstacles.end(), Point(17, 10)),
        config.obstacles.end()
    );
    config.obstacles.erase(
        std::remove(config.obstacles.begin(), config.obstacles.end(), Point(12, 15)),
        config.obstacles.end()
    );
    
    // Вертикальные стены
    for (int y = 0; y < 5; ++y) {
        config.obstacles.push_back(Point(7, y));
        config.obstacles.push_back(Point(14, y));
        config.obstacles.push_back(Point(20, y));
    }
    for (int y = 6; y < 10; ++y) {
        config.obstacles.push_back(Point(5, y));
        config.obstacles.push_back(Point(11, y));
        config.obstacles.push_back(Point(18, y));
    }
    for (int y = 11; y < 15; ++y) {
        config.obstacles.push_back(Point(8, y));
        config.obstacles.push_back(Point(15, y));
        config.obstacles.push_back(Point(21, y));
    }
    for (int y = 16; y < 20; ++y) {
        config.obstacles.push_back(Point(6, y));
        config.obstacles.push_back(Point(13, y));
        config.obstacles.push_back(Point(19, y));
    }
    
    return config;
}

} // namespace IO

