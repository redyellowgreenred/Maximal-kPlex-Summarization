#include <algorithm>
#include <chrono>
#include <climits>
#include <cmath>
#include <ctime>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <queue>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>
#include "seed_local_anchor.h"

int k;
int lb;
int bd;
long cntT=0;
#if SEED_LOCAL_ANCHOR
unsigned long long summary_seed_local_anchor_injected_count = 0;
unsigned long long summary_seed_local_anchor_subq_injected_count = 0;
unsigned long long summary_seed_local_anchor_probe_count = 0;
unsigned long long summary_seed_local_anchor_probe_check_count = 0;
unsigned long long summary_seed_local_anchor_independent_prune_count = 0;
unsigned long long summary_seed_local_anchor_discarded_natural_count = 0;
unsigned long long summary_seed_local_anchor_discarded_end_count = 0;
unsigned long long summary_seed_local_anchor_core_checked_count = 0;
unsigned long long summary_seed_local_anchor_core_rejected_count = 0;
unsigned long long summary_seed_local_anchor_completion_candidate_count = 0;
unsigned long long summary_seed_local_anchor_completion_append_count = 0;
unsigned long long summary_seed_local_anchor_completion_injected_count = 0;
#endif

struct VertexSetHash {
    size_t operator()(const std::vector<int> &vertices) const noexcept
    {
        size_t hash = static_cast<size_t>(1469598103934665603ULL);
        for (const int vertex : vertices) {
            hash ^= static_cast<size_t>(static_cast<unsigned int>(vertex));
            hash *= static_cast<size_t>(1099511628211ULL);
        }
        hash ^= vertices.size() + static_cast<size_t>(0x9e3779b97f4a7c15ULL);
        return hash;
    }
};

std::unordered_set<std::vector<int>, VertexSetHash> injected_vertex_sets;
#if SEED_LOCAL_ANCHOR

std::unordered_set<std::vector<int>, VertexSetHash>
    seed_local_anchor_injected_original_sets;
#endif
bool baseline_enabled = false;
int baseline_filter_compare_limit = 128;
bool summary_enabled = false;
double summary_threshold = 1.0;
bool legacy_exact_nohit_gate_enabled = false;
unsigned long long legacy_exact_nohit_gate_checked_count = 0;
unsigned long long legacy_exact_nohit_gate_skipped_count = 0;
bool summary_novelty_first_branch_enabled = false;
int maximality_always_addable_excl_mode = 0;
unsigned long long maximality_always_addable_excl_attempt_count = 0;
unsigned long long maximality_always_addable_excl_scan_count = 0;
unsigned long long maximality_always_addable_excl_certificate_count = 0;
unsigned long long maximality_always_addable_excl_pruned_count = 0;
int summary_window = 1;
bool summary_filter_enabled = false;
bool summary_prune_enabled = false;

unsigned long long summary_visibility_single_call_count = 0;
unsigned long long summary_visibility_single_point_count = 0;
int summary_prune_window = 0;
bool summary_prune_window_explicit = false;
unsigned long long summary_generated_count = 0;
unsigned long long summary_kept_count = 0;
unsigned long long summary_dropped_count = 0;
unsigned long long summary_overlap_check_count = 0;
unsigned long long summary_branch_checked_count = 0;
unsigned long long summary_branch_pruned_count = 0;
#if SINGLE_THETA_SUMMARY_ENTRY_DEDUP
unsigned long long summary_redundant_entry_skip_count = 0;
bool single_theta_summary_entry_dedup_runtime_safe = false;
#endif
unsigned long long summary_branch_gap_skipped_count = 0;
unsigned long long summary_branch_overlap_check_count = 0;
unsigned long long summary_window_interval_skip_count = 0;
std::vector<int> summary_window_mark;
int summary_window_stamp = 1;
std::vector<std::vector<int>> summary_recent_plexes;
std::vector<std::pair<int, int>> summary_recent_ranges;
struct SummaryCacheSlot {
    std::vector<int> vertices;
    std::pair<int, int> range;
    bool active = false;
};

std::vector<SummaryCacheSlot> summary_cache_slots;
std::vector<int> active_slots;
int summary_cache_capacity = 0;
int summary_cache_active_count = 0;
int summary_cache_fifo_cursor = 0;

#if SUMMARY_TREE_PROFILE
unsigned long long summary_tree_profile_visited_nodes = 0;
#endif
std::vector<uint64_t> summary_incremental_window_bits;
std::vector<int> summary_incremental_window_vertex_count;
std::vector<uint64_t> summary_incremental_window_word_mask;
std::vector<int> summary_incremental_window_rep_sizes;
int summary_incremental_window_capacity = 0;
int summary_incremental_window_word_count = 0;
int summary_incremental_window_version = 1;
bool summary_incremental_window_ready = false;
unsigned long long summary_incremental_last_checked_count = 0;
unsigned long long summary_incremental_last_pruned_count = 0;
unsigned long long summary_incremental_last_refresh_count = 0;
unsigned long long summary_incremental_last_update_count = 0;
unsigned long long summary_incremental_last_missed_count = 0;
double total_runtime_sec = 0.0;

#include <cmath>
#include "kPlexEnum.h"

SummaryYBoundMode summary_y_bound_mode = SUMMARY_Y_BOUND_BASE;
unsigned long long summary_y_bound_evaluation_count = 0;
unsigned long long summary_y_bound_tightened_count = 0;
unsigned long long summary_y_bound_total_reduction = 0;
unsigned long long summary_y_bound_pruned_count = 0;
unsigned long long summary_y_bound_independent_pruned_count = 0;
unsigned long long summary_y_bound_degree_verification_count = 0;
unsigned long long summary_y_bound_degree_correction_count = 0;
unsigned long long summary_y_bound_evaluation_limit = 0;
unsigned long long summary_y_bound_evaluation_stride = 1;
#include <queue>

namespace {
    void applyBaselineMode()
    {
        if (!baseline_enabled) return;
        summary_enabled = true;
        summary_filter_enabled = true;
        summary_prune_enabled = true;
        summary_window = 1;
        summary_prune_window = 1;
        summary_prune_window_explicit = true;
    }

}
namespace kPlexEnum{
struct PlexEmitor{
        const vector<int> *blk;
        mutable int last_remembered_slot = -1;
#if SEED_LOCAL_ANCHOR

        bool seed_local_anchor_probe_active = false;
        bool seed_local_anchor_probe_completed = false;
        std::vector<uint8_t> seed_local_anchor_probe_mark;
        std::vector<int> seed_local_anchor_probe_cache_vertices;
        std::vector<int> seed_local_anchor_probe_original_vertices;
#endif

        explicit PlexEmitor(const vector<int> *_blk = nullptr)
            : blk(_blk) {}

        int toGlobal(const int local) const
        {
            return blk ? (*blk)[local] : local;
        }

        int activeSlotByDepth(const int depth) const {
            const int index = static_cast<int>(active_slots.size()) - depth;
            return index >= 0 && index < static_cast<int>(active_slots.size())
                ? active_slots[index] : -1;
        }

        bool incrementalWindowSupported() const
        {
            const int capacity = activeSummaryPruneWindowLimit();
            return capacity > 0 && capacity <= 4096;
        }

        bool incrementalWindowReady() const
        {
            return summary_incremental_window_ready &&
                   summary_cache_active_count > 0 &&
                   summary_incremental_window_capacity > 0;
        }

        int incrementalWindowVersion() const
        {
            return summary_incremental_window_version;
        }

        int incrementalWindowCapacity() const
        {
            return summary_incremental_window_capacity;
        }

        int incrementalWindowCount() const
        {
            return summary_cache_active_count;
        }

        int incrementalWindowWordCount() const
        {
            return summary_incremental_window_word_count;
        }

        int incrementalWindowRepSize(const int slot) const
        {
            return slot >= 0 && slot < static_cast<int>(summary_incremental_window_rep_sizes.size())
                ? summary_incremental_window_rep_sizes[slot] : 0;
        }

        int incrementalWindowActiveDepthLimit() const
        {
            return static_cast<int>(active_slots.size());
        }

        int incrementalWindowSlotByDepth(const int depth) const
        {
            return activeSlotByDepth(depth);
        }

        bool incrementalWindowSlotActive(const int slot) const
        {
            return slot >= 0 &&
                   slot < static_cast<int>(summary_cache_slots.size()) &&
                   summary_cache_slots[slot].active;
        }

