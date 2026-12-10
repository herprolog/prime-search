#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <omp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SEARCH_LIMIT 100000000000000ULL
#define TIME_LIMIT_SECONDS 60.0
#define STOP_AFTER_SECONDS 59.0
#define SEGMENT_ODDS (1U << 20)

typedef struct {
    uint64_t count;
    uint64_t last_prime;
} SegmentResult;

static double elapsed_seconds(const struct timespec *start)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);

    return (double)(now.tv_sec - start->tv_sec)
        + (double)(now.tv_nsec - start->tv_nsec) / 1000000000.0;
}

static uint32_t *generate_base_primes(uint32_t limit, size_t *prime_count)
{
    uint8_t *composite = calloc((size_t)limit + 1, sizeof(*composite));
    uint32_t *primes = malloc(((size_t)limit / 2 + 1) * sizeof(*primes));

    if (composite == NULL || primes == NULL) {
        free(composite);
        free(primes);
        return NULL;
    }

    size_t count = 0;

    for (uint32_t n = 3; n <= limit; n += 2) {
        if (composite[n]) {
            continue;
        }

        primes[count++] = n;

        if ((uint64_t)n * n <= limit) {
            for (uint64_t multiple = (uint64_t)n * n;
                 multiple <= limit;
                 multiple += (uint64_t)n * 2) {
                composite[multiple] = 1;
            }
        }
    }

    free(composite);
    *prime_count = count;
    return primes;
}

/*
 * 篩の対象は low 以上の奇数 len 個。
 * low は必ず奇数で、flags[i] が 1 なら素数候補として残っている。
 */
static SegmentResult sieve_segment(
    uint64_t low,
    size_t len,
    const uint32_t *base_primes,
    size_t base_count,
    uint8_t *flags)
{
    memset(flags, 1, len);

    uint64_t high = low + 2ULL * (len - 1);

    for (size_t i = 0; i < base_count; i++) {
        uint64_t p = base_primes[i];
        uint64_t square = p * p;

        if (square > high) {
            break;
        }

        uint64_t first = square;

        if (first < low) {
            uint64_t remainder = low % p;
            first = remainder == 0 ? low : low + (p - remainder);
        }

        if ((first & 1ULL) == 0) {
            first += p;
        }

        if (first > high) {
            continue;
        }

        size_t index = (size_t)((first - low) / 2);

        for (size_t j = index; j < len; j += (size_t)p) {
            flags[j] = 0;
        }
    }

    SegmentResult result = {0, 0};

    for (size_t i = 0; i < len; i++) {
        if (flags[i]) {
            result.count++;
            result.last_prime = low + 2ULL * i;
        }
    }

    return result;
}

int main(void)
{
    struct timespec start;
    clock_gettime(CLOCK_MONOTONIC, &start);

    uint32_t root = (uint32_t)sqrt((double)SEARCH_LIMIT);
    while ((uint64_t)(root + 1) * (root + 1) <= SEARCH_LIMIT) {
        root++;
    }
    while ((uint64_t)root * root > SEARCH_LIMIT) {
        root--;
    }

    size_t base_count = 0;
    uint32_t *base_primes = generate_base_primes(root, &base_count);

    if (base_primes == NULL) {
        fprintf(stderr, "基礎素数のメモリ確保に失敗しました。\n");
        return EXIT_FAILURE;
    }

    int thread_count = omp_get_max_threads();
    if (thread_count < 1) {
        thread_count = 1;
    }

    const uint64_t segment_span = 2ULL * SEGMENT_ODDS;
    const uint64_t total_segments =
        (SEARCH_LIMIT - 3ULL) / segment_span + 1ULL;

    SegmentResult *results =
        malloc((size_t)thread_count * sizeof(*results));

    if (results == NULL) {
        fprintf(stderr, "結果配列のメモリ確保に失敗しました。\n");
        free(base_primes);
        return EXIT_FAILURE;
    }

    uint64_t prime_count = 1; /* 素数 2 */
    uint64_t last_prime = 2;
    uint64_t next_segment = 0;
    int allocation_failed = 0;

    printf("探索上限: %" PRIu64 "\n", (uint64_t)SEARCH_LIMIT);
    printf("基礎素数: %zu 個（sqrt(N) = %u）\n", base_count, root);
    printf("OpenMP 最大スレッド数: %d\n", thread_count);
    printf("セグメント: 奇数候補 %u 個\n", SEGMENT_ODDS);
    fflush(stdout);

    while (next_segment < total_segments
           && elapsed_seconds(&start) < STOP_AFTER_SECONDS) {
        uint64_t remaining = total_segments - next_segment;
        int batch_size = remaining < (uint64_t)thread_count
            ? (int)remaining
            : thread_count;

        /*
         * 各スレッドは専用の flags を持つ。
         * バッチ完了後にセグメント番号順で結果を集計する。
         */
        #pragma omp parallel
        {
            uint8_t *flags = malloc(SEGMENT_ODDS * sizeof(*flags));

            if (flags == NULL) {
                #pragma omp atomic write
                allocation_failed = 1;
            }

            #pragma omp for schedule(static)
            for (int i = 0; i < batch_size; i++) {
                if (flags == NULL) {
                    results[i] = (SegmentResult){0, 0};
                    continue;
                }

                uint64_t segment_id = next_segment + (uint64_t)i;
                uint64_t low = 3ULL + segment_id * segment_span;
                uint64_t remaining_values =
                    (SEARCH_LIMIT - low) / 2ULL + 1ULL;
                size_t len = remaining_values < SEGMENT_ODDS
                    ? (size_t)remaining_values
                    : SEGMENT_ODDS;

                results[i] = sieve_segment(
                    low, len, base_primes, base_count, flags);
            }

            free(flags);
        }

        if (allocation_failed) {
            fprintf(stderr, "セグメント用メモリの確保に失敗しました。\n");
            free(results);
            free(base_primes);
            return EXIT_FAILURE;
        }

        for (int i = 0; i < batch_size; i++) {
            prime_count += results[i].count;
            if (results[i].last_prime != 0) {
                last_prime = results[i].last_prime;
            }
        }

        next_segment += (uint64_t)batch_size;
    }

    double elapsed = elapsed_seconds(&start);

    printf("\n===== 結果 =====\n");
    printf("最大の素数: %" PRIu64 "\n", last_prime);
    printf("小さい方から: %" PRIu64 " 番目\n", prime_count);
    printf("探索済み上限: %" PRIu64 "\n",
           next_segment == 0
               ? 2ULL
               : (3ULL + next_segment * segment_span - 2ULL
                  < SEARCH_LIMIT
                    ? 3ULL + next_segment * segment_span - 2ULL
                    : SEARCH_LIMIT));
    printf("完了セグメント数: %" PRIu64 "\n", next_segment);
    printf("経過時間: %.3f 秒（制限 %.1f 秒）\n",
           elapsed, TIME_LIMIT_SECONDS);

    free(results);
    free(base_primes);
    return EXIT_SUCCESS;
}
