#include <iostream>
#include <vector>
#include <cmath>
using namespace std;

double cosine(const vector<double>& a, const vector<double>& b) {
    double dot = 0, na = 0, nb = 0;
    for (size_t i = 0; i < a.size(); i++) {
        dot += a[i] * b[i];   // dot product
        na  += a[i] * a[i];   // a ki length ka square
        nb  += b[i] * b[i];   // b ki length ka square
    }
    return dot / (sqrt(na) * sqrt(nb));
}
double euclidean(const vector<double>& a, const vector<double>& b) {
    double sum = 0;
    for (size_t i = 0; i < a.size(); i++) {
       double diff = a[i] - b[i];   // dono ka difference
       sum += diff * diff;         // difference ka square
    }
          return sqrt(sum);       // square root
}
int main() {
    cout << cosine({1, 2}, {2, 4}) << endl;
    cout << euclidean({1, 2}, {2, 4}) << endl;
}