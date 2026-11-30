#include <algorithm>
#include <limits>
#include <numeric>

#include "orienteering.h"

namespace {

// Largest k such that the k smallest values of sorted_costs sum to at most budget,
// together with that sum.
pair<int, double> take_cheapest(const vector<double> &sorted_costs, double budget) {
    int k = 0;
    double sum = 0;
    for (double c: sorted_costs) {
        if (sum + c > budget) {
            break;
        }
        sum += c;
        k++;
    }
    return {k, sum};
}

} // namespace

vector<int> solve_st_dop(const vector<int> &ids,
                         const vector<double> &x,
                         const vector<double> &drop,
                         double alpha,
                         double residual) {
    const int u = static_cast<int>(ids.size());

    // Best path found so far: first and last position in ids, number of interior
    // pylons, total number of pylons, and energy used beyond take-off and landing.
    int best_first = -1, best_last = -1, best_interior = 0, best_count = 0;
    double best_energy = numeric_limits<double>::infinity();

    auto consider = [&](int first, int last, int interior, double energy) {
        int count = (first == last ? 1 : 2) + interior;
        if (count > best_count || (count == best_count && energy < best_energy)) {
            best_first = first;
            best_last = last;
            best_interior = interior;
            best_count = count;
            best_energy = energy;
        }
    };

    // Drop costs of the pylons strictly between first and last, kept sorted.
    vector<double> interior_costs;

    for (int first = 0; first < u; first++) {
        const double drop_first = drop[ids[first]];
        if (drop_first > residual) {
            continue;
        }
        consider(first, first, 0, drop_first);

        interior_costs.clear();
        for (int last = first + 1; last < u; last++) {
            const double span = alpha * (x[ids[last]] - x[ids[first]]);
            if (span + drop_first > residual) {
                break; // the span only grows with last
            }

            const double drop_last = drop[ids[last]];
            const double budget = residual - span - drop_first - drop_last;
            if (budget >= 0) {
                auto [k, sum] = take_cheapest(interior_costs, budget);
                consider(first, last, k, span + drop_first + drop_last + sum);
            }

            interior_costs.insert(upper_bound(interior_costs.begin(), interior_costs.end(), drop_last), drop_last);
        }
    }

    if (best_count == 0) {
        return {};
    }

    // Rebuild the path: both endpoints plus the best_interior cheapest pylons between them.
    vector<int> between(max(0, best_last - best_first - 1));
    iota(between.begin(), between.end(), best_first + 1);
    stable_sort(between.begin(), between.end(), [&](int p, int q) {
        return drop[ids[p]] < drop[ids[q]];
    });
    between.resize(best_interior);

    vector<int> positions = between;
    positions.push_back(best_first);
    if (best_last != best_first) {
        positions.push_back(best_last);
    }
    sort(positions.begin(), positions.end());

    vector<int> path;
    for (int p: positions) {
        path.push_back(ids[p]);
    }
    return path;
}
