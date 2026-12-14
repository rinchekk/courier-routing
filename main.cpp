#include <algorithm>
#include <array>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <tuple>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

struct Point {
    int x;
    int y;
};

using Route = vector<Point>;
constexpr Point depot{0, 0};

// Расстояние вдоль улиц: сумма изменений двух координат.
int distance(Point a, Point b) {
    return abs(a.x - b.x) + abs(a.y - b.y);
}

bool by_coordinates(Point a, Point b) {
    return tie(a.x, a.y) < tie(b.x, b.y);
}

// При равных расстояниях сначала выбираем меньший X, затем меньший Y.
Route nearest_first(Route remaining) {
    Route route;
    Point current = depot;

    while (!remaining.empty()) {
        auto nearest = min_element(
            remaining.begin(), remaining.end(), [current](Point a, Point b) {
                return make_tuple(distance(current, a), a.x, a.y)
                     < make_tuple(distance(current, b), b.x, b.y);
            });
        current = *nearest;
        route.push_back(current);
        remaining.erase(nearest);
    }
    return route;
}

int route_length(const Route& route) {
    Point current = depot;
    int length = 0;
    for (Point next : route) {
        length += distance(current, next);
        current = next;
    }
    // После последнего адреса курьер возвращается на склад.
    return length + distance(current, depot);
}

Route generate_addresses(int count, mt19937& generator) {
    // Перемешиваем все точки города без склада и берём первые count точек.
    // Так адреса не повторяются, а порядок их появления остаётся случайным.
    Route available;
    for (int x = 0; x < 30; ++x) {
        for (int y = 0; y < 30; ++y) {
            if (x != 0 || y != 0) {
                available.push_back({x, y});
            }
        }
    }
    shuffle(available.begin(), available.end(), generator);
    available.resize(count);
    return available;
}

void run_experiments(mt19937& generator) {
    constexpr int experiments = 1000;
    const array<const char*, 3> names{
        "Исходный порядок", "Ближайший адрес", "Сортировка по X, Y"
    };

    cout << "\nЭкспериментов для каждого числа заказов: " << experiments << '\n';
    cout << "Заказов | Способ | Средняя длина | Экономия, % | Лучший результат, %\n";
    cout << fixed << setprecision(2);

    for (int count : {10, 20, 30}) {
        array<long long, 3> total_lengths{};
        array<int, 3> best_counts{};

        for (int experiment = 0; experiment < experiments; ++experiment) {
            // Все три способа используют один и тот же набор адресов.
            const Route addresses = generate_addresses(count, generator);
            Route sorted = addresses;
            sort(sorted.begin(), sorted.end(), by_coordinates);
            const array<int, 3> lengths{
                route_length(addresses),
                route_length(nearest_first(addresses)),
                route_length(sorted)
            };
            const int shortest = *min_element(lengths.begin(), lengths.end());
            for (size_t method = 0; method < lengths.size(); ++method) {
                total_lengths[method] += lengths[method];
                // При ничьей лучший результат засчитывается каждому способу.
                if (lengths[method] == shortest) {
                    ++best_counts[method];
                }
            }
        }

        for (size_t method = 0; method < names.size(); ++method) {
            // Экономия по средним длинам относительно исходного порядка.
            const double saving = 100.0 * (total_lengths[0] - total_lengths[method])
                                / total_lengths[0];
            cout << count << " | " << names[method]
                 << " | " << double(total_lengths[method]) / experiments
                 << " | " << saving
                 << " | " << 100.0 * best_counts[method] / experiments << '\n';
        }
    }
}

void print_route(const char* name, const Route& route) {
    cout << name << ": (0, 0)";
    Point current = depot;
    int length = 0;

    for (Point next : route) {
        int leg = distance(current, next);
        cout << " --" << leg << "--> (" << next.x << ", " << next.y << ')';
        length += leg;
        current = next;
    }

    int back = distance(current, depot);
    cout << " --" << back << "--> (0, 0) | Длина: " << length + back << '\n';
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    cout << "Контрольный пример на трёх адресах\n";
    const Route addresses{{4, 1}, {0, 5}, {1, 2}};
    Route sorted = addresses;
    sort(sorted.begin(), sorted.end(), by_coordinates);

    print_route("Исходный порядок", addresses);
    print_route("Ближайший адрес", nearest_first(addresses));
    print_route("Сортировка по X, Y", sorted);

    // Фиксированное начальное значение позволяет повторить опыты в этой сборке.
    constexpr unsigned int seed = 207;
    mt19937 generator(seed);
    cout << "\nНачальное значение генератора: " << seed << '\n';
    run_experiments(generator);
    return 0;
}

