/*
 * WEB TYPES -- Exhaustive spider web architecture taxonomy
 * 30 families across 8 clades, each linked to Cosmopoiesis coordinates.
 *
 * Classification axes (Blackledge et al. 2009, Zschokke 1995):
 *   1. Graph topology:  star / spoke+ring / random planar / random 3D / degenerate
 *   2. Symmetry:        Cn / bilateral / cylindrical / asymmetric / none
 *   3. Capture type:    archimedean / logarithmic / cribellate / gumfoot / none
 *   4. Dimensionality:  1D / 2D / 2.5D / 3D
 *   5. Dynamic mode:    passive / spring-loaded / active-mobile
 *
 * ARMISTICE Protocol // RETICULUM // THE WEB
 * AUTHOR: Star Seeker
 */

#pragma once

#include <cstdint>
#include <cmath>
#include <vector>
#include "silk_materia.h"

/* ================================================================ */
/* THREAD TYPES                                                     */
/* ================================================================ */

enum class ThreadType : uint8_t {
    FRAME,          /* Anchor/bridge threads */
    RADIAL,         /* Hub-to-periphery structural */
    AUX_SPIRAL,     /* Temporary dry scaffold */
    CAPTURE,        /* Sticky spiral (main web) */
    HUB,            /* Hub reinforcement */
    SIGNAL,         /* Hunting/signal thread */
    TRIP,           /* Vertical drop / tripline */
    DRAGLINE,       /* Safety line */
    STABILIMENTUM,  /* Decorative silk overlay */
    KNOCKDOWN,      /* Barrier threads above sheet */
    GUMFOOT,        /* Pendant sticky line (cobweb) */
    TUBE            /* Cylindrical retreat wall */
};

inline bool isViscidThread(ThreadType type) {
    return type == ThreadType::CAPTURE || type == ThreadType::GUMFOOT;
}

/* ================================================================ */
/* 30 WEB FAMILIES -- Full taxonomy                                 */
/* ================================================================ */

enum class WebFamily : uint8_t {
    /* Clade I: Orb derivatives (radial + spiral) */
    ORB_CLASSIC = 0,    /* Araneus diadematus -- the archetype */
    ORB_CRIBELLATE,     /* Uloborus -- hackled silk, no glue */
    ORB_HORIZONTAL,     /* Tetragnatha -- horizontal plane, open hub */
    ORB_GOLDEN,         /* Nephila/Trichonephila -- elongated, hub offset, barrier */
    ORB_MISSING_SECTOR, /* Zygiella -- one wedge removed, signal line */
    ORB_LADDER,         /* Scoloderus -- hyper-elongated vertical */
    ORB_DECORATED,      /* Argiope -- stabilimentum overlay */
    ORB_CONE,           /* Theridiosoma -- pulled into cone, spring-loaded */
    ORB_TRIANGLE,       /* Hyptiotes -- 3-4 radii, 60deg sector */
    ORB_NET_CAST,       /* Deinopis -- portable rectangle */
    ORB_BOLAS,          /* Mastophora -- single thread + globule */
    ORB_PSEUDO,         /* Fecenia (Psechridae) -- convergent orb */

    /* Clade II: Sheets (dense planar mesh) */
    SHEET_FLAT,         /* Linyphiidae -- flat mesh + knockdowns */
    SHEET_BOWL_DOILY,   /* Frontinella -- concave bowl over flat doily */
    SHEET_DOME,         /* Neriene -- convex dome + tangle */
    SHEET_TENT,         /* Cyrtophora -- modified orb collapsed to dome */

    /* Clade III: Tangles (3D random graph) */
    TANGLE_GUMFOOT,     /* Latrodectus -- scaffold + pendant sticky lines */
    TANGLE_SPACE,       /* Pholcus -- minimal loose 3D */
    TANGLE_SCAFFOLD,    /* Nesticidae -- cave cobweb */

    /* Clade IV: Funnels */
    FUNNEL_SHEET,       /* Agelenidae -- flat sheet + tube retreat */
    FUNNEL_CRIBELLATE,  /* Psechrus -- large cribellate sheet + funnel */

    /* Clade V: Tubes (cylindrical / burrow) */
    TUBE_PURSE,         /* Atypus -- sealed cylinder */
    TUBE_TRIPLINE,      /* Segestria -- tube + radial trip wires */
    TUBE_TRAPDOOR,      /* Ctenizidae -- hinged door + optional triplines */

