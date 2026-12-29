#pragma once
#include <vector>
#include <algorithm>
#include "metrics.h"

inline int nearest(const std::vector<double>& p,
                   const std::vector<std::vector<double>>& centres) {
    int best = 0;
    double bestDist = euclidean(p, centres[0]);
    for (size_t i = 1; i < centres.size(); i++) {
        double d = euclidean(p, centres[i]);
        if (d < bestDist) { bestDist = d; best = i; }
    }
    return best;
}

inline std::vector<double> average(const std::vector<std::vector<double>>& points) {
    std::vector<double> centre(points[0].size(), 0.0);
    for (const auto& p : points)
        for (size_t i = 0; i < centre.size(); i++) centre[i] += p[i];
    for (size_t i = 0; i < centre.size(); i++) centre[i] /= points.size();
    return centre;
}

inline std::vector<std::vector<double>> kmeans(
        const std::vector<std::vector<double>>& points, size_t k, int rounds) {
    std::vector<std::vector<double>> centres(points.begin(), points.begin() + k);
    for (int r = 0; r < rounds; r++) {
        std::vector<std::vector<std::vector<double>>> groups(k);
        for (const auto& p : points) groups[nearest(p, centres)].push_back(p);
        for (size_t c = 0; c < k; c++)
            if (!groups[c].empty()) centres[c] = average(groups[c]);
    }
    return centres;
}

inline std::vector<std::vector<int>> buildLists(
        const std::vector<std::vector<double>>& points,
        const std::vector<std::vector<double>>& centres) {
    std::vector<std::vector<int>> lists(centres.size());
    for (size_t i = 0; i < points.size(); i++)
        lists[nearest(points[i], centres)].push_back(i);
    return lists;
}

inline std::vector<std::pair<double, int>> ivfSearch(
        const std::vector<std::vector<double>>& points,
        const std::vector<std::vector<double>>& centres,
        const std::vector<std::vector<int>>& lists,
        const std::vector<double>& query, size_t k, size_t nprobe) {
    std::vector<std::pair<double, int>> order, results;
    for (size_t c = 0; c < centres.size(); c++)
        order.push_back({euclidean(query, centres[c]), (int)c});
    std::sort(order.begin(), order.end());

    for (size_t j = 0; j < nprobe && j < order.size(); j++)
        for (int i : lists[order[j].second])
            results.push_back({euclidean(query, points[i]), i});

    std::sort(results.begin(), results.end());
    if (results.size() > k) results.resize(k);
    return results;
}