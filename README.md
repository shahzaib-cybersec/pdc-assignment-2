# CS4172 Assignment 2: The Antivirus Scanner (OpenMP)

Seed: 044 (run as `./a2_scan 44`)

## Files
- `hw.pdf`: scan of the hard copy (graded copy)
- `code/a2_scan.cpp`: final program (Part 1 pragma, Part 2 fix, Part 4 pragmas)
- `output/`: program outputs for each schedule, output before the Part 2 fix, and the Part 3 bar chart

## Compile and run
    g++ -fopenmp code/a2_scan.cpp -o a2_scan
    ./a2_scan 44

## Summary of results
- Part 1: `#pragma omp parallel for num_threads(THREADS) reduction(+:suspicious) reduction(max:largest)` gives CORRECT
- Part 2: `found` was shared between threads (data race); declared it inside the loop
- Part 3: busiest thread share: static 79.9%, static,1 25.7%, dynamic 25.3%
- Part 4: loop A safe (0 wrong); loop B has a loop-carried dependence (wrong values)
