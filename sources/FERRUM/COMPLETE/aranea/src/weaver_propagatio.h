#pragma once
/*
 * weaver_propagatio.h -- Quadratic aerodynamic drag + vibration band-pass.
 *
 * Reference: Limebeer & Graham (2026 frontier). Air resistance is the
 * primary energy dissipation mechanism for web survival. Drag force
 * scales with v^2, NOT linearly, and concentric capture fibers dominate
 * the damping effect over radial threads.
 *
 * Notes-to-code alias: the research vocabulary uses PropagationEngine /
 * VibrationSolver; this module uses Latin stems per the Appellatio canon:
 *     PropagationEngine -> PropagatioEngine
 *     VibrationSolver   -> Vibratio (bandpass namespace)
 *
 * Status: exposed public API. The web_builder's visual render pipeline
 * does not yet consume these values; later stages wire them into the
 * catenary-sag visual proxy and an optional wind-simulation tool. Exposing
 * the API now lets downstream tools call them without first needing to
 * refactor web_builder.cpp.
 *
 * ARMISTICE Protocol // RETICULUM // THE WEB
 */

#include "silk_materia.h"
#include "web_types.h"

#include <cmath>

namespace aranea {

class PropagatioEngine {
public:
    /* --------------------------------------------------------------
     * Quadratic drag force multiplier.
     *
     *   F_d = k_quad * v * |v|
     *
     * Returns the coefficient k_quad * |v|, so the caller can multiply
     * by v to get F_d (signed). Separates direction from magnitude.
     *
     * Dispatch rule (Limebeer 2026):
     *   - CAPTURE threads (viscid silk on concentric spiral): high drag
     *     due to glycoprotein droplets + cross-sectional profile
     *   - RADIAL / FRAME threads (dragline): lower drag
     *
     * The planner's requirement is "concentric capture fibers dominate".
     * We express this by setting captureK / radialK ~ 3:1.
     * -------------------------------------------------------------- */
    static float dampingCoefficient(float v, ThreadType type, const SilkMateria &m) {
        const float absV   = std::fabs(v);
        const float baseK  = isCaptureThread(type) ? 0.090f : 0.030f;
        /* Prestress modulates drag slightly: a more-prestressed strand
           oscillates less, so effective drag per unit velocity is higher. */
        const float prestressGain = 0.6f + 0.4f * effectivePrestress(m);
        return baseK * absV * prestressGain;
    }

    /* Compute an integrator-free approximation of sag amplitude under a
       nominal steady-state lateral wind velocity v_wind. Returns a scalar
       multiplier to apply to the thread's rest-state sag. Useful for the
       visual render pipeline to show wind-loaded versus still webs.

       Derivation: at steady state, sag increases with drag force, which
       scales as v^2 on capture silk. We model the multiplier as:
          1 + clampedQuadratic(v_wind)
       Clamped so the visual never exceeds 2x rest sag. */
    static float sagMultiplier(float vWind, ThreadType type, const SilkMateria &m) {
        const float coeff = dampingCoefficient(vWind, type, m);
        const float load  = coeff * std::fabs(vWind); /* proportional to v^2 */
        const float clamped = (load > 1.0f) ? 1.0f : load;
        return 1.0f + clamped;
    }

private:
    static bool isCaptureThread(ThreadType t) {
        /* Aranea's ThreadType enum lives in web_types.h. The capture
           spiral is its own type; all others (RADIAL, FRAME, AUX,
           STABILIMENTUM, etc.) treat as dragline-dominated. */
        return t == ThreadType::CAPTURE;
    }
};

/* ==================================================================
 * Biosensory vibration band-pass filter (Wave 2d).
 *
 * Reference: Frequency Decoupling frontier. Separates underdamped
 * "fast launch" responses (for slingshot hunting, e.g. Hyptiotes) from
 * steady-state wind vibrations.
 *
 * The module exposes gain curves indexed by frequency (Hz). A downstream
 * telemetry tool can multiply incoming vibration amplitudes by the gain
 * to classify a signal as "prey-event" (high fast-launch gain) vs
 * "wind-noise" (high steady-state gain).
 * ================================================================== */
namespace Vibratio {

struct Gain {
    float fastLaunchGain;   /* 0 ... 1, high for 20-200 Hz resonant band    */
    float steadyStateGain;  /* 0 ... 1, high for 1-10 Hz drift band         */
};

/* Band-pass evaluated at frequency f (Hz). Implemented as a paired
   simple transfer function approximation; sufficient for gating signal
   vs noise in the existing simulation loop without requiring a real
   IIR state variable. */
inline Gain bandpass(float fHz) {
    /* Fast-launch (high-Q): peak at 80 Hz, bandwidth ~80 Hz around it. */
    const float fcFast = 80.0f;
    const float bwFast = 80.0f;
    const float xF     = (fHz - fcFast) / bwFast;
    const float fast   = std::exp(-xF * xF);

    /* Steady-state (low-Q): peak at 3 Hz, bandwidth ~4 Hz. */
    const float fcSlow = 3.0f;
    const float bwSlow = 4.0f;
    const float xS     = (fHz - fcSlow) / bwSlow;
    const float slow   = std::exp(-xS * xS);

    return { fast, slow };
}

/* Classify an incoming vibration sample (frequency + amplitude) as
   likely prey event (returns true) or ambient noise (false).
   Threshold tuned so only signals with significant fast-launch gain
   AND amplitude above a detection floor register. */
inline bool isPreyEvent(float fHz, float amplitude, float detectionFloor = 0.02f) {
    if (amplitude < detectionFloor) return false;
    const Gain g = bandpass(fHz);
    return g.fastLaunchGain > g.steadyStateGain * 1.5f;
}

} /* namespace Vibratio */

} /* namespace aranea */
