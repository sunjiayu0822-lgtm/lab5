/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, ii, jj, k, tmp;
    int a0, a1, a2, a3, a4, a5, a6, a7;

    if (M == 32 && N == 32) {
        /* 8×8 分块；整行先读入 8 个寄存器再写回，避免对角线读写冲突 */
        for (ii = 0; ii < 32; ii += 8)
            for (jj = 0; jj < 32; jj += 8)
                for (i = ii; i < ii + 8; i++) {
                    a0 = A[i][jj];     a1 = A[i][jj + 1];
                    a2 = A[i][jj + 2]; a3 = A[i][jj + 3];
                    a4 = A[i][jj + 4]; a5 = A[i][jj + 5];
                    a6 = A[i][jj + 6]; a7 = A[i][jj + 7];
                    B[jj][i] = a0;     B[jj + 1][i] = a1;
                    B[jj + 2][i] = a2; B[jj + 3][i] = a3;
                    B[jj + 4][i] = a4; B[jj + 5][i] = a5;
                    B[jj + 6][i] = a6; B[jj + 7][i] = a7;
                }
    } else if (M == 64 && N == 64) {
        /* 8×8 分块，块内再分 4×4 子块，消除 4 行间隔的组冲突 */
        for (ii = 0; ii < 64; ii += 8) {
            for (jj = 0; jj < 64; jj += 8) {
                /* 左上 4×4 转置；右上 4×4 暂存到 B 的左下象限 */
                for (k = ii; k < ii + 4; k++) {
                    a0 = A[k][jj];     a1 = A[k][jj + 1];
                    a2 = A[k][jj + 2]; a3 = A[k][jj + 3];
                    a4 = A[k][jj + 4]; a5 = A[k][jj + 5];
                    a6 = A[k][jj + 6]; a7 = A[k][jj + 7];
                    B[jj][k] = a0;     B[jj + 1][k] = a1;
                    B[jj + 2][k] = a2; B[jj + 3][k] = a3;
                    B[jj][k + 4] = a4;     B[jj + 1][k + 4] = a5;
                    B[jj + 2][k + 4] = a6; B[jj + 3][k + 4] = a7;
                }
                /* 左下 4×4 转到 B 右上；暂存的右上 4×4 转到 B 左下 */
                for (k = jj; k < jj + 4; k++) {
                    a0 = A[ii + 4][k]; a1 = A[ii + 5][k];
                    a2 = A[ii + 6][k]; a3 = A[ii + 7][k];
                    a4 = B[k][ii + 4]; a5 = B[k][ii + 5];
                    a6 = B[k][ii + 6]; a7 = B[k][ii + 7];
                    B[k][ii + 4] = a0; B[k][ii + 5] = a1;
                    B[k][ii + 6] = a2; B[k][ii + 7] = a3;
                    B[k + 4][ii] = a4;     B[k + 4][ii + 1] = a5;
                    B[k + 4][ii + 2] = a6; B[k + 4][ii + 3] = a7;
                }
                /* 右下 4×4 转置 */
                for (k = ii + 4; k < ii + 8; k++) {
                    a0 = A[k][jj + 4]; a1 = A[k][jj + 5];
                    a2 = A[k][jj + 6]; a3 = A[k][jj + 7];
                    B[jj + 4][k] = a0; B[jj + 5][k] = a1;
                    B[jj + 6][k] = a2; B[jj + 7][k] = a3;
                }
            }
        }
    } else {
        /* 通用（61×67）：17×17 分块 */
        for (ii = 0; ii < N; ii += 17)
            for (jj = 0; jj < M; jj += 17)
                for (i = ii; i < ii + 17 && i < N; i++)
                    for (j = jj; j < jj + 17 && j < M; j++) {
                        tmp = A[i][j];
                        B[j][i] = tmp;
                    }
    }
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}

