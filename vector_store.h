#pragma once
#include <vector>
#include <unordered_map>
#include <stdexcept>
#include <algorithm>
#include "metrics.h"
#include "ivf.h"

using std::vector;
using std::pair;
using std::unordered_map;
using std::invalid_argument;
using std::sort;

enum class Metric { Euclidean, Cosine, Dot };

class VectorStore {
private:
    size_t dim;
    unordered_map<int, vector<double>> data;
    vector<int> ids;
    vector<vector<double>> points, centres;
    vector<vector<int>> lists;

public:
    VectorStore(size_t d) : dim(d) {}

    void insert(int id, const vector<double>& v) {
        if (v.size() != dim) throw invalid_argument("dimension galat hai");
        if (data.count(id)) throw invalid_argument("ye id pehle se hai");
        data[id] = v;
        centres.clear();
    }

    size_t size() const { return data.size(); }

    vector<pair<double, int>> search(const vector<double>& query, size_t k,
                                     Metric m = Metric::Euclidean) const {
        if (query.size() != dim) throw invalid_argument("query dimension galat hai");
        vector<pair<double, int>> results;
        for (const auto& item : data) {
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
        sort(ids.begin(), ids.end());
        for (int id : ids) points.push_back(data[id]);
        centres = kmeans(points, nlist, rounds);
        lists = buildLists(points, centres);
    }

    vector<pair<double, int>> searchIVF(const vector<double>& query,
                                        size_t k, size_t nprobe) const {
        if (centres.empty()) throw invalid_argument("pehle buildIndex chalao");
        if (query.size() != dim) throw invalid_argument("query dimension galat hai");
        auto results = ivfSearch(points, centres, lists, query, k, nprobe);
        for (auto& r : results) r.second = ids[r.second];
        return results;
    }
};