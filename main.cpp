#include <iostream>
#include <sstream>
#include <cmath>
#include "vector_store.h"
using namespace std;

// "1,2,3" text ko {1, 2, 3} banata hai
vector<double> parseVector(const string& text) {
    stringstream ss(text);
    string part;
    vector<double> v;
    while (getline(ss, part, ',')) v.push_back(stod(part));
    return v;
}

void build(const string& csv, const string& indexFile) {
    ifstream in(csv);
    if (!in) throw runtime_error("CSV file nahi mili");

    vector<pair<int, vector<double>>> rows;
    string line;
    while (getline(in, line)) {
        if (line.find_first_not_of(" \t\r") == string::npos) continue;
        vector<double> v = parseVector(line);
        if (v.size() < 2) throw invalid_argument("har line me ID aur values chahiye");
        int id = (int)v[0];
        v.erase(v.begin());
        rows.push_back({id, v});
    }
    if (rows.empty()) throw invalid_argument("CSV khali hai");

    VectorStore store(rows[0].second.size());
    for (const auto& r : rows) store.insert(r.first, r.second);

    size_t nlist = max(1, (int)sqrt(rows.size()));
    store.buildIndex(nlist, 10);
    store.save(indexFile);
    cout << rows.size() << " vectors, " << nlist << " lists, saved: " << indexFile << endl;
}

void runSearch(const string& indexFile, const string& text, size_t k, size_t nprobe) {
    vector<double> query = parseVector(text);
    VectorStore store(query.size());
    store.load(indexFile);
    for (const auto& r : store.searchIVF(query, k, nprobe))
        cout << "ID " << r.second << " distance " << r.first << endl;
}

int main(int argc, char* argv[]) {
    try {
        string cmd = argc > 1 ? argv[1] : "";
        if (cmd == "build" && argc == 4)
            build(argv[2], argv[3]);
        else if (cmd == "search" && (argc == 5 || argc == 6))
            runSearch(argv[2], argv[3], stoul(argv[4]), argc == 6 ? stoul(argv[5]) : 5);
        else {
            cout << "Usage:\n"
                 << "  vectorforge build <data.csv> <index.bin>\n"
                 << "  vectorforge search <index.bin> \"v1,v2,...\" <k> [nprobe]\n";
            return 1;
        }
    } catch (const exception& e) {
        cout << "Error: " << e.what() << endl;
        return 1;
    }
}