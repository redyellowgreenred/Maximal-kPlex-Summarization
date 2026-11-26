#include <cassert>
#include <chrono>
#include <functional>
#include <smmintrin.h>
#include "utils.h"
#include "timer.h"
#include "MRandSet.h"
#include "MStack.h"
#include "degeneracy.h"
#include "graph.h"
#include "graphIO.h"
#include "sequence.h"
#include "seed_local_anchor.h"
#include "enumeration_y_bound.h"

#ifndef SUMMARY_TREE_PROFILE
#define SUMMARY_TREE_PROFILE 0
#endif

#ifndef SINGLE_THETA_SUMMARY_ENTRY_DEDUP
#define SINGLE_THETA_SUMMARY_ENTRY_DEDUP 0
#endif

#if SUMMARY_TREE_PROFILE
extern unsigned long long summary_tree_profile_visited_nodes;
#endif

#if SINGLE_THETA_SUMMARY_ENTRY_DEDUP
#define KPLEX_LIST_BRANCH_ARG const bool single_theta_summary_prechecked = false
#define KPLEX_LIST_BRANCH_PASS(prechecked_value) prechecked_value
#else
#define KPLEX_LIST_BRANCH_ARG
#define KPLEX_LIST_BRANCH_PASS(prechecked_value)
#endif

extern bool legacy_exact_nohit_gate_enabled;
extern unsigned long long legacy_exact_nohit_gate_checked_count;
extern unsigned long long legacy_exact_nohit_gate_skipped_count;

extern bool summary_novelty_first_branch_enabled;

enum SummaryYBoundMode : int {
    SUMMARY_Y_BOUND_BASE = 0,
    SUMMARY_Y_BOUND_DEGREE = 1,
    SUMMARY_Y_BOUND_CORE = 2,
    SUMMARY_Y_BOUND_ENUMERATION = 3
};
extern SummaryYBoundMode summary_y_bound_mode;
extern unsigned long long summary_y_bound_evaluation_count;
extern unsigned long long summary_y_bound_tightened_count;
extern unsigned long long summary_y_bound_total_reduction;
extern unsigned long long summary_y_bound_pruned_count;
extern unsigned long long summary_y_bound_independent_pruned_count;
extern unsigned long long summary_y_bound_degree_verification_count;
extern unsigned long long summary_y_bound_degree_correction_count;
extern unsigned long long summary_y_bound_evaluation_limit;
extern unsigned long long summary_y_bound_evaluation_stride;

namespace kPlexEnum{
    using VtxSet = RandSet<int>;
    using Graph = graph<int>;

    enum : uint8_t{
        UNLINK2LESS=0,
        LINK2LESS=1,
        UNLINK2EQUAL=2,
        LINK2EQUAL=3,
        UNLINK2MORE=4,
        LINK2MORE=5
    };
    struct PlexEmitor;
    struct DecomposeMaxChecker;
    template <typename MaximalityChecker, typename Emitor>
    struct kPlexEnumor{
        const Graph subg;
        MaximalityChecker *plexMaxChecker;
        Emitor *emitor;
        int * neiInP;
        int * const neiInG;
        Stack<int> * const plex;
        VtxSet * const cand1;
        VtxSet * const cand2;
        VtxSet *excl;
        VtxSet * const exclBK;
        Stack<int> * const exclStack;
        const int hopSz, hop2Sz;
        const vector<uint8_t>& commonMtx;

        int * nonadjInP;
        mutable std::vector<int> summary_inc_window_overlap_p;
        mutable std::vector<int> summary_inc_window_inside_cand1;

        mutable std::vector<int> summary_inc_window_degree_eligible_cand1;
        mutable int summary_degree_eligible_cand1 = 0;
        mutable std::vector<int> summary_enumeration_charged_deficit;
        mutable int summary_inc_window_version_seen = 0;
        kPlexEnumor(const Graph &_subg,MaximalityChecker *_plexMaxChecker, Emitor *_emitor,
                    Stack<int> *_plex, VtxSet *_cand1, VtxSet *_cand2, VtxSet *_excl, VtxSet *_exclBK, Stack<int> *_exclStack,
                    int *_neiInP, int *_neiInG, int *_nonadjInP,int _hopSz, int _hop2Sz, const vector<uint8_t>& _commonMtx)
        :subg(_subg),plexMaxChecker(_plexMaxChecker),emitor(_emitor)
        ,plex(_plex),cand1(_cand1),cand2(_cand2),excl(_excl),exclBK(_exclBK),exclStack(_exclStack)
        ,neiInP(_neiInP),neiInG(_neiInG),nonadjInP(_nonadjInP),hopSz(_hopSz),hop2Sz(_hop2Sz),commonMtx(_commonMtx)
        {
        }

        void del(){
            delete plex;
            delete cand1;
            delete excl;
            delete exclStack;
            delete[] neiInP;
            delete[] neiInG;
            delete[] nonadjInP;
        }
        int getIdx(const int v1,const int v2) const {
            return v1*subg.n+v2;
        }

        bool isAdjMtx(const int v1,const int v2) const
        {
            return commonMtx[getIdx(v1,v2)]&1;
        }

        bool summaryPrunesWithVisibilityBound(const int max_extra) const
        {
            return emitor->branchPrunedByVisibility(
                plex, cand1, max_extra, lb);
        }