        bool localIncrementalWindowHasAny(const int local) const
        {
            const int global = toGlobal(local);
            return global >= 0 &&
                   global < static_cast<int>(summary_incremental_window_vertex_count.size()) &&
                   summary_incremental_window_vertex_count[global] > 0;
        }

        int localActiveRepresentativeMembershipCount(const int local) const
        {
            if (!incrementalWindowReady()) return 0;
            int count = 0;
            for (int word_idx = 0; word_idx < incrementalWindowWordCount(); ++word_idx) {
                count += __builtin_popcountll(localIncrementalWindowBits(local, word_idx));
            }
            return count;
        }

        uint64_t localIncrementalWindowBits(const int local, const int word_idx) const
        {
            const int global = toGlobal(local);
            if (global < 0 || word_idx < 0 ||
                word_idx >= summary_incremental_window_word_count ||
                global >= static_cast<int>(summary_incremental_window_vertex_count.size())) {
                return 0;
            }
            const size_t base = static_cast<size_t>(global) *
                static_cast<size_t>(summary_incremental_window_word_count);
            return summary_incremental_window_bits[base + word_idx];
        }

        uint64_t localIncrementalWindowWordMask(const int local) const
        {
            const int global = toGlobal(local);
            return global >= 0 &&
                   global < static_cast<int>(summary_incremental_window_word_mask.size())
                ? summary_incremental_window_word_mask[global] : 0;
        }

        std::vector<int> materializeCurrent(Stack<int> *plex) const
        {
            std::vector<int> vertices;
            vertices.reserve(plex->sz);
            for (int i = 0; i < plex->sz; ++i) {
                const int global = toGlobal(plex->members[i]);
                if (global >= 0 && global < static_cast<int>(summary_window_mark.size())) {
                    vertices.push_back(global);
                }
            }
            return vertices;
        }

        std::pair<int, int> vertexRange(const std::vector<int> &vertices) const
        {
            if (vertices.empty()) return {INT_MAX, INT_MIN};
            int lo = vertices[0];
            int hi = vertices[0];
            for (const int v : vertices) {
                lo = std::min(lo, v);
                hi = std::max(hi, v);
            }
            return {lo, hi};
        }

        bool rangesDisjoint(const std::pair<int, int> &lhs,
                            const std::pair<int, int> &rhs) const
        {
            return lhs.second < rhs.first || rhs.second < lhs.first;
        }

        bool overlapsRepresentative(const std::vector<int> &representative,
                                    const std::vector<int> &current)
        {
            ++summary_overlap_check_count;
            ++summary_window_stamp;
            if (summary_window_stamp == INT_MAX) {
                std::fill(summary_window_mark.begin(), summary_window_mark.end(), 0);
                summary_window_stamp = 1;
            }
            for (const int v : representative) summary_window_mark[v] = summary_window_stamp;

            int overlap = 0;
            for (const int v : current) {
                if (summary_window_mark[v] == summary_window_stamp) ++overlap;
            }
            return static_cast<double>(overlap) >= summary_threshold * static_cast<double>(current.size());
        }

        int activeSummaryPruneWindowLimit() const
        {
            return summary_prune_window > 0 ? summary_prune_window : summary_window;
        }
        bool hasSummaryRepresentatives() const
        {
            return baseline_enabled ? !summary_recent_plexes.empty()
                                    : summary_cache_active_count > 0;
        }

        int overlapThreshold(const int current_size) const
        {
            return static_cast<int>(
                std::ceil(summary_threshold * static_cast<double>(current_size) - 1e-12));
        }

        bool representativeDropsCurrent(const std::vector<int> &current,
                                        const std::pair<int, int> &current_range,
                                        const std::vector<int> &representative,
                                        const std::pair<int, int> &representative_range)
        {
            if (rangesDisjoint(current_range, representative_range)) {
                ++summary_window_interval_skip_count;
                return false;
            }
            return overlapsRepresentative(representative, current);
        }

        void resetIncrementalWindowCache(const int capacity) const
        {
            summary_incremental_window_capacity = capacity;
            summary_incremental_window_word_count = (capacity + 63) / 64;
            summary_incremental_window_version = 1;
            const size_t required_words =
                static_cast<size_t>(summary_window_mark.size()) *
                static_cast<size_t>(std::max(1, summary_incremental_window_word_count));
            summary_incremental_window_bits.assign(required_words, 0);
            summary_incremental_window_vertex_count.assign(summary_window_mark.size(), 0);
            summary_incremental_window_word_mask.assign(summary_window_mark.size(), 0);
            summary_incremental_window_rep_sizes.assign(std::max(1, capacity), 0);

            summary_incremental_window_ready = false;
        }

        void ensureIncrementalWindowCache(const int capacity) const
        {
            if (capacity <= 0 || capacity > 4096) return;
            if (summary_incremental_window_capacity != capacity ||
                summary_incremental_window_word_count != (capacity + 63) / 64 ||
                summary_incremental_window_vertex_count.size() != summary_window_mark.size() ||
                summary_incremental_window_bits.empty()) {
            resetIncrementalWindowCache(capacity);
            }
        }

        void clearIncrementalWindowSlot(const std::vector<int> &vertices, const int slot) const
        {
            if (slot < 0 || slot >= summary_incremental_window_capacity) return;
            const int word_idx = slot >> 6;
            const uint64_t bit_mask = 1ULL << (slot & 63);
            const uint64_t clear_mask = ~bit_mask;
            for (const int v : vertices) {
                if (v >= 0 && v < static_cast<int>(summary_incremental_window_vertex_count.size())) {
                    const size_t base = static_cast<size_t>(v) *
                        static_cast<size_t>(summary_incremental_window_word_count);
                    uint64_t &word_bits = summary_incremental_window_bits[base + word_idx];
                    if (word_bits & bit_mask) {
                        if (summary_incremental_window_vertex_count[v] > 0) {
                            --summary_incremental_window_vertex_count[v];
                        }
                        word_bits &= clear_mask;
                        if (word_bits == 0 &&
                            v < static_cast<int>(summary_incremental_window_word_mask.size())) {
                            summary_incremental_window_word_mask[v] &= ~(1ULL << word_idx);
                        }
                    }
                }
            }
            summary_incremental_window_rep_sizes[slot] = 0;

            ++summary_incremental_window_version;
            if (summary_incremental_window_version == INT_MAX) {
                summary_incremental_window_version = 1;
            }
        }

        void setIncrementalWindowSlot(const std::vector<int> &vertices, const int slot) const
        {
            if (slot < 0 || slot >= summary_incremental_window_capacity) return;
            const int word_idx = slot >> 6;
            const uint64_t set_mask = 1ULL << (slot & 63);
            for (const int v : vertices) {
                if (v >= 0 && v < static_cast<int>(summary_incremental_window_vertex_count.size())) {
                    const size_t base = static_cast<size_t>(v) *
                        static_cast<size_t>(summary_incremental_window_word_count);
                    uint64_t &word_bits = summary_incremental_window_bits[base + word_idx];
                    if ((word_bits & set_mask) == 0) {
                        ++summary_incremental_window_vertex_count[v];
                    }
                    word_bits |= set_mask;
                    if (v < static_cast<int>(summary_incremental_window_word_mask.size())) {
                        summary_incremental_window_word_mask[v] |= 1ULL << word_idx;
                    }
                }
            }
            summary_incremental_window_rep_sizes[slot] = static_cast<int>(vertices.size());

            ++summary_incremental_window_version;
            if (summary_incremental_window_version == INT_MAX) {
                summary_incremental_window_version = 1;
            }
        }

        void resetSummaryCacheSlots(const int capacity) const
        {
            summary_cache_capacity = capacity;
            summary_cache_active_count = 0;
            summary_cache_slots.assign(std::max(0, capacity), SummaryCacheSlot());
            active_slots.clear();
            summary_cache_fifo_cursor = 0;

                resetIncrementalWindowCache(capacity);

        }

        void ensureSummaryCacheSlots(const int capacity) const
        {
            if (capacity <= 0 || capacity > 4096) return;
            if (summary_cache_capacity != capacity ||
                static_cast<int>(summary_cache_slots.size()) != capacity) {
                resetSummaryCacheSlots(capacity);
                return;
            }

            ensureIncrementalWindowCache(capacity);

        }

        void refreshSlotCacheState() const
        {
            summary_incremental_window_ready =
                summary_incremental_window_capacity > 0 && summary_cache_active_count > 0;
        }

