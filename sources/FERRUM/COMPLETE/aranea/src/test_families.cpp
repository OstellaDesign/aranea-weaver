/*
 * TEST FAMILIES -- Quick validation of all 30 web family recipes.
 * Builds each family, runs construction to completion, checks sanity.
 * Optional PNG renders are written only when --render-dir <path> is supplied.
 *
 * Usage: aranea_test.exe (30 fresh families plus reusable-builder checks)
 */

#include <QApplication>
#include <QCoreApplication>
#include <QImage>
#include <QPainter>
#include <QDir>
#include <QCryptographicHash>
#include <QStringList>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <memory>
#include <cstring>
#include <type_traits>
#include "web_types.h"
#include "web_builder.h"
#include "weaver_propagatio.h"
#include "weaver_resiliens.h"

static constexpr int IMG_SIZE = 512;
static constexpr int MAX_TICKS = 50000;

/* Render a completed web state to a QImage */
static QImage renderWebToImage(const WebState &state, const WebRecipe &r)
{
    QImage img(IMG_SIZE, IMG_SIZE, QImage::Format_ARGB32);
    img.fill(QColor(5, 4, 4)); /* STYGIAN */

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);

    /* Auto-fit-to-bounds: compute the actual extent of the thread soup
       and choose scale+center so it fits well within the image with a
       small margin. Eliminates cropping regardless of hubOffset or
       envelope aspect. */
    float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
    for (const auto &t : state.threads) {
        if (std::isnan(t.x1) || std::isnan(t.x2) ||
            std::isnan(t.y1) || std::isnan(t.y2)) continue;
        minX = std::min({minX, t.x1, t.x2});
        maxX = std::max({maxX, t.x1, t.x2});
        minY = std::min({minY, t.y1, t.y2});
        maxY = std::max({maxY, t.y1, t.y2});
    }
    /* Fallback bounds if no threads (degenerate web) */
    if (minX > maxX) { minX = -1.0f; maxX = 1.0f; minY = -1.0f; maxY = 1.0f; }

    const float worldW = std::max(1e-3f, maxX - minX);
    const float worldH = std::max(1e-3f, maxY - minY);
    const float marginPx = IMG_SIZE * 0.08f;   /* 8% margin on each side */
    const float usableW = IMG_SIZE - 2.0f * marginPx;
    const float usableH = IMG_SIZE - 2.0f * marginPx;
    const float scale = std::min(usableW / worldW, usableH / worldH);
    /* Center the world bbox in the image */
    const float wcx = 0.5f * (minX + maxX);
    const float wcy = 0.5f * (minY + maxY);
    const float cx = IMG_SIZE * 0.5f - wcx * scale;
    const float cy = IMG_SIZE * 0.5f + wcy * scale; /* + because we flip Y */

    auto toX = [&](float x) { return cx + x * scale; };
    auto toY = [&](float y) { return cy - y * scale; }; /* Flip Y */

    /* Draw threads */
    for (const auto &t : state.threads) {
        int alpha = (int)(t.alpha * 255.0f);
        QColor col;
        switch (t.type) {
        case ThreadType::FRAME:
            col = QColor((int)(r.c2r * 115), (int)(r.c2g * 115), (int)(r.c2b * 115), alpha);
            break;
        case ThreadType::RADIAL:
            col = QColor((int)(r.c1r * 100 + r.c2r * 50), (int)(r.c1g * 100 + r.c2g * 50),
                         (int)(r.c1b * 100 + r.c2b * 50), alpha);
            break;
        case ThreadType::AUX_SPIRAL:
            col = QColor((int)(r.c2r * 65), (int)(r.c2g * 65), (int)(r.c2b * 65), alpha);
            break;
        case ThreadType::CAPTURE:
            col = QColor((int)(r.c1r * 255), (int)(r.c1g * 255), (int)(r.c1b * 255), alpha);
            break;
        case ThreadType::SIGNAL:
            col = QColor(230, 194, 90, alpha); /* OPHANIM */
            break;
        case ThreadType::STABILIMENTUM:
            col = QColor(255, 255, 255, alpha / 2);
            break;
        case ThreadType::GUMFOOT:
            col = QColor((int)(r.c1r * 180), (int)(r.c1g * 180), (int)(r.c1b * 180), alpha);
            break;
        default:
            col = QColor((int)(r.c1r * 200), (int)(r.c1g * 200), (int)(r.c1b * 200), alpha);
            break;
        }
        p.setPen(QPen(col, std::max(0.5f, t.width * 0.8f)));
        p.drawLine(QPointF(toX(t.x1), toY(t.y1)), QPointF(toX(t.x2), toY(t.y2)));
    }

    /* Draw dewdrops */
    for (const auto &d : state.dewdrops) {
        QColor col((int)(r.c1r * 255), (int)(r.c1g * 255), (int)(r.c1b * 255),
                   (int)(d.alpha * 200));
        p.setPen(Qt::NoPen);
        p.setBrush(col);
        p.drawEllipse(QPointF(toX(d.x), toY(d.y)), d.size * 0.5f, d.size * 0.5f);
    }

    /* Label */
    int fi = (int)state.family;
    const char *name = (fi >= 0 && fi < NUM_WEB_FAMILIES) ? FAMILY_INFO[fi].name : "?";
    p.setPen(QColor(200, 190, 200));
    p.setFont(QFont("Inter", 10, QFont::Bold));
    p.drawText(10, 20, QString("[%1] %2").arg(fi, 2, 10, QChar('0')).arg(name));
    p.setFont(QFont(QStringList{QStringLiteral("JetBrains Mono"), QStringLiteral("Consolas")}, 8));
    p.setPen(QColor(120, 113, 120));
    p.drawText(10, 36, QString("threads: %1  dew: %2  radials: %3  rings: %4")
               .arg(state.threads.size()).arg(state.dewdrops.size())
               .arg(r.numRadials).arg(r.numRings));

    p.end();
    return img;
}