        bool summaryPruneActive() const
        {
            return summary_enabled &&
                   summary_prune_enabled &&
                   emitor->hasSummaryRepresentatives();
        }

#if SINGLE_THETA_SUMMARY_ENTRY_DEDUP
        bool canReuseSingleThetaSummaryMissAtListBranch() const
        {

            return !baseline_enabled && single_theta_summary_entry_dedup_runtime_safe;
        }
#endif

        bool summaryIncrementalWindowCanAccelerate() const
        {
            return summary_enabled &&
                   summary_prune_enabled &&
                   !baseline_enabled &&
                   emitor->incrementalWindowSupported();
        }

        bool summaryIncrementalLastActive() const
        {
            return summaryIncrementalWindowCanAccelerate() &&
                   emitor->incrementalWindowReady();
        }

        bool summaryIncrementalLastStateCurrent() const
        {
            return summaryIncrementalLastActive() &&
                   summary_inc_window_version_seen == emitor->incrementalWindowVersion();
        }

        void ensureSummaryIncrementalWindowStorage() const
        {
            const int capacity = emitor->incrementalWindowCapacity();
            if (capacity <= 0) return;
            if (static_cast<int>(summary_inc_window_overlap_p.size()) != capacity) {
                summary_inc_window_overlap_p.assign(capacity, 0);
                summary_inc_window_inside_cand1.assign(capacity, 0);
                summary_inc_window_degree_eligible_cand1.assign(capacity, 0);
            }
        }

        bool legacyExactNoHitGateSkips(const int min_extra, const int d) const
        {
            if (!legacy_exact_nohit_gate_enabled ||
                !summaryIncrementalLastStateCurrent()) return false;

            ++legacy_exact_nohit_gate_checked_count;
            int overlap_max = 0;
            int union_max = 0;
            const int capacity = emitor->incrementalWindowCapacity();
            for (int slot = 0; slot < capacity; ++slot) {
                if (!emitor->incrementalWindowSlotActive(slot)) continue;
                overlap_max = std::max(overlap_max, summary_inc_window_overlap_p[slot]);
                union_max = std::max(union_max,
                    summary_inc_window_overlap_p[slot] + summary_inc_window_inside_cand1[slot]);
            }
            const auto upper = [&](const int extra) {
                return std::max(overlap_max, union_max - cand1->sz + extra);
            };
            const auto required = [&](const int extra) {
                return emitor->overlapThreshold(plex->sz + extra);
            };
            const bool no_witness = upper(min_extra) < required(min_extra) ||
                                    upper(d) < required(d);
            if (no_witness) ++legacy_exact_nohit_gate_skipped_count;
            return no_witness;
        }

        int summaryIncrementalFullScanPruneSlot(
            const int min_extra,
            const int d) const
        {
            const int min_possible_size = plex->sz + min_extra;
            const int min_required_overlap = emitor->overlapThreshold(min_possible_size);
            const int capacity = emitor->incrementalWindowCapacity();
            const int active_depth_limit = emitor->incrementalWindowActiveDepthLimit();
            for (int depth = 1; depth <= active_depth_limit; ++depth) {
                const int slot = emitor->incrementalWindowSlotByDepth(depth);
                if (slot < 0 || slot >= capacity) continue;
                if (!emitor->incrementalWindowSlotActive(slot)) continue;
                if (emitor->incrementalWindowRepSize(slot) < min_required_overlap) {
                    continue;
                }
                const int outside_candidates =
                    cand1->sz - summary_inc_window_inside_cand1[slot];

                if (!emitor->visibilityAlwaysRedundant(
                        plex->sz,
                        summary_inc_window_overlap_p[slot],
                        outside_candidates,
                        min_extra,
                        d)) {
                    if (!summaryYBoundSampleSelected()) continue;
                    const int y_bound = summaryExperimentalYBound(
                        slot, outside_candidates);
                    bool strong_certificate = emitor->visibilityAlwaysRedundant(
                            plex->sz,
                            summary_inc_window_overlap_p[slot],
                            y_bound,
                            min_extra,
                            d);
                    if (strong_certificate && summaryDegreeYBoundActive()) {

                        ++summary_y_bound_degree_verification_count;
                        const int direct_y_bound = summaryDirectDegreeYBound(slot);
                        if (direct_y_bound != y_bound) {
                            ++summary_y_bound_degree_correction_count;
                        }
                        strong_certificate = emitor->visibilityAlwaysRedundant(
                            plex->sz, summary_inc_window_overlap_p[slot],
                            direct_y_bound, min_extra, d);
                    }
                    if (!strong_certificate) {
                        continue;
                    }
                    ++summary_y_bound_pruned_count;

                    ++summary_y_bound_independent_pruned_count;
                }
                return slot;
            }
            return -1;
        }

