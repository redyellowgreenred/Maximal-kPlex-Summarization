#ifndef KPLEX_MPS_STAR_H
#define KPLEX_MPS_STAR_H

#ifndef MPS_STAR
#define MPS_STAR 0
#endif

#if MPS_STAR

#include <cstdint>
#include <functional>
#include <vector>

#include "graph.h"

namespace mps_star {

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
