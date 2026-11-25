#ifndef ENUMERATION_Y_BOUND_H
#define ENUMERATION_Y_BOUND_H

#include <vector>

namespace summary_y_bound {

template <class InitialDeficit, class IsOutside, class IsAdjacent>
int enumerationCapacity(const int k, const int prefix_size,
                        const int candidate_size, InitialDeficit deficit,
                        IsOutside outside, IsAdjacent adjacent,
                        std::vector<int> &charged_deficit)
{
    charged_deficit.resize(prefix_size);
    for (int p = 0; p < prefix_size; ++p) charged_deficit[p] = deficit(p);
    int capacity = 0;
    for (int i = 0; i < candidate_size; ++i) {
        if (!outside(i)) continue;
        int max_deficit = -1;
        int witness = -1;
        for (int p = 0; p < prefix_size; ++p) {
            if (!adjacent(i, p) && charged_deficit[p] > max_deficit) {
                max_deficit = charged_deficit[p];
                witness = p;
            }
        }
        if (witness < 0) {
            ++capacity;
        } else if (max_deficit < k) {
            ++capacity;
            ++charged_deficit[witness];
        }
    }
    return capacity;
}

}
#endif
