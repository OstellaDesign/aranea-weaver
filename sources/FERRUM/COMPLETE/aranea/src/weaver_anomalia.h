#pragma once
/*
 * weaver_anomalia.h — Stochastic behavioural anomaly for capture-spiral construction.
 *
 * Reference: Pasquet et al. (2013), Toscani et al. (2012).
 * Real Araneae exhibit a ~3.6% per-spiral-unit anomaly rate caused primarily by
 * leg-positioning errors during stigmergic building. This module upgrades the
 * prior single-case SKIP behaviour in WebBuilder into a three-branch
 * classifier matching the two geometric anomaly types reported in the
 * literature, preserving determinism via WebBuilder::hashNoise().
 *
 * Notes-to-code alias: the external research vocabulary uses names like
 * "AnomalyApplicator" / "PropagationEngine" / "VibrationSolver" — this codebase
 * uses Latin stems (weaver_anomalia, weaver_propagatio, weaver_resiliens,
 * weaver_vibratio) per the Appellatio naming canon. Functional mapping:
 *     AnomalyApplicator  -> AnomaliaApplicator
 *     PropagationEngine  -> PropagatioEngine
 *     VibrationSolver    -> VibratioSolver
 *     ResiliensSolver    -> ResiliensSolver
 *
 * Applied AFTER the baseline Archimedean/logarithmic radial calculation and
 * AxisQuotient (envelope) scaling — local jitter, not global deformation.
 */

#include <cmath>

namespace aranea {

enum class AnomalyKind {
    NONE,
    NON_PARALLEL,     /* NP: perturb attachment along radial thread direction   */
    TWO_STUCK,        /* T2: snap attachment to the previous attachment's radial */
};

/*
 * Roll the anomaly dice. Preserves the prior probability shape: the original
 * code used `hashNoise(idx) > (1 - rate*2)` on a uniform [-1,+1] source, giving
 * P(anomaly) = rate. We keep that roll, then use a SECOND, decorrelated
 * hashNoise draw to choose between NP and T2 with equal weight.
 *
 *   rollSample     : primary hashNoise sample (in [-1, +1])
 *   typeSample     : secondary hashNoise sample (in [-1, +1], decorrelated index)
 *   anomalyRate    : per-step anomaly probability (canonical 0.036 baseline;
 *                    the caller may scale by family — e.g. cribellate at 0.5x).
 *   aged           : if true, apply aging multiplier (caller decides bounds).
 *   stepGuard      : canonical code gated this on `step > 5` to avoid early
 *                    attachments; caller should still apply that guard.
 */
inline AnomalyKind rollAnomalyKind(float rollSample, float typeSample, float anomalyRate) {
    /* Preserve prior scaling: the legacy boolean used rate * 2.0f as threshold
       offset, i.e. P(anomaly) == rate. Maintain that. */
    const float threshold = 1.0f - anomalyRate * 2.0f;
    if (rollSample <= threshold) return AnomalyKind::NONE;
    return (typeSample >= 0.0f) ? AnomalyKind::NON_PARALLEL : AnomalyKind::TWO_STUCK;
}

/*
 * Non-parallel perturbation: nudge rFinal radially (toward hub or rim) by a
 * small fraction of baseStep*rBase, so the resulting spiral segment is
 * geometrically out of parallel with the preceding unit in that sector.
 *
 * Returns the perturbed rFinal. `dirSample` should be a decorrelated
 * hashNoise value in [-1, +1] determining inward vs outward nudge.
 *
 * Magnitude follows the legacy "subtle defect" aesthetic of the existing
 * envelope jitter terms (~0.006 * rBase in web_builder.cpp:915); we apply
 * up to ~0.04 * rBase, large enough to be visible but small enough to stay
 * inside the current bundle's visual envelope.
 */
inline float applyNonParallel(float rFinal, float rBase, float dirSample) {
    const float magnitude = 0.04f * rBase;
    return rFinal + dirSample * magnitude;
}

/*
 * Two-stuck collapse: force the current attachment to coincide (radially)
 * with the previous attachment, producing the "two adjacent spiral units
 * fused to the same radial" signature observed in field specimens.
 *
 * We return an angleOverride — the caller should use this as the angle for
 * the current attachment, which collapses the spacing between this and the
 * prior unit. The caller remains responsible for drawing the (x1,y1) point
 * and the segment to the prior (x2,y2); this function merely supplies the
 * angle to use.
 *
 *   currentAngle   : the current m_captureAngle BEFORE advancement
 *   prevAngle      : the angle used for the prior attachment (nA in the
 *                    existing code = currentAngle - baseStep)
 *   collapseAmount : 0.0 leaves angle unchanged; 1.0 snaps to prev.
 *                    0.95 gives "nearly identical" which reads as T2 in
 *                    real webs without producing a degenerate zero-length
 *                    segment (numerical safety).
 */
inline float applyTwoStuck(float currentAngle, float prevAngle, float collapseAmount = 0.95f) {
    return currentAngle + (prevAngle - currentAngle) * collapseAmount;
}

} /* namespace aranea */