/* Force a specific family by finding a seed that hashes to it */
static QString findSeedForFamily(WebFamily target)
{
    /* Brute force: try seeds until we hit the target family */
    for (int i = 0; i < 10000; i++) {
        QString seed = QString("TEST_%1_%2").arg((int)target).arg(i);
        QByteArray hash = QCryptographicHash::hash(seed.toUtf8(), QCryptographicHash::Sha256);
        QByteArray hex = hash.toHex();
        bool ok;
        uint32_t hv = QString::fromLatin1(hex.mid(0, 2)).toUInt(&ok, 16);

        /* Replicate the family selection logic */
        WebFamily got;
        uint8_t b = hv & 0xFF;
        if      (b <  22) got = WebFamily::ORB_CLASSIC;
        else if (b <  38) got = WebFamily::ORB_CRIBELLATE;
        else if (b <  52) got = WebFamily::ORB_HORIZONTAL;
        else if (b <  64) got = WebFamily::ORB_GOLDEN;
        else if (b <  76) got = WebFamily::ORB_MISSING_SECTOR;
        else if (b <  86) got = WebFamily::ORB_LADDER;
        else if (b <  96) got = WebFamily::ORB_DECORATED;
        else if (b < 104) got = WebFamily::ORB_CONE;
        else if (b < 114) got = WebFamily::ORB_TRIANGLE;
        else if (b < 122) got = WebFamily::ORB_NET_CAST;
        else if (b < 128) got = WebFamily::ORB_BOLAS;
        else if (b < 134) got = WebFamily::ORB_PSEUDO;
        else if (b < 146) got = WebFamily::SHEET_FLAT;
        else if (b < 154) got = WebFamily::SHEET_BOWL_DOILY;
        else if (b < 162) got = WebFamily::SHEET_DOME;
        else if (b < 170) got = WebFamily::SHEET_TENT;
        else if (b < 184) got = WebFamily::TANGLE_GUMFOOT;
        else if (b < 194) got = WebFamily::TANGLE_SPACE;
        else if (b < 202) got = WebFamily::TANGLE_SCAFFOLD;
        else if (b < 214) got = WebFamily::FUNNEL_SHEET;
        else if (b < 222) got = WebFamily::FUNNEL_CRIBELLATE;
        else if (b < 228) got = WebFamily::TUBE_PURSE;
        else if (b < 234) got = WebFamily::TUBE_TRIPLINE;
        else if (b < 240) got = WebFamily::TUBE_TRAPDOOR;
        else if (b < 246) got = WebFamily::LACE_WALL;
        else if (b < 250) got = WebFamily::LACE_LEAF;
        else if (b < 252) got = WebFamily::SOCIAL_COLONY;
        else if (b < 253) got = WebFamily::SPECIAL_WOOLLY;
        else if (b < 254) got = WebFamily::SPECIAL_AQUATIC;
        else              got = WebFamily::SPECIAL_DRAGLINE;

        if (got == target) return seed;
    }
    return QString("FALLBACK_%1").arg((int)target);
}

