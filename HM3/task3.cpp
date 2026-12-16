#include <iostream>
#include <cstdlib>
#include <vector>
#include <cmath>
#include <chrono>
#include <algorithm>

int main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cout << "Using: ./task3 <size of grid> <c> <eps>\n";
        return 1;
    }

    int n = strtol(argv[1], nullptr, 10);
    double c = strtod(argv[2], nullptr);
    double eps = strtod(argv[3], nullptr);

    double h = 1.0 / (n - 1);
    double h2 = h * h;

    std::vector<double> v(n * n, c);
    std::vector<double> f(n * n, 0.0);

    double max_diff = __INT_MAX__;

    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 1; i < n - 1; i++) {
        for (int j = 1; j < n - 1; j++) {
            double x = i * h;
            double y = j * h;
            f[i * n + j] = -2.0 * M_PI * M_PI * sin(M_PI * x) * sin(M_PI * y);
        }
    }

    int iterations = 0;

    while (max_diff > eps) {
        iterations++;
        max_diff = 0;

        for (int i = 1; i < n - 1; i++) {
            for (int j = 1; j < n - 1; j++) {
                int idx = i * n + j;
                double old_value = v[idx];
                double new_value = (v[idx - n] + v[idx + n] + v[idx - 1] + v[idx + 1] - h2 * f[idx]) / 4.0;
                v[idx] = new_value;
                double diff = std::abs(new_value - old_value);
                max_diff = std::max(max_diff, diff);
            }
        }
    }

    if (iterations < 2) {
        std::cout << "Use a smaller epsilon value" << std::endl;
        return 0;
    }

    auto end = std::chrono::high_resolution_clock::now();

    double elapsed = std::chrono::duration<double>(end - start).count();
    std::cout << elapsed << std::endl;
}