        bool summaryPrunesWithIncrementalFullScan(const int min_extra,
                                                  const int d) const
        {
            if (legacyExactNoHitGateSkips(min_extra, d)) {
                ++summary_incremental_last_missed_count;
#if SEED_LOCAL_ANCHOR
                if (emitor->tryPromoteSeedLocalAnchorProbe(
                        plex, cand1, min_extra, d)) return true;
#endif
                return false;
            }
            const int slot =
                summaryIncrementalFullScanPruneSlot(min_extra, d);
            if (slot < 0) {
                ++summary_incremental_last_missed_count;
#if SEED_LOCAL_ANCHOR
                if (emitor->tryPromoteSeedLocalAnchorProbe(
                        plex, cand1, min_extra, d)) return true;
#endif
                return false;
            }
            ++summary_branch_pruned_count;
            ++summary_incremental_last_pruned_count;

            return true;
        }
        void applySummaryIncrementalWindowBits(uint64_t bits,
                                               const int word_idx,
                                               const int delta_p,
                                               const int delta_c) const
        {
            const int slot_base = word_idx << 6;
            const int min_extra = std::max(
                plex->sz >= lb ? 0 : lb - plex->sz,
                cand1->sz > 0 ? 1 : 0);
            const int min_required_overlap = static_cast<int>(std::ceil(
                summary_threshold * static_cast<double>(plex->sz + min_extra) - 1e-12));
            while (bits) {
                const int slot = slot_base + __builtin_ctzll(bits);
                if (delta_p != 0) summary_inc_window_overlap_p[slot] += delta_p;
                if (delta_c != 0) summary_inc_window_inside_cand1[slot] += delta_c;
                bits &= bits - 1;
                ++summary_incremental_last_update_count;
            }
        }

        void applySummaryIncrementalWindowBitsForLocal(const int u,
                                                       const int delta_p,
                                                       const int delta_c) const
        {
            if (delta_p == 0 && delta_c == 0) return;
            if (!summaryIncrementalLastStateCurrent()) {
                return;
            }
            const int word_count = emitor->incrementalWindowWordCount();
            if (word_count <= 0) return;
            if (word_count == 1) {
                const uint64_t bits = emitor->localIncrementalWindowBits(u, 0);
                if (bits) applySummaryIncrementalWindowBits(bits, 0, delta_p, delta_c);
                return;
            }
            if (!emitor->localIncrementalWindowHasAny(u)) {
                return;
            }
            uint64_t word_mask = emitor->localIncrementalWindowWordMask(u);
            while (word_mask) {
                const int word_idx = __builtin_ctzll(word_mask);
                const uint64_t bits = emitor->localIncrementalWindowBits(u, word_idx);
                if (bits) applySummaryIncrementalWindowBits(bits, word_idx, delta_p, delta_c);
                word_mask &= word_mask - 1;
            }
        }

        void refreshSummaryIncrementalLastState() const
        {
            if (!summaryIncrementalLastActive()) {
                summary_inc_window_version_seen = 0;
                summary_inc_window_overlap_p.clear();
                summary_inc_window_inside_cand1.clear();
                summary_inc_window_degree_eligible_cand1.clear();
                summary_degree_eligible_cand1 = 0;

                return;
            }

            summary_inc_window_version_seen = emitor->incrementalWindowVersion();
            ensureSummaryIncrementalWindowStorage();

            std::fill(summary_inc_window_overlap_p.begin(), summary_inc_window_overlap_p.end(), 0);
            std::fill(summary_inc_window_inside_cand1.begin(), summary_inc_window_inside_cand1.end(), 0);
            std::fill(summary_inc_window_degree_eligible_cand1.begin(),
                      summary_inc_window_degree_eligible_cand1.end(), 0);
            summary_degree_eligible_cand1 = 0;
            for (int i = 0; i < plex->sz; ++i) {
                applySummaryIncrementalWindowBitsForLocal(plex->members[i], 1, 0);
            }
            for (int i = 0; i < cand1->sz; ++i) {
                applySummaryIncrementalWindowBitsForLocal(cand1->members[i], 0, 1);
                if (summaryDegreeYBoundActive() &&
                    summaryDegreeEligible(cand1->members[i])) {
                    summaryAdjustDegreeEligibleCand1ForLocal(cand1->members[i], 1);
                }
            }
            ++summary_incremental_last_refresh_count;
        }

        bool summaryYBoundExperimentalActive() const
        {
            return summary_y_bound_mode != SUMMARY_Y_BOUND_BASE;
        }

        bool summaryYBoundSampleSelected() const
        {
            if (!summaryYBoundExperimentalActive()) return false;
            if (summary_y_bound_evaluation_limit > 0 &&
                summary_y_bound_evaluation_count >= summary_y_bound_evaluation_limit) {
                return false;
            }
            return summary_branch_checked_count %
                std::max(1ULL, summary_y_bound_evaluation_stride) == 0;
        }

        bool summaryDegreeYBoundActive() const
        {
            return summary_y_bound_mode == SUMMARY_Y_BOUND_DEGREE;
        }

        bool summaryDegreeEligible(const int u) const
        {
            return neiInG[u] >= std::max(0, lb - k);
        }

        int summaryDegreeThreshold() const { return std::max(0, lb - k); }

        bool summaryLiveCand1Contains(const int u) const
        {
            return u >= 0 && u < hopSz && cand1->pos[u] < cand1->sz;
        }

        void summaryAdjustDegreeEligibleCand1ForLocal(const int u,
                                                       const int delta) const
        {
            if (!summaryDegreeYBoundActive() || delta == 0 ||
                !summaryIncrementalLastStateCurrent()) return;
            summary_degree_eligible_cand1 += delta;
            for (int word = 0; word < emitor->incrementalWindowWordCount(); ++word) {
                uint64_t bits = emitor->localIncrementalWindowBits(u, word);
                while (bits) {
                    const int slot = (word << 6) + __builtin_ctzll(bits);
                    if (slot < static_cast<int>(summary_inc_window_degree_eligible_cand1.size())) {
                        summary_inc_window_degree_eligible_cand1[slot] += delta;
                    }
                    bits &= bits - 1;
                }
            }
        }

