#include <iostream>
#include <random>
#include <chrono>
#include "vector_store.h"
using namespace std;

double recall(const vector<pair<double, int>>& exact,
              const vector<pair<double, int>>& approx) {
    int count = 0;
    for (const auto& e : exact)
        for (const auto& a : approx)
            if (e.second == a.second) count++;
    return (double)count / exact.size();
}

int main() {
    const int D = 128;
    mt19937 gen(42);
    uniform_real_distribution<double> place(0, 100);
    normal_distribution<double> noise(0, 10);

    // 100 "topics": real embeddings usually form groups like this
    vector<vector<double>> topics(100, vector<double>(D));
    for (auto& t : topics)
        for (double& x : t) x = place(gen);

    auto randomVec = [&]() {
        vector<double> v = topics[gen() % topics.size()];
        for (double& x : v) x += noise(gen);
        return v;
    };

    for (int n : {1000, 10000, 100000}) {
        VectorStore store(D);
        for (int i = 0; i < n; i++) store.insert(i, randomVec());

        size_t nlist = (size_t)sqrt(n);          // common starting choice
        auto t0 = chrono::steady_clock::now();
        store.buildIndex(nlist, 10);
        auto t1 = chrono::steady_clock::now();
        cout << "\nN=" << n << " nlist=" << nlist << " build "
             << chrono::duration<double>(t1 - t0).count() << " s" << endl;
        store.printMemory();
        
        vector<vector<double>> queries;
        for (int i = 0; i < 100; i++) queries.push_back(randomVec());

        vector<vector<pair<double, int>>> exact;
        t0 = chrono::steady_clock::now();
        for (const auto& q : queries) exact.push_back(store.search(q, 10));
        t1 = chrono::steady_clock::now();
        double brute = chrono::duration<double, milli>(t1 - t0).count() / 100;
        cout << "brute " << brute << " ms" << endl;

        for (size_t nprobe : {1, 5, 10}) {
            vector<vector<pair<double, int>>> found;
            t0 = chrono::steady_clock::now();
            for (const auto& q : queries)
                found.push_back(store.searchIVF(q, 10, nprobe));
            t1 = chrono::steady_clock::now();
            double ms = chrono::duration<double, milli>(t1 - t0).count() / 100;

            double total = 0;
            for (int i = 0; i < 100; i++) total += recall(exact[i], found[i]);
            cout << "nprobe " << nprobe << " recall " << total / 100
                 << " time " << ms << " ms speedup " << brute / ms << "x" << endl;
        }
    }
}