/* The studio reuses one builder. Fresh-per-family tests cannot detect recipe
   modifiers leaking from a previous seed into the next web. Compare actual
   completed production states, field by field (never struct padding). */
struct StateComparison {
    size_t differences = 0;
    QStringList firstDifferences;
    QByteArray expectedData = QByteArrayLiteral("aranea-state-v1\n");
    QByteArray actualData = QByteArrayLiteral("aranea-state-v1\n");

    template<class T>
    static void appendScalar(QByteArray& data, const T& value) {
        quint64 bits;
        if constexpr (std::is_floating_point<T>::value) {
            static_assert(sizeof(T) == sizeof(quint32), "Fixture scalar must be a float");
            quint32 floatBits;
            std::memcpy(&floatBits, &value, sizeof(floatBits));
            bits = floatBits;
        } else {
            bits = static_cast<quint64>(value);
        }
        // Explicit scalar bytes only: no native endianness or struct padding.
        for (int shift = 56; shift >= 0; shift -= 8)
            data.append(char((bits >> shift) & 0xff));
    }

    template<class T>
    void field(const T& expected, const T& actual, const char* name,
               qint64 index = -1) {
        appendScalar(expectedData, expected);
        appendScalar(actualData, actual);
        if (expected == actual) return;
        ++differences;
        if (firstDifferences.size() < 8) {
            QString label = QString::fromLatin1(name);
            if (index >= 0) label += QString("[%1]").arg(index);
            firstDifferences.append(label);
        }
    }
};

