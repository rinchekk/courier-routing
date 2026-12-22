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

int distance(Point a, Point b);
bool by_coordinates(Point a, Point b);
Route nearest_first(Route remaining);
array<Route, 3> build_routes(const Route& addresses);
int route_length(const Route& route, bool print_legs = false);
Route generate_addresses(int count, mt19937& generator);
void run_experiments(mt19937& generator);
void print_route(const char* name, const Route& route);

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    cout << "Контрольный пример на трёх адресах\n";
    const Route addresses{{4, 1}, {0, 5}, {1, 2}};
    const auto routes = build_routes(addresses);
    print_route("Исходный порядок", routes[0]);
    print_route("Ближайший адрес", routes[1]);
    print_route("Сортировка по X, Y", routes[2]);

    // Фиксированное начальное значение позволяет повторить опыты в этой сборке.
    constexpr unsigned int seed = 207;
    mt19937 generator(seed);
    cout << "\nНачальное значение генератора: " << seed << '\n';
    run_experiments(generator);
    return 0;
}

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
        auto nearest = remaining.begin();
        int minimum = distance(current, *nearest);
        for (auto candidate = nearest + 1; candidate != remaining.end(); ++candidate) {
            const int d = distance(current, *candidate);
            if (d < minimum || (d == minimum && by_coordinates(*candidate, *nearest))) {
                nearest = candidate;
                minimum = d;
            }
        }
        current = *nearest;
        route.push_back(current);
        remaining.erase(nearest);
    }
    return route;
}

array<Route, 3> build_routes(const Route& addresses) {
    Route sorted = addresses;
    sort(sorted.begin(), sorted.end(), by_coordinates);
    return {addresses, nearest_first(addresses), sorted};
}

int route_length(const Route& route, bool print_legs) {
    Point current = depot;
    int length = 0;
    for (Point next : route) {
        const int leg = distance(current, next);
        if (print_legs) {
            cout << " --" << leg << "--> (" << next.x << ", " << next.y << ')';
        }
        length += leg;
        current = next;
    }
    // После последнего адреса курьер возвращается на склад.
    const int back = distance(current, depot);
    if (print_legs) {
        cout << " --" << back << "--> (0, 0)";
    }
    return length + back;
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
            const auto routes = build_routes(addresses);
            const array<int, 3> lengths{
                route_length(routes[0]),
                route_length(routes[1]),
                route_length(routes[2])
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
    const int length = route_length(route, true);
    cout << " | Длина: " << length << '\n';
}