        void clearSlot(const int slot) const
        {
            if (slot < 0 || slot >= static_cast<int>(summary_cache_slots.size())) return;
            auto &cache_slot = summary_cache_slots[slot];
            if (!cache_slot.active) return;

            clearIncrementalWindowSlot(cache_slot.vertices, slot);

            cache_slot.vertices.clear();
            cache_slot.range = {INT_MAX, INT_MIN};
            cache_slot.active = false;
            if (summary_cache_active_count > 0) --summary_cache_active_count;
            refreshSlotCacheState();
        }

        void setSlot(const int slot, std::vector<int> &&vertices,
                     const std::pair<int, int> &range) const
        {
            if (slot < 0 || slot >= static_cast<int>(summary_cache_slots.size())) return;
            auto &cache_slot = summary_cache_slots[slot];
            const bool was_active = cache_slot.active;
            cache_slot.vertices = std::move(vertices);
            cache_slot.range = range;
            cache_slot.active = true;

            setIncrementalWindowSlot(cache_slot.vertices, slot);

            if (!was_active) ++summary_cache_active_count;
            refreshSlotCacheState();
        }

        int chooseSummaryCacheSlot() const
        {
            if (summary_cache_active_count < summary_cache_capacity) {
                for (int slot = 0; slot < summary_cache_capacity; ++slot) {
                    if (!summary_cache_slots[slot].active) return slot;
                }
            }

            if (active_slots.empty()) return -1;
            if (summary_cache_fifo_cursor < 0 ||
                summary_cache_fifo_cursor >= static_cast<int>(active_slots.size())) {
                summary_cache_fifo_cursor = 0;
            }
            return active_slots[summary_cache_fifo_cursor];
        }

        void rememberSlotCacheKept(std::vector<int> &&vertices,
                                   const std::pair<int, int> &range) const
        {
            const int capacity = std::max(1, activeSummaryPruneWindowLimit());
            if (capacity > 4096) return;
            ensureSummaryCacheSlots(capacity);
            const int slot = chooseSummaryCacheSlot();
            if (slot < 0) return;
            last_remembered_slot = slot;
            if (summary_cache_slots[slot].active) {
                clearSlot(slot);
                if (!active_slots.empty()) {
                    summary_cache_fifo_cursor =
                        (summary_cache_fifo_cursor + 1) % static_cast<int>(active_slots.size());
                }
            } else {
                active_slots.push_back(slot);
            }
            setSlot(slot, std::move(vertices), range);
        }

        bool visibilityAlwaysRedundant(const int prefix_size,
                                       const int overlap_prefix,
                                       const int outside_bound,
                                       const int min_extra,
                                       const int d) const
        {
            ++summary_visibility_single_call_count;

            if (min_extra > d) return false;
            auto covered = [&](const int t) {
                const int guaranteed_overlap = overlap_prefix + std::max(t - outside_bound, 0);
                const int possible_size = prefix_size + t;
                return static_cast<double>(guaranteed_overlap) >=
                       summary_threshold * static_cast<double>(possible_size);
            };

            const int critical_t =
                std::max(min_extra, std::min(d, outside_bound));
            ++summary_visibility_single_point_count;
            return covered(critical_t);
        }

#if SEED_LOCAL_ANCHOR
        void beginSeedLocalAnchorProbe(
            const std::vector<int> &local_vertices,
            std::vector<int> cache_vertices,
            std::vector<int> original_vertices,
            const bool original_completed = false)
        {
            seed_local_anchor_probe_active = false;
            seed_local_anchor_probe_completed = false;
            if (local_vertices.empty() || cache_vertices.empty() ||
                original_vertices.empty()) return;
            std::sort(cache_vertices.begin(), cache_vertices.end());
            cache_vertices.erase(std::unique(cache_vertices.begin(), cache_vertices.end()),
                                 cache_vertices.end());
            std::sort(original_vertices.begin(), original_vertices.end());
            original_vertices.erase(
                std::unique(original_vertices.begin(), original_vertices.end()),
                original_vertices.end());
            if (cache_vertices.empty() || original_vertices.empty() ||
                cache_vertices.size() > original_vertices.size() ||
                seed_local_anchor_injected_original_sets.find(original_vertices) !=
                    seed_local_anchor_injected_original_sets.end()) return;
            int max_local = -1;
            for (const int v : local_vertices) max_local = std::max(max_local, v);
            if (max_local < 0) return;
            seed_local_anchor_probe_mark.assign(
                static_cast<std::size_t>(max_local) + 1, 0);
            for (const int v : local_vertices) {
                if (v < 0) return;
                seed_local_anchor_probe_mark[v] = 1;
            }
            seed_local_anchor_probe_cache_vertices = std::move(cache_vertices);
            seed_local_anchor_probe_original_vertices = std::move(original_vertices);
            seed_local_anchor_probe_active = true;
            seed_local_anchor_probe_completed = original_completed;
            ++summary_seed_local_anchor_probe_count;
        }

        void discardSeedLocalAnchorProbe(const bool natural_representative)
        {
            if (!seed_local_anchor_probe_active) return;
            seed_local_anchor_probe_active = false;
            seed_local_anchor_probe_completed = false;
            if (natural_representative) {
                ++summary_seed_local_anchor_discarded_natural_count;
            } else {
                ++summary_seed_local_anchor_discarded_end_count;
            }
            seed_local_anchor_probe_mark.clear();
            seed_local_anchor_probe_cache_vertices.clear();
            seed_local_anchor_probe_original_vertices.clear();
        }

        bool tryPromoteSeedLocalAnchorProbe(
            Stack<int> *plex, VtxSet *cand,
            const int min_extra, const int d)
        {
            if (!seed_local_anchor_probe_active || min_extra > d) return false;
            ++summary_seed_local_anchor_probe_check_count;
            int overlap_prefix = 0;
            for (int i = 0; i < plex->sz; ++i) {
                const int local = plex->members[i];
                if (local >= 0 &&
                    local < static_cast<int>(seed_local_anchor_probe_mark.size()) &&
                    seed_local_anchor_probe_mark[local]) {
                    ++overlap_prefix;
                }
            }
            int outside_candidates = 0;
            for (int i = 0; i < cand->sz; ++i) {
                const int local = cand->members[i];
                if (local < 0 ||
                    local >= static_cast<int>(seed_local_anchor_probe_mark.size()) ||
                    !seed_local_anchor_probe_mark[local]) {
                    ++outside_candidates;
                }
            }
            if (!visibilityAlwaysRedundant(plex->sz, overlap_prefix,
                                           outside_candidates, min_extra, d)) {
                return false;
            }
            const int slot = injectSeedLocalAnchorRepresentative(
                seed_local_anchor_probe_cache_vertices,
                seed_local_anchor_probe_original_vertices);
            if (slot < 0) {
                discardSeedLocalAnchorProbe(false);
                return false;
            }
            ++summary_seed_local_anchor_injected_count;
            if (seed_local_anchor_probe_completed) {
                ++summary_seed_local_anchor_completion_injected_count;
            }
            if (static_cast<int>(seed_local_anchor_probe_original_vertices.size()) < lb) {
                ++summary_seed_local_anchor_subq_injected_count;
            }
            seed_local_anchor_probe_active = false;
            seed_local_anchor_probe_completed = false;
            seed_local_anchor_probe_mark.clear();
            seed_local_anchor_probe_cache_vertices.clear();
            seed_local_anchor_probe_original_vertices.clear();
            ++summary_seed_local_anchor_independent_prune_count;
            ++summary_branch_pruned_count;
            ++summary_incremental_last_pruned_count;

            return true;
        }
#endif

        bool branchPrunedByBaselineVisibility(Stack<int> *plex, VtxSet *cand,
                                              const int min_extra,
                                              const int d) const
        {
            if (summary_recent_plexes.empty()) return false;

            const auto &representative = summary_recent_plexes.back();
            ++summary_branch_overlap_check_count;
            ++summary_window_stamp;
            if (summary_window_stamp == INT_MAX) {
                std::fill(summary_window_mark.begin(), summary_window_mark.end(), 0);
                summary_window_stamp = 1;
            }
            for (const int v : representative) {
                if (v >= 0 && v < static_cast<int>(summary_window_mark.size())) {
                    summary_window_mark[v] = summary_window_stamp;
                }
            }

            int overlap_prefix = 0;
            for (int i = 0; i < plex->sz; ++i) {
                const int global = toGlobal(plex->members[i]);
                if (global >= 0 &&
                    global < static_cast<int>(summary_window_mark.size()) &&
                    summary_window_mark[global] == summary_window_stamp) {
                    ++overlap_prefix;
                }
            }

            int outside_candidates = 0;
            for (int i = 0; i < cand->sz; ++i) {
                const int global = toGlobal(cand->members[i]);
                if (global < 0 ||
                    global >= static_cast<int>(summary_window_mark.size()) ||
                    summary_window_mark[global] != summary_window_stamp) {
                    ++outside_candidates;
                }
            }

            if (visibilityAlwaysRedundant(plex->sz, overlap_prefix,
                                          outside_candidates,
                                          min_extra, d)) {

                ++summary_branch_pruned_count;
                return true;
            }
            return false;
        }

