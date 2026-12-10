#include <stdio.h>
#include <omp.h>
#include <math.h>
#include <inttypes.h>
#include <stdlib.h>

#define LIMIT 100ULL

int main(void) {
  uint64_t count = 1;
  uint64_t rootLimit = sqrt(LIMIT);
  uint8_t *isPrime = calloc(LIMIT, 8);
  for (int i = 0; i < rootLimit; i++) {
    if (!isPrime[i]) {
      count++;
      uint64_t num = (i << 1) + 3;
      for(int j = i + num; j < rootLimit; j += num) {
	isPrime[j] = 1;
      }
    }
  }
  printf("%ld\n", count);
  free(isPrime);
  return 0;
}