    /* Clade VI: Lace / Mesh (cribellate sheet) */
    LACE_WALL,          /* Amaurobius -- irregular cribellate on wall */
    LACE_LEAF,          /* Dictyna -- small mesh on leaf surface */

    /* Clade VII: Social (multi-agent) */
    SOCIAL_COLONY,      /* Stegodyphus -- massive communal tangle */

    /* Clade VIII: Specialized */
    SPECIAL_WOOLLY,     /* Eresus -- cribellate ground sheet from burrow */
    SPECIAL_AQUATIC,    /* Wendilgarda -- anchored to water surface */
    SPECIAL_DRAGLINE,   /* Cursorial hunters -- safety line only */

    NUM_FAMILIES
};

static constexpr int NUM_WEB_FAMILIES = (int)WebFamily::NUM_FAMILIES;

/* ---- Family metadata ---- */
struct FamilyInfo {
    const char *name;       /* Display name */
    const char *taxon;      /* Spider family */
    const char *clade;      /* Clade grouping */
    const char *topology;   /* Graph description */
    const char *symmetry;   /* Symmetry type */
};

static const FamilyInfo FAMILY_INFO[] = {
    /* Clade I: Orb derivatives */
    {"CLASSIC ORB",       "Araneidae",        "ORB",     "spoke+ring",      "Cn rotational"  },
    {"CRIBELLATE ORB",    "Uloboridae",       "ORB",     "spoke+ring",      "Cn rotational"  },
    {"HORIZONTAL ORB",    "Tetragnathidae",   "ORB",     "spoke+ring",      "Cn rotational"  },
    {"GOLDEN ORB",        "Nephilinae",       "ORB",     "spoke+ring",      "bilateral"      },
    {"MISSING-SECTOR",    "Zygiella",         "ORB",     "spoke+ring-1",    "Cn minus sector"},
    {"LADDER",            "Scoloderus",       "ORB",     "spoke+ring",      "bilateral"      },
    {"DECORATED ORB",     "Argiope",          "ORB",     "spoke+ring+X",    "Cn + 4-fold"    },
    {"CONE / SLINGSHOT",  "Theridiosomatidae","ORB",     "spoke+ring+axial","Cn -> conical"  },
    {"TRIANGLE",          "Hyptiotes",        "ORB",     "3-spoke sector",  "none (wedge)"   },
    {"NET-CASTING",       "Deinopidae",       "ORB",     "rectangle mesh",  "bilateral rect" },
    {"BOLAS",             "Mastophora",       "ORB",     "single edge",     "none (1D)"      },
    {"PSEUDO-ORB",        "Psechridae",       "ORB",     "spoke+ring",      "Cn rotational"  },

    /* Clade II: Sheets */
    {"FLAT SHEET",        "Linyphiidae",      "SHEET",   "random planar",   "~radial"        },
    {"BOWL & DOILY",      "Frontinella",      "SHEET",   "nested surfaces", "~radial"        },
    {"DOME",              "Neriene",          "SHEET",   "curved surface",  "~radial"        },
    {"TENT / CYRTOPHORA", "Cyrtophora",       "SHEET",   "collapsed orb",   "~radial"        },

    /* Clade III: Tangles */
    {"GUMFOOT COBWEB",    "Theridiidae",      "TANGLE",  "random 3D",       "asymmetric"     },
    {"SPACE WEB",         "Pholcidae",        "TANGLE",  "sparse 3D",       "asymmetric"     },
    {"SCAFFOLD COBWEB",   "Nesticidae",       "TANGLE",  "random 3D",       "asymmetric"     },

    /* Clade IV: Funnels */
    {"SHEET & FUNNEL",    "Agelenidae",       "FUNNEL",  "plane + tube",    "bilateral"      },
    {"CRIBELLATE FUNNEL", "Psechrus",         "FUNNEL",  "plane + tube",    "bilateral"      },

    /* Clade V: Tubes */
    {"PURSE WEB",         "Atypidae",         "TUBE",    "closed cylinder", "cylindrical"    },
    {"TUBE + TRIPLINES",  "Segestria",        "TUBE",    "star graph",      "radial"         },
    {"TRAPDOOR",          "Ctenizidae",       "TUBE",    "disk + star",     "radial"         },

    /* Clade VI: Lace */
    {"LACE WEB",          "Amaurobius",       "LACE",    "random planar",   "asymmetric"     },
    {"LEAF MESH",         "Dictyna",          "LACE",    "small mesh",      "asymmetric"     },

    /* Clade VII: Social */
    {"COLONY WEB",        "Stegodyphus",      "SOCIAL",  "multi-agent 3D",  "asymmetric"     },

    /* Clade VIII: Specialized */
    {"WOOLLY SHEET",      "Eresus",           "SPECIAL", "cribellate plane","~radial"        },
    {"AQUATIC WEB",       "Wendilgarda",      "SPECIAL", "surface-anchored","~radial"        },
    {"DRAGLINE ONLY",     "Gnaphosidae",      "SPECIAL", "null graph",      "none"           },
};

