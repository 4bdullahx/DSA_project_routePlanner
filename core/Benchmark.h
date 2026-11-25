// Benchmark.h - times bubble, insertion and merge sort on random arrays.
// <chrono> is used here only for timing.
#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <iostream>
#include "DynArray.h"
#include "Sorting.h"

struct BenchmarkRow {
    int size;               // number of values sorted
    double bubbleMs;        // time in milliseconds
    double insertionMs;
    double mergeMs;
    long long bubbleComparisons;
    long long insertionComparisons;
    long long mergeComparisons;
    bool allSame;           // true if the three sorts produced identical output
};

// Our own pseudo-random generator (linear congruential), so we need no <cstdlib>.
unsigned int nextRandom(unsigned int& seed);

// Fill records with `count` random keys between 0 and 100 km.
void makeRandomRecords(DynArray<SortRecord>& records, int count, unsigned int seed);

// Time the three sorts on the same random array of `size` values.
BenchmarkRow benchmarkSorts(int size, unsigned int seed);

// Run sizes 100, 1,000 and 5,000 (or the sizes given) and print a table.
void runBenchmark(const int sizes[], int sizeCount, DynArray<BenchmarkRow>& rows);
void printBenchmark(std::ostream& out, const DynArray<BenchmarkRow>& rows);

#endif
