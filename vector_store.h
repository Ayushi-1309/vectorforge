#pragma once
#include <vector>
#include <unordered_map>
#include <stdexcept>
#include <algorithm>
#include "metrics.h"
#include "ivf.h"
#include <fstream>
#include <string>
#include <iostream>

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
    static void put(std::ofstream& out, size_t x) { out.write((const char*)&x, sizeof x); }
    static size_t get(std::ifstream& in) { size_t x = 0; in.read((char*)&x, sizeof x); return x; }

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
        void save(const std::string& path) const {
        if (centres.empty()) throw invalid_argument("pehle buildIndex chalao");
        std::ofstream out(path, std::ios::binary);
        if (!out) throw std::runtime_error("file nahi khuli");
        put(out, dim); put(out, ids.size()); put(out, centres.size());
        out.write((const char*)ids.data(), ids.size() * sizeof(int));
        for (const auto& p : points)  out.write((const char*)p.data(), dim * sizeof(double));
        for (const auto& c : centres) out.write((const char*)c.data(), dim * sizeof(double));
        for (const auto& l : lists) {
            put(out, l.size());                     // pehle list ki length
            out.write((const char*)l.data(), l.size() * sizeof(int));
        }
    }

    void load(const std::string& path) {
        std::ifstream in(path, std::ios::binary);
        if (!in) throw std::runtime_error("file nahi mili");
        if (get(in) != dim) throw invalid_argument("file ka dimension alag hai");
        size_t n = get(in), nlist = get(in);

        vector<int> newIds(n);
        in.read((char*)newIds.data(), n * sizeof(int));
        vector<vector<double>> newPoints(n, vector<double>(dim)), newCentres(nlist, vector<double>(dim));
        for (auto& p : newPoints)  in.read((char*)p.data(), dim * sizeof(double));
        for (auto& c : newCentres) in.read((char*)c.data(), dim * sizeof(double));
        vector<vector<int>> newLists(nlist);
        for (auto& l : newLists) {
            l.resize(get(in));
            in.read((char*)l.data(), l.size() * sizeof(int));
        }
        if (!in) throw std::runtime_error("file adhoori hai");

        ids = newIds; points = newPoints; centres = newCentres; lists = newLists;
        data.clear();
        for (size_t i = 0; i < n; i++) data[ids[i]] = points[i];
    }
    void printMemory() const {
        double mb = 1024.0 * 1024.0;
        double vectors = data.size() * dim * sizeof(double) / mb;
        double copy = points.size() * dim * sizeof(double) / mb;
        double index = (centres.size() * dim * sizeof(double)
                        + (ids.size() + points.size()) * sizeof(int)) / mb;
        std::cout << "memory: vectors " << vectors << " MB, copy " << copy
                  << " MB, index " << index << " MB" << std::endl;
    }
};
    