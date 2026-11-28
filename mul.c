/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k;
    /* A 2 x 8 output tile reuses one B cache line for two A rows.
     * Keep partial sums in scalars and store each C element just once. */
    for (i = 0; i + 1 < N; i += 2) {
        for (j = 0; j + 7 < N; j += 8) {
            int c00 = 0, c01 = 0, c02 = 0, c03 = 0;
            int c04 = 0, c05 = 0, c06 = 0, c07 = 0;
            int c10 = 0, c11 = 0, c12 = 0, c13 = 0;
            int c14 = 0, c15 = 0, c16 = 0, c17 = 0;
            for (k = 0; k < M; ++k) {
                int a0 = A[i][k], a1 = A[i + 1][k], v;
                v = B[k][j];     c00 += a0 * v; c10 += a1 * v;
                v = B[k][j + 1]; c01 += a0 * v; c11 += a1 * v;
                v = B[k][j + 2]; c02 += a0 * v; c12 += a1 * v;
                v = B[k][j + 3]; c03 += a0 * v; c13 += a1 * v;
                v = B[k][j + 4]; c04 += a0 * v; c14 += a1 * v;
                v = B[k][j + 5]; c05 += a0 * v; c15 += a1 * v;
                v = B[k][j + 6]; c06 += a0 * v; c16 += a1 * v;
                v = B[k][j + 7]; c07 += a0 * v; c17 += a1 * v;
            }
            C[i][j] = c00;     C[i][j + 1] = c01;
            C[i][j + 2] = c02; C[i][j + 3] = c03;
            C[i][j + 4] = c04; C[i][j + 5] = c05;
            C[i][j + 6] = c06; C[i][j + 7] = c07;
            C[i + 1][j] = c10;     C[i + 1][j + 1] = c11;
            C[i + 1][j + 2] = c12; C[i + 1][j + 3] = c13;
            C[i + 1][j + 4] = c14; C[i + 1][j + 5] = c15;
            C[i + 1][j + 6] = c16; C[i + 1][j + 7] = c17;
        }
        for (; j < N; ++j) {
            int c0 = 0, c1 = 0;
            for (k = 0; k < M; ++k) {
                int v = B[k][j];
                c0 += A[i][k] * v;
                c1 += A[i + 1][k] * v;
            }
            C[i][j] = c0;
            C[i + 1][j] = c1;
        }
    }
    for (; i < N; ++i)
        for (j = 0; j < N; ++j) {
            int sum = 0;
            for (k = 0; k < M; ++k)
                sum += A[i][k] * B[k][j];
            C[i][j] = sum;
        }
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);

    /* Register any additional multiply functions */
    registerMulFunction(mul, mul_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}
