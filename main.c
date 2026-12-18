#include <stdio.h>
#include <omp.h>
#include <math.h>
#include <inttypes.h>
#include <stdlib.h>

#define LIMIT 100000000000ULL
#define SIZE 500000ULL

int main(void) {
  uint8_t primeSet[] = {7, 11, 13, 17, 19, 23, 29, 1};
  uint64_t rootLimit = sqrt(LIMIT);
  uint8_t *isPrime = calloc(rootLimit, sizeof(uint8_t));
  uint64_t *prime = malloc(sizeof(uint64_t) * rootLimit);
  uint64_t prime_cou = 0;
  for (uint64_t i = 0; i < rootLimit; i++) {
    uint8_t base = 30 * i;
    if (!isPrime[base + primeSet[i & 7]]) {
      uint64_t num = (i << 1) + 3;
      prime[prime_cou++] = num;
      for (uint64_t j = (num * num - 3) >> 1; j < rootLimit; j += num)
	isPrime[j] = 1;
    }
  }
  uint8_t set[] = {1, 7, 11, 13, 17, 19, 23, 29};
  uint64_t seg = LIMIT / SIZE;
  uint64_t *counts = malloc(sizeof(uint64_t) * seg);
  uint64_t *maxs = malloc(sizeof(uint64_t) * seg);
  #pragma omp parallel for
  for (uint64_t i = 0; i < seg; i++) {
    uint8_t *segIsPrime = calloc(SIZE, 1);
    uint64_t segCount = 0;
    uint64_t segMax = 0;
    uint64_t segStart = i * SIZE;
    uint64_t segEnd = segStart + SIZE;
    for (uint64_t j = 0; j < prime_cou; j++) {
      uint64_t num = prime[j];
      uint64_t suq = num * num;
      uint64_t tar = ((((segStart << 1) + 3 + num - 1) / num) * num);
      if (!(tar & 1))
	tar += num;
      if (tar < suq)
	tar = suq;
      tar = (tar - 3) >> 1;
      for (; tar < segEnd; tar += num)
        segIsPrime[tar - segStart] = 1;
    }
    for (uint64_t j = 0; j < SIZE; j++) {
      if (!segIsPrime[j]) {
	segCount++;
	segMax = j;
      }
    }
    counts[i] = segCount;
    maxs[i] = segMax + segStart;
    free(segIsPrime);
  }
  uint64_t count = 1;
  uint64_t max = 0;
  for (uint64_t i = 0; i < seg; i++) {
    count += counts[i];
    if (max < maxs[i]) max = maxs[i];
  }
  printf("%"PRIu64" %"PRIu64"\n", count, (max << 1) + 3);
  free(prime);
  free(isPrime);
  free(counts);
  free(maxs);
  return 0;
}