        bool summarySlotContainsLocal(const int slot, const int local) const
        {
            return (emitor->localIncrementalWindowBits(local, slot >> 6) &
                    (1ULL << (slot & 63))) != 0;
        }

        int summaryDirectDegreeYBound(const int slot) const
        {
            int survivors = 0;
            const int threshold = std::max(0, lb - k);
            for (int i = 0; i < cand1->sz; ++i) {
                const int y = cand1->members[i];
                if (!summarySlotContainsLocal(slot, y) && neiInG[y] >= threshold) ++survivors;
            }
            return survivors;
        }

        int summaryExperimentalYBound(const int slot,
                                      const int outside_candidates) const
        {
            if (!summaryYBoundExperimentalActive() || outside_candidates <= 0) {
                return outside_candidates;
            }
            ++summary_y_bound_evaluation_count;
            int result = outside_candidates;
            if (summary_y_bound_mode == SUMMARY_Y_BOUND_DEGREE) {
                result = std::max(0, std::min(outside_candidates,
                    summary_degree_eligible_cand1 -
                    summary_inc_window_degree_eligible_cand1[slot]));
            } else if (summary_y_bound_mode == SUMMARY_Y_BOUND_CORE) {

                const int n = plex->sz + cand1->sz;
                std::vector<int> vertices;
                vertices.reserve(n);
                for (int i = 0; i < plex->sz; ++i) vertices.push_back(plex->members[i]);
                for (int i = 0; i < cand1->sz; ++i) vertices.push_back(cand1->members[i]);
                std::vector<int> degree(n, 0);
                std::vector<unsigned char> alive(n, 1);
                std::deque<int> queue;
                const int threshold = std::max(0, lb - k);
                for (int i = 0; i < n; ++i) {
                    for (int j = 0; j < n; ++j) if (i != j && isAdjMtx(vertices[i], vertices[j])) ++degree[i];
                    if (degree[i] < threshold) queue.push_back(i);
                }
                while (!queue.empty()) {
                    const int u = queue.front(); queue.pop_front();
                    if (!alive[u]) continue;
                    alive[u] = 0;
                    for (int v = 0; v < n; ++v) {
                        if (alive[v] && isAdjMtx(vertices[u], vertices[v]) &&
                            --degree[v] == threshold - 1) queue.push_back(v);
                    }
                }
                result = 0;
                for (int i = 0; i < cand1->sz; ++i) {
                    if (alive[plex->sz + i] && !summarySlotContainsLocal(slot, cand1->members[i])) ++result;
                }
            } else {
                result = summary_y_bound::enumerationCapacity(
                    k, plex->sz, cand1->sz,
                    [&](const int p) { return plex->sz - neiInP[plex->members[p]]; },
                    [&](const int i) { return !summarySlotContainsLocal(slot, cand1->members[i]); },
                    [&](const int i, const int p) {
                        return isAdjMtx(cand1->members[i], plex->members[p]);
                    },
                    summary_enumeration_charged_deficit);
            }
            result = std::max(0, std::min(result, outside_candidates));
            if (result < outside_candidates) {
                ++summary_y_bound_tightened_count;
                summary_y_bound_total_reduction += outside_candidates - result;
            }
            return result;
        }

        void summaryIncrementalLastAddP(const int u)
        {
            applySummaryIncrementalWindowBitsForLocal(u, 1, 0);
        }

        void summaryIncrementalLastSubP(const int u)
        {
            applySummaryIncrementalWindowBitsForLocal(u, -1, 0);
        }

        void summaryIncrementalLastAddCand1(const int u)
        {
            applySummaryIncrementalWindowBitsForLocal(u, 0, 1);
            if (summaryDegreeYBoundActive() && summaryDegreeEligible(u)) {
                summaryAdjustDegreeEligibleCand1ForLocal(u, 1);
            }
        }

        void summaryIncrementalLastSubCand1(const int u)
        {
            applySummaryIncrementalWindowBitsForLocal(u, 0, -1);
            if (summaryDegreeYBoundActive() && summaryDegreeEligible(u)) {
                summaryAdjustDegreeEligibleCand1ForLocal(u, -1);
            }
        }

        void summaryIncrementalLastCand1ToPlex(const int u)
        {
            applySummaryIncrementalWindowBitsForLocal(u, 1, -1);
            if (summaryDegreeYBoundActive() && summaryDegreeEligible(u)) {
                summaryAdjustDegreeEligibleCand1ForLocal(u, -1);
            }
        }

        void summaryIncrementalLastPlexToCand1(const int u)
        {
            applySummaryIncrementalWindowBitsForLocal(u, -1, 1);
            if (summaryDegreeYBoundActive() && summaryDegreeEligible(u)) {
                summaryAdjustDegreeEligibleCand1ForLocal(u, 1);
            }
        }

        void recoverCand1FakeAddWithSummary(const int len)
        {
            if (summaryIncrementalLastStateCurrent()) {
                int *cursor = cand1->members + cand1->sz;
                for (int i = 0; i < len; ++i) {
                    applySummaryIncrementalWindowBitsForLocal(cursor[i], 0, 1);
                    if (summaryDegreeEligible(cursor[i])) {
                        summaryAdjustDegreeEligibleCand1ForLocal(cursor[i], 1);
                    }
                }
            }
            cand1->fakeRecoverAdd(len, this);
        }

