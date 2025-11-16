#include <iostream>
#include <vector>
#include <algorithm>
#include <random>
#include <chrono>
#include <fstream>

using namespace std;

struct ArrayGenerator {
    int maxN;
    int lo, hi;
    vector<int> baseRandom;
    vector<int> baseReversed;
    vector<int> baseAlmost;

    ArrayGenerator(int maxN, int lo, int hi) : maxN(maxN), lo(lo), hi(hi) {
        mt19937 rng(123456);
        uniform_int_distribution<int> dist(lo, hi);

        baseRandom.resize(maxN);
        for (int i = 0; i < maxN; ++i)
            baseRandom[i] = dist(rng);

        baseReversed = baseRandom;
        sort(baseReversed.begin(), baseReversed.end(), greater<int>());

        baseAlmost = baseRandom;
        sort(baseAlmost.begin(), baseAlmost.end());
        int swaps = maxN / 100;
        for (int s = 0; s < swaps; ++s) {
            int i = rng() % maxN;
            int j = rng() % maxN;
            swap(baseAlmost[i], baseAlmost[j]);
        }
    }

    vector<int> getRandom(int n) const {
        return vector<int>(baseRandom.begin(), baseRandom.begin() + n);
    }
    vector<int> getReversed(int n) const {
        return vector<int>(baseReversed.begin(), baseReversed.begin() + n);
    }
    vector<int> getAlmostSorted(int n) const {
        return vector<int>(baseAlmost.begin(), baseAlmost.begin() + n);
    }
};

void insertionSort(int* a, int n) {
    for (int i = 1; i < n; ++i) {
        int v = a[i];
        int j = i - 1;
        while (j >= 0 && a[j] > v) {
            a[j + 1] = a[j];
            --j;
        }
        a[j + 1] = v;
    }
}

void mergeRange(int* a, int l, int m, int r, int* buf) {
    int i = l, j = m, k = l;
    while (i < m && j < r)
        buf[k++] = (a[i] <= a[j] ? a[i++] : a[j++]);
    while (i < m)
        buf[k++] = a[i++];
    while (j < r)
        buf[k++] = a[j++];
    for (int p = l; p < r; ++p)
        a[p] = buf[p];
}

void mergeSortRec(int* a, int l, int r, int* buf) {
    int len = r - l;
    if (len <= 1) return;
    int m = (l + r) >> 1;
    mergeSortRec(a, l, m, buf);
    mergeSortRec(a, m, r, buf);
    if (a[m - 1] <= a[m]) return;
    mergeRange(a, l, m, r, buf);
}

void hybridSortRec(int* a, int l, int r, int t, int* buf) {
    int len = r - l;
    if (len <= t) {
        insertionSort(a + l, len);
        return;
    }
    int m = (l + r) >> 1;
    hybridSortRec(a, l, m, t, buf);
    hybridSortRec(a, m, r, t, buf);
    if (a[m - 1] <= a[m]) return;
    mergeRange(a, l, m, r, buf);
}

struct SortTester {
    using Clock = chrono::high_resolution_clock;

    ArrayGenerator gen;
    int runs;

    SortTester(int runs) : gen(100000, 0, 6000), runs(runs) {}

    long long measureMerge(const vector<int>& base) {
        int n = (int)base.size();
        vector<int> a;
        vector<int> buf(n);
        long long total = 0;
        for (int it = 0; it < runs; ++it) {
            a = base;
            auto start = Clock::now();
            mergeSortRec(a.data(), 0, n, buf.data());
            auto elapsed = Clock::now() - start;
            total += chrono::duration_cast<chrono::microseconds>(elapsed).count();
        }
        return total / runs;
    }

    long long measureHybrid(const vector<int>& base, int threshold) {
        int n = (int)base.size();
        vector<int> a;
        vector<int> buf(n);
        long long total = 0;
        for (int it = 0; it < runs; ++it) {
            a = base;
            auto start = Clock::now();
            hybridSortRec(a.data(), 0, n, threshold, buf.data());
            auto elapsed = Clock::now() - start;
            total += chrono::duration_cast<chrono::microseconds>(elapsed).count();
        }
        return total / runs;
    }

    void runAll(const vector<int>& thresholds, const string& filename) {
        ofstream out(filename);
        out << "type,n,algo,threshold,avg_microseconds\n";
        const char* types[3] = {"random", "reversed", "almost"};

        for (int ti = 0; ti < 3; ++ti) {
            for (int n = 500; n <= 100000; n += 100) {
                vector<int> base;
                if (ti == 0) base = gen.getRandom(n);
                else if (ti == 1) base = gen.getReversed(n);
                else base = gen.getAlmostSorted(n);

                long long tMerge = measureMerge(base);
                out << types[ti] << ',' << n << ',' << "merge" << ',' << 0 << ',' << tMerge << '\n';

                for (int thr : thresholds) {
                    long long tHybrid = measureHybrid(base, thr);
                    out << types[ti] << ',' << n << ',' << "hybrid" << ',' << thr << ',' << tHybrid << '\n';
                }
            }
        }
    }
};

int main() {
    SortTester tester(2);
    vector<int> thresholds = {10, 20, 30};
    tester.runAll(thresholds, "results.csv");
    return 0;
}
