#include <iostream>
#include <cstdlib>
#include <vector>
#include <cmath>
#include <algorithm>
#include <mpi.h>

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);

    int rank = 0;
    int world_size = 1;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &world_size);

    if (argc < 5) {
        if (rank == 0) {
            std::cout << "Using: ./task3_mpi <size of grid> <block size> <c> <eps>\n";
        }
        MPI_Finalize();
        return 1;
    }

    int n = strtol(argv[1], NULL, 10);
    int block_size = strtol(argv[2], NULL, 10);
    double c = strtod(argv[3], NULL);
    double eps = strtod(argv[4], NULL);

    int blocks = (n - 2 + block_size - 1) / block_size;
    if (blocks < world_size) {
        if (rank == 0) {
            std::cout << "Number of MPI processes must not exceed the number of block rows\n";
        }
        MPI_Finalize();
        return 1;
    }

    int waves = 2 * blocks - 1;
    double h = 1.0 / (n - 1);
    double h2 = h * h;

    int block_row_start = rank * blocks / world_size;
    int block_row_end = (rank + 1) * blocks / world_size;
    int global_row_start = 1 + block_row_start * block_size;
    int global_row_end = std::min(1 + block_row_end * block_size, n - 1);
    int local_rows = global_row_end - global_row_start;

    std::vector<double> v((local_rows + 2) * n, c);
    std::vector<double> f((local_rows + 2) * n, 0.0);

    for (int global_i = global_row_start; global_i < global_row_end; global_i++) {
        int li = global_i - global_row_start + 1;
        double x = global_i * h;
        for (int j = 1; j < n - 1; j++) {
            double y = j * h;
            f[li * n + j] = -2.0 * M_PI * M_PI * sin(M_PI * x) * sin(M_PI * y);
        }
    }

    int prev_rank = MPI_PROC_NULL;
    if (rank > 0) {
        prev_rank = rank - 1;
    }

    int next_rank = MPI_PROC_NULL;
    if (rank < world_size - 1) {
        next_rank = rank + 1;
    }

    int iterations = 0;
    double max_diff = eps;

    MPI_Barrier(MPI_COMM_WORLD);
    double start_time = MPI_Wtime();

    while (max_diff >= eps) {
        double local_max_diff = 0.0;
        for (int wave = 0; wave < waves; wave++) {
            int start_block_i = std::max(0, wave - blocks + 1);
            int end_block_i = std::min(wave, blocks - 1);
            int local_start_block_i = std::max(start_block_i, block_row_start);
            int local_end_block_i = std::min(end_block_i + 1, block_row_end);

            for (int block_i = local_start_block_i; block_i < local_end_block_i; block_i++) {
                int block_j = wave - block_i;
                int start_i = 1 + block_i * block_size;
                int start_j = 1 + block_j * block_size;
                int end_i = std::min(start_i + block_size, n - 1);
                int end_j = std::min(start_j + block_size, n - 1);

                for (int i = start_i; i < end_i; i++) {
                    int local_i = i - global_row_start + 1;

                    for (int j = start_j; j < end_j; j++) {
                        int idx = local_i * n + j;
                        double old_value = v[idx];
                        double new_value = (v[idx - n] + v[idx + n] + v[idx - 1] + v[idx + 1] - h2 * f[idx]) / 4.0;
                        v[idx] = new_value;
                        double diff = std::abs(new_value - old_value);
                        local_max_diff = std::max(local_max_diff, diff);
                    }
                }
            }

            int send_block_j = wave - block_row_end + 1;
            int receive_block_j = wave - block_row_start + 1;

            int send_count = 0;
            int receive_count = 0;
            double* send_ptr = v.data();
            double* receive_ptr = v.data();

            if (next_rank != MPI_PROC_NULL && send_block_j >= 0 && send_block_j < blocks) {
                int send_start_j = 1 + send_block_j * block_size;
                int send_end_j = std::min(send_start_j + block_size, n - 1);
                send_count = send_end_j - send_start_j;
                send_ptr = &v[local_rows * n + send_start_j];
            }
            if (prev_rank != MPI_PROC_NULL && receive_block_j >= 0 && receive_block_j < blocks) {
                int receive_start_j = 1 + receive_block_j * block_size;
                int receive_end_j = std::min(receive_start_j + block_size, n - 1);
                receive_count = receive_end_j - receive_start_j;
                receive_ptr = &v[receive_start_j];
            }
            MPI_Sendrecv(send_ptr, send_count, MPI_DOUBLE, next_rank, 100, receive_ptr, receive_count, MPI_DOUBLE, prev_rank, 100, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }

        MPI_Sendrecv(&v[n], n, MPI_DOUBLE, prev_rank, 200, &v[(local_rows + 1) * n], n, MPI_DOUBLE, next_rank, 200, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Allreduce(&local_max_diff, &max_diff, 1, MPI_DOUBLE, MPI_MAX, MPI_COMM_WORLD);
        iterations++;
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double elapsed = MPI_Wtime() - start_time;
    double max_elapsed = 0.0;
    MPI_Reduce(&elapsed, &max_elapsed, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    double local_max_error = 0.0;
    for (int i = global_row_start; i < global_row_end; i++) {
        int local_i = i - global_row_start + 1;
        double x = i * h;
        for (int j = 0; j < n; j++) {
            double y = j * h;
            double exact = c + sin(M_PI * x) * sin(M_PI * y);
            double error = std::abs(v[local_i * n + j] - exact);
            local_max_error = std::max(local_max_error, error);
        }
    }

    double max_error = 0.0;
    MPI_Reduce(&local_max_error, &max_error, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    int center_i = n / 2;
    int center_j = n / 2;
    double local_center = 0.0;

    if (center_i >= global_row_start && center_i < global_row_end) {
        local_center = v[(center_i - global_row_start + 1) * n + center_j];
    }

    double center_temperature = 0.0;
    MPI_Reduce(&local_center, &center_temperature, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        std::cout << max_elapsed << std::endl;
        std::cout << "Max error: " << max_error << std::endl;
        std::cout << "Iterations: " << iterations << std::endl;
        std::cout << "Center temperature: " << center_temperature << std::endl;
    }

    MPI_Finalize();
    return 0;
}
