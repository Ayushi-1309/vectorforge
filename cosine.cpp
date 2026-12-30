#include <iostream>
#include <vector>
#include <cmath>
#include <unordered_map>
#include <stdexcept>
#include <algorithm>
#include <random>
#include "metrics.h"
#include "ivf.h"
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

int main()
{
    VectorStore s2(2);
    s2.insert(1, {1, 2});
    s2.insert(2, {5, 5});
    s2.insert(3, {3, 1});

    cout << "Euclidean:" << endl;
    for (const auto& r : s2.search({1, 1}, 2))
        cout << "ID " << r.second << " distance " << r.first << endl;

    cout << "Cosine:" << endl;
    for (const auto& r : s2.search({1, 1}, 2, Metric::Cosine))
        cout << "ID " << r.second << " score " << r.first << endl;

    cout << "Dot:" << endl;
    for (const auto& r : s2.search({1, 1}, 2, Metric::Dot))
        cout << "ID " << r.second << " score " << r.first << endl;

        cout << nearest({7, 9}, {{1, 1}, {8, 8}}) << endl;
        vector<double> c = average({{0, 0}, {2, 2}, {4, 10}});
        cout << c[0] << " " << c[1] << endl;
        for (const auto& c : kmeans({{1}, {2}, {10}, {11}}, 2, 5))
         cout << "centre " << c[0] << endl;
         auto lists = buildLists({{1}, {2}, {10}, {11}}, {{1.5}, {10.5}});
        for (int i : lists[1]) cout << i << " ";
        cout << endl;
        for (const auto& r : ivfSearch({{1}, {2}, {10}, {11}}, {{1.5}, {10.5}},
                               lists, {9}, 1, 1))
        cout << "index " << r.second << " distance " << r.first << endl;
            VectorStore s3(1);
    s3.insert(101, {1});
    s3.insert(102, {2});
    s3.insert(103, {10});
    s3.insert(104, {11});
    s3.buildIndex(2, 5);
    for (const auto& r : s3.searchIVF({9}, 1, 1))
        cout << "ID " << r.second << " distance " << r.first << endl;
    mt19937 gen(42);                               // 42: har run me same numbers
    uniform_real_distribution<double> dist(0, 100);
    auto randomVec = [&]() {                       // 8 random numbers ka vector
        vector<double> v(8);
        for (double& x : v) x = dist(gen);
        return v;
    };

    VectorStore big(8);
    for (int i = 0; i < 1000; i++) big.insert(i, randomVec());
    big.buildIndex(20, 10);                        // 20 lists, 10 rounds

    vector<vector<double>> queries;
    for (int i = 0; i < 100; i++) queries.push_back(randomVec());

    for (size_t nprobe : {1, 5, 20}) {
        double total = 0;
        for (const auto& q : queries)
            total += recall(big.search(q, 5), big.searchIVF(q, 5, nprobe));
        cout << "nprobe " << nprobe << " recall " << total / queries.size() << endl;
    } 
        s3.save("index.bin");
    VectorStore loaded(1);
    loaded.load("index.bin");
    for (const auto& r : loaded.searchIVF({9}, 1, 1))
        cout << "loaded: ID " << r.second << " distance " << r.first << endl;
} 