        bool summaryPrunesWithIncrementalLast(const int max_extra) const
        {
            if (!summary_enabled) return false;
            const int d = std::min(max_extra, cand1->sz);
            const int effective_lb = lb;
            const int min_extra = std::max(
                plex->sz >= effective_lb ? 0 : effective_lb - plex->sz,
                cand1->sz > 0 ? 1 : 0);
            if (d < min_extra) {
                ++summary_branch_gap_skipped_count;
                ++summary_branch_pruned_count;

                return true;
            }
            if (!summaryIncrementalLastActive()) {
#if SEED_LOCAL_ANCHOR
                return emitor->tryPromoteSeedLocalAnchorProbe(
                    plex, cand1, min_extra, d);
#else
                return false;
#endif
            }
            if (!summaryIncrementalLastStateCurrent()) {
                refreshSummaryIncrementalLastState();
            }

            ++summary_branch_checked_count;
            ++summary_incremental_last_checked_count;
            ++summary_branch_overlap_check_count;
            return summaryPrunesWithIncrementalFullScan(min_extra, d);
        }

        int summaryStaticDegreeBound() const
        {
            int ub = plex->sz + cand1->sz;
            for (int t = 0; t < plex->sz; ++t) {
                const int v = plex->members[t];

                ub = std::min(ub, neiInG[v] + k);
            }
            return ub;
        }

        int summaryEnumerationMaxExtra(
            const int candidate_bound,
            const int known_static_degree_bound = -1) const
        {
            int max_extra = std::min(candidate_bound, cand1->sz);

            const int ub = known_static_degree_bound >= 0
                ? known_static_degree_bound
                : summaryStaticDegreeBound();
            max_extra = std::min(max_extra, std::max(0, ub - plex->sz));
            return max_extra;
        }

        bool summaryPrunesWithStaticDegreeBound(
            const int known_static_degree_bound = -1) const
        {
            const int max_extra = summaryEnumerationMaxExtra(
                cand1->sz, known_static_degree_bound);
            if (summaryIncrementalWindowCanAccelerate()) {
                return summaryPrunesWithIncrementalLast(max_extra);
            }
            if (!summaryPruneActive()) return false;
            return summaryPrunesWithVisibilityBound(max_extra);
        }

        bool legacyUpperbound(const int u)
        {
            const int prune_target = lb;
            int degree_bound = plex->sz + cand1->sz;
            for(int t=0;t<plex->sz;t++){
                const int v = plex->members[t];
                if (neiInG[v]+k<prune_target) return false;
                degree_bound = std::min(degree_bound, neiInG[v] + k);
                nonadjInP[t] = plex->sz - neiInP[v];
            }
            if (!baseline_enabled && summaryPrunesWithStaticDegreeBound(degree_bound)) return false;
            if(!subg.proper) return true;

            int cnt = k+neiInP[u];
            for(int i=0;i<cand1->sz;i++){
                int max_noadj = -1;
                int max_index = 0;
                const int ele = cand1->members[i];
                if(isAdjMtx(u,ele)){
                    for(int j=0;j<plex->sz;j++){
                        const int v = plex->members[j];
                        if(!isAdjMtx(ele,v)&&nonadjInP[j]>max_noadj){
                            max_noadj = nonadjInP[j];
                            max_index = j;
                        }
                    }
                    if(max_noadj<k) {
                        cnt++;
                        nonadjInP[max_index]++;
                        if(cnt>=prune_target) return true;
                    }
                }
            }
            return (cnt>=prune_target);
        }

        bool legacyUpperboundK()
        {
            const int prune_target = lb;
            int cnt = plex->sz;
            int degree_bound = plex->sz + cand1->sz;
            for(int t=0;t<plex->sz;t++){
                const int v = plex->members[t];
                if (neiInG[v]+k<prune_target) return false;
                degree_bound = std::min(degree_bound, neiInG[v] + k);
                nonadjInP[t] = plex->sz - neiInP[v];
            }
            if (!baseline_enabled && summaryPrunesWithStaticDegreeBound(degree_bound)) return false;
            if(!subg.proper) return true;

            for(int i=0;i<cand1->sz;i++){
                int max_noadj = -1;
                int max_index = 0;
                const int ele = cand1->members[i];
                for(int j=1;j<plex->sz;j++){
                    const int v = plex->members[j];
                    if(!isAdjMtx(ele,v)&&nonadjInP[j]>max_noadj){
                        max_noadj = nonadjInP[j];
                        max_index = j;
                    }
                }
                if(max_noadj<k) {
                    cnt++;
                    nonadjInP[max_index]++;
                }
                if(cnt>=prune_target) return true;
            }
            return cnt>=prune_target;
        }

        void addG(const int u){
            for (int i = 0; i < subg.V[u].degree; i++)
            {
                const int nei = subg.V[u].Neighbors[i];
                neiInG[nei]++;
                if (summaryDegreeYBoundActive() && summaryLiveCand1Contains(nei) &&
                    neiInG[nei] == summaryDegreeThreshold()) {
                    summaryAdjustDegreeEligibleCand1ForLocal(nei, 1);
                }
            }
        }

        void subG(const int u){
            for (int i = 0; i < subg.V[u].degree; i++)
            {
                const int nei = subg.V[u].Neighbors[i];
                if (summaryDegreeYBoundActive() && summaryLiveCand1Contains(nei) &&
                    neiInG[nei] == summaryDegreeThreshold()) {
                    summaryAdjustDegreeEligibleCand1ForLocal(nei, -1);
                }
                neiInG[nei]--;
            }
        }

