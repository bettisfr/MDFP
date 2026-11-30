#ifndef ORIENTEERING_H
#define ORIENTEERING_H

#include <vector>

using namespace std;

// s-t Directed Orienteering Problem (s-t DOP) on the graph G of MDFP-AD.
//
// G has a source v_s, a sink v_t, and one node per pylon. An s-t path visits
// pylons i_1 < ... < i_k (sorted by x) and its length is
//     2*alpha*sqrt(y^2+z^2) + alpha*(x_{i_k} - x_{i_1}) + sum_q drop_{i_q},
// i.e., the energy E^+ of the mission {i_1, ..., i_k}. Since every edge (v_i, v_j)
// with i < j exists, the induced subgraph on the uncovered pylons is already
// its own metric completion, and no arc has to be expanded into a path.
//
// Once the first pylon a and the last pylon b of the path are fixed, the length
// depends only on which interior pylons are added, through their drop costs.
// Taking them in nondecreasing order of drop cost maximizes their number.
// Trying every pair (a, b) therefore solves the s-t DOP exactly (ratio 1).
//
// Input:
//   ids       candidate pylons (the uncovered ones), sorted by x-coordinate;
//   x, drop   x-coordinate and drop cost of every pylon, indexed by pylon id;
//   alpha     energy per unit distance;
//   residual  energy budget minus take-off and landing, E - 2*alpha*sqrt(y^2+z^2).
// Output:
//   a maximum-size subset of ids, sorted by x, whose mission energy is within
//   the budget; empty if no single pylon fits.
vector<int> solve_st_dop(const vector<int> &ids,
                         const vector<double> &x,
                         const vector<double> &drop,
                         double alpha,
                         double residual);

#endif //ORIENTEERING_H
