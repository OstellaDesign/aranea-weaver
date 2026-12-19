/*
 * WEB BUILDER -- Recipe-driven construction engine
 * 30 families x 5 base algorithms, parameterized by Hash Diviner.
 *
 * Sacred constant mappings:
 *   F_FERRITE  (1.1065) -> structural rigidity, thread spacing scale
 *   H_DECAY    (0.6065) -> persistence, bundling loop count
 *   PHI_GOLDEN (1.6180) -> spiral growth rate, golden angle radial placement
 *   DELTA_ENT  (0.0120) -> perturbation amplitude, jitter magnitude
 *   ETA_SAT    (0.6620) -> saturation boundary, free zone radius
 *   V_VISCOSITY(0.30369) -> sag/droop coefficient   [canonized 2026-05-22]
 *   LAMBDA_LEAK(0.10123) -> gap/anomaly probability scale  [canonized 2026-05-22]
 *   LEIDENFROST(1.7321) -> packing density, thread count scale
 *   OMEGA_HUM  (0.5120) -> oscillation base frequency
 *   UNITY      (0.9972) -> completeness ratio (sector coverage)
 *
 * ARMISTICE Protocol // RETICULUM // THE WEB
 * AUTHOR: Star Seeker
 */

#include "web_builder.h"
#include "weaver_anomalia.h"
#include "silk_materia.h"
#include "weaver_resiliens.h"
#include <QCryptographicHash>
#include <cmath>
#include <algorithm>

/* ---- Sacred Constants ---- */
static constexpr float F   = 1.1065f;  /* 1/2 + 1/sqrt(e); F_OPERANS 1.1063 retired 2026-06-06 */
static constexpr float H   = 0.6065f;
static constexpr float PHI = 1.6180339887f;
static constexpr float D   = 0.0120f;
static constexpr float ETA = 0.6620f;
static constexpr float V   = 0.3000f;
static constexpr float LAM = 0.1000f;
static constexpr float LEI = 1.7321f;
static constexpr float OMG = 0.5120f;
static constexpr float UNI = 0.9972f;
static constexpr float PI  = 3.14159265358979f;
static constexpr float TAU = 6.28318530717959f;

/* ================================================================ */
/* CONSTRUCTOR / SPEED                                              */
/* ================================================================ */

WebBuilder::WebBuilder(QObject *parent) : QObject(parent)
{
    m_timer.setInterval(16);
    connect(&m_timer, &QTimer::timeout, this, &WebBuilder::tick);
}

void WebBuilder::setSpeedMode(SpeedMode mode)
{
    m_speedMode = mode;
    /* Re-apply pacing. If a build is in flight, this retunes mid-build;
       otherwise it just seeds defaults that applyAdaptivePacing() will
       overwrite at the next buildWeb() call. */
    applyAdaptivePacing();
}

/* Estimate total build steps across all phases for current recipe.
   Does not need to be exact -- just proportional so timing is consistent. */
static int estimateTotalSteps(const WebRecipe &r)
{
    int steps = 0;

    switch (r.algorithm) {
    case BaseAlgorithm::ORB:
        steps += 5;                                     /* frame anchors */
        steps += r.numRadials;                          /* radials */
        if (r.subsidiaryRadii) steps += r.subsidiaryCount;
        steps += r.numRings;                            /* aux spiral loops */
        steps += r.numRings * r.numRadials;             /* capture spiral (one attach per radial per ring) */
        if (r.laceLayers > 1) steps *= r.laceLayers;   /* lace: multiple full spiral passes */
        steps += 10;                                    /* finishing (stabilimentum, dewdrops, signal) */
        break;

    case BaseAlgorithm::SHEET: {
        int cols = (int)(r.numRadials * r.sheetDensity);
        int rows = (int)(r.numRings * r.sheetDensity);
        steps += cols;                                  /* frame */
        steps += rows * cols;                           /* grid threads */
        if (r.knockdownThreads) steps += cols / 2;     /* knockdowns */
        if (r.doilyLayer) steps += rows * cols / 2;    /* second layer */
        steps += 10;
        break;
    }

    case BaseAlgorithm::TANGLE:
        steps += r.numAnchors;                          /* anchor placement */
        steps += r.numJunctions;                        /* junction placement */
        steps += (int)(r.numAnchors * r.connectionDensity * 2); /* edges */
        if (r.gumfootLines) steps += r.gumfootCount;   /* pendant lines */
        steps += 10;
        break;

    case BaseAlgorithm::FUNNEL: {
        int cols = (int)(r.numRadials * r.sheetDensity);
        int rows = (int)(r.numRings * r.sheetDensity);
        steps += cols;                                  /* frame */
        steps += rows * cols;                           /* sheet grid */
        steps += r.numRadials * 3;                      /* retreat tube */
        steps += 10;
        break;
    }

    case BaseAlgorithm::TUBE:
        steps += 4;                                     /* frame */
        steps += r.numRadials;                          /* longitudinals */
        if (r.numTriplines > 0) steps += r.numTriplines;
        steps += 10;
        break;
    }

    return std::max(20, steps);
}

int WebBuilder::stepsPerTick() const
{
    return m_stepsPerTick;
}

/* Adaptive temporality: NORMAL targets a fixed wall-clock duration regardless
   of web size. Tiny webs slow the tick interval so each step is visible;
   massive webs keep the 16ms tick and scale up steps-per-tick. TURBO stays
   snappy with a shorter target duration. */
void WebBuilder::applyAdaptivePacing()
{
    int total = estimateTotalSteps(m_state.recipe);

    const int minTick = 16;
    const int targetMs = (m_speedMode == SpeedMode::NORMAL) ? 10000 : 1800;
    const int ticksAtMin = targetMs / minTick;  /* NORMAL ~625, TURBO ~112 */

    if (total >= ticksAtMin) {
        /* Big web: cap tick rate at 60fps and scale spt upward so we still
           land near targetMs. ceil() keeps us honest for large webs. */
        m_timer.setInterval(minTick);
        m_stepsPerTick = (total + ticksAtMin - 1) / ticksAtMin;
    } else {
        /* Small web: fix spt at 1 and stretch the interval so each step
           takes a roughly even share of targetMs. Every step is visible. */
        int interval = targetMs / std::max(1, total);
        m_timer.setInterval(std::max(minTick, interval));
        m_stepsPerTick = 1;
    }
}

float WebBuilder::estimatedBuildTime() const
{
    int total = estimateTotalSteps(m_state.recipe);
    int spt = std::max(1, m_stepsPerTick);
    int interval = std::max(1, m_timer.interval());
    return (total / (float)spt) * (interval / 1000.0f);
}

void WebBuilder::stop()
{
    m_timer.stop();
    m_state.phase = BuildPhase::IDLE;
}

/* ================================================================ */
/* HASH DIVINER -> FAMILY + RECIPE                                  */
/* ================================================================ */

WebFamily WebBuilder::familyFromHash(uint32_t hv) const
{
    /* Weighted distribution across 30 families.
       Orb derivatives are most common in nature (~50% of web-building spiders).
       Distribution follows approximate species diversity. */
    uint8_t b = hv & 0xFF;

    if (b <  22) return WebFamily::ORB_CLASSIC;        /* 8.6% */
    if (b <  38) return WebFamily::ORB_CRIBELLATE;     /* 6.3% */
    if (b <  52) return WebFamily::ORB_HORIZONTAL;     /* 5.5% */
    if (b <  64) return WebFamily::ORB_GOLDEN;         /* 4.7% */
    if (b <  76) return WebFamily::ORB_MISSING_SECTOR; /* 4.7% */
    if (b <  86) return WebFamily::ORB_LADDER;         /* 3.9% */
    if (b <  96) return WebFamily::ORB_DECORATED;      /* 3.9% */
    if (b < 104) return WebFamily::ORB_CONE;           /* 3.1% */
    if (b < 114) return WebFamily::ORB_TRIANGLE;       /* 3.9% */
    if (b < 122) return WebFamily::ORB_NET_CAST;       /* 3.1% */
    if (b < 128) return WebFamily::ORB_BOLAS;          /* 2.4% */
    if (b < 134) return WebFamily::ORB_PSEUDO;         /* 2.4% */

    if (b < 146) return WebFamily::SHEET_FLAT;         /* 4.7% */
    if (b < 154) return WebFamily::SHEET_BOWL_DOILY;   /* 3.1% */
    if (b < 162) return WebFamily::SHEET_DOME;         /* 3.1% */
    if (b < 170) return WebFamily::SHEET_TENT;         /* 3.1% */

    if (b < 184) return WebFamily::TANGLE_GUMFOOT;     /* 5.5% */
    if (b < 194) return WebFamily::TANGLE_SPACE;       /* 3.9% */
    if (b < 202) return WebFamily::TANGLE_SCAFFOLD;    /* 3.1% */

    if (b < 214) return WebFamily::FUNNEL_SHEET;       /* 4.7% */
    if (b < 222) return WebFamily::FUNNEL_CRIBELLATE;  /* 3.1% */

    if (b < 228) return WebFamily::TUBE_PURSE;         /* 2.4% */
    if (b < 234) return WebFamily::TUBE_TRIPLINE;      /* 2.4% */
    if (b < 240) return WebFamily::TUBE_TRAPDOOR;      /* 2.4% */

    if (b < 246) return WebFamily::LACE_WALL;          /* 2.4% */
    if (b < 250) return WebFamily::LACE_LEAF;          /* 1.6% */

    if (b < 252) return WebFamily::SOCIAL_COLONY;      /* 0.8% */
    if (b < 253) return WebFamily::SPECIAL_WOOLLY;     /* 0.4% */
    if (b < 254) return WebFamily::SPECIAL_AQUATIC;    /* 0.4% */
    return WebFamily::SPECIAL_DRAGLINE;                 /* 0.8% */
}