        bool branchPrunedByVisibility(Stack<int> *plex, VtxSet *cand,
                                      const int max_extra,
                                      const int effective_lb) const
        {
            if (!summary_enabled) {
                return false;
            }
            const int d = std::min(max_extra, cand->sz);
            const int lower_bound = std::max(lb, effective_lb);
            const int min_extra = std::max(
                plex->sz >= lower_bound ? 0 : lower_bound - plex->sz,
                cand->sz > 0 ? 1 : 0);
            if (d < min_extra) {
                ++summary_branch_gap_skipped_count;
                ++summary_branch_pruned_count;

                return true;
            }

            if (!summary_prune_enabled || !hasSummaryRepresentatives()) {
                return false;
            }

            ++summary_branch_checked_count;
            if (baseline_enabled) {
                const bool pruned =
                    branchPrunedByBaselineVisibility(plex, cand, min_extra, d);
                return pruned;
            }

            for (const int slot : active_slots) {
                if (slot < 0 || slot >= static_cast<int>(summary_cache_slots.size())) continue;
                auto &cache_slot = summary_cache_slots[slot];
                if (!cache_slot.active) continue;
                const auto &representative = cache_slot.vertices;
                ++summary_branch_overlap_check_count;
                ++summary_window_stamp;
                if (summary_window_stamp == INT_MAX) {
                    std::fill(summary_window_mark.begin(), summary_window_mark.end(), 0);
                    summary_window_stamp = 1;
                }
                for (const int v : representative) summary_window_mark[v] = summary_window_stamp;

                int overlap_prefix = 0;
                for (int i = 0; i < plex->sz; ++i) {
                    const int global = toGlobal(plex->members[i]);
                    if (global < static_cast<int>(summary_window_mark.size()) &&
                        summary_window_mark[global] == summary_window_stamp) {
                        ++overlap_prefix;
                    }
                }

                int outside_candidates = 0;
                for (int i = 0; i < cand->sz; ++i) {
                    const int global = toGlobal(cand->members[i]);
                    if (global >= static_cast<int>(summary_window_mark.size()) ||
                        summary_window_mark[global] != summary_window_stamp) {
                        ++outside_candidates;
                    }
                }

                if (visibilityAlwaysRedundant(plex->sz, overlap_prefix,
                                              outside_candidates, min_extra, d)) {

                    ++summary_branch_pruned_count;
                    return true;
                }
            }
            return false;
        }

        void rememberKept(std::vector<int> &&vertices)
        {
            last_remembered_slot = -1;
            const std::pair<int, int> range = vertexRange(vertices);
            if (baseline_enabled) {
                summary_recent_plexes.push_back(std::move(vertices));
                summary_recent_ranges.push_back(range);
                return;
            }
            rememberSlotCacheKept(std::move(vertices), range);
        }

#if SEED_LOCAL_ANCHOR
        int injectSeedLocalAnchorRepresentative(
            const std::vector<int> &cache_vertices,
            const std::vector<int> &full_original_vertices)
        {
            if (!summary_enabled) return -1;

            std::vector<int> canonical_cache(cache_vertices);
            std::sort(canonical_cache.begin(), canonical_cache.end());
            canonical_cache.erase(
                std::unique(canonical_cache.begin(), canonical_cache.end()),
                canonical_cache.end());
            std::vector<int> canonical_full(full_original_vertices);
            std::sort(canonical_full.begin(), canonical_full.end());
            canonical_full.erase(
                std::unique(canonical_full.begin(), canonical_full.end()),
                canonical_full.end());
            if (canonical_cache.empty() || canonical_full.empty() ||
                canonical_cache.size() > canonical_full.size()) {
                return -1;
            }

            const auto full_inserted =
                seed_local_anchor_injected_original_sets.insert(canonical_full);
            if (!full_inserted.second) return -1;
            const auto cache_inserted =
                injected_vertex_sets.insert(canonical_cache);
            if (!cache_inserted.second) {
                seed_local_anchor_injected_original_sets.erase(canonical_full);
                return -1;
            }

            ++summary_generated_count;

            rememberKept(std::move(canonical_cache));
            ++summary_kept_count;
            ++cntT;
            return last_remembered_slot;
        }
#endif

