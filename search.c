#include <stdio.h>
#include <omp.h>

int main(void) {
    const long long N = 100000000;
    long long sum = 0;

    #pragma omp parallel for reduction(+:sum)
    for (long long i = 0; i < N; i++) {
        sum += i;
    }

    printf("sum      = %lld\n", sum);
    printf("expected = %lld\n", N * (N - 1) / 2);

    return 0;
}
