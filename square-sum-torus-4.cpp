#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <vector>
using namespace std;

struct Interval { int lo, hi; };
struct Option { int value; Interval range; };

class Search {
    const int bound;
    vector<int> squares;
    vector<unsigned char> is_square;
    vector<vector<int>> left_squares;
    vector<vector<int>> next_axis;
    array<int,16> offset{};
    array<int,4> axis_index{};
    array<bool,16> assigned{};
    array<bool,16> odd{};
    array<array<int,4>,16> adj{};
    array<int,16> nearby{};
    uint64_t cliques = 0;
    uint64_t calls = 0;
    int solved_root = 0;

    Interval trim(Interval r, bool is_odd, int b) const {
        if (is_odd) {
            r.lo = max(r.lo, b - bound);
            r.hi = min(r.hi, (b - 1) / 2);
        } else {
            if (b <= 0) return {1,0};
            r.hi = min(r.hi, bound - b);
        }
        return r;
    }

    bool available(int root) const {
        for (int u = 0; u < 16; ++u) {
            if (!odd[u]) continue;
            for (int v = 0; v < 16; ++v) {
                if (!odd[v] && offset[u] - offset[v] == 2 * root) return false;
            }
        }
        return true;
    }

    bool descend(Interval range, int remaining) {
        ++calls;
        if (!remaining) {
            for (int root = range.lo; root <= range.hi; ++root) {
                if (available(root)) { solved_root = root; return true; }
            }
            return false;
        }
        int best = -1;
        vector<Option> options;
        vector<Option> temp;
        for (int v = 1; v < 16; ++v) {
            if (assigned[v] || nearby[v] == 0) continue;
            int first = -1;
            int upto = 0;
            array<int,4> sum_offsets;
            for (int n : adj[v]) {
                if (!assigned[n]) continue;
                sum_offsets[upto++] = offset[n];
                if (first < 0) first = offset[n];
            }
            temp.clear();
            auto add = [&](int b) {
                for (int i = 0; i < upto; ++i) {
                    const int s = b + sum_offsets[i];
                    if (s < 0 || s > 2 * bound || !is_square[s]) return;
                }
                for (int u = 0; u < 16; ++u) {
                    if (assigned[u] && odd[u] == odd[v] && offset[u] == b) return;
                }
                const auto r = trim(range, odd[v], b);
                if (r.lo <= r.hi) temp.push_back({b,r});
            };
            if (upto >= 2) {
                const int other = sum_offsets[1];
                const int lo = min(first, other);
                for (int s : left_squares[abs(first - other)]) {
                    add(s - lo);
                    if (best >= 0 && temp.size() > options.size()) break;
                }
            } else {
                for (int s : squares) {
                    add(s - first);
                    if (best >= 0 && temp.size() > options.size()) break;
                }
            }
            if (temp.empty()) return false;
            if (best < 0 || temp.size() < options.size() ||
                (temp.size() == options.size() && nearby[v] > nearby[best])) {
                best = v;
                options.swap(temp);
            }
        }
        assigned[best] = true;
        for (int v : adj[best]) ++nearby[v];
        for (auto option : options) {
            offset[best] = option.value;
            if (descend(option.range, remaining - 1)) return true;
        }
        for (int v : adj[best]) --nearby[v];
        assigned[best] = false;
        return false;
    }

    bool choose_axis(Interval r, int depth) {
        if (depth == 4) {
            ++cliques;
            return descend(r, 11);
        }
        const int v = 1 << depth;
        const auto &choices = next_axis[depth ? axis_index[depth - 1] + 1 : 0];
        for (int i : choices) {
            const int s = squares[i];
            Interval narrowed = trim(r, true, s);
            if (narrowed.lo > narrowed.hi) continue;
            for (int j = 0; j < depth; ++j) {
                const int t = squares[axis_index[j]];
                const auto &pairs = left_squares[s - t];
                auto bigger = upper_bound(pairs.begin(), pairs.end(), t);
                if (bigger == pairs.end()) { narrowed.hi = 0; break; }
                narrowed.hi = min(narrowed.hi, bound - (*bigger - t));
                if (narrowed.lo > narrowed.hi) break;
            }
            if (narrowed.lo > narrowed.hi) continue;
            axis_index[depth] = i;
            offset[v] = s;
            if (choose_axis(narrowed, depth + 1)) return true;
        }
        return false;
    }

public:
    Search(int n): bound(n), is_square(2*n+1), left_squares(2*n+1) {
        for (int k = 2; k*k <= 2*n; ++k) {
            squares.push_back(k*k);
            is_square[k*k] = 1;
        }
        for (int s : squares) {
            for (int t : squares) {
                if (t > s) left_squares[t-s].push_back(s);
            }
        }
        next_axis.resize(squares.size()+1);
        for (int i = 0; i < static_cast<int>(squares.size()); ++i) {
            next_axis[0].push_back(i);
            for (int j = i+1; j < static_cast<int>(squares.size()); ++j) {
                const int s = squares[i];
                const int t = squares[j];
                auto &pairs = left_squares[t-s];
                if (pairs.back() > s) next_axis[i+1].push_back(j);
            }
        }
        for (int v = 0; v < 16; ++v) {
            for (int i = 0; i < 4; ++i) adj[v][i] = v ^ (1 << i);
            odd[v] = __builtin_parity(static_cast<unsigned>(v));
        }
        for (int v : {0,1,2,4,8}) {
            assigned[v] = true;
            for (int u : adj[v]) ++nearby[u];
        }
    }

    void run() {
        if (choose_axis({1,bound}, 0)) {
            cout << "YES " << bound << " cliques " << cliques << " calls " << calls << " labels";
            for (int v = 0; v < 16; ++v) cout << ' ' << offset[v] + (odd[v] ? -solved_root : solved_root);
            cout << endl;
        } else {
            cout << "NO " << bound << " cliques " << cliques << " calls " << calls << endl;
        }
    }
};

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) Search(atoi(argv[i])).run();
}