        bool acceptPlex(Stack<int> *plex)
        {
            if (plex->sz < lb) return false;
            if (!summary_enabled) {
                cntT++;
                return true;
            }

            ++summary_generated_count;
            std::vector<int> current = materializeCurrent(plex);
            if (!injected_vertex_sets.empty()) {
                std::vector<int> canonical(current);
                std::sort(canonical.begin(), canonical.end());
                if (injected_vertex_sets.find(canonical) !=
                    injected_vertex_sets.end()) {
                    ++summary_dropped_count;
                    return false;
                }
            }
            if (!summary_filter_enabled) {
#if SEED_LOCAL_ANCHOR
                discardSeedLocalAnchorProbe(true);
#endif
                rememberKept(std::move(current));
                ++summary_kept_count;
                cntT++;
                return true;
            }

            const std::pair<int, int> current_range = vertexRange(current);
            bool dropped = false;
            if (baseline_enabled) {
                int checked = 0;
                for (int i = static_cast<int>(summary_recent_plexes.size()) - 1;
                     i >= 0 &&
                     (baseline_filter_compare_limit <= 0 ||
                      checked < baseline_filter_compare_limit);
                     --i, ++checked) {
                    if (representativeDropsCurrent(current, current_range, summary_recent_plexes[i],
                                                      summary_recent_ranges[i])) {

                        dropped = true;
                        break;
                    }
                }
            }
            else {
                for (int i = static_cast<int>(active_slots.size()) - 1;
                     i >= 0; --i) {
                    const int slot = active_slots[i];
                    if (slot < 0 ||
                        slot >= static_cast<int>(summary_cache_slots.size())) {
                        continue;
                    }
                    const auto &cache_slot = summary_cache_slots[slot];
                    if (!cache_slot.active) continue;
                    if (representativeDropsCurrent(current, current_range,
                            cache_slot.vertices, cache_slot.range)) {

                        dropped = true;
                        break;
                    }
                }
            }
            if (dropped) {
                ++summary_dropped_count;
                return false;
            }
#if SEED_LOCAL_ANCHOR
            discardSeedLocalAnchorProbe(true);
#endif
            rememberKept(std::move(current));
            ++summary_kept_count;
            cntT++;
            return true;
        }

#ifdef SET
        bool emitPlex(Stack<int> * plex){
            if (!acceptPlex(plex)) return false;
            for (int i = 0; i < plex->sz; i++) {
                cout << plex->members[i] << " ";
            }
            cout << "\n";
            return true;
        }
#else
        bool emitPlex(Stack<int> * plex){
            return acceptPlex(plex);
        }
#endif
    };
    struct DecomposeMaxChecker{
        const graph<int> subg;
        DecomposeMaxChecker(const graph<int> &_subg)
            : subg(_subg){}
        bool canGlobalAdd(int u, int szplex,int* plex){
            int cnt = 0;
            for (int j = 0; j < szplex;++j)
            {
                const int ele = plex[j];
                if(binary_search(subg.V[ele].NeighborsLeft,subg.V[ele].NeighborsLeft+subg.V[ele].degreeLeft,u))
                    cnt++;
            }
            if (cnt + k >= szplex + 1)
                return true;
            return false;
        }
        bool isMaximal(int *list, int szplex, int* neiInP)
        {

            assert(szplex < PSIZE_LIMIT);
            int sat[PSIZE_LIMIT];
            int nsat = 0;
            bool max = true;
            static RandSet<int> uni(CAP_LIMIT2);
            for (int i = 0; i < szplex; i++){
                const int v = list[i];
                if (neiInP[v] + k == szplex){
                    sat[nsat++] = v;
                }
            }
            if (nsat){
                int v0 = sat[0];
                int *commons = new int[subg.V[v0].degreeLeft];
                copy(subg.V[v0].NeighborsLeft, subg.V[v0].NeighborsLeft + subg.V[v0].degreeLeft, commons);
                int szcom = subg.V[v0].degreeLeft;
                for (int i = 1; i < nsat; i++){
                    int u = sat[i];
                    szcom = utils::interSection(subg.V[u].NeighborsLeft, subg.V[u].degreeLeft, commons, szcom, commons);
                }

                if(nsat==1){
                    for (int i = 0; i < k;++i){
                        int u = list[i];
                        for (int j = 0; j < subg.V[u].degreeLeft;++j){
                            const int ele = subg.V[u].NeighborsLeft[j];
                            if(!uni.contains(ele))uni.add(ele);
                        }
                    }
                    int sz = szcom;
                    szcom = 0;
                    for (int i = 0; i < sz;++i)
                    {
                        if(uni.contains(commons[i]))
                            commons[szcom++]=commons[i];
                    }
                    uni.clearByEle();
                }
                for (int i = 0; i < szcom; i++){
                    int u = commons[i];
                    if (canGlobalAdd(u, szplex, list)){
                        max = false;
                        break;
                    }
                }
                delete[] commons;
            }
            else{
                for (int i = 0; i < k;++i){
                    int u = list[i];
                    for (int j = 0; j < subg.V[u].degreeLeft;++j){
                        const int ele = subg.V[u].NeighborsLeft[j];
                        if(!uni.contains(ele))uni.add(ele);
                    }
                }
                for (int i = 0; i < uni.sz;++i)
                {
                    const int ele = uni.members[i];

                    if (canGlobalAdd(ele, szplex,list)){
                        max = false;
                        break;
                    }
                }
                uni.clearByEle();
            }
            return max;
		}
    };
    int decompose(const Graph &g,const int vstart,vector<int> &neibors_1a2hop,vector<int> &neibors_1a2hopLeft,const int* dpos,vector<uint8_t> &visited,vector<int> &count,vector<int> &neibors,vector<int> &neiborsLeft){

        visited[vstart]  = 1;
        for(int j = 0; j < g.V[vstart].degree; j++){
            const int nei = g.V[vstart].Neighbors[j];
            if (!visited[nei]){
                visited[nei] = 1;
                if(dpos[vstart]<dpos[nei])
                    neibors_1a2hop.emplace_back(nei);
                else
                    neibors_1a2hopLeft.emplace_back(nei);
            }
        }
        auto filter = [&](const std::vector<int>& origin,const std::vector<int>& neibors_1hop,const int thres) {
            std::vector<int> filtered;
            const int sz2 = neibors_1hop.size();
            for (const auto u : origin) {
                size_t cnt = 0;
                const int sz1 = g.V[u].degree;

                if(sz2 * log2(sz1) < (sz2 + sz1)){
                    for (auto v : neibors_1hop) {
                        if (g.isAdj(u,v))cnt++;
                    }
                }
                else{
                    const int *const lst1 = g.V[u].Neighbors;
                    const int *const lst2 = neibors_1hop.data();
                    int j1 = 0, j2 = 0;
                    while (j1 < sz1 && j2 < sz2) {
                        if (lst1[j1] < lst2[j2])
                            ++j1;
                        else if (lst1[j1] > lst2[j2])++j2;
                        else {
                            cnt++,j1++, j2++;
                        }
                    }
                }
                if (cnt >= thres) filtered.push_back(u);
                else
                    visited[u] = 0;
            }
            return filtered;
        };
        size_t sz;
        const int lb_2k = lb - 2 * k;
        do {
            sz = neibors_1a2hop.size();
            if(sz<bd)goto CLEAN;

            neibors_1a2hop = filter(neibors_1a2hop, neibors_1a2hop, lb_2k);
        } while (neibors_1a2hop.size() < sz);

        neibors_1a2hopLeft = filter(neibors_1a2hopLeft, neibors_1a2hop,lb_2k+1);

        for(const auto nei1 : neibors_1a2hop){
            for (int j = 0; j < g.V[nei1].degree; j++)
            {
                const int nei2 = g.V[nei1].Neighbors[j];
                if (!visited[nei2]){
                    if(!count[nei2]){
                        if(dpos[vstart]<dpos[nei2])
                            neibors.emplace_back(nei2);
                        else
                            neiborsLeft.emplace_back(nei2);
                    }
                    count[nei2]++;
                }
            }
        }
        neibors_1a2hop.emplace_back(vstart);
        swap(neibors_1a2hop[0], neibors_1a2hop[neibors_1a2hop.size() - 1]);

    CLEAN:
        visited[vstart] = 0;
        for (auto v : neibors_1a2hop ){
            visited[v] = 0;
        }
        for (auto v : neibors_1a2hopLeft){
            visited[v] = 0;
        }
        for (int v : neibors) {

            if (count[v] >= lb_2k + 2) {
                neibors_1a2hop.emplace_back(v);
            }
            count[v] = 0;
        }
        for (int v : neiborsLeft) {

            if (count[v] >= lb_2k+3) {
                neibors_1a2hopLeft.emplace_back(v);
            }
            count[v] = 0;
        }
        neibors.clear();
        neiborsLeft.clear();
        return sz+1;
    }

    Graph buildSubgraph(const Graph &g,const vector<int>& blk,const vector<int>& left,const vector<uint8_t> &inBlk, const vector<uint8_t> &inLeft,const int hopSz,vector<uint8_t> &isNei,vector<uint8_t> &commonMtx){
        const int blkSz = blk.size();
        const int leftSz = left.size();
        vertex<int> *vertices = newA(vertex<int>, blkSz);
        int edgesHop=0,edges=0;
        for (int i = 0; i < blkSz; i++){
            const int origin = blk[i];
            int ne = 0, neLeft = 0;
            for (int j = 0; j < g.V[origin].degree; j++){
                const int nei = g.V[origin].Neighbors[j];
                if (inBlk[nei]){
                    ne++;
                    isNei[nei]=true;
                }
                if (inLeft[nei]){
                    neLeft++;
                    isNei[nei]=true;
                }
            }
            vertices[i].Neighbors = newA(int,ne);
            vertices[i].NeighborsLeft = newA(int,neLeft);
            vertices[i].degree=ne;
            vertices[i].degreeLeft=neLeft;

            int cnt = 0;
            for (int j = 0; j < blkSz; j++){
                const int nei = blk[j];
                commonMtx[i*blkSz+j]=isNei[nei];
                if (isNei[nei]){
                    vertices[i].Neighbors[cnt++] = j;
                    isNei[nei]=false;
                }
                if(j==hopSz-1)vertices[i].degreeHop=cnt;
            }

            cnt = 0;
            for (int j = 0; j < leftSz; j++){
                const int nei = left[j];
                if (isNei[nei]){
                    vertices[i].NeighborsLeft[cnt++] = j;
                    isNei[nei]=false;
                }
            }
            if(i<hopSz)edgesHop+=vertices[i].degreeHop;
            edges+=vertices[i].degree;
        }
        const bool proper=(double(edgesHop)/(hopSz*(hopSz-1)))<0.95 && (double(edges)/(blkSz*(blkSz-1)))<0.9;
        return Graph(vertices, blkSz, 0, nullptr, proper);
    }

    Graph peelGraph(const Graph &g, bool* const mark, int * const resNei,
                    std::vector<int> *peeled_to_input = nullptr){
        const int n=g.n;
        static queue<int> Q;
        for(int i=0;i<n;++i){
            if(g.V[i].degree<bd){
                mark[i]=false;
                Q.push(i);
            }
            else{
                mark[i]=true;
                resNei[i]=g.V[i].degree;
            }
        }
        while(Q.size()){
            const int ele=Q.front();
            Q.pop();
            for(int i=0;i<g.V[ele].degree;++i){
                const int nei=g.V[ele].Neighbors[i];
                if(mark[nei]){
                    resNei[nei]--;
                    if(resNei[nei]<bd){
                        mark[nei]=false;
                        Q.push(nei);
                    }
                }
            }
        }
        int* const map=new int[n];
        for(int i=0;i<n;++i)map[i]=i;
        _seq<int> leadList = sequence::pack(map, mark, n);
        const int pn=leadList.n;
        if (peeled_to_input != nullptr) {
            peeled_to_input->clear();
            if (pn > 0) {
                peeled_to_input->assign(leadList.A, leadList.A + pn);
            }
        }
        for(int i=0;i<pn;++i)map[leadList.A[i]]=i;
        vertex<int> *vertices = newA(vertex<int>, pn);
        for (int i = 0; i < pn; i++){
            const int ori = leadList.A[i];
            const int en=resNei[ori];
            vertices[i].Neighbors = newA(int,en);
            vertices[i].NeighborsLeft = nullptr;
            vertices[i].degree=en;
            int cursor=0;
            for(int j=0;j<g.V[ori].degree;++j){
                const int nei=g.V[ori].Neighbors[j];
                if(mark[nei])vertices[i].Neighbors[cursor++]=map[nei];
            }
        }
        delete[] map;
        leadList.del();
        return Graph(vertices, pn, 0, nullptr);
    }