/* ================================================================ */
/* CONSTRUCTION PHASES                                              */
/* ================================================================ */

enum class BuildPhase : uint8_t {
    IDLE,
    FRAME,
    RADIALS,
    AUX_SPIRAL,
    CAPTURE_SPIRAL,
    FINISHING,
    COMPLETE
};

/* ================================================================ */
/* BASE ALGORITHM TYPES                                             */
/* ================================================================ */

/* Each family maps to one of 5 base construction algorithms,
   parameterized by the WebRecipe struct below. */
enum class BaseAlgorithm : uint8_t {
    ORB,        /* Radial + spiral construction */
    SHEET,      /* Dense random mesh */
    TANGLE,     /* Random 3D graph connections */
    FUNNEL,     /* Dense sheet + tube retreat */
    TUBE,       /* Cylindrical + optional triplines */
};

/* ================================================================ */
/* WEB RECIPE -- Parametric construction descriptor                 */
/* ================================================================ */

/* Every family produces a recipe from the Hash Diviner coordinates.
   The recipe feeds the base algorithm to produce unique webs. */
struct WebRecipe {
    BaseAlgorithm algorithm = BaseAlgorithm::ORB;

    /* --- Envelope geometry --- */
    float envelopeAspect = 1.0f;    /* 1.0 = circle, >1 = tall, <1 = wide */
    float sectorAngle = 6.2832f;    /* Full circle = 2*PI, triangle = PI/3 */
    float sectorOffset = 0.0f;      /* Angular offset of sector */
    float hubOffsetX = 0.0f;        /* Hub displacement from center */
    float hubOffsetY = 0.0f;
    bool  conePull = false;         /* Pull center out-of-plane (slingshot) */
    float conePullStrength = 0.0f;

    /* --- Radial parameters --- */
    int   numRadials = 28;
    float radialJitter = 0.06f;     /* Angular noise on radials */
    bool  subsidiaryRadii = false;  /* Nephila-style extra radii */
    int   subsidiaryCount = 0;

    /* --- Spiral parameters --- */
    int   numRings = 24;
    float sagFactor = 0.04f;
    float spiralRate = 0.5f;
    bool  cribellate = false;       /* Hackled silk instead of viscid */
    float anomalyRate = 0.036f;     /* Construction error rate */
    float freeZoneRadius = 0.12f;

    /* --- Missing sector (Zygiella) --- */
    bool  missingSector = false;
    float missingSectorAngle = 0.0f;
    float missingSectorWidth = 0.5f; /* Radians */
    bool  signalThread = false;

    /* --- Stabilimentum (Argiope) --- */
    bool  stabilimentum = false;
    int   stabilimentumType = 0;    /* 0=cruciate, 1=linear, 2=discoid */

    /* --- Ladder distortion (Scoloderus) --- */
    bool  ladderDistort = false;
    float ladderXCompress = 0.35f;  /* X-axis compression factor */
    float ladderXLimit = 0.22f;     /* X-axis clip boundary */

    /* --- Dome curvature (Neriene) --- */
    bool  domeBulge = false;        /* Inverted sag: threads bow outward */
    float domeBulgeStrength = 1.5f; /* Multiplier on sag factor for dome */

    /* --- Bolas pendulum (Mastophora) --- */
    bool  bolasPendulum = false;
    float bolasSwingRange = 0.5f;   /* Pendulum arc width (radians) */
    float bolasDroopStrength = 2.0f;/* Catenary droop multiplier */

