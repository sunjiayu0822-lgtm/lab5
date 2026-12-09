/*
 * solver.c - Cache Lab Bonus: 逆向推断缓存参数
 *
 * 思路：
 *   1) 块偏移 b：flush 后载入块 0，再探测 1,2,4,...，第一个 miss 的 2 的幂就是块大小。
 *   2) 相联度 E 与组数 s：对每个 stride D（2 的幂）求"按该间隔最多能放下多少块"。
 *      当 D 恰好是组跨度(或它的倍数)时，这些块都落在同一组，最多放下 E 块；
 *      其它 D 会让块分散到多组，能放更多。于是所有 D 中容量的最小值就是 E，
 *      第一次达到该最小值的最小 D 就是组跨度 S = 2^s。
 *   3) 写分配：flush 后 store(0) 再 load(0)，命中说明写缺失会调入块。
 *   4) 替换策略：填满一组后命中块 0，再调入新块，看块 0 是否被换出。
 *      LRU 会换出别的块(块 0 刚被刷新)；FIFO 会换出块 0；RANDOM 结果不定。
 */
#include "solver.h"

/* 块索引 idx 对应的起始地址（块大小 2^b） */
static uint32_t blk(int idx, int b)
{
    return (uint32_t)((uint64_t)idx << b);
}

/* 按 stride D（块为单位）最多能放下多少块：flush 后载入 0,D,2D,... 再回读，
 * 回读全部命中说明这些块都还在。二分查找最大 n。 */
static int cap_at_stride(int b, int D)
{
    int lo = 1, hi = 8192;   /* C = S*E 最大 = 512*16 */
    while (lo < hi) {
        int mid = (lo + hi + 1) / 2;
        int i, hits = 0;
        cache_flush();
        for (i = 0; i < mid; i++)
            cache_load(blk(i * D, b));
        for (i = 0; i < mid; i++)
            if (cache_load(blk(i * D, b)))
                hits++;
        if (hits == mid)
            lo = mid;
        else
            hi = mid - 1;
    }
    return lo;
}

/* 已知 b、S、E，推断替换策略 */
static int find_policy(int b, int S, int E)
{
    int i, j, present = 0, absent = 0;

    if (E == 1)
        return POLICY_LRU;   /* E=1 不评分，随便填 */

    for (i = 0; i < 100; i++) {
        cache_flush();
        for (j = 0; j < E; j++)                 /* 填满组 0 的 E 行 */
            cache_load(blk(j * S, b));
        cache_load(0);                           /* 命中刷新块 0 */
        cache_load(blk(E * S, b));               /* 再调入一块，换出一行 */
        if (cache_load(0))                       /* 块 0 还在？ */
            present++;
        else
            absent++;
    }
    if (absent == 0)
        return POLICY_LRU;      /* 块 0 从不被换出 */
    if (present == 0)
        return POLICY_FIFO;     /* 块 0 总是被换出 */
    return POLICY_RANDOM;       /* 结果不定 */
}

void solve(void)
{
    int b = 0, E, S = 1, s = 0, D, wa, policy;

    /* 1. 块偏移位数 b */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* 2. 相联度 E 与组跨度 S：遍历所有 2 的幂 stride，取最小容量 */
    E = 8192;
    for (D = 1; D <= 512; D <<= 1) {
        int cap = cap_at_stride(b, D);
        if (cap < E) {
            E = cap;
            S = D;
        }
    }

    /* 3. s = log2(S) */
    while ((1 << s) < S)
        s++;

    /* 4. 写分配：flush 后 store(0)，再 load(0) 看是否命中 */
    cache_flush();
    cache_store(0);
    wa = cache_load(0);

    /* 5. 替换策略 */
    policy = find_policy(b, S, E);

    report(b, s, E, policy, wa);
}