void WebBuilder::populateRecipe(WebFamily fam, float alpha, float mu, float eps, float zoom)
{
    WebRecipe &r = m_state.recipe;

    /* Base defaults (orb-like) */
    r.algorithm = BaseAlgorithm::ORB;
    r.envelopeAspect = 1.0f + std::abs(hashNoise(20)) * 0.15f; /* 1.0-1.15 base */
    r.sectorAngle = TAU;
    r.sectorOffset = 0.0f;
    r.hubOffsetX = hashNoise(21) * 0.04f;
    r.hubOffsetY = hashNoise(22) * 0.04f + 0.04f; /* Slight upward bias */
    r.conePull = false;
    r.numRadials = (int)(std::abs(alpha) * 3.0f) % 9 + 24;
    r.radialJitter = D * 5.0f;  /* DELTA scales jitter */
    r.numRings = (int)zoom + 8;
    r.sagFactor = eps * V * 0.27f + 0.02f; /* V_VISCOSITY scales sag */
    r.spiralRate = mu / (7.5f / PHI + F);
    r.cribellate = false;
    r.anomalyRate = LAM * 0.36f; /* LAMBDA scales anomaly rate */
    r.freeZoneRadius = ETA * 0.18f; /* ETA defines free zone boundary */
    r.missingSector = false;
    r.stabilimentum = false;
    r.sheetDensity = 1.0f;
    r.knockdownThreads = false;
    r.curvature = 0.0f;
    r.doilyLayer = false;
    r.numAnchors = 20;
    r.numJunctions = 15;
    r.connectionDensity = 2.5f;
    r.gumfootLines = false;
    r.gumfootCount = 0;
    r.tangledepth = 0.5f;
    r.tubeWidth = 0.15f;
    r.tubeLength = 0.85f;
    r.numTriplines = 0;
    r.trapdoor = false;
    r.sealedTube = false;
    r.subsidiaryRadii = false;
    r.subsidiaryCount = 0;
    r.funnelWidth = 0.2f;
    r.funnelDepth = 0.4f;
    r.warpFreq = 15.0f;

    /* Per-family overrides -- each linked to sacred constants */
    switch (fam) {
    case WebFamily::ORB_CLASSIC:
        /* Archetype: all defaults. Peters 1937 axis quotient. */
        r.envelopeAspect = 1.24f + hashNoise(20) * 0.08f;
        break;

    case WebFamily::ORB_CRIBELLATE:
        r.cribellate = true;
        r.sagFactor *= H; /* Cribellate silk is stiffer: sag * H_DECAY */
        r.anomalyRate *= 0.5f; /* Fewer anomalies in cribellate */
        break;

    case WebFamily::ORB_HORIZONTAL:
        r.envelopeAspect = 1.0f; /* Circular (no gravity elongation) */
        r.freeZoneRadius = ETA * 0.25f; /* Wider open hub */
        r.sagFactor *= 0.5f; /* Less sag without gravity */
        break;

    case WebFamily::ORB_GOLDEN:
        /* Nephila: elongated, hub displaced upward, subsidiary radii */
        r.envelopeAspect = PHI; /* Golden ratio aspect! */
        r.hubOffsetY = 0.15f + hashNoise(23) * 0.05f; /* Hub high */
        r.subsidiaryRadii = true;
        r.subsidiaryCount = (int)(r.numRadials * H); /* H_DECAY fraction */
        r.numRadials = (int)(r.numRadials * 0.7f); /* Fewer primary */
        break;

    case WebFamily::ORB_MISSING_SECTOR:
        /* Zygiella: one wedge removed, signal line through gap */
        r.missingSector = true;
        r.missingSectorAngle = PI * 0.5f + hashNoise(24) * 0.2f; /* Upper quadrant */
        r.missingSectorWidth = UNI * 0.6f; /* UNITY scales sector width */
        r.signalThread = true;
        r.numRadials = std::max(16, r.numRadials - 4);
        break;

    case WebFamily::ORB_LADDER:
        /* Scoloderus: hyper-elongated with X-axis compression (Python _ladder_distort) */
        r.envelopeAspect = LEI * 2.0f;
        r.numRings = (int)(r.numRings * LEI);
        r.ladderDistort = true;
        r.ladderXCompress = V + 0.05f; /* V_VISCOSITY + slight offset */
        r.ladderXLimit = 0.22f;
        break;

    case WebFamily::ORB_DECORATED:
        /* Argiope: standard orb + stabilimentum overlay (cruciate/linear/discoid) */
        r.stabilimentum = true;
        r.stabilimentumType = (int)(std::abs(hashNoise(25)) * 3.0f); /* 0=cruciate, 1=linear, 2=discoid */
        r.numRadials = std::max(20, r.numRadials);
        r.envelopeAspect = 1.15f + hashNoise(26) * 0.1f; /* Slightly elongated */
        break;

    case WebFamily::ORB_CONE:
        /* Theridiosoma: orb pulled into cone shape */
        r.conePull = true;
        r.conePullStrength = V + hashNoise(26) * 0.1f; /* V_VISCOSITY base */
        r.numRadials = std::max(16, (int)(r.numRadials * 0.8f));
        break;

    case WebFamily::ORB_TRIANGLE:
        /* Hyptiotes: 3-4 radii, 60deg sector */
        r.sectorAngle = PI / 3.0f;
        r.sectorOffset = hashNoise(0) * 0.1f;
        r.numRadials = 4;
        r.cribellate = true;
        r.sagFactor *= 0.6f;
        r.signalThread = true;
        break;

    case WebFamily::ORB_NET_CAST:
        /* Deinopis: tiny portable rectangle */
        r.sectorAngle = PI * 0.4f; /* Narrow */
        r.envelopeAspect = 0.6f; /* Wider than tall */
        r.numRadials = 6;
        r.numRings = 8;
        r.cribellate = true;
        break;

    case WebFamily::ORB_BOLAS:
        /* Mastophora: anchor bridge + drop thread + pendulum swing */
        r.algorithm = BaseAlgorithm::TUBE;
        r.numRadials = 1;
        r.numRings = 0;
        r.numTriplines = 3;
        r.tubeWidth = 0.02f;
        r.tubeLength = 0.7f;
        r.bolasPendulum = true;
        r.bolasSwingRange = V + std::abs(hashNoise(2)) * 0.3f;
        r.bolasDroopStrength = 2.0f;
        break;

    case WebFamily::ORB_PSEUDO:
        /* Fecenia: convergent orb (not true Orbiculariae) */
        r.cribellate = true;
        r.envelopeAspect = 1.1f;
        r.anomalyRate = LAM * 0.5f; /* Slightly different error pattern */
        break;

    /* ---- SHEETS ---- */
    case WebFamily::SHEET_FLAT:
        r.algorithm = BaseAlgorithm::SHEET;
        r.sheetDensity = LEI; /* LEIDENFROST packing density */
        r.knockdownThreads = true;
        r.curvature = 0.0f;
        r.numRadials = (int)(r.numRadials * 1.2f);
        break;

    case WebFamily::SHEET_BOWL_DOILY:
        r.algorithm = BaseAlgorithm::SHEET;
        r.sheetDensity = F; /* F_FERRITE density */
        r.knockdownThreads = true;
        r.curvature = -0.3f; /* Concave bowl */
        r.doilyLayer = true;
        break;

    case WebFamily::SHEET_DOME:
        /* Neriene: inverted bowl -- threads bow outward, support threads above */
        r.algorithm = BaseAlgorithm::SHEET;
        r.sheetDensity = F;
        r.knockdownThreads = true;
        r.curvature = 0.25f;
        r.domeBulge = true;
        r.domeBulgeStrength = 1.5f; /* 1.5x sag factor, OUTWARD */
        break;

    case WebFamily::SHEET_TENT:
        /* Cyrtophora: collapsed orb -> dome. Use ORB algorithm with sheet-like density */
        r.algorithm = BaseAlgorithm::ORB;
        r.envelopeAspect = 1.0f;
        r.numRings = (int)(r.numRings * LEI); /* Very dense rings */
        r.sagFactor = 0.0f; /* No sag -- taut dome */
        r.subsidiaryRadii = true;
        r.subsidiaryCount = r.numRadials;
        break;

    /* ---- TANGLES ---- */
    case WebFamily::TANGLE_GUMFOOT:
        r.algorithm = BaseAlgorithm::TANGLE;
        r.numAnchors = r.numRadials + 8;
        r.numJunctions = (int)(r.numRings * F);
        r.connectionDensity = LEI; /* sqrt(3) connection density */
        r.gumfootLines = true;
        r.gumfootCount = (int)(r.numRadials * V); /* V_VISCOSITY fraction */
        r.tangledepth = H; /* H_DECAY depth */
        break;

    case WebFamily::TANGLE_SPACE:
        r.algorithm = BaseAlgorithm::TANGLE;
        r.numAnchors = (int)(r.numRadials * 0.5f);
        r.numJunctions = (int)(r.numRings * 0.6f);
        r.connectionDensity = F; /* Sparser than gumfoot */
        r.tangledepth = V;
        break;

    case WebFamily::TANGLE_SCAFFOLD:
        r.algorithm = BaseAlgorithm::TANGLE;
        r.numAnchors = r.numRadials;
        r.numJunctions = r.numRings;
        r.connectionDensity = 2.0f;
        r.tangledepth = ETA;
        break;

    /* ---- FUNNELS ---- */
    case WebFamily::FUNNEL_SHEET:
        r.algorithm = BaseAlgorithm::FUNNEL;
        r.numRings = (int)(r.numRings * LEI);
        r.funnelWidth = V; /* V_VISCOSITY = funnel width */
        r.funnelDepth = H; /* H_DECAY = funnel depth */
        r.warpFreq = 15.0f + std::abs(hashNoise(0)) * 10.0f;
        break;

    case WebFamily::FUNNEL_CRIBELLATE:
        r.algorithm = BaseAlgorithm::FUNNEL;
        r.cribellate = true;
        r.numRings = (int)(r.numRings * LEI * 1.2f);
        r.funnelWidth = V * 1.5f;
        r.funnelDepth = H * 1.2f;
        r.warpFreq = 12.0f;
        break;

    /* ---- TUBES ---- */
    case WebFamily::TUBE_PURSE:
        /* Atypus: sealed sock tube with longitudinal + circumferential threads */
        r.algorithm = BaseAlgorithm::TUBE;
        r.sealedTube = true;
        r.tubeWidth = D * 12.0f + std::abs(hashNoise(1)) * 0.08f;
        r.tubeLength = UNI * 0.9f;
        r.numTriplines = 0;
        r.purseTube = true;
        r.purseTubeAngle = hashNoise(0) * 0.5f;
        r.purseLongThreads = std::max(6, r.numRadials / 3);
        r.purseRingDensity = 2;
        break;

    case WebFamily::TUBE_TRIPLINE:
        r.algorithm = BaseAlgorithm::TUBE;
        r.tubeWidth = 0.08f;
        r.tubeLength = 0.3f;
        r.numTriplines = 6 + (int)(std::abs(hashNoise(2)) * 4.0f);
        break;

    case WebFamily::TUBE_TRAPDOOR:
        r.algorithm = BaseAlgorithm::TUBE;
        r.trapdoor = true;
        r.tubeWidth = 0.12f;
        r.tubeLength = 0.25f;
        r.numTriplines = 4 + (int)(std::abs(hashNoise(3)) * 3.0f);
        break;

    /* ---- LACE ---- */
    case WebFamily::LACE_WALL:
        /* Amaurobius: 3-layer woolly cribellate mesh with composite noise */
        r.algorithm = BaseAlgorithm::SHEET;
        r.cribellate = true;
        r.sheetDensity = LEI * 1.5f;
        r.knockdownThreads = false;
        r.numRadials = (int)(r.numRadials * 1.5f);
        r.anomalyRate = LAM * 0.15f;
        r.laceLayers = 3;
        r.laceWoolFreq1 = 31.7f;
        r.laceWoolFreq2 = 97.0f;
        break;

    case WebFamily::LACE_LEAF:
        r.algorithm = BaseAlgorithm::SHEET;
        r.cribellate = true;
        r.sheetDensity = F;
        r.knockdownThreads = false;
        r.numRadials = (int)(r.numRadials * 0.6f); /* Smaller web */
        r.numRings = (int)(r.numRings * 0.5f);
        break;

    /* ---- SOCIAL ---- */
    case WebFamily::SOCIAL_COLONY:
        r.algorithm = BaseAlgorithm::TANGLE;
        r.numAnchors = r.numRadials * 3; /* Many builders */
        r.numJunctions = r.numRings * 3;
        r.connectionDensity = LEI * 2.0f;
        r.tangledepth = 1.0f; /* Full depth */
        break;

    /* ---- SPECIAL ---- */
    case WebFamily::SPECIAL_WOOLLY:
        r.algorithm = BaseAlgorithm::SHEET;
        r.cribellate = true;
        r.sheetDensity = 1.0f;
        r.numRadials = 12;
        break;

    case WebFamily::SPECIAL_AQUATIC:
        r.algorithm = BaseAlgorithm::ORB;
        r.envelopeAspect = 1.0f;
        r.sagFactor = V * 0.5f; /* Water surface tension reduces sag */
        r.numRadials = 16;
        r.numRings = 12;
        break;

    case WebFamily::SPECIAL_DRAGLINE:
        /* Minimal: just a few draglines from a point */
        r.algorithm = BaseAlgorithm::TUBE;
        r.numTriplines = 2;
        r.tubeWidth = 0.01f;
        r.tubeLength = 0.1f;
        break;

    default:
        break;
    }
}