static StateComparison compareStates(const WebState& expected,
                                     const WebState& actual)
{
    StateComparison result;
    const auto& a = expected.recipe;
    const auto& b = actual.recipe;
#define RECIPE_FIELD(name) result.field(a.name, b.name, "recipe." #name)
    RECIPE_FIELD(algorithm);
    RECIPE_FIELD(envelopeAspect); RECIPE_FIELD(sectorAngle); RECIPE_FIELD(sectorOffset);
    RECIPE_FIELD(hubOffsetX); RECIPE_FIELD(hubOffsetY);
    RECIPE_FIELD(conePull); RECIPE_FIELD(conePullStrength);
    RECIPE_FIELD(numRadials); RECIPE_FIELD(radialJitter);
    RECIPE_FIELD(subsidiaryRadii); RECIPE_FIELD(subsidiaryCount);
    RECIPE_FIELD(numRings); RECIPE_FIELD(sagFactor); RECIPE_FIELD(spiralRate);
    RECIPE_FIELD(cribellate); RECIPE_FIELD(anomalyRate); RECIPE_FIELD(freeZoneRadius);
    RECIPE_FIELD(missingSector); RECIPE_FIELD(missingSectorAngle);
    RECIPE_FIELD(missingSectorWidth); RECIPE_FIELD(signalThread);
    RECIPE_FIELD(stabilimentum); RECIPE_FIELD(stabilimentumType);
    RECIPE_FIELD(ladderDistort); RECIPE_FIELD(ladderXCompress); RECIPE_FIELD(ladderXLimit);
    RECIPE_FIELD(domeBulge); RECIPE_FIELD(domeBulgeStrength);
    RECIPE_FIELD(bolasPendulum); RECIPE_FIELD(bolasSwingRange); RECIPE_FIELD(bolasDroopStrength);
    RECIPE_FIELD(purseTube); RECIPE_FIELD(purseTubeAngle);
    RECIPE_FIELD(purseLongThreads); RECIPE_FIELD(purseRingDensity);
    RECIPE_FIELD(laceLayers); RECIPE_FIELD(laceWoolFreq1); RECIPE_FIELD(laceWoolFreq2);
    RECIPE_FIELD(sheetDensity); RECIPE_FIELD(knockdownThreads);
    RECIPE_FIELD(curvature); RECIPE_FIELD(doilyLayer);
    RECIPE_FIELD(numAnchors); RECIPE_FIELD(numJunctions); RECIPE_FIELD(connectionDensity);
    RECIPE_FIELD(gumfootLines); RECIPE_FIELD(gumfootCount); RECIPE_FIELD(tangledepth);
    RECIPE_FIELD(tubeWidth); RECIPE_FIELD(tubeLength); RECIPE_FIELD(numTriplines);
    RECIPE_FIELD(trapdoor); RECIPE_FIELD(sealedTube);
    RECIPE_FIELD(funnelWidth); RECIPE_FIELD(funnelDepth); RECIPE_FIELD(warpFreq);
    RECIPE_FIELD(c1r); RECIPE_FIELD(c1g); RECIPE_FIELD(c1b);
    RECIPE_FIELD(c2r); RECIPE_FIELD(c2g); RECIPE_FIELD(c2b);
#undef RECIPE_FIELD
    result.field(expected.family, actual.family, "family");
    result.field(expected.phase, actual.phase, "phase");
    result.field(expected.radialAngles.size(), actual.radialAngles.size(), "radialAngles.size");
    for (size_t i = 0; i < std::min(expected.radialAngles.size(), actual.radialAngles.size()); ++i)
        result.field(expected.radialAngles[i], actual.radialAngles[i], "radialAngles", qint64(i));
    result.field(expected.threads.size(), actual.threads.size(), "threads.size");
    for (size_t i = 0; i < std::min(expected.threads.size(), actual.threads.size()); ++i) {
        const auto& a = expected.threads[i];
        const auto& b = actual.threads[i];
#define THREAD_FIELD(name) result.field(a.name, b.name, "threads." #name, qint64(i))
        THREAD_FIELD(x1); THREAD_FIELD(y1); THREAD_FIELD(x2); THREAD_FIELD(y2);
        THREAD_FIELD(type); THREAD_FIELD(alpha); THREAD_FIELD(width);
#undef THREAD_FIELD
    }
    result.field(expected.dewdrops.size(), actual.dewdrops.size(), "dewdrops.size");
    for (size_t i = 0; i < std::min(expected.dewdrops.size(), actual.dewdrops.size()); ++i) {
        const auto& a = expected.dewdrops[i];
        const auto& b = actual.dewdrops[i];
#define DEWDROP_FIELD(name) result.field(a.name, b.name, "dewdrops." #name, qint64(i))
        DEWDROP_FIELD(x); DEWDROP_FIELD(y); DEWDROP_FIELD(size); DEWDROP_FIELD(alpha);
#undef DEWDROP_FIELD
    }
    result.field(expected.spider.x, actual.spider.x, "spider.x");
    result.field(expected.spider.y, actual.spider.y, "spider.y");
    result.field(expected.spider.angle, actual.spider.angle, "spider.angle");
    result.field(expected.spider.visible, actual.spider.visible, "spider.visible");
    return result;
}

static void printFreshFingerprint(const QString& seed, const WebState& state)
{
    const StateComparison compared = compareStates(state, state);
    const QByteArray fingerprint = QCryptographicHash::hash(
        compared.expectedData, QCryptographicHash::Sha256).toHex();
    std::printf("RECIPE_FRESH_STATE seed=%s family=%d threads=%zu dewdrops=%zu sha256=%s\n",
                seed.toUtf8().constData(), int(state.family), state.threads.size(),
                state.dewdrops.size(), fingerprint.constData());
}

