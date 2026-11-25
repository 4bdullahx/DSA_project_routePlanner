// Benchmark.cpp - sorting benchmark.
#include "Benchmark.h"
#include <chrono>

// seed = seed * 1103515245 + 12345 (the classic C library formula), keep 31 bits.
unsigned int nextRandom(unsigned int& seed) {
    seed = seed * 1103515245u + 12345u;
    return (seed / 65536u) % 32768u;
}

// Keys like 37.4 (0.0 to 100.0 km, one decimal), ids 0..count-1, groups 0..5.
void makeRandomRecords(DynArray<SortRecord>& records, int count, unsigned int seed) {
    records.clear();
    for (int i = 0; i < count; i++) {
        SortRecord r;
        r.id = i;
        r.key = (nextRandom(seed) % 1001) / 10.0;
        r.group = nextRandom(seed) % 6;
        records.add(r);
    }
}

// True if both arrays hold the same ids in the same order.
static bool sameOrder(const DynArray<SortRecord>& a, const DynArray<SortRecord>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (int i = 0; i < a.size(); i++) {
        if (a.get(i).id != b.get(i).id) {
            return false;
        }
    }
    return true;
}

// Milliseconds between two time points.
static double millisBetween(std::chrono::steady_clock::time_point a, std::chrono::steady_clock::time_point b) {
    return std::chrono::duration<double, std::milli>(b - a).count();
}

// Copy the same random data three times, sort each copy with a different algorithm.
BenchmarkRow benchmarkSorts(int size, unsigned int seed) {
    BenchmarkRow row;
    row.size = size;
    DynArray<SortRecord> original;
    makeRandomRecords(original, size, seed);
    DynArray<SortRecord> a = original;
    DynArray<SortRecord> b = original;
    DynArray<SortRecord> c = original;

    std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
    row.bubbleComparisons = bubbleSort(a, SORT_BY_KEY);
    std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
    row.insertionComparisons = insertionSort(b, SORT_BY_KEY);
    std::chrono::steady_clock::time_point t2 = std::chrono::steady_clock::now();
    row.mergeComparisons = mergeSort(c, SORT_BY_KEY);
    std::chrono::steady_clock::time_point t3 = std::chrono::steady_clock::now();

    row.bubbleMs = millisBetween(t0, t1);
    row.insertionMs = millisBetween(t1, t2);
    row.mergeMs = millisBetween(t2, t3);
    row.allSame = sameOrder(a, b) && sameOrder(b, c);
    return row;
}

// One row per size; a different seed for each size.
void runBenchmark(const int sizes[], int sizeCount, DynArray<BenchmarkRow>& rows) {
    rows.clear();
    for (int i = 0; i < sizeCount; i++) {
        rows.add(benchmarkSorts(sizes[i], 2026u + i));
    }
}

// Print one column with a fixed width.
static void cell(std::ostream& out, double value, int width) {
    out.width(width);
    out << value;
}

// Table: size | bubble ms | insertion ms | merge ms | comparisons | same output?
void printBenchmark(std::ostream& out, const DynArray<BenchmarkRow>& rows) {
    out.setf(std::ios::fixed);
    out.precision(3);
    out << "   size   bubble(ms) insertion(ms)  merge(ms)   bubble cmp  insertion cmp  merge cmp  same?\n";
    for (int i = 0; i < rows.size(); i++) {
        const BenchmarkRow& r = rows.get(i);
        out.width(7);
        out << r.size;
        cell(out, r.bubbleMs, 13);
        cell(out, r.insertionMs, 14);
        cell(out, r.mergeMs, 11);
        out.width(13);
        out << r.bubbleComparisons;
        out.width(15);
        out << r.insertionComparisons;
        out.width(11);
        out << r.mergeComparisons;
        out << "  " << (r.allSame ? "yes" : "NO") << "\n";
    }
    out.precision(1);
}
