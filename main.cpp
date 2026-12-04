#include <algorithm>
#include <array>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <tuple>
#include <vector>

struct Point {
    int x;
    int y;
};

using Route = std::vector<Point>;
constexpr Point depot{0, 0};

int distance(Point a, Point b) {
    return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}

bool by_coordinates(Point a, Point b) {
    return std::tie(a.x, a.y) < std::tie(b.x, b.y);
}

Route nearest_first(Route remaining) {
    Route route;
    Point current = depot;

    while (!remaining.empty()) {
        auto nearest = std::min_element(
            remaining.begin(), remaining.end(), [current](Point a, Point b) {
                return std::make_tuple(distance(current, a), a.x, a.y)
                     < std::make_tuple(distance(current, b), b.x, b.y);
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
    return length + distance(current, depot);
}

Route generate_addresses(int count, std::mt19937& generator) {
    Route available;
    for (int x = 0; x < 30; ++x) {
        for (int y = 0; y < 30; ++y) {
            if (x != 0 || y != 0) {
                available.push_back({x, y});
            }
        }
    }
    std::shuffle(available.begin(), available.end(), generator);
    available.resize(count);
    return available;
}

void run_experiments(std::mt19937& generator) {
    constexpr int experiments = 1000;
    const std::array<const char*, 3> names{
        "Input order", "Nearest first", "Sorted by X, then Y"
    };

    std::cout << "\nExperiments per order count: " << experiments << '\n';
    std::cout << std::left << std::setw(8) << "Orders"
              << std::setw(24) << "Method"
              << std::setw(16) << "Mean length"
              << std::setw(16) << "Saving (%)" << "Best (%)\n";
    std::cout << std::fixed << std::setprecision(2);

    for (int count : {10, 20, 30}) {
        std::array<long long, 3> total_lengths{};
        std::array<int, 3> best_counts{};

        for (int experiment = 0; experiment < experiments; ++experiment) {
            const Route addresses = generate_addresses(count, generator);
            Route sorted = addresses;
            std::sort(sorted.begin(), sorted.end(), by_coordinates);
            const std::array<int, 3> lengths{
                route_length(addresses),
                route_length(nearest_first(addresses)),
                route_length(sorted)
            };
            const int shortest = *std::min_element(lengths.begin(), lengths.end());
            for (std::size_t method = 0; method < lengths.size(); ++method) {
                total_lengths[method] += lengths[method];
                if (lengths[method] == shortest) {
                    ++best_counts[method];
                }
            }
        }

        for (std::size_t method = 0; method < names.size(); ++method) {
            // Compare mean lengths relative to the input-order baseline.
            const double saving = 100.0 * (total_lengths[0] - total_lengths[method])
                                / total_lengths[0];
            std::cout << std::left << std::setw(8) << count
                      << std::setw(24) << names[method]
                      << std::setw(16) << double(total_lengths[method]) / experiments
                      << std::setw(16) << saving
                      << 100.0 * best_counts[method] / experiments << '\n';
        }
    }
}

void print_route(const char* name, const Route& route) {
    std::cout << name << ": (0, 0)";
    Point current = depot;
    int length = 0;

    for (Point next : route) {
        int leg = distance(current, next);
        std::cout << " --" << leg << "--> (" << next.x << ", " << next.y << ')';
        length += leg;
        current = next;
    }

    int back = distance(current, depot);
    std::cout << " --" << back << "--> (0, 0) | total: " << length + back << '\n';
}

int main() {
    const Route addresses{{4, 1}, {0, 5}, {1, 2}};
    Route sorted = addresses;
    std::sort(sorted.begin(), sorted.end(), by_coordinates);

    print_route("Input order", addresses);
    print_route("Nearest first", nearest_first(addresses));
    print_route("Sorted by X, then Y", sorted);

    constexpr unsigned int seed = 207;
    std::mt19937 generator(seed);
    std::cout << "\nSeed: " << seed << '\n';
    run_experiments(generator);
}