    void buildCommonMtx(const Graph &subg,const int blkSz,const int hopSz,vector<uint8_t> &commonMtx){
        const int thresPP1=lb-k-2*max(k-2,0),thresPP2=lb-k-2*max(k-3,0);
        const int thresPC1=lb-2*k-max(k-2,0),thresPC2=lb-k-1-max(k-2,0)-max(k-3,0);
        const int thresCC1=lb-2*k-(k-1),thresCC2=lb-2*k+2-(k-1);

        for(int i=0;i<hopSz;++i){
            for(int j=0;j<i;++j){
                const int common=utils::commonEle(
                    subg.V[i].Neighbors,
                    subg.V[i].degreeHop,
                    subg.V[j].Neighbors,
                    subg.V[j].degreeHop
                );
                if(commonMtx[i*blkSz+j]){
                    if(common>thresCC1)commonMtx[i*blkSz+j]=LINK2MORE;
                    else if(common==thresCC1)commonMtx[i*blkSz+j]=LINK2EQUAL;
                    else commonMtx[i*blkSz+j]=LINK2LESS;
                }
                else{
                    if(common>thresCC2)commonMtx[i*blkSz+j]=UNLINK2MORE;
                    else if(common==thresCC2)commonMtx[i*blkSz+j]=UNLINK2EQUAL;
                    else commonMtx[i*blkSz+j]=UNLINK2LESS;
                }
                commonMtx[j*blkSz+i]=commonMtx[i*blkSz+j];
            }
        }

        for(int i=hopSz;i<blkSz;++i){
            for(int j=0;j<hopSz;++j){
                const int common=utils::commonEle(
                    subg.V[i].Neighbors,
                    subg.V[i].degreeHop,
                    subg.V[j].Neighbors,
                    subg.V[j].degreeHop
                );
                if(commonMtx[i*blkSz+j]){
                    if(common>thresPC1)commonMtx[i*blkSz+j]=LINK2MORE;
                    else if(common==thresPC1)commonMtx[i*blkSz+j]=LINK2EQUAL;
                    else commonMtx[i*blkSz+j]=LINK2LESS;
                }
                else{
                    if(common>thresPC2)commonMtx[i*blkSz+j]=UNLINK2MORE;
                    else if(common==thresPC2)commonMtx[i*blkSz+j]=UNLINK2EQUAL;
                    else commonMtx[i*blkSz+j]=UNLINK2LESS;
                }
                commonMtx[j*blkSz+i]=commonMtx[i*blkSz+j];
            }
            if(k==2)continue;

            for(int j=hopSz;j<i;++j){
                const int common=utils::commonEle(
                    subg.V[i].Neighbors,
                    subg.V[i].degreeHop,
                    subg.V[j].Neighbors,
                    subg.V[j].degreeHop
                );
                if(commonMtx[i*blkSz+j]){
                    if(common>thresPP1)commonMtx[i*blkSz+j]=LINK2MORE;
                    else if(common==thresPP1)commonMtx[i*blkSz+j]=LINK2EQUAL;
                    else commonMtx[i*blkSz+j]=LINK2LESS;
                }
                else{
                    if(common>thresPP2)commonMtx[i*blkSz+j]=UNLINK2MORE;
                    else if(common==thresPP2)commonMtx[i*blkSz+j]=UNLINK2EQUAL;
                    else commonMtx[i*blkSz+j]=UNLINK2LESS;
                }
                commonMtx[j*blkSz+i]=commonMtx[i*blkSz+j];
            }
        }
    }

