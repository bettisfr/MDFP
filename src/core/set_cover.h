#ifndef SET_COVER_H
#define SET_COVER_H

#include <vector>

using namespace std;

struct set_cover_result {
    // Indices (into the input family) of the selected sets.
    vector<int> selected;
    // True if the solver proved the cover to have minimum cardinality.
    bool optimal = false;
};

// Minimum Set Cover Problem solved by an ILP with Gurobi:
//     min sum_S y_S   s.t.   sum_{S contains i} y_S >= 1 for every element i,   y_S in {0, 1}.
// Identical sets are merged before building the model. The optional warm start
// (e.g., the greedy cover) is passed to Gurobi as an initial solution.
// time_limit is in seconds (0 = no limit). If the limit is reached, the best cover
// found so far is returned with optimal = false.
// The elements are 0, ..., num_elements - 1, and every element must belong to some set.
set_cover_result exact_set_cover(const vector<vector<int>> &family,
                                 int num_elements,
                                 const vector<int> &warm_start,
                                 double time_limit);

#endif //SET_COVER_H
