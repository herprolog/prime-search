#include <stdio.h>
#include <omp.h>
#include <math.h>
#include <inttypes.h>
#include <stdlib.h>

#define LIMIT 5000000ULL
#define SIZE 1000ULL

int main(void) {
  uint64_t rootLimit = sqrt(LIMIT);
  uint8_t *isPrime = calloc(LIMIT, 8);
  for (uint64_t i = 0; i < rootLimit; i++) {
    if (!isPrime[i]) {
      uint64_t num = (i << 1) + 3;
      for (uint64_t j = i + num; j < rootLimit; j += num) {
	isPrime[j] = 1;
      }
    }
  }
  uint64_t seg = LIMIT / SIZE;
  uint64_t *counts = malloc(sizeof(uint64_t) * seg);
  uint64_t *maxs = malloc(sizeof(uint64_t) * seg);
  #pragma pmp parallel for
  for (uint8_t i = 0; i < seg; i++) {
    uint64_t segCount = 0;
    uint64_t segMax = 0;
    uint64_t segStart = i * SIZE;
    uint64_t segEnd = segStart + SIZE;
    for (uint64_t j = 0; j < rootLimit; j++) {
      if (!isPrime[j]) {
	uint64_t num = (j << 1) + 3;
	uint64_t tar = ((segStart + num - 1) / num) * num;
	for (; tar < segEnd; tar += num) {
	  isPrime[tar] = 1;
	}
      }
    }
    for (uint64_t j = segStart; j < segEnd; j++) {
      if (!isPrime[j]) {
	segCount++;
	segMax = j;
      }
    }
    counts[i] = segCount;
    maxs[i] = segMax;
  }
  uint64_t count = 0;
  uint64_t max = 0;
  for (uint8_t i = 0; i < seg; i++) {
    if (count < counts[i]) count = counts[i];
    if (max < maxs[i]) max = maxs[i];
  }
  printf("%ld %ld\n", count, max);
  free(isPrime);
  return 0;
}
