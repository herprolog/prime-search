#include <stdio.h>
#include <omp.h>
#include <math.h>
#include <inttypes.h>
#include <stdlib.h>

#define LIMIT 3200000000000ULL
#define SIZE 500000ULL
#define CORE 128

int main(void) {
  uint64_t rootLimit = sqrt(LIMIT);
  uint8_t *isPrime = calloc(rootLimit, sizeof(uint8_t));
  uint64_t *prime = malloc(sizeof(uint64_t) * rootLimit);
  uint64_t prime_cou = 2;
  uint8_t set[] = {1, 3, 2, 1, 2, 1, 2, 3};
  prime[0] = 3;
  prime[1] = 5;
  for (uint64_t i = 2; i < rootLimit; i += set[i & 7]) {
    if (!isPrime[i]) {
      uint64_t num = (i << 1) + 3;
      prime[prime_cou++] = num;
      for (uint64_t j = (num * num - 3) >> 1; j < rootLimit; j += num)
	isPrime[j] = 1;
    }
  }
  uint64_t size = (LIMIT - 1) >> 1;
  uint64_t seg = (size + SIZE - 1) / SIZE;
  uint64_t segRes = (seg + CORE - 1) / CORE;
  uint64_t *counts = malloc(sizeof(uint64_t) * seg);
  uint64_t *maxs = malloc(sizeof(uint64_t) * seg);
  #pragma omp parallel for
  for (uint64_t i = 0; i < CORE; i++) {
    uint64_t *startNum = malloc(sizeof(uint64_t) * prime_cou);
    for (uint64_t j = 0; j < prime_cou; j++) {
      uint64_t threStart = i * segRes * SIZE;
      uint64_t primeTar = prime[j];
      startNum[j] = (((threStart << 1) + 3 + primeTar - 1) / primeTar)
	            * primeTar;
    }
    for (uint64_t j = 0; j < segRes; j++) {
      uint64_t base = i * segRes + j;
      if (base >= seg)
	break;
      uint8_t *segIsPrime = calloc(SIZE, 1);
      uint64_t segCount = 0;
      uint64_t segMax = 0;
      uint64_t segStart = base * SIZE;
      uint64_t segEnd = segStart + SIZE;
      if (segEnd > size)
	segEnd = size;
      for (uint64_t k = 0; k < prime_cou; k++) {
	uint64_t num = prime[k];
	uint64_t suq = num * num;
	uint64_t tar = startNum[k];
	if (!(tar & 1))
	  tar += num;
	if (tar < suq)
	  tar = suq;
	tar = (tar - 3) >> 1;
	for (; tar < segEnd; tar += num)
	  segIsPrime[tar - segStart] = 1;
	startNum[k] = (tar << 1) + 3;
      }
      for (uint64_t k = 0; k < segEnd - segStart; k++) {
	if (!segIsPrime[k]) {
	  segCount++;
	  segMax = k;
	}
      }
      counts[base] = segCount;
      maxs[base] = segMax + segStart;
      free(segIsPrime);
    }
    free(startNum);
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