void WebBuilder::deriveRecipe(const QString &seed)
{
    QByteArray hash = QCryptographicHash::hash(seed.toUtf8(), QCryptographicHash::Sha256);
    m_hashBytes = hash.toHex();
    m_hashHex = QString::fromLatin1(m_hashBytes);

    auto hexVal = [&](int off, int len) -> uint32_t {
        bool ok; return m_hashHex.mid(off, len).toUInt(&ok, 16);
    };

    /* Raw hash -> coordinates */
    float raw_a = hexVal(0, 4) / 65535.0f;
    float raw_m = hexVal(4, 4) / 65535.0f;
    float raw_e = hexVal(8, 4) / 65535.0f;
    int zoom_raw = hexVal(12, 2);

    float alpha = ((raw_a * ETA * F / H) * (1.0f + D) * 10.0f) - 5.0f;
    float mu    = (raw_m * 15.0f) / PHI + F;
    float eps   = std::max(D, raw_e * 2.0f);
    float zoom  = (float)(zoom_raw % 20) + H * 10.0f;

    /* Family selection */
    WebFamily fam = familyFromHash(hexVal(0, 2));

    /* Build noise array */
    m_noise.resize(256);
    std::mt19937 noiseRng(hexVal(0, 8));
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
    for (int i = 0; i < 256; i++) m_noise[i] = dist(noiseRng);
    m_rng.seed(hexVal(0, 8));

    /* Populate recipe */
    m_state.family = fam;
    populateRecipe(fam, alpha, mu, eps, zoom);

    /* Colors from hash */
    WebRecipe &r = m_state.recipe;
    r.c1r = hexVal(40, 2) / 255.0f;
    r.c1g = hexVal(42, 2) / 255.0f;
    r.c1b = hexVal(44, 2) / 255.0f;
    r.c2r = hexVal(46, 2) / 255.0f;
    r.c2g = hexVal(48, 2) / 255.0f;
    r.c2b = hexVal(50, 2) / 255.0f;

    /* Ensure visibility */
    auto boost = [](float &r, float &g, float &b) {
        float lum = 0.299f * r + 0.587f * g + 0.114f * b;
        if (lum < 0.15f) { r += 0.3f; g += 0.3f; b += 0.3f; }
        r = std::min(1.0f, r); g = std::min(1.0f, g); b = std::min(1.0f, b);
    };
    boost(r.c1r, r.c1g, r.c1b);
    boost(r.c2r, r.c2g, r.c2b);

    /* Special seed overrides */
    QString upper = seed.toUpper().trimmed();
    if (upper == "ARMISTICE" || upper == "ARCHITECTUS") {
        m_state.family = WebFamily::ORB_CLASSIC;
        r.algorithm = BaseAlgorithm::ORB;
        r.c1r = 0.49f; r.c1g = 0.35f; r.c1b = 0.90f;
        r.c2r = 0.90f; r.c2g = 0.49f; r.c2b = 0.35f;
    } else if (upper == "ARACHNE") {
        m_state.family = WebFamily::ORB_CLASSIC;
        r.algorithm = BaseAlgorithm::ORB;
        r.numRadials = 28; r.sagFactor = 0.04f;
    } else if (upper == "CHARLOTTE") {
        m_state.family = WebFamily::ORB_CLASSIC;
        r.algorithm = BaseAlgorithm::ORB;
        r.numRadials = 24; r.numRings = 30;
        r.c1r = 0.75f; r.c1g = 0.75f; r.c1b = 0.78f;
        r.c2r = 0.55f; r.c2g = 0.55f; r.c2b = 0.60f;
    } else if (upper == "NEPHILA" || upper == "GOLDEN") {
        m_state.family = WebFamily::ORB_GOLDEN;
        populateRecipe(WebFamily::ORB_GOLDEN, alpha, mu, eps, zoom);
    } else if (upper == "ZYGIELLA") {
        m_state.family = WebFamily::ORB_MISSING_SECTOR;
        populateRecipe(WebFamily::ORB_MISSING_SECTOR, alpha, mu, eps, zoom);
    } else if (upper == "WIDOW" || upper == "LATRODECTUS") {
        m_state.family = WebFamily::TANGLE_GUMFOOT;
        populateRecipe(WebFamily::TANGLE_GUMFOOT, alpha, mu, eps, zoom);
    }

    /* QA-swarm fix: build radialAngles AFTER the special-seed overrides finalize
     * r.numRadials (ARACHNE/CHARLOTTE reassign it; the named families re-run
     * populateRecipe). Building it earlier desynced radialAngles.size() from
     * numRadials, so orbRadials() skipped the trailing radials -> malformed web. */
    m_state.radialAngles.resize(r.numRadials);
    float step = r.sectorAngle / (float)r.numRadials;
    float base = -r.sectorAngle * 0.5f + r.sectorOffset;
    for (int i = 0; i < r.numRadials; i++) {
        float jitter = hashNoise(i + 30) * r.radialJitter;
        m_state.radialAngles[i] = base + (float)i * step + step * 0.5f + jitter;
    }

    emit paramsChanged(m_state.family, r, m_hashHex.left(8));
}

/* ================================================================ */
/* BUILD ENTRY                                                      */
/* ================================================================ */

