#include <iostream>
#include <vector>
#include <cmath>
#include <unordered_map>
#include <stdexcept>
#include <algorithm>
#include <random>
#include "metrics.h"
#include "ivf.h"
using namespace std;

enum class Metric { Euclidean, Cosine, Dot };

class VectorStore
{
private:
    size_t dim;
    unordered_map<int, vector<double>> data;
        vector<int> ids;
    vector<vector<double>> points, centres;
    vector<vector<int>> lists;

public:
    VectorStore(size_t d) : dim(d) {}

    void insert(int id, const vector<double> &v)
    {
        if (v.size() != dim)
            throw invalid_argument("dimension galat hai");
        if (data.count(id))
            throw invalid_argument("ye id pehle se hai");
        data[id] = v;
                centres.clear();
    }

    size_t size() const { return data.size(); }

    // ---------- search ----------
   vector<pair<double, int>> search(const vector<double>& query, size_t k,
                                 Metric m = Metric::Euclidean) const {
    
        vector<pair<double, int>> results;
        for (const auto &item : data)
        {
            double d;
            if (m == Metric::Euclidean)   d = euclidean(query, item.second);
            else if (m == Metric::Cosine) d = cosine(query, item.second);
            else                          d = dot(query, item.second);
                 results.push_back({d, item.first});
        }
        if (m == Metric::Euclidean)
            sort(results.begin(), results.end());     
        else
            sort(results.rbegin(), results.rend());   
        if (results.size() > k) results.resize(k);
        return results;
    }

    void buildIndex(size_t nlist, int rounds) {
        if (nlist == 0 || nlist > data.size()) throw invalid_argument("nlist galat hai");
        ids.clear();
        points.clear();
        for (const auto& item : data) ids.push_back(item.first);
        sort(ids.begin(), ids.end());       // har run me same order
        for (int id : ids) points.push_back(data[id]);

        centres =  kmeans(points, nlist, rounds); 
        lists =  buildLists(points, centres);  
    }

    vector<pair<double, int>> searchIVF(const vector<double>& query,
                                        size_t k, size_t nprobe) const {
        if (centres.empty()) throw invalid_argument("pehle buildIndex chalao");
        if (query.size() != dim) throw invalid_argument("query dimension galat hai");
        auto results = ivfSearch(points, centres, lists, query, k, nprobe);
        for (auto& r : results)
            r.second = ids[r.second];
        return results;
    }
};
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
} 