    /* --- Purse tube (Atypidae) --- */
    bool  purseTube = false;
    float purseTubeAngle = 0.0f;    /* Tube orientation */
    int   purseLongThreads = 6;     /* Longitudinal threads along tube */
    int   purseRingDensity = 2;     /* Ring multiplier */

    /* --- Lace multi-layer (Amaurobiidae) --- */
    int   laceLayers = 1;           /* Number of overlapping spiral passes */
    float laceWoolFreq1 = 31.7f;    /* First wool noise frequency */
    float laceWoolFreq2 = 97.0f;    /* Second wool noise frequency */

    /* --- Sheet parameters --- */
    float sheetDensity = 1.0f;      /* Thread density multiplier */
    bool  knockdownThreads = true;  /* Barrier above sheet */
    float curvature = 0.0f;         /* 0=flat, >0=dome, <0=bowl */
    bool  doilyLayer = false;       /* Second flat layer below (bowl & doily) */

    /* --- Tangle parameters --- */
    int   numAnchors = 20;
    int   numJunctions = 15;
    float connectionDensity = 2.5f;
    bool  gumfootLines = false;     /* Pendant sticky drops */
    int   gumfootCount = 0;
    float tangledepth = 0.5f;       /* Z-depth for 3D tangles */

    /* --- Tube parameters --- */
    float tubeWidth = 0.15f;
    float tubeLength = 0.85f;
    int   numTriplines = 0;         /* Radial trip wires from tube */
    bool  trapdoor = false;
    bool  sealedTube = false;       /* Purse web: closed cylinder */

    /* --- Funnel parameters --- */
    float funnelWidth = 0.2f;
    float funnelDepth = 0.4f;
    float warpFreq = 15.0f;        /* Chaos frequency in sheet */

    /* --- Colors (from hash) --- */
    float c1r = 0.35f, c1g = 0.90f, c1b = 0.49f;
    float c2r = 0.49f, c2g = 0.35f, c2b = 0.90f;

    /* Envelope radius at given angle */
    float envelopeRadius(float theta) const {
        /* Only use sector if < 2*PI */
        if (sectorAngle < 6.28f) {
            float halfSec = sectorAngle * 0.5f;
            float rel = fmodf(theta - sectorOffset + 100.0f * 6.2832f, 6.2832f);
            if (rel > halfSec && rel < 6.2832f - halfSec) return 0.0f;
        }
        /* Elliptical envelope */
        float a = 1.0f;
        float b = a / envelopeAspect;
        float ct = cosf(theta), st = sinf(theta);
        float r = (a * b) / sqrtf(b * b * ct * ct + a * a * st * st);
        /* Cone pull: reduce radius toward center for visual depth */
        if (conePull) {
            r *= (1.0f - conePullStrength * 0.3f);
        }
        return r;
    }
};

/* ================================================================ */
/* THREAD / DEWDROP / SPIDER STRUCTS                                */
/* ================================================================ */

struct Thread {
    float x1, y1;
    float x2, y2;
    ThreadType type;
    float alpha;
    float width;
};

struct Dewdrop {
    float x, y;
    float size;
    float alpha;
};

struct SpiderAgent {
    float x = 0.0f;
    float y = 0.0f;
    float angle = 0.0f;
    bool visible = false;
};

/* ================================================================ */
/* WEB STATE                                                        */
/* ================================================================ */

struct WebState {
    WebRecipe recipe;
    WebFamily family = WebFamily::ORB_CLASSIC;
    std::vector<Thread> threads;
    std::vector<aranea::SilkMateria> threadMateria;
    std::vector<int> damagedIndices;
    std::vector<Dewdrop> dewdrops;
    SpiderAgent spider;
    BuildPhase phase = BuildPhase::IDLE;

    /* Phase-specific progress counters */
    int frameIndex = 0;
    int radialIndex = 0;
    int spiralStep = 0;
    int captureStep = 0;
    int finishStep = 0;

    /* Pre-computed radial angles */
    std::vector<float> radialAngles;

    void clear() {
        recipe = WebRecipe{};
        threads.clear();
        threadMateria.clear();
        damagedIndices.clear();
        dewdrops.clear();
        spider = SpiderAgent{};
        phase = BuildPhase::IDLE;
        frameIndex = radialIndex = spiralStep = captureStep = finishStep = 0;
        radialAngles.clear();
    }
};