void WebBuilder::buildWeb(const QString &seed)
{
    m_timer.stop();
    m_state.clear();
    emit damageChanged(0, 0.0f, true);
    deriveRecipe(seed);

    m_state.phase = BuildPhase::FRAME;
    m_state.spider.visible = true;

    /* Reset construction state */
    m_auxSpiralAngle = m_auxSpiralRadius = m_captureAngle = 0.0f;
    m_bundleLoopsRemaining = m_bundleAuxLoopIdx = 0;
    m_bundleTargetR = 0.0f;
    m_auxLoopRadii.clear();
    m_captureAttachPause = false;
    m_radialBuildOrder.clear();
    m_tangleEdgeIndex = 0;
    m_tangleAnchors.clear();
    m_tangleJunctions.clear();

    applyAdaptivePacing();
    m_timer.start();
}

/* ================================================================ */
/* TICK                                                             */
/* ================================================================ */

void WebBuilder::tick()
{
    int steps = stepsPerTick();
    for (int s = 0; s < steps; s++) {
        bool done = false;
        switch (m_state.phase) {
        case BuildPhase::FRAME:
            done = buildFrame();
            if (done) { m_state.phase = BuildPhase::RADIALS; m_state.radialIndex = 0; }
            break;
        case BuildPhase::RADIALS:
            done = buildRadials();
            if (done) { m_state.phase = BuildPhase::AUX_SPIRAL; m_state.spiralStep = 0; }
            break;
        case BuildPhase::AUX_SPIRAL:
            done = buildAuxSpiral();
            if (done) { m_state.phase = BuildPhase::CAPTURE_SPIRAL; m_state.captureStep = 0; }
            break;
        case BuildPhase::CAPTURE_SPIRAL:
            done = buildCaptureSpiral();
            if (done) { m_state.phase = BuildPhase::FINISHING; m_state.finishStep = 0; }
            break;
        case BuildPhase::FINISHING:
            done = buildFinishing();
            if (done) {
                m_state.phase = BuildPhase::COMPLETE;
                /* Spider rests at hub center -- where she naturally waits */
                moveSpider(m_state.recipe.hubOffsetX, m_state.recipe.hubOffsetY);
                m_timer.stop();
                emit buildComplete();
            }
            break;
        default:
            m_timer.stop();
            return;
        }
    }
    emit webUpdated();
}

/* ================================================================ */
/* PHASE DISPATCHERS -- route to base algorithm                     */
/* ================================================================ */

bool WebBuilder::buildFrame()
{
    switch (m_state.recipe.algorithm) {
    case BaseAlgorithm::ORB:    return orbFrame();
    case BaseAlgorithm::TANGLE: return tangleFrame();
    case BaseAlgorithm::SHEET:  return sheetFrame();
    case BaseAlgorithm::FUNNEL: return funnelFrame();
    case BaseAlgorithm::TUBE:   return tubeFrame();
    }
    return true;
}

bool WebBuilder::buildRadials()
{
    switch (m_state.recipe.algorithm) {
    case BaseAlgorithm::ORB:    return orbRadials();
    case BaseAlgorithm::TANGLE: return tangleRadials();
    case BaseAlgorithm::SHEET:  return sheetRadials();
    case BaseAlgorithm::FUNNEL: return funnelRadials();
    case BaseAlgorithm::TUBE:   return tubeRadials();
    }
    return true;
}

bool WebBuilder::buildAuxSpiral()
{
    if (m_state.recipe.algorithm != BaseAlgorithm::ORB) return true;
    return orbAuxSpiral();
}

bool WebBuilder::buildCaptureSpiral()
{
    switch (m_state.recipe.algorithm) {
    case BaseAlgorithm::ORB:    return orbCaptureSpiral();
    case BaseAlgorithm::SHEET:  return sheetCaptureSpiral();
    case BaseAlgorithm::FUNNEL: return funnelCaptureSpiral();
    default: return true;
    }
}

bool WebBuilder::buildFinishing()
{
    return orbFinishing(); /* Generic finishing for all types */
}

/* ================================================================ */
/* BASE ALGORITHM: ORB                                              */
/* ================================================================ */

bool WebBuilder::orbFrame()
{
    const WebRecipe &r = m_state.recipe;
    int &idx = m_state.frameIndex;

    float hx = r.hubOffsetX, hy = r.hubOffsetY;

    switch (idx) {
    case 0: /* Bridge thread */
        moveSpider(-1.0f, 0.85f);
        addThread(-1.0f, 0.85f, 1.0f, 0.85f, ThreadType::FRAME, 0.6f, 1.2f);
        break;
    case 1: /* Left anchor */
        moveSpider(-0.8f, -0.9f);
        addThread(-0.8f, -0.9f, hx, hy, ThreadType::FRAME, 0.6f, 1.2f);
        break;
    case 2: /* Right anchor */
        moveSpider(0.8f, -0.9f);
        addThread(0.8f, -0.9f, hx, hy, ThreadType::FRAME, 0.6f, 1.2f);
        break;
    case 3: /* Drop to hub */
        addThread(hx, 0.85f, hx, hy, ThreadType::FRAME, 0.6f, 1.2f);
        moveSpider(hx, hy);
        break;
    default:
        return true;
    }
    idx++;
    return idx > 3;
}

bool WebBuilder::orbRadials()
{
    const WebRecipe &r = m_state.recipe;
    int &idx = m_state.radialIndex;
    if (idx >= r.numRadials) return true;

    /* Build exit-radius order on first call */
    if (idx == 0 && m_radialBuildOrder.empty()) {
        m_radialBuildOrder.resize(r.numRadials);
        int left = 1, right = 1;
        for (int i = 0; i < r.numRadials; i++) {
            if (i == 0) m_radialBuildOrder[i] = 0;
            else if (i % 2 == 1) { m_radialBuildOrder[i] = right; right++; }
            else { m_radialBuildOrder[i] = r.numRadials - left; left++; }
        }
    }

    int ri = m_radialBuildOrder[idx];
    if (ri >= (int)m_state.radialAngles.size()) { idx++; return idx >= r.numRadials; }

    float angle = m_state.radialAngles[ri];
    float envR = r.envelopeRadius(angle);
    if (envR < 0.01f) { idx++; return idx >= r.numRadials; } /* Skip if in missing sector */

    float hx = r.hubOffsetX, hy = r.hubOffsetY;
    float outerR = envR * (0.92f + hashNoise(ri + 50) * 0.05f);

    float x1 = hx + 0.02f * cosf(angle), y1 = hy + 0.02f * sinf(angle);
    float x2 = hx + outerR * cosf(angle), y2 = hy + outerR * sinf(angle);

    moveSpider(x1, y1);
    moveSpider(x2, y2);
    addThread(x1, y1, x2, y2, ThreadType::RADIAL, 0.55f, 0.9f);

    /* Signal thread (Zygiella missing sector / Triangle center) */
    if (r.signalThread && idx == 0) {
        float sa = r.missingSector ? r.missingSectorAngle : r.sectorOffset;
        float sr = r.envelopeRadius(sa);
        if (sr < 0.01f) sr = 1.0f; /* Fallback for sector-limited webs */
        sr *= 1.15f;
        addThread(hx, hy, hx + sr * cosf(sa), hy + sr * sinf(sa),
                  ThreadType::SIGNAL, 0.7f, 1.0f);
    }

    /* Subsidiary radii (Nephila: extra radii between primary ones) */
    if (r.subsidiaryRadii && idx == r.numRadials - 1) {
        for (int si = 0; si < r.subsidiaryCount; si++) {
            /* Place subsidiary between two existing primaries */
            int ia = si % r.numRadials;
            int ib = (ia + 1) % r.numRadials;
            if (ia >= (int)m_state.radialAngles.size() || ib >= (int)m_state.radialAngles.size()) continue;
            float midAngle = (m_state.radialAngles[ia] + m_state.radialAngles[ib]) * 0.5f;
            float subJitter = hashNoise(si + 80) * 0.02f;
            midAngle += subJitter;
            float subEnvR = r.envelopeRadius(midAngle);
            if (subEnvR < 0.01f) continue;
            /* Subsidiary starts partway out (not from hub) */
            float startR = 0.15f + std::abs(hashNoise(si + 85)) * 0.2f;
            float endR = subEnvR * (0.88f + hashNoise(si + 90) * 0.05f);
            addThread(hx + startR * cosf(midAngle), hy + startR * sinf(midAngle),
                      hx + endR * cosf(midAngle), hy + endR * sinf(midAngle),
                      ThreadType::RADIAL, 0.4f, 0.7f);
        }
    }

    idx++;
    return idx >= r.numRadials;
}

bool WebBuilder::orbAuxSpiral()
{
    const WebRecipe &r = m_state.recipe;
    int &step = m_state.spiralStep;

    float maxR = 0.90f, hubR = 0.03f;
    int auxLoops = std::max(8, r.numRings / 2);
    int stepsPerLoop = r.numRadials * 2;
    int totalSteps = auxLoops * stepsPerLoop;
    if (step >= totalSteps) return true;

    float hx = r.hubOffsetX, hy = r.hubOffsetY;
    float t0 = (float)step / (float)totalSteps;
    float t1 = (float)(step + 1) / (float)totalSteps;

    float totalAngle = (float)auxLoops * TAU;
    float k = logf(maxR / hubR) / totalAngle;

    float a0 = t0 * totalAngle, a1 = t1 * totalAngle;
    float r0 = hubR * expf(k * a0), r1 = hubR * expf(k * a1);
    float e0 = r.envelopeRadius(a0), e1 = r.envelopeRadius(a1);

    if (e0 > 0.01f && e1 > 0.01f) {
        addThread(hx + r0*e0*cosf(a0), hy + r0*e0*sinf(a0),
                  hx + r1*e1*cosf(a1), hy + r1*e1*sinf(a1),
                  ThreadType::AUX_SPIRAL, 0.25f, 0.6f);
        moveSpider(hx + r1*e1*cosf(a1), hy + r1*e1*sinf(a1));
    }

    /* Record loop radii */
    int prevLoop = (int)(t0 * auxLoops), currLoop = (int)(t1 * auxLoops);
    if (currLoop > prevLoop) m_auxLoopRadii.push_back(r1);

    step++;
    return step >= totalSteps;
}

