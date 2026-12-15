#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

void InputDims(int my_rank, int* r, int* c);
void InputVec(int my_rank, int n, int* vec);
void InputMatrix(int* A, int* local_mat,
    int* sizes, int* displs, int my_rank);
void InputMatrixCols(int my_rank, int comm_sz,
    int r, int c, int* A, int* local_mat,
    int* sizes_m, int* displs_m,
    int* sizes_c, int* displs_c);
void MatVecMult_rows(int* mat, int* local_res, int* global_res,
    int c, int* vec, int* sizes, int* displs, int my_rank);
void MatVecMult_cols(int* mat, int* local_res,
    int* global_res, int r, int local_c, int* vec);
void MatVecMult_blocks(int my_rank, int comm_sz,
    int r, int c, int* A, int* v, int* global_res,
    double* max_time);
void PrintVec(int my_rank, int* v, int n);
void BuildSizes(int comm_sz, int r, int c, int* sizes);
void BuildDispls(int comm_sz, int* displs, int* sizes);


int main() {
    double start, finish;
    double local_time, max_time;

    int my_rank, comm_sz;

    MPI_Init(NULL, NULL);

    MPI_Comm_size(MPI_COMM_WORLD, &comm_sz);
    MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);

    int r, c;
    InputDims(my_rank, &r, &c);

    int* A = NULL;
    int* v = calloc(c, sizeof(int));

    if (my_rank == 0) {
        A = calloc(r * c, sizeof(int));

        printf("Matrix:\n");
        for (int i = 0; i < r; i++) {
            for (int j = 0; j < c; j++) {
                A[i * c + j] = rand() % 5;
                printf("%d ", A[i * c + j]);
            }
            printf("\n");
        }

        printf("Vector:\n");
        for (int i = 0; i < c; i++) {
            v[i] = rand() % 5;
            printf("%d ", v[i]);
        }
        printf("\n");
    }

    MPI_Bcast(v, c, MPI_INT, 0, MPI_COMM_WORLD);

    int* sizes_v = calloc(comm_sz, sizeof(int));
    int* displs_v = calloc(comm_sz, sizeof(int));
    int* sizes_m = calloc(comm_sz, sizeof(int));
    int* displs_m = calloc(comm_sz, sizeof(int));

    int* local_res = calloc(r, sizeof(int));
    int* global_res = NULL;

    if (my_rank == 0)
        global_res = calloc(r, sizeof(int));


    // ================= ROWS =================
    BuildSizes(comm_sz, r, 1, sizes_v);
    BuildDispls(comm_sz, displs_v, sizes_v);
    BuildSizes(comm_sz, r, c, sizes_m);
    BuildDispls(comm_sz, displs_m, sizes_m);

    int* m = calloc(sizes_m[my_rank], sizeof(int));
    InputMatrix(A, m, sizes_m, displs_m, my_rank);

    for (int i = 0; i < r; i++)
        local_res[i] = 0;

    MPI_Barrier(MPI_COMM_WORLD);
    
    start = MPI_Wtime();
    MatVecMult_rows(m, local_res, global_res, c, v,
        sizes_v, displs_v, my_rank);
    finish = MPI_Wtime();
    local_time = finish - start;
    MPI_Reduce(&local_time, &max_time, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    
    PrintVec(my_rank, global_res, r);

    if (my_rank == 0)
        printf("Rows time = %e seconds\n", max_time);
    free(m);

    // ================= COLUMNS =================
    BuildSizes(comm_sz, c, 1, sizes_v);
    BuildDispls(comm_sz, displs_v, sizes_v);
    BuildSizes(comm_sz, c, r, sizes_m);
    BuildDispls(comm_sz, displs_m, sizes_m);

    int local_c = sizes_v[my_rank];
    m = calloc(sizes_m[my_rank], sizeof(int));
    int* local_vec = calloc(local_c, sizeof(int));
    for (int i = 0; i < r; i++)
        local_res[i] = 0;

    InputMatrixCols(my_rank, comm_sz, r, c, A, m,
        sizes_m, displs_m, sizes_v, displs_v);
    MPI_Scatterv(v, sizes_v, displs_v, MPI_INT,
        local_vec, local_c, MPI_INT, 0, MPI_COMM_WORLD);

    MPI_Barrier(MPI_COMM_WORLD);

    start = MPI_Wtime();
    MatVecMult_cols(m, local_res, global_res, r, local_c, local_vec);
    finish = MPI_Wtime();
    local_time = finish - start;
    MPI_Reduce(&local_time, &max_time, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    
    PrintVec(my_rank, global_res, r);

    if (my_rank == 0)
        printf("Columns time = %e seconds\n", max_time);

    // ================= BLOCKS =================
    double block_time;

    MatVecMult_blocks(my_rank, comm_sz, r, c, A, v, global_res, &block_time);
    PrintVec(my_rank, global_res, r);

    if (my_rank == 0)
        printf("Blocks time = %e seconds\n", block_time);


    // ================= CLEANUP =================
    free(m);
    free(local_vec);
    free(local_res);
    free(v);

    free(sizes_v);
    free(displs_v);
    free(sizes_m);
    free(displs_m);

    if (my_rank == 0) {
        free(A);
        free(global_res);
    }

    MPI_Finalize();
    return 0;
}

void BuildSizes(int comm_sz, int r, int c, int* sizes) {
    for (int i = 0; i < comm_sz; ++i) {
        sizes[i] = r / comm_sz;
        if (i < r % comm_sz)
            sizes[i]++;
        sizes[i] *= c;
    }
}

void BuildDispls(int comm_sz, int* displs, int* sizes) {
    displs[0] = 0;
    for (int i = 1; i < comm_sz; ++i) {
        displs[i] = displs[i - 1] + sizes[i - 1];
    }
}

void InputDims(int my_rank, int* r, int* c) {
    if (my_rank == 0) {
        scanf("%d", r);
        scanf("%d", c);
    }
    MPI_Bcast(r, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(c, 1, MPI_INT, 0, MPI_COMM_WORLD);
}

void InputVec(int my_rank, int n, int* vec) {
    if (my_rank == 0) {
        for (int i = 0; i < n; i++)
            vec[i] = rand() % 5;
    }
    MPI_Bcast(vec, n, MPI_INT, 0, MPI_COMM_WORLD);
}

void InputMatrix(int* A, int* local_mat, int* sizes, int* displs, int my_rank) {
    MPI_Scatterv(A, sizes, displs, MPI_INT,
        local_mat, sizes[my_rank], MPI_INT, 0, MPI_COMM_WORLD);
}

void InputMatrixCols(int my_rank, int comm_sz, int r, int c, int* A, int* local_mat,
    int* sizes_m, int* displs_m, int* sizes_c, int* displs_c) {
    int* packed = NULL;
    if (my_rank == 0) {
        packed = calloc(r * c, sizeof(int));
        int pos = 0;
        for (int p = 0; p < comm_sz; ++p) {
            for (int i = 0; i < r; ++i) {
                for (int j = 0; j < sizes_c[p]; ++j) {
                    packed[pos++] = A[i * c + displs_c[p] + j];
                }
            }
        }
    }

    MPI_Scatterv(packed, sizes_m, displs_m, MPI_INT,
        local_mat, sizes_m[my_rank], MPI_INT, 0, MPI_COMM_WORLD);

    if (my_rank == 0)
        free(packed);
}

void MatVecMult_rows(int* mat, int* local_res, int* global_res,
    int c, int* vec, int* sizes, int* displs, int my_rank) {
    for (int i = 0; i < sizes[my_rank]; ++i) {
        for (int j = 0; j < c; ++j) {
            local_res[i] += mat[i * c + j] * vec[j];
        }
    }
    MPI_Gatherv(local_res, sizes[my_rank], MPI_INT,
        global_res, sizes, displs, MPI_INT, 0, MPI_COMM_WORLD);
}

void MatVecMult_cols(int* mat, int* local_res,
    int* global_res, int r, int c, int* vec) {
    for (int i = 0; i < r; ++i) {
        for (int j = 0; j < c; ++j) {
            local_res[i] += mat[i * c + j] * vec[j];
        }
    }
    MPI_Reduce(local_res, global_res, r, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);
}

void PrintVec(int my_rank, int *v, int n) {
    if (my_rank == 0) {
        printf("Result: ");
        for (int i = 0; i < n; ++i)
            printf("%d ", v[i]);
        printf("\n");
    }
}

void GetBlock(int n, int p, int coord, int* local_n, int* start) {
    *local_n = n / p;

    if (coord < n % p)
        (*local_n)++;

    *start = coord * (n / p);
    if (coord < n % p)
        *start += coord;
    else
        *start += n % p;
}


void MatVecMult_blocks(int my_rank, int comm_sz,
    int r, int c, int* A, int* v, int* global_res,
    double* max_time) {

    int dims[2] = {0, 0};
    int periods[2] = {0, 0};

    MPI_Dims_create(comm_sz, 2, dims);

    if (dims[0] > r || dims[1] > c) {
        if (my_rank == 0)
            printf("Error: process grid is too large for matrix\n");

        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    MPI_Comm cart_comm;

    MPI_Cart_create(MPI_COMM_WORLD, 2, dims,
        periods, 0, &cart_comm);

    int coords[2];

    MPI_Cart_coords(cart_comm, my_rank, 2, coords);

    int row_coord = coords[0];
    int col_coord = coords[1];

    int local_r, local_c;
    int start_r, start_c;

    GetBlock(r, dims[0], row_coord,
        &local_r, &start_r);

    GetBlock(c, dims[1], col_coord,
        &local_c, &start_c);

    int local_size = local_r * local_c;

    int* local_mat = calloc(local_size, sizeof(int));

    int* sizes = NULL;
    int* displs = NULL;
    int* packed = NULL;

    if (my_rank == 0) {
        sizes = calloc(comm_sz, sizeof(int));
        displs = calloc(comm_sz, sizeof(int));
        packed = calloc(r * c, sizeof(int));

        int pos = 0;

        for (int p = 0; p < comm_sz; p++) {
            int p_coords[2];

            MPI_Cart_coords(cart_comm, p, 2, p_coords);

            int p_local_r, p_local_c;
            int p_start_r, p_start_c;

            GetBlock(r, dims[0], p_coords[0],
                &p_local_r, &p_start_r);

            GetBlock(c, dims[1], p_coords[1],
                &p_local_c, &p_start_c);

            sizes[p] = p_local_r * p_local_c;
            displs[p] = pos;

            for (int i = 0; i < p_local_r; i++) {
                for (int j = 0; j < p_local_c; j++) {
                    packed[pos++] =
                        A[(p_start_r + i) * c + p_start_c + j];
                }
            }
        }
    }

    MPI_Scatterv(packed, sizes, displs, MPI_INT,
        local_mat, local_size, MPI_INT,
        0, cart_comm);

    if (my_rank == 0) {
        free(sizes);
        free(displs);
        free(packed);
    }

    int* local_res = calloc(local_r, sizeof(int));
    double start_time = MPI_Wtime();
    
    for (int i = 0; i < local_r; i++) {
        for (int j = 0; j < local_c; j++) {
            local_res[i] +=
                local_mat[i * local_c + j] * v[start_c + j];
        }
    }

    MPI_Comm row_comm;

    MPI_Comm_split(cart_comm, row_coord, col_coord,
        &row_comm);

    MPI_Comm leaders_comm;

    int color = (col_coord == 0) ? 0 : MPI_UNDEFINED;

    MPI_Comm_split(cart_comm, color, row_coord,
        &leaders_comm);

    int* result_sizes = NULL;
    int* result_displs = NULL;

    if (my_rank == 0) {
        result_sizes = calloc(dims[0], sizeof(int));
        result_displs = calloc(dims[0], sizeof(int));

        for (int i = 0; i < dims[0]; i++) {
            int start;

            GetBlock(r, dims[0], i,
                &result_sizes[i], &start);

            if (i == 0)
                result_displs[i] = 0;
            else
                result_displs[i] =
                    result_displs[i - 1] + result_sizes[i - 1];
        }
    }

    int* row_res = NULL;
    if (col_coord == 0)
        row_res = calloc(local_r, sizeof(int));

    MPI_Barrier(cart_comm);

    MPI_Reduce(local_res, row_res, local_r,
        MPI_INT, MPI_SUM, 0, row_comm);

    if (col_coord == 0) {
        MPI_Gatherv(row_res, local_r, MPI_INT,
            global_res, result_sizes, result_displs,
            MPI_INT, 0, leaders_comm);
    }

    double finish_time = MPI_Wtime();

    double local_time = finish_time - start_time;


    MPI_Reduce(&local_time, max_time, 1,
        MPI_DOUBLE, MPI_MAX, 0, cart_comm);

    free(local_mat);
    free(local_res);

    if (row_res != NULL)
        free(row_res);

    if (my_rank == 0) {
        free(result_sizes);
        free(result_displs);
    }

    MPI_Comm_free(&row_comm);

    if (col_coord == 0)
        MPI_Comm_free(&leaders_comm);

    MPI_Comm_free(&cart_comm);
}