    void decomposableSearch(const Graph &g){
#if SUMMARY_TREE_PROFILE
        summary_tree_profile_visited_nodes = 0;
#endif
        int *dpos = new int[g.n];
        int *dseq = new int[g.n];
        bool *mark = new bool[g.n];
        int *resNei = new int[g.n];
        for(int i=0;i<g.n;++i)dpos[i]=INT_MAX;

        Timer watch;
        watch.start();

#if SEED_LOCAL_ANCHOR
        std::vector<int> seed_local_anchor_to_input;
        Graph peelG = peelGraph(
            g, mark, resNei, &seed_local_anchor_to_input);
        std::vector<int> seed_local_anchor_original_seen;
        std::vector<int> seed_local_anchor_core_seen;
        std::vector<int> seed_local_anchor_input_to_core;
        int seed_local_anchor_original_stamp = 0;
        int seed_local_anchor_core_stamp = 0;
        {
            seed_local_anchor_original_seen.assign(g.n, 0);
            seed_local_anchor_core_seen.assign(peelG.n, 0);
            seed_local_anchor_input_to_core.assign(g.n, -1);
            for (int core_vertex = 0;
                 core_vertex < static_cast<int>(seed_local_anchor_to_input.size());
                 ++core_vertex) {
                const int input_vertex =
                    seed_local_anchor_to_input[core_vertex];
                assert(input_vertex >= 0 && input_vertex < g.n);
                seed_local_anchor_input_to_core[input_vertex] = core_vertex;
            }
            seed_local_anchor_injected_original_sets.clear();
        }
#else
        Graph peelG=peelGraph(g,mark,resNei);
#endif
        const int pn=peelG.n;
        auto resetSummaryRunState = [&]() {
            if (!summary_enabled) return;
            summary_generated_count = 0;
            summary_kept_count = 0;
#if SEED_LOCAL_ANCHOR
            summary_seed_local_anchor_injected_count = 0;
            summary_seed_local_anchor_subq_injected_count = 0;
            summary_seed_local_anchor_probe_count = 0;
            summary_seed_local_anchor_probe_check_count = 0;
            summary_seed_local_anchor_independent_prune_count = 0;
            summary_seed_local_anchor_discarded_natural_count = 0;
            summary_seed_local_anchor_discarded_end_count = 0;
            summary_seed_local_anchor_core_checked_count = 0;
            summary_seed_local_anchor_core_rejected_count = 0;
            summary_seed_local_anchor_completion_candidate_count = 0;
            summary_seed_local_anchor_completion_append_count = 0;
            summary_seed_local_anchor_completion_injected_count = 0;
#endif
            summary_dropped_count = 0;
            legacy_exact_nohit_gate_checked_count = 0;
            legacy_exact_nohit_gate_skipped_count = 0;
            maximality_always_addable_excl_attempt_count = 0;
            maximality_always_addable_excl_scan_count = 0;
            maximality_always_addable_excl_certificate_count = 0;
            maximality_always_addable_excl_pruned_count = 0;
            summary_overlap_check_count = 0;
            summary_branch_checked_count = 0;
            summary_branch_pruned_count = 0;
#if SINGLE_THETA_SUMMARY_ENTRY_DEDUP
            summary_redundant_entry_skip_count = 0;
#endif
            summary_branch_gap_skipped_count = 0;
            summary_branch_overlap_check_count = 0;
            summary_window_mark.assign(pn, 0);
            summary_window_stamp = 1;
            summary_incremental_window_bits.clear();
            summary_incremental_window_vertex_count.clear();
            summary_incremental_window_word_mask.clear();
            summary_incremental_window_rep_sizes.clear();

            summary_incremental_window_capacity = 0;
            summary_incremental_window_word_count = 0;
            summary_incremental_window_version = 1;
            summary_incremental_window_ready = false;
            summary_incremental_last_checked_count = 0;
            summary_incremental_last_pruned_count = 0;
            summary_incremental_last_refresh_count = 0;
            summary_incremental_last_update_count = 0;
            summary_incremental_last_missed_count = 0;
            summary_recent_plexes.clear();
            summary_recent_ranges.clear();
            summary_cache_capacity = std::max(1, summary_window);
            summary_cache_active_count = 0;
            summary_cache_slots.assign(summary_cache_capacity, SummaryCacheSlot());
            active_slots.clear();
            summary_cache_fifo_cursor = 0;
            total_runtime_sec = 0.0;
        };
        resetSummaryRunState();
        volatile bool* const ready=(volatile bool*)mark;
        vector<uint8_t> visited(pn,0);
        vector<int> count(pn,0);
        vector<int> neibors;
        vector<int> neiborsLeft;
        Stack<int> plex(PSIZE_LIMIT);
        VtxSet cand1(CAP_LIMIT1);
        VtxSet cand2(CAP_LIMIT2);
        VtxSet excl(CAP_LIMIT2);
        VtxSet exclBK(CAP_LIMIT2);
        Stack<int> exclStack(CAP_LIMIT2);
        vector<int> neiInP(CAP_LIMIT2,0);
        vector<int> neiInG(CAP_LIMIT2);
        vector<uint8_t> commonMtx(CAP_LIMIT2*CAP_LIMIT2);
        vector<int> blk;
        vector<int> left;
        vector<uint8_t> inBlk(pn,0);
        vector<uint8_t> inLeft(pn,0);

        vector<int>nonadjInP(PSIZE_LIMIT,0);

        for(int i=0;i<pn;++i)mark[i]=false;

        ListLinearHeap<int> *linear_heap = new ListLinearHeap<int>(pn, pn-1);
        linear_heap->init(pn, pn-1);
        for(int i=0;i<pn;++i){
            linear_heap->insert(i,peelG.V[i].degree);
        }
        for (int i = 0; i < pn; i++) {
            int u, key;
            linear_heap->pop_min(u, key);
            dpos[u] = i;
            dseq[i] = u;
            ready[i] = true;
            for (int j = 0; j < peelG.V[u].degree; j++){
                const int nei = peelG.V[u].Neighbors[j];
                if(dpos[nei]==INT_MAX) {
                    linear_heap->decrement(nei);
                }
            }
        }
        delete linear_heap;

        std::function<void(int)> runSeed = [&](const int idx) {
            while (!ready[idx]);
            const int vstart = dseq[idx];
            blk.clear(); left.clear();
            const int hopSz = decompose(peelG, vstart, blk, left, dpos, visited,
                                        count, neibors, neiborsLeft);
            const int blkSz = static_cast<int>(blk.size());
            if (blkSz < lb) return;
            const int hop2Sz = blkSz - hopSz;
            for (const int u : blk) inBlk[u] = true;
            for (const int u : left) inLeft[u] = true;
            Graph subg = buildSubgraph(peelG, blk, left, inBlk, inLeft, hopSz,
                                       visited, commonMtx);
            if (subg.proper) buildCommonMtx(subg, blkSz, hopSz, commonMtx);
            plex.resize(hopSz + k); cand1.resize(hopSz); cand2.resize(hop2Sz);
            excl.resize(blkSz); exclBK.resize(blkSz);
            for (int j = 0; j < subg.n; ++j) {
                neiInG[j] = subg.V[j].degreeHop;
                if (j < hopSz) cand1.add(j); else cand2.add(j);
            }
            DecomposeMaxChecker maxchecker(subg);
            PlexEmitor emitor(&blk);
            kPlexEnumor<DecomposeMaxChecker, PlexEmitor> listor(
                subg, &maxchecker, &emitor, &plex, &cand1, &cand2, &excl,
                &exclBK, &exclStack, neiInP.data(), neiInG.data(),
                nonadjInP.data(), hopSz, hop2Sz, commonMtx);
            auto *const seed_root = listor.cand1ToPlex(0);
#if SEED_LOCAL_ANCHOR
            {
                std::uint64_t active_mask = 0;
                for (int slot = 0; slot < emitor.incrementalWindowCapacity() && slot < 64; ++slot) {
                    if (emitor.incrementalWindowSlotActive(slot)) active_mask |= 1ULL << slot;
                }
                std::vector<std::uint64_t> membership(subg.n, 0);
                for (int local = 0; local < subg.n; ++local) {
                    membership[local] = emitor.localIncrementalWindowBits(local, 0) & active_mask;
                }
                std::vector<int> completed_original;
                bool candidate_completed = false;
                const auto is_maximal = [&](const std::vector<int> &local_vertices) {
                    std::vector<int> counts(subg.n, 0);
                    for (const int u : local_vertices)
                        for (int e = 0; e < subg.V[u].degree; ++e) ++counts[subg.V[u].Neighbors[e]];
                    if (!maxchecker.isMaximal(const_cast<int *>(local_vertices.data()),
                                               static_cast<int>(local_vertices.size()), counts.data())) return false;
                    if (static_cast<int>(local_vertices.size()) >= lb) return true;
                    {

                        std::vector<int> core_vertices;
                        core_vertices.reserve(local_vertices.size());
                        for (const int local : local_vertices) {
                            core_vertices.push_back(blk[local]);
                        }
                        std::sort(core_vertices.begin(), core_vertices.end());
                        ++summary_seed_local_anchor_core_checked_count;
                        if (!seed_local_anchor::isMaximalInOriginalGraph(
                                peelG, k, core_vertices, seed_local_anchor_core_seen,
                                seed_local_anchor_core_stamp).maximal) {
                            ++summary_seed_local_anchor_core_rejected_count;
                            return false;
                        }
                    }
                    std::vector<int> original;
                    for (const int local : local_vertices) original.push_back(seed_local_anchor_to_input[blk[local]]);
                    std::sort(original.begin(), original.end());
                    const auto completion = seed_local_anchor::completeInOriginalGraph(
                        g, k, original, seed_local_anchor_original_seen,
                        seed_local_anchor_original_stamp);
                    if (!completion.maximal) return false;
                    if (completion.appended_vertices > 0) {
                        ++summary_seed_local_anchor_completion_candidate_count;
                        summary_seed_local_anchor_completion_append_count +=
                            completion.appended_vertices;
                        completed_original = std::move(original);
                        candidate_completed = true;
                    }
                    return true;
                };
                const auto built = seed_local_anchor::build(
                    subg, k, membership, active_mask, emitor.overlapThreshold(lb),
                    is_maximal);
                if (!built.candidates.empty()) {
                    std::vector<int> original;
                    for (const int local : built.candidates.front().local_vertices)
                        original.push_back(seed_local_anchor_to_input[blk[local]]);
                    std::sort(original.begin(), original.end());
                    if (candidate_completed) original.swap(completed_original);
                    std::vector<int> cache;
                    for (const int v : original) {
                        const int core = seed_local_anchor_input_to_core[v];
                        if (core >= 0) cache.push_back(core);
                    }
                    if (candidate_completed) {
                        std::vector<int> initial_core;
                        for (const int local : built.candidates.front().local_vertices) {
                            initial_core.push_back(blk[local]);
                        }
                        std::sort(initial_core.begin(), initial_core.end());

                        assert(cache == initial_core);
                    }
                    emitor.beginSeedLocalAnchorProbe(
                        built.candidates.front().local_vertices,
                        std::move(cache), std::move(original), candidate_completed);
                }
            }
#endif
            seed_root->kSearch(k - 1);
#if SEED_LOCAL_ANCHOR
            emitor.discardSeedLocalAnchorProbe(false);
#endif
            listor.plexToCand1();
            for (const int u : blk) inBlk[u] = false;
            for (const int u : left) inLeft[u] = false;
            cand1.clear(); cand2.clear(); excl.clear(); exclBK.clear(); exclStack.clear();
            subg.del();
        };

        auto visitSeed = [&](const int idx) {
            while(!ready[idx]);
            runSeed(idx);
        };

        for (int idx = 0; idx < pn; ++idx) {
            visitSeed(idx);
        }
        double durat = watch.stop();
        total_runtime_sec = durat;
        delete[] dseq;
        delete[] resNei;
        delete[] dpos;
        delete[] mark;
        peelG.del();
    }
}
void usage() {
    fprintf(stderr, "usage: ./PlexEnum <dataset> -k <k> -q <q> [summary options]\n");
}
int check_inc(int i, int max) {
    if (i == max) {
        usage();
        exit(1);
    }
    return i + 1;
}

