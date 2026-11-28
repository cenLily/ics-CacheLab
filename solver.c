/*
 * solver.c - Cache Lab Bonus: discover geometry and replacement policy.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

/* This returns true exactly when all n distinct blocks fit together.
 * Checking every block avoids assuming which victim RANDOM chooses. */
static int fits(int n, uint32_t stride)
{
    cache_flush();
    for (int i = 0; i < n; ++i)
        cache_load((uint32_t)i * stride);
    for (int i = 0; i < n; ++i)
        if (!cache_load((uint32_t)i * stride))
            return 0;
    return 1;
}

/* Tags are ordered from oldest to newest; -1 denotes an empty line. */
static int model_load(int tags[16], int E, int tag, int policy)
{
    int pos;
    for (pos = 0; pos < E && tags[pos] != tag; ++pos)
        ;
    int hit = pos < E;
    if (hit && policy == POLICY_FIFO)
        return 1;
    if (!hit)
        pos = 0;
    for (int i = pos; i + 1 < E; ++i)
        tags[i] = tags[i + 1];
    tags[E - 1] = tag;
    return hit;
}

void solve(void)
{
    int b = 0, s = 0, E = 1;
    int policy = POLICY_LRU;

    /* Load block 0. The first power-of-two offset that misses is its size. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* The maximum allowed s is 9: this stride always maps to set 0. */
    uint32_t stride = 1u << (b + 9);
    while (E < 16 && fits(E + 1, stride))
        ++E;

    /* E+1 blocks first conflict when the stride reaches one set span. */
    while (s < 9 && fits(E + 1, 1u << (b + s)))
        ++s;
    stride = 1u << (b + s);

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);

    if (E > 1) {
        int lru[16], fifo[16];
        int lru_possible = 1, fifo_possible = 1;
        uint32_t state = 0x9e3779b9u;
        for (int i = 0; i < E; ++i)
            lru[i] = fifo[i] = -1;
        cache_flush();

        /* A reproducible mixed hit/miss stream distinguishes the two
         * deterministic models. Repeated disagreements identify RANDOM;
         * it is not inferred from any single random victim. */
        for (int i = 0; i < 1024; ++i) {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            int tag = (int)(state % (uint32_t)(E + 3));
            int hit = cache_load((uint32_t)tag * stride);
            if (hit != model_load(lru, E, tag, POLICY_LRU))
                lru_possible = 0;
            if (hit != model_load(fifo, E, tag, POLICY_FIFO))
                fifo_possible = 0;
            if (!lru_possible && !fifo_possible)
                break;
        }
        policy = lru_possible ? POLICY_LRU :
                 fifo_possible ? POLICY_FIFO : POLICY_RANDOM;
    }
    report(b, s, E, policy, write_allocate);
}
