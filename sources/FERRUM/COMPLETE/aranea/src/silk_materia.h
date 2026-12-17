#pragma once
/*
 * silk_materia.h -- Hierarchical tensegrity silk material model.
 *
 * Reference: Schniepp et al. (2026 digital-twin frontier). Spider silk is
 * not a solid cylinder; it is composed of ~10 nm-diameter nanofibrils
 * providing extreme toughness. Prestress is the controlling parameter of
 * mechanical properties; its release via humidity/wetting permanently
 * alters web behaviour. The crystalline beta-sheet domains deform in sync
 * with the surrounding matrix (the "uniform strain" model).
 *
 * Notes-to-code alias: the external vocabulary uses names like
 * "dragline_silk" / "viscid_silk" classes. We represent the two canonical
 * silk kinds as a single POD struct with a Kind enum, file-static default
 * constants for each, and an index stored on each Thread. This keeps
 * sizeof(Thread) growth to +1 byte and avoids heap allocation.
 *
 * ARMISTICE Protocol // RETICULUM // THE WEB
 */

#include <cstdint>

namespace aranea {

struct SilkMateria {
    enum class Kind : uint8_t {
        DRAGLINE = 0,   /* radial + frame threads: stiff axial fibroin */
        VISCID   = 1,   /* capture spiral: glycoprotein-coated flagelliform */
    };

    Kind  kind                = Kind::DRAGLINE;
    float prestress           = 1.0f;  /* axial tension, 0..1  (Schniepp)   */
    float humidityRelaxation  = 0.0f;  /* prestress permanently reduced     */
                                       /* by this fraction after wetting    */
    float betaSheetCoupling   = 0.9f;  /* uniform-strain coefficient 0..1.  */
                                       /* 1.0 = beta-sheets deform in sync  */
                                       /* with matrix (Schniepp's ideal)    */
};

/* Effective prestress after humidity relaxation: prestress * (1 - humidityRelaxation).
   Clamped to [0, 1]. */
inline float effectivePrestress(const SilkMateria &m) {
    const float p = m.prestress * (1.0f - m.humidityRelaxation);
    return (p < 0.0f) ? 0.0f : (p > 1.0f ? 1.0f : p);
}

/* ------------------------------------------------------------------
 * Canonical defaults. Indexed by MateriaIdx (DRAGLINE=0, VISCID=1).
 * Values roughly match published ranges for Araneus diadematus at
 * normal humidity (RH ~ 55%). Tune per-family in future stages.
 * ------------------------------------------------------------------ */
constexpr SilkMateria SILK_DRAGLINE_DEFAULT {
    SilkMateria::Kind::DRAGLINE,
    /* prestress           */ 0.85f,
    /* humidityRelaxation  */ 0.00f,
    /* betaSheetCoupling   */ 0.92f,
};

constexpr SilkMateria SILK_VISCID_DEFAULT {
    SilkMateria::Kind::VISCID,
    /* prestress           */ 0.55f,   /* capture spiral is softer, more elastic */
    /* humidityRelaxation  */ 0.00f,
    /* betaSheetCoupling   */ 0.88f,
};

/* Thread-width modulation from prestress: higher prestress reads visually
   as a thinner, tauter strand in the current silk-render aesthetic. Returns
   a multiplier to apply to the existing stroke width.
   Range: prestress 1.0 -> 0.85x; prestress 0.0 -> 1.25x. */
inline float widthModifier(const SilkMateria &m) {
    const float p = effectivePrestress(m);
    return 1.25f - 0.40f * p;
}

} /* namespace aranea */