        void addP(const int u){
            for (int i = 0; i < subg.V[u].degree; i++)
            {
                const int nei = subg.V[u].Neighbors[i];
                neiInP[nei]++;
            }
        }
        void subP(const int u){
            for (int i = 0; i < subg.V[u].degree; i++)
            {
                const int nei = subg.V[u].Neighbors[i];
                neiInP[nei]--;
            }
        }

        bool upperbound(const int u){
            return legacyUpperbound(u);
        }

        bool upperboundK(){
            return legacyUpperboundK();
        }

        kPlexEnumor* cand1ToPlex(const int v)
        {
            summaryIncrementalLastCand1ToPlex(v);
            plex->push(v);

            cand1->remove(v);
            addP(v);
            return this;
        }

        kPlexEnumor* plexToCand1()
        {
            assert(plex->sz > 0);
            const int u = plex->top();
            summaryIncrementalLastPlexToCand1(u);
            cand1->add(u);
            plex->pop();

            subP(u);
            return this;
        }

        int cand2BackToPlex()
        {
            const int v=cand2->pop_back();
            summaryIncrementalLastAddP(v);
            plex->push(v);

            addP(v);
            addG(v);
            return v;
        }

        kPlexEnumor* plexToCand2()
        {
            assert(plex->sz > 0);
            const int u = plex->top();
            summaryIncrementalLastSubP(u);
            cand2->add(u);
            plex->pop();

            subP(u);
            subG(u);
            return this;
        }

        void addCurrentExcluded(const int v)
        {
            excl->add(v);
        }

        void removeCurrentExcluded(const int v)
        {
            excl->remove(v);
        }
        kPlexEnumor* cand1ToExcl(const int v)
        {
            summaryIncrementalLastSubCand1(v);
            cand1->remove(v);
            addCurrentExcluded(v);
            subG(v);
            return this;
        }

        kPlexEnumor* exclToCand1(const int v)
        {
            removeCurrentExcluded(v);
            summaryIncrementalLastAddCand1(v);
            cand1->add(v);
            addG(v);
            return this;
        }

        int cand2BackToExcl()
        {
            const int u=cand2->pop_back();
            addCurrentExcluded(u);
            return u;
        }

        kPlexEnumor* exclToCand2(const int v)
        {
            removeCurrentExcluded(v);
            cand2->add(v);
            return this;
        }

        kPlexEnumor* updateExcl(int& recExcl,const int v2add){
            recExcl=excl->sz;
            for (int i = 0; i < excl->sz;)
            {
                const int ele = excl->members[i];
                if((subg.proper&&UNLINK2MORE>commonMtx[getIdx(ele,v2add)])||!canFormPlex(ele,1)){
                    removeCurrentExcluded(ele);
                    exclStack->push(ele);
                }
                else ++i;
            }
            recExcl-=excl->sz;
            return this;
        }

        kPlexEnumor* updateExclK(int& recExcl,const int v2add){
            recExcl=excl->sz;
            for (int i = 0; i < excl->sz;)
            {
                int ele = excl->members[i];
                if(subg.proper&&UNLINK2MORE>commonMtx[getIdx(ele,v2add)]){
                    removeCurrentExcluded(ele);
                    exclStack->push(ele);
                }
                else ++i;
            }
            recExcl-=excl->sz;
            return this;
        }

        kPlexEnumor* updateCand1(int& recCand1,const int v2add){
            recCand1=cand1->sz;
            for (int i = 0; i < cand1->sz;)
            {
                const int ele = cand1->members[i];
                if((subg.proper&&UNLINK2EQUAL>commonMtx[getIdx(ele,v2add)])||!canFormPlex(ele,0)){
                    summaryIncrementalLastSubCand1(ele);
                    cand1->remove(ele);
                    subG(ele);
                }
                else ++i;
            }
            recCand1-=cand1->sz;
            return this;
        }

        kPlexEnumor* updateCand1Fake(int& recCand1,const  int v2add){
            recCand1=cand1->sz;
            for (int i = 0; i < cand1->sz;)
            {
                int ele = cand1->members[i];
                if((subg.proper&&UNLINK2EQUAL>commonMtx[getIdx(v2add,ele)])||!canFormPlex(ele,0)){
                    summaryIncrementalLastSubCand1(ele);
                    cand1->fakeRemove(ele);
                    subG(ele);
                }
                else ++i;
            }
            recCand1-=cand1->sz;
            return this;
        }

        kPlexEnumor* updateCand1KFake(int& recCand1,const  int v2add){
            recCand1=cand1->sz;
            for (int i = 0; i < cand1->sz;)
            {
                int ele = cand1->members[i];
                if(subg.proper&&UNLINK2EQUAL>commonMtx[getIdx(v2add,ele)]){
                    summaryIncrementalLastSubCand1(ele);
                    cand1->fakeRemove(ele);
                    subG(ele);
                }
                else ++i;
            }
            recCand1-=cand1->sz;
            return this;
        }

        kPlexEnumor* updateCand2Fake(int& recCand2,const int v2add){
            recCand2=cand2->sz;
            for (int i = 0; i < cand2->sz;)
            {
                int ele = cand2->members[i];
                if(subg.proper&&UNLINK2EQUAL>commonMtx[getIdx(v2add,ele)]){
                    cand2->fakeRemove(ele);
                }
                else ++i;
            }
            recCand2-=cand2->sz;
            return this;
        }

