#ifndef KPLEX_SEED_LOCAL_ANCHOR_H
#define KPLEX_SEED_LOCAL_ANCHOR_H

#ifndef SEED_LOCAL_ANCHOR
#define SEED_LOCAL_ANCHOR 0
#endif

#if SEED_LOCAL_ANCHOR

#include <cstdint>
#include <functional>
#include <vector>

#include "graph.h"

namespace seed_local_anchor {

struct Candidate {
    std::vector<int> local_vertices;
};

struct BuildResult {
    std::vector<Candidate> candidates;
    int attempts = 0;
    int maximality_checks = 0;
};

struct OriginalMaximalityResult {
    bool maximal = true;

    int extension_vertex = -1;
    unsigned long long examined_vertices = 0;
};

struct OriginalCompletionResult {
    bool maximal = false;
    unsigned long long checks = 0;
    unsigned long long appended_vertices = 0;
    unsigned long long examined_vertices = 0;
};

using MaximalityPredicate = std::function<bool(const std::vector<int> &)>;

BuildResult build(const graph<int> &subgraph, int k,
                  const std::vector<std::uint64_t> &membership,
                  std::uint64_t active_mask,
                  int minimum_size,
                  const MaximalityPredicate &is_maximal);

OriginalMaximalityResult isMaximalInOriginalGraph(
    const graph<int> &original_graph,
    int k,
    const std::vector<int> &candidate_vertices,
    std::vector<int> &seen_stamp,
    int &stamp);

OriginalCompletionResult completeInOriginalGraph(
    const graph<int> &original_graph,
    int k,
    std::vector<int> &candidate_vertices,
    std::vector<int> &seen_stamp,
    int &stamp);

}

#endif
#endif
