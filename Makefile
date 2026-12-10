main:
	gcc -O2 -fopenmp main.c -o main
    OMP_NUM_THREADS=8 ./main
