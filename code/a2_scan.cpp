// CS4172 Assignment 2: The Antivirus Scanner
// Compile:  g++ -fopenmp a2_scan.cpp -o a2_scan
// Run:      ./a2_scan SEED        (SEED = last 3 digits of your roll number)
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <omp.h>

const int FILES   = 400;       // files to scan
const int THREADS = 4;
const int BLOCKS  = 100000;     // blocks in 1 MB
const int ENTRIES = 1000000;   // entries in the scan log (Part 4)

int seed;
int size_mb[FILES];            // size of each file; scanning time grows with size

void make_files() {            // 360 small files, then 40 large disk images
    srand(seed);
    for (int i = 0; i < FILES; i++)
        size_mb[i] = (i < 360) ? 1 + rand() % 3 : 50 + rand() % 21;
}

bool is_suspicious(int file, int block) {
    unsigned x = seed * 7919u + file * 104729u + block * 1299709u;
    x ^= x >> 13;  x *= 2654435761u;  x ^= x >> 16;
    return x % 50 == 0;
}

// ---------- Serial version: correct, do not change ----------
void scan_serial(long &suspicious, int &largest) {
    suspicious = 0;  largest = 0;
    for (int i = 0; i < FILES; i++) {
        for (int b = 0; b < size_mb[i] * BLOCKS; b++)
            if (is_suspicious(i, b)) suspicious++;
        if (size_mb[i] > largest) largest = size_mb[i];
    }
}

// ---------- PART 1: add one OpenMP line ----------
void scan_parallel(long &suspicious_out, int &largest_out) {
    long suspicious = 0;
    int  largest = 0;
    #pragma omp parallel for num_threads(THREADS) reduction(+:suspicious) reduction(max:largest)
    for (int i = 0; i < FILES; i++) {
        for (int b = 0; b < size_mb[i] * BLOCKS; b++)
            if (is_suspicious(i, b)) suspicious++;
        if (size_mb[i] > largest) largest = size_mb[i];
    }
    suspicious_out = suspicious;  largest_out = largest;
}

// ---------- PART 2: a colleague's version. Find the error and fix it ----------
long scan_colleague() {
    long suspicious = 0;
    #pragma omp parallel for num_threads(THREADS) reduction(+:suspicious)
    for (int i = 0; i < FILES; i++) {
        int found = 0;
        for (int b = 0; b < size_mb[i] * BLOCKS; b++)
            if (is_suspicious(i, b)) found++;
        suspicious += found;
    }
    return suspicious;
}

// ---------- PART 3: change only what is inside schedule( ) ----------
// Try:  schedule(static)   schedule(static, 1)   schedule(dynamic)
void scan_balance(long work[]) {
    #pragma omp parallel for num_threads(THREADS) schedule(static)
    for (int i = 0; i < FILES; i++) {
        int found = 0;
        for (int b = 0; b < size_mb[i] * BLOCKS; b++)
            if (is_suspicious(i, b)) found++;
        work[omp_get_thread_num()] += size_mb[i];     // MB scanned by this thread
    }
}

// ---------- PART 4: which loop is safe for parallel for? ----------
void loop_A(std::vector<long> &risk, const std::vector<long> &hits) {
    #pragma omp parallel for num_threads(THREADS)
    for (int i = 1; i < ENTRIES; i++)
        risk[i] = 10 * hits[i] + 5;
}
void loop_B(std::vector<long> &chain, const std::vector<long> &hits) {
    #pragma omp parallel for num_threads(THREADS)
    for (int i = 1; i < ENTRIES; i++)
        chain[i] = (chain[i-1] * 31 + hits[i]) % 1000003;
}

int main(int argc, char **argv) {
    if (argc < 2) { printf("Usage: ./a2_scan SEED\n"); return 1; }
    seed = atoi(argv[1]);
    make_files();

    long s, p;  int ls, lp;
    double t0 = omp_get_wtime();  scan_serial(s, ls);
    double t1 = omp_get_wtime();  scan_parallel(p, lp);
    double t2 = omp_get_wtime();
    printf("PART 1\n  serial:    suspicious = %ld, largest = %d MB, time = %.2f s\n", s, ls, t1 - t0);
    printf("  parallel:  suspicious = %ld, largest = %d MB, time = %.2f s   %s\n",
           p, lp, t2 - t1, (s == p && ls == lp) ? "CORRECT" : "WRONG");

    long c = scan_colleague();
    printf("PART 2\n  colleague: suspicious = %ld   %s\n", c, c == s ? "CORRECT" : "WRONG");

    long work[THREADS] = {0}, total = 0;
    scan_balance(work);
    for (int t = 0; t < THREADS; t++) total += work[t];
    printf("PART 3\n");
    for (int t = 0; t < THREADS; t++)
        printf("  thread %d: %5ld MB  %5.1f%%\n", t, work[t], 100.0 * work[t] / total);

    std::vector<long> hits(ENTRIES), risk(ENTRIES, 0), chain(ENTRIES, 0);
    for (int i = 0; i < ENTRIES; i++) hits[i] = (i * 7L + seed) % 100;
    loop_A(risk, hits);  loop_B(chain, hits);
    long badA = 0, badB = 0, prev = 0;
    for (int i = 1; i < ENTRIES; i++) {
        if (risk[i] != 10 * hits[i] + 5) badA++;
        prev = (prev * 31 + hits[i]) % 1000003;
        if (chain[i] != prev) badB++;
    }
    printf("PART 4\n  loop A: %ld wrong values\n  loop B: %ld wrong values\n", badA, badB);
}