int main(int argc, char **argv)
{
    int i = 2;
    if(argc<6){
        usage();
        exit(1);
    }
    while(i<argc){
       if(!strcmp(argv[i],"-k")){
            i = check_inc(i, argc);
            k = atoi(argv[i]);
        }
       else if(!strcmp(argv[i],"-q")){
            i = check_inc(i, argc);
            lb = atoi(argv[i]);
        }
       else if(!strcmp(argv[i],"--summary")){
            i = check_inc(i, argc);
            summary_enabled = atoi(argv[i]) != 0;
        }
       else if(!strcmp(argv[i],"--baseline")){
            i = check_inc(i, argc);
            baseline_enabled = atoi(argv[i]) != 0;
        }
       else if(!strcmp(argv[i],"--baseline-filter-limit")){
            i = check_inc(i, argc);
            baseline_filter_compare_limit = atoi(argv[i]);
        }
       else if(!strcmp(argv[i],"--summary-threshold")){
            i = check_inc(i, argc);
            summary_threshold = atof(argv[i]);
            if (summary_threshold < 0.0) summary_threshold = 0.0;
            summary_enabled = true;
        }
       else if(!strcmp(argv[i],"--summary-window")){
            i = check_inc(i, argc);
            summary_window = atoi(argv[i]);
            if (summary_window < 1) summary_window = 1;
            summary_enabled = true;
        }
       else if(!strcmp(argv[i],"--summary-prune-window")){
            i = check_inc(i, argc);
            summary_prune_window = atoi(argv[i]);
            if (summary_prune_window < 1) summary_prune_window = 1;
            summary_prune_window_explicit = true;
            summary_enabled = true;
        }
       else if(!strcmp(argv[i],"--summary-filter")){
            i = check_inc(i, argc);
            summary_filter_enabled = atoi(argv[i]) != 0;
            summary_enabled = true;
        }

       else if(!strcmp(argv[i],"--summary-prune")){
           i = check_inc(i, argc);
           summary_prune_enabled = atoi(argv[i]) != 0;
       }
       else if(!strcmp(argv[i],"--summary-y-bound")){
            i = check_inc(i, argc);
            if (!strcmp(argv[i], "base")) {
                summary_y_bound_mode = SUMMARY_Y_BOUND_BASE;
            }
            else if (!strcmp(argv[i], "degree")) {
                summary_y_bound_mode = SUMMARY_Y_BOUND_DEGREE;
            }
            else if (!strcmp(argv[i], "core")) {
                summary_y_bound_mode = SUMMARY_Y_BOUND_CORE;
            }
            else if (!strcmp(argv[i], "enumeration")) {
                summary_y_bound_mode = SUMMARY_Y_BOUND_ENUMERATION;
            }
            else {
                fprintf(stderr,
                        "error: --summary-y-bound accepts base, degree, core, or enumeration\\n");
                std::abort();
            }
            summary_enabled = true;
        }
       else if(!strcmp(argv[i],"--summary-y-bound-evaluation-limit")){
            i = check_inc(i, argc);
            summary_y_bound_evaluation_limit = strtoull(argv[i], nullptr, 10);
        }
       else if(!strcmp(argv[i],"--summary-y-bound-evaluation-stride")){
            i = check_inc(i, argc);
            summary_y_bound_evaluation_stride = strtoull(argv[i], nullptr, 10);
            if (summary_y_bound_evaluation_stride == 0) {
                summary_y_bound_evaluation_stride = 1;
            }
        }
       else if(!strcmp(argv[i],"--summary-exact-nohit-gate")){
            i = check_inc(i, argc);
            if (strcmp(argv[i], "0") && strcmp(argv[i], "1")) {
                fprintf(stderr,
                        "error: --summary-exact-nohit-gate accepts only 0 or 1\n");
                std::abort();
            }
            legacy_exact_nohit_gate_enabled = argv[i][0] == '1';
        }
       else if(!strcmp(argv[i],"--summary-novelty-first-branch")){
            i = check_inc(i, argc);
            if (strcmp(argv[i], "0") && strcmp(argv[i], "1")) {
                fprintf(stderr,
                        "error: --summary-novelty-first-branch accepts only 0 or 1\n");
                std::abort();
            }
            summary_novelty_first_branch_enabled = argv[i][0] == '1';
        }
       else if(!strcmp(argv[i],"--maximality-always-addable-excl")){
            i = check_inc(i, argc);
            maximality_always_addable_excl_mode = atoi(argv[i]);
            if (maximality_always_addable_excl_mode != 0 &&
                maximality_always_addable_excl_mode != 2) {
                fprintf(stderr,
                        "error: --maximality-always-addable-excl accepts only 0 or 2\n");
                std::abort();
            }
        }

        else {
            usage();
            exit(1);
        }
        i++;
    }
    applyBaselineMode();
    if (summary_y_bound_mode != SUMMARY_Y_BOUND_BASE) {
        if (summary_window != 1 ||
            (summary_prune_window_explicit && summary_prune_window != 1)) {
            fprintf(stderr,
                    "error: --summary-y-bound is an experimental W=1-only path\\n");
            std::abort();
        }
        if (legacy_exact_nohit_gate_enabled) {
            fprintf(stderr,
                    "error: --summary-y-bound requires --summary-exact-nohit-gate 0; the gate is derived for |Y|\\n");
            std::abort();
        }
    }
#if SEED_LOCAL_ANCHOR
    if (!summary_enabled || baseline_enabled || !summary_prune_enabled ||
         summary_window < 1 ||
         summary_window > 64 ||
         (summary_prune_window > 0 ? summary_prune_window : summary_window) != summary_window) {
        fprintf(stderr,
                "error: seed-local anchor requires fixed normal W<=64 exact incremental summary pruning with matching windows\\n");
        std::abort();
    }
#endif
    const int effective_summary_prune_window =
        summary_prune_window > 0 ? summary_prune_window : summary_window;
    if (summary_novelty_first_branch_enabled &&
        (!summary_enabled || baseline_enabled || !summary_prune_enabled ||
         summary_window > 4096 ||
         effective_summary_prune_window != summary_window)) {
        fprintf(stderr, "error: novelty requires a fixed W<=4096 exact summary window\\n");
        std::abort();
    }
    if (summary_enabled && (summary_window > 4096 || effective_summary_prune_window > 4096)) {
        fprintf(stderr, "error: summary window exceeds the supported maximum 4096\\n");
        std::abort();
    }
    bd = lb-k;
#if SINGLE_THETA_SUMMARY_ENTRY_DEDUP
    single_theta_summary_entry_dedup_runtime_safe =
        summary_enabled && summary_prune_enabled;
#endif
    graph<intT> g = kPlexEnum::readBinaryGraph(argv[1]);
    kPlexEnum::decomposableSearch(g);
    if (summary_enabled) {
        printf("raw_output_count = %llu\nsummary_count = %llu\n",
               summary_generated_count, summary_kept_count);
#if SEED_LOCAL_ANCHOR
        {
            printf("seed_local_anchor_injected_count = %llu\n"
                   "seed_local_anchor_subq_injected_count = %llu\n"
                   "seed_local_anchor_probe_count = %llu\n"
                   "seed_local_anchor_probe_check_count = %llu\n"
                   "seed_local_anchor_independent_prune_count = %llu\n"
                   "seed_local_anchor_discarded_natural_count = %llu\n"
                   "seed_local_anchor_discarded_end_count = %llu\n",
                   summary_seed_local_anchor_injected_count,
                   summary_seed_local_anchor_subq_injected_count,
                   summary_seed_local_anchor_probe_count,
                   summary_seed_local_anchor_probe_check_count,
                   summary_seed_local_anchor_independent_prune_count,
                   summary_seed_local_anchor_discarded_natural_count,
                   summary_seed_local_anchor_discarded_end_count);
#if SUMMARY_TREE_PROFILE
            printf("seed_local_anchor_core_checked_count = %llu\n"
                   "seed_local_anchor_core_rejected_count = %llu\n"
                   "seed_local_anchor_completion_candidate_count = %llu\n"
                   "seed_local_anchor_completion_append_count = %llu\n"
                   "seed_local_anchor_completion_injected_count = %llu\n",
                   summary_seed_local_anchor_core_checked_count,
                   summary_seed_local_anchor_core_rejected_count,
                   summary_seed_local_anchor_completion_candidate_count,
                   summary_seed_local_anchor_completion_append_count,
                   summary_seed_local_anchor_completion_injected_count);
#endif
        }
#endif
        if (summary_y_bound_mode != SUMMARY_Y_BOUND_BASE) {
            static const char *const y_bound_names[] = {
                "base", "degree", "core", "enumeration"};
            printf("summary_y_bound_mode = %s\n"
                   "summary_y_bound_evaluation_count = %llu\n"
                   "summary_y_bound_independent_pruned_count = %llu\n",
                   y_bound_names[summary_y_bound_mode],
                   summary_y_bound_evaluation_count,
                   summary_y_bound_independent_pruned_count);
        }
        printf("total_runtime = %.6f\n", total_runtime_sec);
    }
    else {
        printf("raw_output_count = %ld\n", cntT);
        printf("total_runtime = %.6f\n", total_runtime_sec);
    }
    g.del();
    return 0;
}
