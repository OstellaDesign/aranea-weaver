#pragma once
/*
 * weaver_resiliens.h -- Dynamic stress-recovery on minor web damage.
 *
 * Reference: Zaera et al. (2026 digital-twin frontier). Minor damage
 * (up to 25% of threads removed) does not alter basic web characteristics
 * due to self-adjustment of tension: surrounding radial and spiral threads
 * redistribute their prestress to maintain structural integrity.
 *
 * This mirrors the self-correcting primordium mechanism Snow & Snow (1952)
 * observed in Lupinus -- a remarkable cross-kingdom convergence of
 * redundancy strategies between orb-weaver silk webs and angiosperm
 * meristem patterning.
 *
 * ARMISTICE Protocol // RETICULUM // THE WEB
 */

#include "silk_materia.h"
#include "web_types.h"

#include <cmath>
#include <vector>

namespace aranea {

class ResiliensSolver {
public:
    /* Threshold above which self-adjustment is no longer sufficient.
       Canonical value from Zaera 2026: 0.25 (25%). */
    static constexpr float kDamageCeiling = 0.25f;

    /* Outcome of a self-adjustment pass. */
    struct Result {
        bool  adjusted;        /* true if damage fraction <= ceiling      */
        int   damagedCount;    /* threads flagged damaged                  */
        int   compensatedCount;/* neighbouring threads whose prestress     */
                               /* was re-increased to compensate           */
        float damageFraction;  /* damagedCount / totalCount                */
    };

    /* Apply self-adjustment to a damaged web.
     *
     *   threads          : full Thread array (indexed by index-in-vector)
     *   threadMateria    : parallel array of SilkMateria per thread
     *                      (indexed identically to threads)
     *   damagedIndices   : indices of threads considered "snapped" or
     *                      removed. Must be sorted; duplicates ignored.
     *
     * Returns a Result describing the outcome. On success:
     *   - each damaged thread's effective prestress is redistributed
     *     proportionally to its k=4 nearest neighbours (by midpoint).
     *   - the damaged thread itself has its materia prestress zeroed
     *     (caller may visually hide or fade these threads).
     *
     * If damageFraction > kDamageCeiling, no redistribution is performed
     * (returns adjusted=false); caller should render the web as damaged
     * rather than self-healed.
     *
     * O(N * k) worst case.
     */
    static Result applyDamage(const std::vector<Thread> &threads,
                              std::vector<SilkMateria> &threadMateria,
                              const std::vector<int> &damagedIndices)
    {
        Result out{};
        out.damagedCount  = static_cast<int>(damagedIndices.size());
        out.damageFraction = threads.empty()
            ? 1.0f
            : static_cast<float>(damagedIndices.size())
              / static_cast<float>(threads.size());

        if (out.damageFraction > kDamageCeiling) {
            out.adjusted = false;
            return out;
        }
        out.adjusted = true;

        constexpr int kNeighbours = 4;

        for (int idx : damagedIndices) {
            if (idx < 0 || idx >= static_cast<int>(threads.size())) continue;
            if (idx >= static_cast<int>(threadMateria.size()))      continue;

            /* Find k nearest neighbours by segment midpoint distance. */
            const Thread &d = threads[idx];
            const float dmx = (d.x1 + d.x2) * 0.5f;
            const float dmy = (d.y1 + d.y2) * 0.5f;

            /* Simple k-NN: for small k, a bounded-insert approach avoids
               allocating per-call. */
            int   neigh[kNeighbours];
            float neighDist[kNeighbours];
            for (int k = 0; k < kNeighbours; ++k) {
                neigh[k] = -1;
                neighDist[k] = 1e18f;
            }
            for (int j = 0; j < static_cast<int>(threads.size()); ++j) {
                if (j == idx) continue;
                /* skip other damaged threads */
                bool skip = false;
                for (int di : damagedIndices) if (di == j) { skip = true; break; }
                if (skip) continue;

                const Thread &t = threads[j];
                const float mx = (t.x1 + t.x2) * 0.5f;
                const float my = (t.y1 + t.y2) * 0.5f;
                const float ddx = mx - dmx;
                const float ddy = my - dmy;
                const float dist2 = ddx * ddx + ddy * ddy;

                /* Insertion sort into the kNeighbours slots. */
                for (int k = 0; k < kNeighbours; ++k) {
                    if (dist2 < neighDist[k]) {
                        for (int s = kNeighbours - 1; s > k; --s) {
                            neighDist[s] = neighDist[s - 1];
                            neigh[s]     = neigh[s - 1];
                        }
                        neighDist[k] = dist2;
                        neigh[k]     = j;
                        break;
                    }
                }
            }

            /* Conservation: redistribute the damaged thread's prestress
               equally across found neighbours. */
            int found = 0;
            for (int k = 0; k < kNeighbours; ++k) if (neigh[k] >= 0) ++found;
            if (found > 0) {
                const float donation = effectivePrestress(threadMateria[idx])
                                     / static_cast<float>(found);
                for (int k = 0; k < kNeighbours; ++k) {
                    if (neigh[k] < 0) continue;
                    SilkMateria &m = threadMateria[neigh[k]];
                    m.prestress = std::min(1.0f, m.prestress + donation);
                    ++out.compensatedCount;
                }
            }
            /* Zero the damaged thread's prestress -- caller may fade/hide. */
            threadMateria[idx].prestress = 0.0f;
        }
        return out;
    }
};

} /* namespace aranea */