bool WebBuilder::orbCaptureSpiral()
{
    const WebRecipe &r = m_state.recipe;
    int &step = m_state.captureStep;

    float outerR = 0.92f, innerR = r.freeZoneRadius;
    float hx = r.hubOffsetX, hy = r.hubOffsetY;
    float baseStep = r.sectorAngle / (float)r.numRadials;

    /* Init bundling */
    if (step == 0) {
        m_bundleAuxLoopIdx = (int)m_auxLoopRadii.size() - 1;
        m_bundleTargetR = m_auxLoopRadii.empty() ? outerR : m_auxLoopRadii[std::max(0, m_bundleAuxLoopIdx)];
        m_bundleLoopsRemaining = 2 + (int)(std::abs(hashNoise(0)) * 2.5f);
        m_captureAngle = 0.0f;
        m_captureAttachPause = false;
    }

    if (m_bundleTargetR <= innerR + 0.02f) return true;

    /* Attachment pause */
    if (m_captureAttachPause) { m_captureAttachPause = false; step++; return false; }

    int passInBundle = (2 + (int)(std::abs(hashNoise(0)) * 2.5f)) - m_bundleLoopsRemaining;
    float rBase = m_bundleTargetR - (float)passInBundle * 0.012f;
    float angle = m_captureAngle;

    /* Catenary */
    float phase = fmodf(fmodf(angle, TAU) + TAU, baseStep) / baseStep;
    float sag = catenarySag(rBase * baseStep, phase);
    sag *= (1.0f + hashNoise(step % 256) * 0.25f);
    float sm = std::min(1.0f, std::max(0.0f, (rBase - innerR) / 0.2f));
    sm = sm * sm * (3.0f - 2.0f * sm);
    sag *= sm;

    float rFinal = rBase - sag * 0.15f;
    rFinal += sinf(angle * 17.3f + hashNoise((step + 70) % 256) * 3.0f) * 0.006f * rBase;

    /* Anomaly -- stochastic behavioural imperfection (Pasquet 2013 / Toscani 2012).
       The prior SKIP-on-roll behaviour is replaced by a two-case classifier
       matching the literature: NON_PARALLEL (radial perturbation) and
       TWO_STUCK (collapse onto prior attachment). See weaver_anomalia.h. */
    aranea::AnomalyKind anomalyKind = aranea::AnomalyKind::NONE;
    if (step > 5) {
        const float rollSample = hashNoise((step + 200) % 256);
        const float typeSample = hashNoise((step +  44) % 256);
        anomalyKind = aranea::rollAnomalyKind(rollSample, typeSample, r.anomalyRate);
        if (anomalyKind == aranea::AnomalyKind::NON_PARALLEL) {
            const float dirSample = hashNoise((step + 117) % 256);
            rFinal = aranea::applyNonParallel(rFinal, rBase, dirSample);
        }
        /* TWO_STUCK applies after x1/x2 are computed -- see below. */
    }

    /* Missing sector check */
    if (r.missingSector) {
        float normAngle = fmodf(angle + 100.0f * TAU, TAU);
        float secCenter = fmodf(r.missingSectorAngle + 100.0f * TAU, TAU);
        float diff = fabsf(normAngle - secCenter);
        if (diff > PI) diff = TAU - diff;
        if (diff < r.missingSectorWidth * 0.5f) {
            m_captureAngle -= baseStep; step++; return false;
        }
    }

    float envR = r.envelopeRadius(angle);
    if (envR < 0.01f) { m_captureAngle -= baseStep; step++; return false; }

    float x1 = hx + rFinal * envR * cosf(angle);
    float y1 = hy + rFinal * envR * sinf(angle);

    float nA = angle - baseStep;
    float nR = rBase - catenarySag(rBase * baseStep, fmodf(fmodf(nA, TAU) + TAU, baseStep) / baseStep) * sm * 0.15f;
    nR += sinf(nA * 17.3f) * 0.004f * rBase;
    float nE = r.envelopeRadius(nA);
    float x2 = hx + nR * nE * cosf(nA);
    float y2 = hy + nR * nE * sinf(nA);

    /* TWO_STUCK collapse (second half of anomaly dispatch): snap the current
       attachment onto the prior sector's attachment point, producing the
       two-adjacent-fused-attachments signature of Pasquet/Toscani T2. */
    if (anomalyKind == aranea::AnomalyKind::TWO_STUCK) {
        const float t = 0.05f; /* 5% toward current angle, 95% collapsed onto prior */
        x1 = x2 + (x1 - x2) * t;
        y1 = y2 + (y1 - y2) * t;
    }

    /* Apply ladder distortion if active (Scoloderus X-compression) */
    applyLadderDistort(x1, y1);
    applyLadderDistort(x2, y2);

    moveSpider(x1, y1);
    if (nE > 0.01f) addThread(x1, y1, x2, y2, ThreadType::CAPTURE, 0.85f, 1.1f);

    m_captureAngle -= baseStep;

    /* Revolution check -> bundling */
    int prev = (int)(-angle / TAU), curr = (int)(-m_captureAngle / TAU);
    if (curr > prev) {
        m_bundleLoopsRemaining--;
        if (m_bundleLoopsRemaining <= 0) {
            m_bundleAuxLoopIdx--;
            m_bundleTargetR = (m_bundleAuxLoopIdx >= 0 && m_bundleAuxLoopIdx < (int)m_auxLoopRadii.size())
                ? m_auxLoopRadii[m_bundleAuxLoopIdx] : m_bundleTargetR - 0.06f;
            m_bundleLoopsRemaining = 2 + (int)(std::abs(hashNoise(m_bundleAuxLoopIdx + 30)) * 2.5f);
        }
    }

    if (step % 3 == 2) m_captureAttachPause = true;
    step++;
    return m_bundleTargetR <= innerR + 0.02f;
}