static bool finishSeed(WebBuilder& builder, const QString& seed, WebFamily family)
{
    builder.buildWeb(seed);
    int ticks = 0;
    while (builder.state().phase != BuildPhase::COMPLETE && ticks < MAX_TICKS) {
        QMetaObject::invokeMethod(&builder, "tick", Qt::DirectConnection);
        ++ticks;
    }
    return builder.state().phase == BuildPhase::COMPLETE && builder.family() == family;
}

static int checkRecipeReuse()
{
    struct Case { const char* name; WebFamily previous; WebFamily target; };
    const Case cases[] = {
        {"ladder_to_classic", WebFamily::ORB_LADDER, WebFamily::ORB_CLASSIC},
        {"dome_to_flat", WebFamily::SHEET_DOME, WebFamily::SHEET_FLAT},
        {"lace_to_leaf", WebFamily::LACE_WALL, WebFamily::LACE_LEAF},
        {"purse_to_tripline", WebFamily::TUBE_PURSE, WebFamily::TUBE_TRIPLINE},
        {"bolas_to_tripline", WebFamily::ORB_BOLAS, WebFamily::TUBE_TRIPLINE},
        {"missing_sector_to_classic", WebFamily::ORB_MISSING_SECTOR, WebFamily::ORB_CLASSIC}
    };
    int failed = 0, setupFailed = 0, passed = 0;
    for (const auto& test : cases) {
        const bool explicitLadder = test.previous == WebFamily::ORB_LADDER;
        const QString previousSeed = explicitLadder ? QStringLiteral("TEST_5_18")
                                                    : findSeedForFamily(test.previous);
        const QString targetSeed = explicitLadder ? QStringLiteral("TEST_0_0")
                                                  : findSeedForFamily(test.target);
        WebBuilder fresh, reused;
        fresh.setSpeedMode(SpeedMode::TURBO);
        reused.setSpeedMode(SpeedMode::TURBO);
        if (!finishSeed(fresh, targetSeed, test.target) ||
            !finishSeed(reused, previousSeed, test.previous) ||
            !finishSeed(reused, targetSeed, test.target)) {
            ++setupFailed;
            std::printf("RECIPE_REUSE_SETUP: FAIL %s (completion/family)\n", test.name);
            continue;
        }
        if (explicitLadder) printFreshFingerprint(targetSeed, fresh.state());
        const StateComparison result = compareStates(fresh.state(), reused.state());
        const bool ok = result.differences == 0;
        if (ok) ++passed; else ++failed;
        std::printf("RECIPE_REUSE_CASE %s %s previous=%s target=%s differences=%zu first=%s\n",
                    test.name, ok ? "PASS" : "FAIL",
                    previousSeed.toUtf8().constData(), targetSeed.toUtf8().constData(),
                    result.differences, result.firstDifferences.join(", ").toUtf8().constData());
    }
    // These seeds populate their recipe again after assigning hash colors.
    // Root's before/after receipts compare these fingerprints to ensure a
    // reset at the new-web boundary does not change fresh special-seed output.
    const struct { const char* seed; WebFamily family; } named[] = {
        {"NEPHILA", WebFamily::ORB_GOLDEN},
        {"ZYGIELLA", WebFamily::ORB_MISSING_SECTOR},
        {"WIDOW", WebFamily::TANGLE_GUMFOOT}
    };
    for (const auto& test : named) {
        WebBuilder fresh;
        fresh.setSpeedMode(SpeedMode::TURBO);
        const QString seed = QString::fromLatin1(test.seed);
        if (!finishSeed(fresh, seed, test.family)) {
            ++setupFailed;
            std::printf("RECIPE_REUSE_SETUP: FAIL fresh %s (completion/family)\n", test.seed);
        } else {
            printFreshFingerprint(seed, fresh.state());
        }
    }
    if (failed)
        std::printf("RECIPE_REUSE_REGRESSION: FAIL (%d completed state comparisons differ)\n", failed);
    else if (!setupFailed)
        std::printf("RECIPE_REUSE_REGRESSION: PASS (%d/6 deterministic sequences)\n", passed);
    return failed + setupFailed;
}