        bool canFormPlex(const int u,const int extra)
        {
            if (neiInP[u] + k < plex->sz + 1 ||
                neiInG[u] + k < max(lb,plex->sz)+extra) {
                return false;
            }

            for (int i = 0; i < plex->sz; i++)
            {
                const int v = plex->members[i];
                assert(v != u);
                if (neiInP[v] + k == plex->sz && !isAdjMtx(v, u))
                {
                    return false;
                }
            }
            return true;
        }

        bool kSearch(
            const int res){
            int recExcl=0,recExclTmp;
            int recCand1[K_LIMIT],recCand2[K_LIMIT];
            if(cand2->sz==0){
                const int target = lb;
                if(plex->sz+cand1->sz<target){
                    return false;
                }

#if SINGLE_THETA_SUMMARY_ENTRY_DEDUP
                bool single_theta_summary_prechecked = false;
                if(plex->sz>1){
                    if(!upperboundK()){
                        return false;
                    }
                    single_theta_summary_prechecked =
                        canReuseSingleThetaSummaryMissAtListBranch();
                }
                const bool delegated = listBranch(
                        KPLEX_LIST_BRANCH_PASS(single_theta_summary_prechecked));
                return delegated;
#else
                if(plex->sz>1&&!upperboundK()){
                    return false;
                }
                const bool delegated = listBranch();
                return delegated;
#endif
            }

            bool produced = false;

            int v2delete=cand2BackToExcl();
            produced = kSearch(
                res) || produced;
            exclToCand2(v2delete);
            int br=1;
            for (; br<res; br++)
            {
                const int v2add=cand2BackToPlex();
                updateCand1KFake(recCand1[br],v2add);
                updateCand2Fake(recCand2[br],v2add);
                updateExclK(recExclTmp,v2add);
                recExcl+=recExclTmp;
                if(cand2->sz){
                    v2delete = cand2BackToExcl();
                    produced = kSearch(
                        res-br) || produced;
                    exclToCand2(v2delete);
                }
                else{
                    produced = kSearch(
                        res-br) || produced;
                    break;
                }
            }
            if(br==res){
                recCand2[br]=0;
                const int v2add=cand2BackToPlex();
                updateCand1Fake(recCand1[br],v2add);
                VtxSet* tmp=excl;
                excl=exclBK;
                const int target = lb;
                if(plex->sz+cand1->sz>=target){

#if SINGLE_THETA_SUMMARY_ENTRY_DEDUP
                    bool single_theta_summary_prechecked = false;
                    const bool ran_upperbound = plex->sz > 1;
                    if(!ran_upperbound || upperboundK()){
                        if(ran_upperbound){
                            single_theta_summary_prechecked =
                                canReuseSingleThetaSummaryMissAtListBranch();
                        }
                        produced = listBranch(
                            KPLEX_LIST_BRANCH_PASS(single_theta_summary_prechecked)) || produced;
                    }
#else
                    if(plex->sz<=1 || upperboundK()){
                        produced = listBranch() || produced;
                    }
#endif
                }
                excl=tmp;
            }
            for (int i = br; i >=1 ; i--)
            {
                recoverCand1FakeAddWithSummary(recCand1[i]);
                cand2->fakeRecover(recCand2[i]);
                plexToCand2();
            }
            for(int i=0;i<recExcl;++i){
                addCurrentExcluded(exclStack->top());
                exclStack->pop();
            }
            return produced;
        }

        bool checkAsMaxPlex()
        {
            memcpy(plex->members + plex->sz, cand1->members, cand1->sz * sizeof(int));
            plex->sz += cand1->sz;
            int *tmp = neiInP;
            neiInP = neiInG;

            bool flag = true;
            for (int i = 0; i < excl->sz;++i)
            {
                if (canFormPlex(excl->members[i],1))
                {
                    flag = false;
                    break;
                }
            }
            bool produced = false;
            const bool maximal = flag &&
                plexMaxChecker->isMaximal(plex->members, plex->sz, neiInP);
            if (maximal)
            {
                produced = emitor->emitPlex(plex);

            }
            plex->sz -= cand1->sz;
            neiInP = tmp;
            return produced;
        }

        bool branchInCand(
            const int pivot)
        {

            bool exclude_first = false;
            if (summary_novelty_first_branch_enabled &&
                emitor->incrementalWindowReady()) {
                const int active_representatives =
                    emitor->incrementalWindowCount();
                if (active_representatives > 0) {
                    const int membership =
                        emitor->localActiveRepresentativeMembershipCount(pivot);
                    exclude_first = 2 * membership >= active_representatives;
                }
            }
            if (exclude_first) {
                bool produced = cand1ToExcl(pivot)->listBranch();
                exclToCand1(pivot);

                int recCand1 = 0;
                int recExcl = 0;
                cand1ToPlex(pivot)->updateCand1Fake(recCand1, pivot);
                const int target = lb;
                if (plex->sz + cand1->sz >= target) {

                        if (upperbound(pivot)) {
                            produced = updateExcl(recExcl, pivot)->listBranch(
                                KPLEX_LIST_BRANCH_PASS(canReuseSingleThetaSummaryMissAtListBranch())) || produced;
                        }

                }
                recoverCand1FakeAddWithSummary(recCand1);
                plexToCand1();
                while (recExcl) {
                    addCurrentExcluded(exclStack->top());
                    exclStack->pop();
                    --recExcl;
                }
                return produced;
            }

            int recCand1=0,recExcl=0;
            bool produced = false;
            cand1ToPlex(pivot)->updateCand1Fake(recCand1,pivot);
            const int target = lb;
            if(plex->sz+cand1->sz>=target){

                    if(upperbound(pivot)){
                        produced = updateExcl(recExcl,pivot)->listBranch(
                            KPLEX_LIST_BRANCH_PASS(canReuseSingleThetaSummaryMissAtListBranch())) || produced;
                    }

            }

            recoverCand1FakeAddWithSummary(recCand1);
            plexToCand1();
            while(recExcl){
                addCurrentExcluded(exclStack->top());
                exclStack->pop();
                recExcl--;
            }

            produced = cand1ToExcl(pivot)->listBranch() || produced;
            exclToCand1(pivot);
            return produced;
        }
        bool excludedVertexPassesAlwaysAddableEnvelope(
            const int excluded, const int union_size) const
        {
            for (int j = 0; j < plex->sz; ++j) {
                const int v = plex->members[j];
                if (!isAdjMtx(excluded, v) &&
                    union_size - neiInG[v] > k - 1) {
                    return false;
                }
            }
            for (int j = 0; j < cand1->sz; ++j) {
                const int v = cand1->members[j];
                if (!isAdjMtx(excluded, v) &&
                    union_size - neiInG[v] > k - 1) {
                    return false;
                }
            }
            return true;
        }