bool WebBuilder::orbFinishing()
{
    const WebRecipe &r = m_state.recipe;
    WebFamily fam = m_state.family;
    int &step = m_state.finishStep;
    float hx = r.hubOffsetX, hy = r.hubOffsetY;

    /* --- Phase A: Hub reinforcement (orb-based only) --- */
    bool isOrb = (r.algorithm == BaseAlgorithm::ORB);
    int hubSteps = isOrb ? 8 : 0;

    if (step < hubSteps) {
        float a = step * (TAU / 8.0f) + hashNoise(step + 100) * 0.1f;
        addThread(hx + 0.02f * cosf(a), hy + 0.02f * sinf(a),
                  hx + 0.05f * cosf(a), hy + 0.05f * sinf(a),
                  ThreadType::HUB, 0.5f, 0.8f);
        step++; return false;
    }

    /* --- Phase B: Stabilimentum (Argiope only) --- */
    int stabStart = hubSteps;
    int stabSteps = r.stabilimentum ? 4 : 0;
    if (r.stabilimentum && step < stabStart + stabSteps) {
        int si = step - stabStart;
        if (r.stabilimentumType == 0) { /* Cruciate X */
            float a = si * PI * 0.5f + PI * 0.25f;
            addThread(hx + 0.04f * cosf(a), hy + 0.04f * sinf(a),
                      hx + 0.35f * cosf(a), hy + 0.35f * sinf(a),
                      ThreadType::STABILIMENTUM, 0.6f, 1.5f);
        } else if (r.stabilimentumType == 1 && si < 2) { /* Linear vertical */
            float dir = (si == 0) ? 1.0f : -1.0f;
            addThread(hx, hy + 0.04f * dir, hx, hy + 0.4f * dir,
                      ThreadType::STABILIMENTUM, 0.6f, 1.5f);
        } else if (r.stabilimentumType == 2) { /* Discoid -- circular silk disc around hub */
            float discR = 0.06f + (float)si * 0.015f;
            int discSegs = 12;
            for (int ds = 0; ds < discSegs; ds++) {
                float a0 = (float)ds / (float)discSegs * TAU;
                float a1 = (float)(ds + 1) / (float)discSegs * TAU;
                addThread(hx + discR * cosf(a0), hy + discR * sinf(a0),
                          hx + discR * cosf(a1), hy + discR * sinf(a1),
                          ThreadType::STABILIMENTUM, 0.5f, 1.2f);
            }
        }
        step++; return false;
    }

    /* --- Phase C: Gumfoot pendant lines (Theridiidae) --- */
    int gumStart = stabStart + stabSteps;
    if (r.gumfootLines && step < gumStart + r.gumfootCount) {
        int gi = step - gumStart;
        float a = hashNoise(gi + 180) * PI;
        float baseR = 0.7f + std::abs(hashNoise(gi + 190)) * 0.25f;
        addThread(baseR * cosf(a), baseR * sinf(a),
                  baseR * cosf(a) + hashNoise(gi + 195) * 0.05f, -0.95f,
                  ThreadType::GUMFOOT, 0.5f, 0.7f);
        /* Fat sticky globule at bottom of each gumfoot */
        addDewdrop(baseR * cosf(a), -0.93f,
                   6.0f + std::abs(hashNoise(gi + 198)) * 5.0f, 0.8f);
        step++; return false;
    }

    /* --- Phase D: Dewdrops (family-specific) --- */
    int dewStart = gumStart + (r.gumfootLines ? r.gumfootCount : 0);

    /* Cribellate silk has NO adhesive droplets -- hackled band entangles instead */
    if (r.cribellate) {
        /* No dewdrops at all. Done. */
        return true;
    }

    /* Bolas: one massive globule at the end of the single thread */
    if (fam == WebFamily::ORB_BOLAS) {
        if (step == dewStart) {
            /* Find the lowest point in the existing threads */
            float lowestY = 0.0f, lowestX = 0.0f;
            for (const auto &t : m_state.threads) {
                if (t.y2 < lowestY) { lowestY = t.y2; lowestX = t.x2; }
                if (t.y1 < lowestY) { lowestY = t.y1; lowestX = t.x1; }
            }
            addDewdrop(lowestX, lowestY, 14.0f, 0.9f); /* Giant bolas globule */
            step++; return false;
        }
        return true;
    }

    /* Tube families: small drops along tube walls + at tripline tips */
    if (r.algorithm == BaseAlgorithm::TUBE) {
        int tubeDewCount = r.numTriplines + 4;
        if (step < dewStart + tubeDewCount) {
            int di = step - dewStart;
            if (di < r.numTriplines) {
                /* Dewdrop at end of each tripline */
                float a = ((float)di / (float)r.numTriplines) * TAU + hashNoise(di + 10) * 0.08f;
                float tLen = 0.5f + std::abs(hashNoise(di + 20)) * 0.4f;
                float oy = -r.tubeLength * 0.5f;
                addDewdrop(tLen * cosf(a), oy + tLen * sinf(a) - 0.1f,
                           3.0f + std::abs(hashNoise(di + 170)) * 2.0f, 0.6f);
            } else {
                /* Small drops along tube wall */
                float ty = -r.tubeLength * 0.5f + hashNoise(di + 130) * r.tubeLength * 0.4f;
                float side = (di % 2 == 0) ? r.tubeWidth : -r.tubeWidth;
                addDewdrop(side + hashNoise(di + 140) * 0.01f, ty,
                           1.5f + std::abs(hashNoise(di + 150)) * 1.5f, 0.4f);
            }
            step++; return false;
        }
        return true;
    }

    /* Tangle families: scattered randomly across thread network, variable size */
    if (r.algorithm == BaseAlgorithm::TANGLE) {
        int tangleDewCount = (int)(r.numAnchors * 1.5f);
        if (step < dewStart + tangleDewCount) {
            int di = step - dewStart;
            /* Place dewdrops at random positions among the tangle nodes */
            float a = hashNoise(di + 160) * PI * 2.0f;
            float rad = 0.1f + std::abs(hashNoise(di + 161)) * 0.7f;
            float droop = -std::abs(hashNoise(di + 162)) * r.sagFactor * 0.4f;
            /* Size varies more in tangles -- some big sticky globules, some tiny */
            float sz = 1.5f + std::abs(hashNoise(di + 163)) * 5.0f;
            float alpha = 0.3f + std::abs(hashNoise(di + 164)) * 0.4f;
            addDewdrop(rad * cosf(a), rad * sinf(a) + droop, sz, alpha);
            step++; return false;
        }
        return true;
    }

    /* Sheet/Funnel families: fine mist of tiny drops across surface */
    if (r.algorithm == BaseAlgorithm::SHEET || r.algorithm == BaseAlgorithm::FUNNEL) {
        int sheetDewCount = (int)(r.numRadials * 1.2f);
        if (step < dewStart + sheetDewCount) {
            int di = step - dewStart;
            float a = hashNoise(di + 170) * TAU;
            float rad = 0.05f + std::abs(hashNoise(di + 171)) * 0.85f;
            /* Sheets have tiny, evenly-distributed dewdrops */
            float sz = 1.0f + std::abs(hashNoise(di + 172)) * 2.0f;
            float curv = r.curvature * sinf(rad * PI) * 0.05f;
            addDewdrop(rad * cosf(a), rad * sinf(a) + curv,
                       sz, 0.3f + std::abs(hashNoise(di + 173)) * 0.2f);
            step++; return false;
        }
        return true;
    }

    /* Orb families (ecribellate): adhesive droplets at radial-spiral intersections.
       Size varies by distance from hub -- bigger toward periphery (more silk stretch).
       Density varies: cone webs have fewer, ladder webs have more. */
    int dewRings = 3;
    if (fam == WebFamily::ORB_LADDER) dewRings = 5;
    if (fam == WebFamily::ORB_CONE) dewRings = 2;
    if (fam == WebFamily::ORB_GOLDEN) dewRings = 4;

    int orbDewCount = r.numRadials * dewRings;
    if (step < dewStart + orbDewCount) {
        int di = step - dewStart;
        int ri = di % r.numRadials;
        int ring = di / r.numRadials + 1;

        float ringFrac = (float)ring / (float)(dewRings + 1);
        float ringR = r.freeZoneRadius + ringFrac * (0.9f - r.freeZoneRadius);

        if (ringR < 0.92f && ri < (int)m_state.radialAngles.size()) {
            float a = m_state.radialAngles[ri] + hashNoise(di + 160) * 0.03f;
            float eR = r.envelopeRadius(a);
            if (eR > 0.01f) {
                /* Size grows with distance from hub (more silk = bigger drops) */
                float baseSz = 1.5f + ringFrac * 3.0f;
                float variation = hashNoise(di + 165) * 1.5f;
                /* Skip some randomly for organic feel */
                if (hashNoise(di + 168) < 0.7f) {
                    addDewdrop(hx + ringR * eR * cosf(a), hy + ringR * eR * sinf(a),
                               baseSz + variation,
                               0.35f + ringFrac * 0.3f);
                }
            }
        }
        step++; return false;
    }

    return true;
}

/* ================================================================ */
/* BASE ALGORITHM: TANGLE (3D random graph)                         */
/* ================================================================ */

bool WebBuilder::tangleFrame()
{
    const WebRecipe &r = m_state.recipe;
    int &idx = m_state.frameIndex;

    if (idx == 0) {
        std::uniform_real_distribution<float> aDist(0.0f, TAU);
        std::uniform_real_distribution<float> aR(0.75f, 1.0f);
        std::uniform_real_distribution<float> jR(0.1f, 0.65f);
        std::uniform_real_distribution<float> zDist(-r.tangledepth, r.tangledepth);

        m_tangleAnchors.resize(r.numAnchors);
        for (int i = 0; i < r.numAnchors; i++) {
            float a = aDist(m_rng), rad = aR(m_rng);
            m_tangleAnchors[i] = {rad * cosf(a), rad * sinf(a), zDist(m_rng)};
        }
        m_tangleJunctions.resize(r.numJunctions);
        for (int i = 0; i < r.numJunctions; i++) {
            float a = aDist(m_rng), rad = jR(m_rng);
            m_tangleJunctions[i] = {rad * cosf(a), rad * sinf(a), zDist(m_rng)};
        }
        m_tangleTotalEdges = (int)((r.numAnchors + r.numJunctions) * r.connectionDensity);
        m_tangleEdgeIndex = 0;
    }

    if (idx < r.numAnchors) {
        auto &an = m_tangleAnchors[idx];
        addThread(an.x * 1.15f, an.y * 1.15f, an.x, an.y, ThreadType::FRAME, 0.4f, 0.8f);
        moveSpider(an.x, an.y);
        idx++; return false;
    }
    return true;
}

bool WebBuilder::tangleRadials()
{
    int &idx = m_state.radialIndex;
    if (idx >= m_tangleTotalEdges) return true;

    int nT = (int)(m_tangleAnchors.size() + m_tangleJunctions.size());
    if (nT < 2) return true;

    std::uniform_int_distribution<int> nDist(0, nT - 1);
    int a = nDist(m_rng), b = nDist(m_rng);
    if (a == b) { idx++; return false; }

    auto getN = [&](int i) -> TangleNode& {
        return (i < (int)m_tangleAnchors.size())
            ? m_tangleAnchors[i]
            : m_tangleJunctions[i - m_tangleAnchors.size()];
    };

    auto &na = getN(a), &nb = getN(b);
    float span = sqrtf((nb.x-na.x)*(nb.x-na.x) + (nb.y-na.y)*(nb.y-na.y));
    int segs = std::max(3, (int)(span * 12.0f));

    for (int s = 0; s < segs - 1; s++) {
        float t0 = (float)s / (float)(segs - 1);
        float t1 = (float)(s+1) / (float)(segs - 1);
        float x0 = na.x + (nb.x-na.x)*t0, y0 = na.y + (nb.y-na.y)*t0;
        float x1 = na.x + (nb.x-na.x)*t1, y1 = na.y + (nb.y-na.y)*t1;
        float droop0 = -m_state.recipe.sagFactor * 0.3f * span * sinf(t0 * PI);
        float droop1 = -m_state.recipe.sagFactor * 0.3f * span * sinf(t1 * PI);
        y0 += droop0; y1 += droop1;
        addThread(x0, y0, x1, y1, ThreadType::CAPTURE, 0.45f, 0.7f);
    }

    moveSpider(nb.x, nb.y);

    if (hashNoise(idx % 256) > 0.4f) {
        float mx = (na.x + nb.x) * 0.5f;
        float my = (na.y + nb.y) * 0.5f - m_state.recipe.sagFactor * 0.15f * span;
        addDewdrop(mx, my, 2.0f + std::abs(hashNoise((idx + 90) % 256)) * 3.0f, 0.5f);
    }

    idx++;
    return idx >= m_tangleTotalEdges;
}

