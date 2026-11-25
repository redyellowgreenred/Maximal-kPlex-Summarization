#include "seed_local_anchor.h"

#if SEED_LOCAL_ANCHOR

#include <algorithm>
#include <climits>

namespace seed_local_anchor {
namespace {

inline bool sparseAdjacent(const graph<int> &subgraph, const int u, const int v)
{
    if (subgraph.V[u].degree > subgraph.V[v].degree) {
        return std::binary_search(subgraph.V[v].Neighbors,
                                  subgraph.V[v].Neighbors + subgraph.V[v].degree,
                                  u);
    }
    return std::binary_search(subgraph.V[u].Neighbors,
                              subgraph.V[u].Neighbors + subgraph.V[u].degree,
                              v);
}

}

OriginalMaximalityResult isMaximalInOriginalGraph(
    const graph<int> &original_graph,
    const int k,
    const std::vector<int> &candidate_vertices,
    std::vector<int> &seen_stamp,
    int &stamp)
{
    OriginalMaximalityResult result;
    const int candidate_size = static_cast<int>(candidate_vertices.size());
    if (candidate_size == 0 || k <= 0 ||
        static_cast<int>(seen_stamp.size()) != original_graph.n) {
        result.maximal = false;
        return result;
    }

    std::vector<int> saturated_vertices;
    saturated_vertices.reserve(candidate_vertices.size());
    for (const int member : candidate_vertices) {
        int non_neighbors = 0;
        for (const int other : candidate_vertices) {
            if (member != other && !original_graph.isAdj(member, other)) {
                ++non_neighbors;
            }
        }
        if (non_neighbors == k - 1) {
            saturated_vertices.push_back(member);
        }
    }

    if (++stamp == INT_MAX) {
        std::fill(seen_stamp.begin(), seen_stamp.end(), 0);
        stamp = 1;
    }

    const int required_neighbors = candidate_size + 1 - k;
    const auto can_extend = [&](const int vertex) {
        if (vertex < 0 || vertex >= original_graph.n ||
            seen_stamp[vertex] == stamp) {
            return false;
        }
        seen_stamp[vertex] = stamp;
        if (std::binary_search(candidate_vertices.begin(),
                               candidate_vertices.end(), vertex)) {
            return false;
        }
        ++result.examined_vertices;

        for (const int saturated : saturated_vertices) {
            if (!original_graph.isAdj(vertex, saturated)) return false;
        }

        int neighbors = 0;
        int remaining = candidate_size;
        for (const int member : candidate_vertices) {
            if (original_graph.isAdj(vertex, member)) ++neighbors;
            --remaining;
            if (neighbors + remaining < required_neighbors) return false;
        }
        return neighbors >= required_neighbors;
    };

    if (!saturated_vertices.empty()) {
        const int source = *std::min_element(
            saturated_vertices.begin(), saturated_vertices.end(),
            [&](const int lhs, const int rhs) {
                return original_graph.V[lhs].degree <
                       original_graph.V[rhs].degree;
            });
        for (int edge = 0; edge < original_graph.V[source].degree; ++edge) {
            if (can_extend(original_graph.V[source].Neighbors[edge])) {
                result.maximal = false;
                result.extension_vertex =
                    original_graph.V[source].Neighbors[edge];
                return result;
            }
        }
        return result;
    }

    if (candidate_size < k) {
        for (int vertex = 0; vertex < original_graph.n; ++vertex) {
            if (can_extend(vertex)) {
                result.maximal = false;
                result.extension_vertex = vertex;
                return result;
            }
        }
        return result;
    }

    for (int source_index = 0; source_index < k; ++source_index) {
        const int source = candidate_vertices[source_index];
        for (int edge = 0; edge < original_graph.V[source].degree; ++edge) {
            if (can_extend(original_graph.V[source].Neighbors[edge])) {
                result.maximal = false;
                result.extension_vertex =
                    original_graph.V[source].Neighbors[edge];
                return result;
            }
        }
    }
    return result;
}

OriginalCompletionResult completeInOriginalGraph(
    const graph<int> &original_graph,
    const int k,
    std::vector<int> &candidate_vertices,
    std::vector<int> &seen_stamp,
    int &stamp)
{
    OriginalCompletionResult result;
    while (true) {
        const auto certificate = isMaximalInOriginalGraph(
            original_graph, k, candidate_vertices, seen_stamp, stamp);
        ++result.checks;
        result.examined_vertices += certificate.examined_vertices;
        if (certificate.maximal) {
            result.maximal = true;
            return result;
        }
        const int witness = certificate.extension_vertex;
        if (witness < 0) return result;
        const auto insertion = std::lower_bound(
            candidate_vertices.begin(), candidate_vertices.end(), witness);
        if (insertion != candidate_vertices.end() && *insertion == witness) {
            return result;
        }
        candidate_vertices.insert(insertion, witness);
        ++result.appended_vertices;
    }
}

BuildResult build(const graph<int> &subgraph, const int k,
                  const std::vector<std::uint64_t> &membership,
                  const std::uint64_t active_mask,
                  const int minimum_size,
                  const MaximalityPredicate &is_maximal)
{
    BuildResult result;
    const int n = subgraph.n;
    if (n <= 0 || k <= 0 || static_cast<int>(membership.size()) != n) {
        return result;
    }

    const auto is_adjacent = [&](const int u, const int v) {
        return sparseAdjacent(subgraph, u, v);
    };

    std::vector<int> active_slots;
    std::uint64_t remaining_slots = active_mask;
    while (remaining_slots) {
        active_slots.push_back(__builtin_ctzll(remaining_slots));
        remaining_slots &= remaining_slots - 1;
    }

    std::vector<int> starts;
    starts.reserve(std::max(0, n - 1));
    for (int v = 1; v < n; ++v) starts.push_back(v);
    std::stable_sort(starts.begin(), starts.end(),
        [&](const int lhs, const int rhs) {
            if (subgraph.V[lhs].degree != subgraph.V[rhs].degree) {
                return subgraph.V[lhs].degree > subgraph.V[rhs].degree;
            }
            return lhs < rhs;
        });
    starts.insert(starts.begin(), -1);

    const int trial_limit = std::min(
        static_cast<int>(starts.size()), 4);
    for (int trial = 0; trial < trial_limit; ++trial) {
        ++result.attempts;
        std::vector<int> selected;
        selected.reserve(n);
        std::vector<std::uint8_t> selected_mark(n, 0);
        std::vector<int> defect(n, 0);
        std::vector<int> selected_neighbor_counts(n, 0);
        std::vector<int> saturated_non_neighbors(n, 0);
        std::vector<int> active_overlaps(active_slots.size(), 0);

        const auto can_add = [&](const int v) {
            return static_cast<int>(selected.size()) -
                       selected_neighbor_counts[v] < k &&
                   saturated_non_neighbors[v] == 0;
        };
        const auto mark_saturated = [&](const int u) {
            for (int v = 1; v < n; ++v) {
                if (!selected_mark[v] && !is_adjacent(u, v)) {
                    ++saturated_non_neighbors[v];
                }
            }
        };
        const auto add = [&](const int v) {
            const int missing = static_cast<int>(selected.size()) -
                selected_neighbor_counts[v];
            selected_mark[v] = 1;
            for (const int u : selected) {
                if (!is_adjacent(u, v)) {
                    const int prior_defect = defect[u];
                    ++defect[u];
                    if (prior_defect == k - 2) mark_saturated(u);
                }
            }
            defect[v] = missing;
            selected.push_back(v);
            for (std::size_t i = 0; i < active_slots.size(); ++i) {
                const std::uint64_t bit = 1ULL << active_slots[i];
                if (membership[v] & bit) ++active_overlaps[i];
            }
            for (int u = 1; u < n; ++u) {
                if (!selected_mark[u] && is_adjacent(u, v)) {
                    ++selected_neighbor_counts[u];
                }
            }
            if (defect[v] == k - 1) mark_saturated(v);
        };

        add(0);
        if (starts[trial] >= 0 &&
            can_add(starts[trial])) {
            add(starts[trial]);
        }
        while (true) {
            int best = -1;
            int best_selected_neighbors = -1;
            int best_degree = -1;
            int best_outside = INT_MIN;
            for (int v = 1; v < n; ++v) {
                if (selected_mark[v]) continue;
                if (!can_add(v)) continue;
                int candidate_outside = static_cast<int>(selected.size()) + 1;
                for (std::size_t i = 0; i < active_slots.size(); ++i) {
                    const std::uint64_t bit = 1ULL << active_slots[i];
                    const int overlap = active_overlaps[i] +
                        ((membership[v] & bit) != 0 ? 1 : 0);
                    candidate_outside = std::min(
                        candidate_outside,
                        static_cast<int>(selected.size()) + 1 - overlap);
                }
                const int selected_neighbors =
                    selected_neighbor_counts[v];
                if (best < 0 ||
                    selected_neighbors > best_selected_neighbors ||
                    (selected_neighbors == best_selected_neighbors &&
                     subgraph.V[v].degree > best_degree) ||
                    (selected_neighbors == best_selected_neighbors &&
                     subgraph.V[v].degree == best_degree &&
                     candidate_outside > best_outside) ||
                    (selected_neighbors == best_selected_neighbors &&
                     subgraph.V[v].degree == best_degree &&
                     candidate_outside == best_outside && v < best)) {
                    best = v;
                    best_selected_neighbors = selected_neighbors;
                    best_degree = subgraph.V[v].degree;
                    best_outside = candidate_outside;
                }
            }
            if (best < 0) break;
            add(best);
        }

        Candidate candidate;
        candidate.local_vertices = std::move(selected);
        std::sort(candidate.local_vertices.begin(),
                  candidate.local_vertices.end());
        if (static_cast<int>(candidate.local_vertices.size()) >= minimum_size) {

            ++result.maximality_checks;
            if (is_maximal(candidate.local_vertices)) {

                result.candidates.push_back(std::move(candidate));
                break;
            }

        }
    }
    return result;
}

}

#endif