static bool checkWebPhysics() {
    using namespace aranea;
    auto fail = [](const char* step) {
        std::fprintf(stderr, "Web physics failed at %s\n", step);
        return false;
    };
    const QString seed = findSeedForFamily(WebFamily::TUBE_TRIPLINE);
    WebBuilder builder;
    if (!finishSeed(builder, seed, WebFamily::TUBE_TRIPLINE)) return fail("setup");
    const auto &state = builder.state();
    if (state.threads.size() < 4 || state.threads.size() != state.threadMateria.size()) return fail("material alignment");
    const auto dry = state.threadMateria;
    for (size_t i = 0; i < state.threads.size(); ++i) {
        const auto expected = isViscidThread(state.threads[i].type) ? SilkMateria::Kind::VISCID : SilkMateria::Kind::DRAGLINE;
        if (dry[i].kind != expected) return fail("material assignment");
    }
    builder.setHumidity(0.45f);
    const auto wet = state.threadMateria;
    if (widthModifier(wet.front()) <= widthModifier(dry.front())
        || PropagatioEngine::sagMultiplier(2.0f, ThreadType::GUMFOOT, wet.front())
               <= PropagatioEngine::sagMultiplier(2.0f, ThreadType::FRAME, wet.front())
        || !Vibratio::isPreyEvent(80.0f, 0.17f) || Vibratio::isPreyEvent(3.0f, 0.17f)) return fail("humidity, drag and frequency response");

    builder.snipThread(0);
    const auto once = state.threadMateria;
    builder.snipThread(0);
    builder.setHumidity(0.45f);
    int compensated = 0;
    for (size_t i = 1; i < once.size(); ++i) {
        if (once[i].prestress > wet[i].prestress) ++compensated;
    }
    if (state.damagedIndices.size() != 1 || once.front().prestress != 0.0f || compensated != 4)
        return fail("first cut and four compensated neighbors");
    for (size_t i = 0; i < once.size(); ++i) {
        if (state.threadMateria[i].prestress != once[i].prestress) return fail("idempotent cut");
    }

    const int beyondCeiling = int(state.threads.size() * ResiliensSolver::kDamageCeiling) + 1;
    for (int index = 1; index < beyondCeiling; ++index) builder.snipThread(index);
    for (size_t i = 0; i < wet.size(); ++i) {
        const float expected = int(i) < beyondCeiling ? 0.0f : wet[i].prestress;
        if (state.threadMateria[i].prestress != expected) return fail("compensation ceiling");
    }
    builder.restoreThreads();
    if (!state.damagedIndices.empty() || state.threadMateria.front().prestress != wet.front().prestress)
        return fail("repair");
    builder.snipThread(0);
    const bool rebuilt = finishSeed(builder, seed, WebFamily::TUBE_TRIPLINE) && state.damagedIndices.empty()
        && state.threadMateria.front().humidityRelaxation == 0.45f
        && std::isfinite(state.spider.angle);
    return rebuilt || fail("new web reset");
}