/* ================================================================ */
/* BASE ALGORITHM: SHEET (dense random mesh)                        */
/* ================================================================ */

bool WebBuilder::sheetFrame()
{
    const WebRecipe &r = m_state.recipe;
    int &idx = m_state.frameIndex;
    if (idx >= r.numRadials) return true;

    float angle = ((float)idx / (float)r.numRadials) * TAU + hashNoise(idx) * 0.15f;
    addThread(0, 0, 0.95f * cosf(angle), 0.95f * sinf(angle), ThreadType::RADIAL, 0.4f, 0.8f);
    moveSpider(0, 0);
    moveSpider(0.95f * cosf(angle), 0.95f * sinf(angle));

    /* Knockdown threads */
    if (r.knockdownThreads && idx % 3 == 0) {
        float ka = angle + hashNoise(idx + 50) * 0.3f;
        float kr = 0.5f + std::abs(hashNoise(idx + 60)) * 0.4f;
        addThread(kr * cosf(ka), kr * sinf(ka),
                  kr * cosf(ka) + hashNoise(idx + 70) * 0.1f,
                  kr * sinf(ka) + 0.15f + std::abs(hashNoise(idx + 80)) * 0.1f,
                  ThreadType::KNOCKDOWN, 0.25f, 0.5f);
    }

    idx++;
    return idx >= r.numRadials;
}

bool WebBuilder::sheetRadials()
{
    /* Sheets don't have separate radials -- frame IS the radials */
    return true;
}

bool WebBuilder::sheetCaptureSpiral()
{
    const WebRecipe &r = m_state.recipe;
    int &step = m_state.captureStep;

    int denseRings = (int)(r.numRings * r.sheetDensity);
    int ptsPerRing = r.numRadials * 3;
    int totalSteps = denseRings * ptsPerRing;
    if (step >= totalSteps) return true;

    float progress = (float)step / (float)totalSteps;
    float t = progress * (float)denseRings * TAU;
    float rBase = 0.03f + progress * 0.92f;

    /* Curvature (dome/bowl) */
    float curv = r.curvature * sinf(rBase * PI) * 0.08f;

    /* Dome bulge: threads bow OUTWARD (Neriene) */
    if (r.domeBulge) {
        float baseStep = TAU / (float)r.numRadials;
        float radPhase = fmodf(fmodf(t, TAU) + TAU, baseStep) / baseStep;
        applyDomeBulge(curv, rBase, radPhase, 0.1f);
    }

    /* Phase noise */
    float noiseFreq = 40.0f + std::abs(hashNoise(3)) * 60.0f;
    float phaseNoise = sinf(progress * noiseFreq) * 0.12f * (1.0f + hashNoise(step % 256) * 0.5f);
    t += phaseNoise;

    /* Lace multi-layer: composite wool noise (Amaurobiidae) */
    float woolNoise = 0.0f;
    if (r.laceLayers > 1) {
        int layer = step % r.laceLayers;
        woolNoise = hashNoise(step % 256) * 0.03f
                  + sinf(t * r.laceWoolFreq1 + layer * 2.1f) * 0.008f
                  + sinf(progress * r.laceWoolFreq2 + layer * 7.0f) * 0.012f;
        woolNoise *= rBase;
    }

    float wobble = sinf(progress * 50.0f) * 0.003f;
    float rVal = std::max(0.01f, rBase + wobble + curv + woolNoise);

    float x1 = rVal * cosf(t), y1 = rVal * sinf(t);

    float nextP = (float)(step + 1) / (float)totalSteps;
    float nextT = nextP * (float)denseRings * TAU + sinf(nextP * noiseFreq) * 0.12f;
    float nextR = std::max(0.01f, 0.03f + nextP * 0.92f + sinf(nextP * 50.0f) * 0.003f + r.curvature * sinf((0.03f + nextP * 0.92f) * PI) * 0.08f);
    float x2 = nextR * cosf(nextT), y2 = nextR * sinf(nextT);

    moveSpider(x1, y1);

    /* Cribellate gaps are rarer */
    float gapThresh = r.cribellate ? 0.96f : 0.88f;
    if (hashNoise((step + 50) % 256) < gapThresh) {
        addThread(x1, y1, x2, y2, ThreadType::CAPTURE, 0.5f, 0.6f);
    }

    /* Doily: second layer below (bowl & doily) */
    if (r.doilyLayer && step % 5 == 0) {
        float dR = rBase * 0.95f;
        float dOff = -0.12f; /* Below the bowl */
        addThread(dR * cosf(t) + hashNoise(step % 256) * 0.02f,
                  dR * sinf(t) + dOff,
                  dR * cosf(t + 0.3f) + hashNoise((step + 1) % 256) * 0.02f,
                  dR * sinf(t + 0.3f) + dOff,
                  ThreadType::CAPTURE, 0.3f, 0.5f);
    }

    step++;
    return step >= totalSteps;
}

/* ================================================================ */
/* BASE ALGORITHM: FUNNEL                                           */
/* ================================================================ */

bool WebBuilder::funnelFrame()
{
    const WebRecipe &r = m_state.recipe;
    int &idx = m_state.frameIndex;

    float angles[] = {0.4f, 1.8f, 3.5f, 5.2f};
    if (idx >= 4) return true;

    float a = angles[idx] + hashNoise(idx) * 0.3f;
    addThread(0.95f * cosf(a), 0.95f * sinf(a), 0, 0, ThreadType::FRAME, 0.5f, 1.0f);
    moveSpider(0, 0);
    idx++;
    return idx >= 4;
}

bool WebBuilder::funnelRadials()
{
    const WebRecipe &r = m_state.recipe;
    int &idx = m_state.radialIndex;
    if (idx >= r.numRadials) return true;

    float angle = ((float)idx / (float)r.numRadials) * TAU;
    float warp = hashNoise(idx) * 0.3f;
    addThread(0.08f * cosf(angle + warp * 0.5f), 0.08f * sinf(angle + warp * 0.5f),
              0.95f * cosf(angle + warp), 0.95f * sinf(angle + warp),
              ThreadType::RADIAL, 0.4f, 0.8f);
    moveSpider(0.08f * cosf(angle + warp * 0.5f), 0.08f * sinf(angle + warp * 0.5f));
    moveSpider(0.95f * cosf(angle + warp), 0.95f * sinf(angle + warp));
    idx++;
    return idx >= r.numRadials;
}

bool WebBuilder::funnelCaptureSpiral()
{
    const WebRecipe &r = m_state.recipe;
    int &step = m_state.captureStep;

    int denseRings = (int)(r.numRings * LEI);
    int totalSteps = denseRings * r.numRadials * 3;
    if (step >= totalSteps) return true;

    float progress = (float)step / (float)totalSteps;
    float t = progress * (float)denseRings * TAU;
    float rBase = 0.08f + progress * 0.87f;

    float wX = sinf(t * r.warpFreq + hashNoise(1) * 5.0f) * r.sagFactor * 0.12f;
    float wY = cosf(t * r.warpFreq * 0.7f + hashNoise(2) * 5.0f) * r.sagFactor * 0.10f;
    float rN = sinf(t * (float)r.numRadials + hashNoise(step % 256) * 2.0f) * 0.04f;
    float rVal = rBase + wX + wY + rN;

    float sing = std::min(1.0f, std::max(0.0f, (rVal - 0.02f) / 0.18f));
    sing = sing * sing * (3.0f - 2.0f * sing);
    rVal = std::max(0.01f, rVal * sing);

    float x1 = rVal * cosf(t), y1 = rVal * sinf(t);

    float nP = (float)(step + 1) / (float)totalSteps;
    float nT = nP * (float)denseRings * TAU;
    float nR = 0.08f + nP * 0.87f;
    nR += sinf(nT * r.warpFreq + hashNoise(1) * 5.0f) * r.sagFactor * 0.12f;
    nR += cosf(nT * r.warpFreq * 0.7f + hashNoise(2) * 5.0f) * r.sagFactor * 0.10f;
    float nS = std::min(1.0f, std::max(0.0f, (nR - 0.02f) / 0.18f));
    nS = nS * nS * (3.0f - 2.0f * nS);
    nR = std::max(0.01f, nR * nS);

    moveSpider(x1, y1);
    if (hashNoise((step + 50) % 256) < 0.80f)
        addThread(x1, y1, nR * cosf(nT), nR * sinf(nT), ThreadType::CAPTURE, 0.6f, 0.7f);

    step++;
    return step >= totalSteps;
}

/* ================================================================ */
/* BASE ALGORITHM: TUBE                                             */
/* ================================================================ */