        bool alwaysAddableExcludedVertexPrunes() const
        {
            if (maximality_always_addable_excl_mode == 0 || excl->sz == 0) {
                return false;
            }
            const int union_size = plex->sz + cand1->sz;
            ++maximality_always_addable_excl_attempt_count;
            for (int i = 0; i < excl->sz; ++i) {
                ++maximality_always_addable_excl_scan_count;
                const int excluded = excl->members[i];
                if (union_size - neiInG[excluded] + 1 > k) continue;
                if (!excludedVertexPassesAlwaysAddableEnvelope(
                        excluded, union_size)) {
                    continue;
                }
                ++maximality_always_addable_excl_certificate_count;
                ++maximality_always_addable_excl_pruned_count;
                return true;
            }
            return false;
        }
        bool listBranch(
            KPLEX_LIST_BRANCH_ARG)
        {
#if SUMMARY_TREE_PROFILE
            ++summary_tree_profile_visited_nodes;
#endif
            bool produced = false;
            const auto baseline_coverage_prunes = [&]() {
                if (!baseline_enabled) return false;
#if SINGLE_THETA_SUMMARY_ENTRY_DEDUP
                if (single_theta_summary_prechecked) return false;
#endif
                return summaryPrunesWithStaticDegreeBound();
            };
            const int target = lb;
            if(plex->sz+cand1->sz<target){
                return produced;
            }

#if SINGLE_THETA_SUMMARY_ENTRY_DEDUP
            if(single_theta_summary_prechecked){
                ++summary_redundant_entry_skip_count;
            }
            else
#endif
            {
                if(!baseline_enabled && summaryPrunesWithStaticDegreeBound()){
                    return produced;
                }
            }
            if (alwaysAddableExcludedVertexPrunes()) {
                return produced;
            }
            if(cand1->sz == 0){
                if (plex->sz >= lb &&
                    excl->sz == 0 &&
                    plexMaxChecker->isMaximal(plex->members, plex->sz, neiInP))
                {
                    bool emitted = false;
                    emitted = emitor->emitPlex(plex);

                    produced = emitted || produced;
                }
                return produced;
            }
            int minnei_Plex=INT_MAX;
            int pivot;
            int minnei_Cand = INT_MAX;
            auto maxswap_Plex = [&](int u) {
                if (neiInG[u] < minnei_Plex)
                {
                    minnei_Plex = neiInG[u];
                    pivot = u;
                }
            };
            {
                plex->for_each(maxswap_Plex);
            }
            int pivot_Plex = pivot;
            if(minnei_Plex + k < max(target,plex->sz)) {
                return produced;
            }
            int mintt = INT_MAX;
            if(minnei_Plex+k < plex->sz + cand1->sz){
                minnei_Cand = INT_MAX;
                bool foundCandPivot = false;
                auto restart = [&](int u){
                    if(!isAdjMtx(u,pivot_Plex)){
                        if(neiInG[u]<minnei_Cand){
                            minnei_Cand = neiInG[u];
                            pivot = u;
                        }
                        else if(neiInG[u]==minnei_Cand&&neiInP[u]<neiInP[pivot]){
                            pivot = u;
                        }
                        foundCandPivot = true;
                    }
                };
                {
                    cand1->for_each(restart);
                }
                if (!foundCandPivot) {
                    return produced;
                }
                if (baseline_coverage_prunes()) return produced;
                const bool child_produced = branchInCand(
                    pivot) || produced;
                return child_produced;
            }
            int minnei = minnei_Plex;
            auto maxswap_Cand = [&](int u){
                if(neiInG[u]<minnei){
                    minnei = neiInG[u];
                    pivot = u;
                }
                else if(neiInG[u]==minnei&&neiInP[u]<neiInP[pivot]){
                    pivot = u;
                }
            };
            {
                cand1->for_each(maxswap_Cand);
            }
            if (minnei >= plex->sz + cand1->sz - k)
            {
                const bool maximal_produced = checkAsMaxPlex() || produced;
                return maximal_produced;
            }
            if (baseline_coverage_prunes()) return produced;
            const bool child_produced = branchInCand(
                pivot) || produced;
            return child_produced;
        }
    };
}