int main(int argc, char *argv[])
{
    /* The canonical CTest is geometry-only. Constructing QApplication in
     * that path can block behind a platform-plugin error dialog on a clean
     * headless machine, even though no window or painter is used. Keep GUI
     * initialization only for the explicit render mode. */
    bool needsGui = false;
    for (int i = 1; i < argc; ++i)
        if (QString::fromLocal8Bit(argv[i]) == "--render-dir") needsGui = true;
    std::unique_ptr<QCoreApplication> app;
    if (needsGui) app = std::make_unique<QApplication>(argc, argv);
    else          app = std::make_unique<QCoreApplication>(argc, argv);

    QString outDir;
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == "--render-dir" && i + 1 < argc)
            outDir = QString::fromLocal8Bit(argv[++i]);
        else if (arg != "--no-render") {
            std::fprintf(stderr, "Unknown argument: %s\n", arg.toUtf8().constData());
            return 2;
        }
    }
    if (!outDir.isEmpty() && !QDir().mkpath(outDir)) {
        std::fprintf(stderr, "Cannot create render directory: %s\n",
                     outDir.toUtf8().constData());
        return 2;
    }

    int passed = 0, failed = 0;

    for (int fi = 0; fi < NUM_WEB_FAMILIES; fi++) {
        WebFamily fam = (WebFamily)fi;
        const char *name = FAMILY_INFO[fi].name;

        /* Find a seed that produces this family */
        QString seed = findSeedForFamily(fam);

        /* Build the web synchronously */
        WebBuilder builder;
        builder.setSpeedMode(SpeedMode::TURBO);
        builder.buildWeb(seed);

        /* Run ticks until complete or timeout */
        int ticks = 0;
        while (builder.state().phase != BuildPhase::COMPLETE && ticks < MAX_TICKS) {
            /* Manually invoke the timer callback */
            QMetaObject::invokeMethod(&builder, "tick", Qt::DirectConnection);
            ticks++;
        }

        const WebState &st = builder.state();
        const WebRecipe &r = st.recipe;
        bool complete = (st.phase == BuildPhase::COMPLETE);

        /* Sanity checks */
        bool hasThreads = st.threads.size() > 0;
        bool correctFamily = (st.family == fam);

        /* Check for NaN/Inf in coordinates */
        bool validCoords = true;
        int nanCount = 0;
        float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
        for (const auto &t : st.threads) {
            if (std::isnan(t.x1) || std::isnan(t.y1) || std::isnan(t.x2) || std::isnan(t.y2) ||
                std::isinf(t.x1) || std::isinf(t.y1) || std::isinf(t.x2) || std::isinf(t.y2)) {
                validCoords = false;
                nanCount++;
            } else {
                minX = std::min({minX, t.x1, t.x2});
                maxX = std::max({maxX, t.x1, t.x2});
                minY = std::min({minY, t.y1, t.y2});
                maxY = std::max({maxY, t.y1, t.y2});
            }
        }

        /* Check bounds (should be roughly in [-1.5, 1.5]) */
        bool inBounds = (maxX < 2.0f && minX > -2.0f && maxY < 2.0f && minY > -2.0f);

        bool ok = complete && hasThreads && correctFamily && validCoords && inBounds;

        printf("[%02d] %-20s seed=%-25s threads=%5zu dew=%3zu ticks=%5d %s%s%s%s%s %s\n",
               fi, name, seed.toUtf8().constData(),
               st.threads.size(), st.dewdrops.size(), ticks,
               complete ? "" : "INCOMPLETE ",
               hasThreads ? "" : "NO_THREADS ",
               correctFamily ? "" : "WRONG_FAMILY ",
               validCoords ? "" : (QString("NAN(%1) ").arg(nanCount).toUtf8().constData()),
               inBounds ? "" : "OUT_OF_BOUNDS ",
               ok ? "[PASS]" : "[FAIL]");

        if (ok) passed++; else failed++;

        if (!outDir.isEmpty()) {
            QImage img = renderWebToImage(st, r);
            QString filename = QString("%1/%2_%3.png")
                .arg(outDir)
                .arg(fi, 2, 10, QChar('0'))
                .arg(QString(name).replace(" ", "_").replace("/", "_").replace("&", "AND"));
            if (!img.save(filename, "PNG")) {
                std::fprintf(stderr, "Failed to save render: %s\n",
                             filename.toUtf8().constData());
                ++failed;
            }
        }
    }

    printf("\n=== RESULTS: %d / %d PASSED ===\n", passed, NUM_WEB_FAMILIES);
    if (failed > 0) printf("    %d FAILED\n", failed);

    const int reuseFailures = checkRecipeReuse();
    const bool physicsOk = checkWebPhysics();
    std::printf("WEB_PHYSICS: %s\n", physicsOk ? "PASS" : "FAIL");
    return (failed > 0 || reuseFailures > 0 || !physicsOk) ? 1 : 0;
}