bool WebBuilder::tubeFrame()
{
    const WebRecipe &r = m_state.recipe;
    int &idx = m_state.frameIndex;

    /* Draw tube walls */
    if (idx == 0) {
        float tw = r.tubeWidth;
        float tl = r.tubeLength;
        /* Left wall */
        addThread(-tw, -tl * 0.5f, -tw, tl * 0.5f, ThreadType::TUBE, 0.5f, 1.0f);
        /* Right wall */
        addThread(tw, -tl * 0.5f, tw, tl * 0.5f, ThreadType::TUBE, 0.5f, 1.0f);
        /* Top cap */
        if (r.sealedTube) addThread(-tw, tl * 0.5f, tw, tl * 0.5f, ThreadType::TUBE, 0.4f, 0.8f);
        /* Bottom (entrance) */
        addThread(-tw, -tl * 0.5f, tw, -tl * 0.5f, ThreadType::FRAME, 0.4f, 0.8f);
        moveSpider(0, -tl * 0.5f);

        /* Trapdoor */
        if (r.trapdoor) {
            float doorR = tw * 1.2f;
            for (int i = 0; i < 8; i++) {
                float a = (float)i * PI / 8.0f;
                addThread(doorR * cosf(a), -tl * 0.5f + doorR * sinf(a) * 0.3f,
                          doorR * cosf(a + PI / 8.0f), -tl * 0.5f + doorR * sinf(a + PI / 8.0f) * 0.3f,
                          ThreadType::FRAME, 0.5f, 0.9f);
            }
        }

        /* Bolas pendulum arc (Mastophora) */
        if (r.bolasPendulum) {
            /* Anchor bridge across top */
            float anchorA = hashNoise(0) * 0.3f;
            addThread(-0.9f * cosf(anchorA), 0.8f, 0.9f * cosf(anchorA), 0.8f,
                      ThreadType::FRAME, 0.6f, 1.0f);
            /* Drop thread */
            float dropA = anchorA + hashNoise(1) * 0.1f;
            addThread(0.0f, 0.8f, 0.0f, 0.15f, ThreadType::RADIAL, 0.5f, 0.8f);
            /* Pendulum swing arc with catenary droop */
            int nPts = 60;
            for (int p = 0; p < nPts - 1; p++) {
                float prog0 = (float)p / (float)nPts;
                float prog1 = (float)(p + 1) / (float)nPts;
                float swing0 = sinf(prog0 * PI) * r.bolasSwingRange;
                float swing1 = sinf(prog1 * PI) * r.bolasSwingRange;
                float droop0 = (1.0f - cosf(prog0 * PI)) * r.sagFactor * r.bolasDroopStrength;
                float droop1 = (1.0f - cosf(prog1 * PI)) * r.sagFactor * r.bolasDroopStrength;
                float bx0 = swing0, by0 = 0.15f - droop0;
                float bx1 = swing1, by1 = 0.15f - droop1;
                addThread(bx0, by0, bx1, by1, ThreadType::CAPTURE, 0.7f, 0.9f);
            }
            /* Giant globule at the bottom of the pendulum */
            float lowestY = 0.15f - r.sagFactor * r.bolasDroopStrength;
            addDewdrop(0.0f, lowestY, 14.0f, 0.9f);
            moveSpider(0.0f, 0.15f);
        }

        /* Purse tube: longitudinal threads along tube length */
        if (r.purseTube) {
            for (int lt = 0; lt < r.purseLongThreads; lt++) {
                float offset = ((float)lt / (float)r.purseLongThreads - 0.5f) * tw * 2.0f;
                float angle = r.purseTubeAngle + offset + hashNoise(lt + 2) * 0.02f;
                addThread(angle, -tl * 0.45f, angle, tl * 0.45f,
                          ThreadType::RADIAL, 0.4f, 0.7f);
            }
        }

        idx++;
    }

    /* Cross-bracing inside tube */
    if (idx > 0 && idx <= 6) {
        float tw = r.tubeWidth;
        float tl = r.tubeLength;
        float y = -tl * 0.5f + (float)idx / 7.0f * tl;
        addThread(-tw, y, tw, y + hashNoise(idx + 40) * 0.03f, ThreadType::CAPTURE, 0.35f, 0.6f);
        moveSpider(0, y);
        idx++;
        return idx > 6;
    }

    return true;
}

bool WebBuilder::tubeRadials()
{
    const WebRecipe &r = m_state.recipe;
    int &idx = m_state.radialIndex;

    /* Purse tube: circumferential rings around the tube body */
    if (r.purseTube) {
        int ringCount = r.numRings * r.purseRingDensity;
        if (idx >= ringCount) return true;

        float tw = r.tubeWidth;
        float tl = r.tubeLength;
        float progress = (float)idx / (float)ringCount;
        float ry = -tl * 0.45f + progress * tl * 0.9f;

        /* Elliptical cross-section ring: sin(phase) * tube_width */
        int ringSegs = r.purseLongThreads * 4;
        for (int s = 0; s < ringSegs; s++) {
            float phase0 = (float)s / (float)ringSegs;
            float phase1 = (float)(s + 1) / (float)ringSegs;
            float x0 = r.purseTubeAngle + sinf(phase0 * TAU) * tw;
            float x1 = r.purseTubeAngle + sinf(phase1 * TAU) * tw;
            float wobble = sinf(progress * 50.0f) * 0.003f;
            addThread(x0, ry + wobble, x1, ry + wobble,
                      ThreadType::CAPTURE, 0.4f, 0.6f);
        }
        moveSpider(r.purseTubeAngle, ry);
        idx++;
        return idx >= ringCount;
    }

    /* Standard triplines */
    if (idx >= r.numTriplines) return true;

    float baseAngle = ((float)idx / (float)r.numTriplines) * TAU;
    float jitter = hashNoise(idx + 10) * 0.08f;
    float angle = baseAngle + jitter;
    float tripLen = 0.5f + std::abs(hashNoise(idx + 20)) * 0.4f;

    float tl = r.tubeLength;
    float ox = 0.0f, oy = -tl * 0.5f;

    addThread(ox, oy,
              ox + tripLen * cosf(angle), oy + tripLen * sinf(angle) - 0.1f,
              ThreadType::TRIP, 0.4f, 0.7f);
    moveSpider(ox + tripLen * cosf(angle), oy + tripLen * sinf(angle) - 0.1f);

    idx++;
    return idx >= r.numTriplines;
}

/* ================================================================ */
/* GEOMETRY HELPERS                                                 */
/* ================================================================ */

void WebBuilder::addThread(float x1, float y1, float x2, float y2,
                           ThreadType type, float alpha, float width) {
    m_state.threads.push_back({x1, y1, x2, y2, type, alpha, width});
    m_state.threadMateria.push_back(baseMateria(type));
}

aranea::SilkMateria WebBuilder::baseMateria(ThreadType type) const {
    auto material = isViscidThread(type) ? aranea::SILK_VISCID_DEFAULT : aranea::SILK_DRAGLINE_DEFAULT;
    material.humidityRelaxation = m_humidity;
    return material;
}

void WebBuilder::setHumidity(float relaxation) {
    m_humidity = std::clamp(relaxation, 0.0f, 1.0f);
    updateMateria();
}

void WebBuilder::snipThread(int index) {
    if (m_state.phase != BuildPhase::COMPLETE || index < 0 || size_t(index) >= m_state.threads.size()) return;
    auto &cuts = m_state.damagedIndices;
    const auto position = std::lower_bound(cuts.begin(), cuts.end(), index);
    if (position != cuts.end() && *position == index) return;
    cuts.insert(position, index);
    updateMateria();
}

void WebBuilder::restoreThreads() {
    m_state.damagedIndices.clear();
    updateMateria();
}

void WebBuilder::updateMateria() {
    for (size_t i = 0; i < m_state.threads.size(); ++i)
        m_state.threadMateria[i] = baseMateria(m_state.threads[i].type);

    if (m_state.damagedIndices.empty()) {
        emit damageChanged(0, 0.0f, true);
    } else {
        const auto result = aranea::ResiliensSolver::applyDamage(
            m_state.threads, m_state.threadMateria, m_state.damagedIndices);
        // Above the ceiling cuts still sever silk, even though compensation stops.
        for (int index : m_state.damagedIndices) m_state.threadMateria[index].prestress = 0.0f;
        emit damageChanged(result.damagedCount, result.damageFraction, result.adjusted);
    }
    emit webUpdated();
}

void WebBuilder::addDewdrop(float x, float y, float size, float alpha) {
    m_state.dewdrops.push_back({x, y, size, alpha});
}

void WebBuilder::moveSpider(float x, float y) {
    const float dx = x - m_state.spider.x;
    const float dy = y - m_state.spider.y;
    if (dx * dx + dy * dy > 1e-8f)
        m_state.spider.angle = std::atan2(dy, dx);
    m_state.spider.x = x; m_state.spider.y = y; m_state.spider.visible = true;
}

void WebBuilder::applyLadderDistort(float &x, float &y) const {
    /* Compress X-axis and clip -- produces the elongated ladder shape.
       Matches Python _ladder_distort: x *= compress, clip to [-limit, limit],
       then reconstruct polar from cartesian. */
    const WebRecipe &r = m_state.recipe;
    if (!r.ladderDistort) return;
    x *= r.ladderXCompress;
    x = std::max(-r.ladderXLimit, std::min(r.ladderXLimit, x));
}

void WebBuilder::applyDomeBulge(float &rFinal, float rBase, float radialPhase,
                                float innerR) const {
    /* Inverted sag: threads bow OUTWARD instead of inward.
       Python: dome_bulge = sag * 1.5 * mid^2 * smoothstep(0.1, 0.6, r) */
    const WebRecipe &r = m_state.recipe;
    if (!r.domeBulge) return;
    float mid = sinf(radialPhase * PI);
    float bulge = r.sagFactor * r.domeBulgeStrength * mid * mid;
    float smooth = std::min(1.0f, std::max(0.0f, (rBase - 0.1f) / 0.5f));
    smooth = smooth * smooth * (3.0f - 2.0f * smooth);
    rFinal += bulge * 0.12f * smooth; /* ADD not subtract -- outward */
}

float WebBuilder::catenarySag(float span, float t) const {
    float mid = sinf(t * PI);
    return m_state.recipe.sagFactor * mid * mid * span * 0.5f;
}

float WebBuilder::hashNoise(int index) const {
    if (m_noise.empty()) return 0.0f;
    return m_noise[((index % 256) + 256) % 256];
}
