#include <iostream>
#include <vector>
#include <cmath>
#include <unordered_map>
#include <stdexcept>
#include <algorithm>
using namespace std;

double cosine(const vector<double> &a, const vector<double> &b)
{
    double dot = 0, na = 0, nb = 0;
    for (size_t i = 0; i < a.size(); i++)
    {
        dot += a[i] * b[i];
        na += a[i] * a[i];
        nb += b[i] * b[i];
    }
    if (na == 0 || nb == 0)
        return 0;
    return dot / (sqrt(na) * sqrt(nb));
}

double euclidean(const vector<double> &a, const vector<double> &b)
{
    double sum = 0;
    for (size_t i = 0; i < a.size(); i++)
    {
        double diff = a[i] - b[i];
        sum += diff * diff;
    }
    return sqrt(sum);
}

// ---------- dot function yahan ----------
double dot(const vector<double> &a, const vector<double> &b)
{
    double sum = 0;
    for (size_t i = 0; i < a.size(); i++)
    {
        sum += a[i] * b[i];
    }
    return sum;
}

class VectorStore
{
private:
    size_t dim;
    unordered_map<int, vector<double>> data;

public:
    VectorStore(size_t d) : dim(d) {}

    void insert(int id, const vector<double> &v)
    {
        if (v.size() != dim)
            throw invalid_argument("dimension galat hai");
        if (data.count(id))
            throw invalid_argument("ye id pehle se hai");
        data[id] = v;
    }

    size_t size() const { return data.size(); }

    // ---------- search YAHAN ----------
    vector<pair<double, int>> search(const vector<double> &query, size_t k) const
    {
        vector<pair<double, int>> results;
        for (const auto &item : data)
        {
            double d = euclidean(query, item.second);
            results.push_back({d, item.first});
        }
        sort(results.begin(), results.end());
        if (results.size() > k)
            results.resize(k);
        return results;
    }
};

int main()
{
    cout << cosine({1, 2}, {2, 4}) << endl;
    cout << euclidean({1, 2}, {2, 4}) << endl;
    cout << dot({1, 3}, {4, 2}) << endl;

    VectorStore store(2);
    store.insert(1, {9, 1});
    store.insert(2, {2, 8});
    cout << store.size() << endl; // 2 aana chahiye
    VectorStore s2(2);
    s2.insert(1, {1, 2});
    s2.insert(2, {5, 5});
    s2.insert(3, {3, 1});
    for (const auto &r : s2.search({1, 1}, 2))
    {
        cout << "ID " << r.second << " distance " << r.first << endl;
    }
}