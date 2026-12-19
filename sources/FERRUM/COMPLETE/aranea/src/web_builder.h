/*
 * WEB BUILDER -- Recipe-driven spider agent behavioral simulation
 * 30 web families constructed via 5 base algorithms + parameter modifiers.
 * Hash Diviner maps any text seed to a unique WebRecipe.
 *
 * ARMISTICE Protocol // RETICULUM // THE WEB
 * AUTHOR: Star Seeker
 */

#pragma once

#include <QObject>
#include <QTimer>
#include <QString>
#include <QByteArray>
#include <vector>
#include <random>
#include "web_types.h"

/* ---- Speed mode ---- */
enum class SpeedMode : int {
    NORMAL = 0,      /* ~20-30 sec */
    TURBO  = 1       /* ~3-5 sec */
};

static const char *SPEED_NAMES[] = { "NORMAL", "TURBO" };

class WebBuilder : public QObject {
    Q_OBJECT
public:
    explicit WebBuilder(QObject *parent = nullptr);

    void buildWeb(const QString &seed);
    void stop();
    void setHumidity(float relaxation);
    void snipThread(int index);
    void restoreThreads();

    const WebState &state() const { return m_state; }
    const WebRecipe &recipe() const { return m_state.recipe; }
    WebFamily family() const { return m_state.family; }

    void setSpeedMode(SpeedMode mode);
    SpeedMode speedMode() const { return m_speedMode; }
    float estimatedBuildTime() const;

signals:
    void webUpdated();
    void buildComplete();
    void damageChanged(int count, float fraction, bool compensated);
    void paramsChanged(WebFamily family, const WebRecipe &recipe, const QString &hashHex);

private slots:
    void tick();

private:
    /* Hash Diviner -> family + recipe */
    void deriveRecipe(const QString &seed);
    WebFamily familyFromHash(uint32_t hashVal) const;
    void populateRecipe(WebFamily family, float alpha, float mu, float eps, float zoom);

    /* Phase dispatchers */
    bool buildFrame();
    bool buildRadials();
    bool buildAuxSpiral();
    bool buildCaptureSpiral();
    bool buildFinishing();

    /* Base algorithm: ORB */
    bool orbFrame();
    bool orbRadials();
    bool orbAuxSpiral();
    bool orbCaptureSpiral();
    bool orbFinishing();

    /* Base algorithm: TANGLE */
    bool tangleFrame();
    bool tangleRadials();

    /* Base algorithm: SHEET */
    bool sheetFrame();
    bool sheetRadials();
    bool sheetCaptureSpiral();

    /* Base algorithm: FUNNEL */
    bool funnelFrame();
    bool funnelRadials();
    bool funnelCaptureSpiral();

    /* Base algorithm: TUBE */
    bool tubeFrame();
    bool tubeRadials();

    /* Geometry helpers */
    void addThread(float x1, float y1, float x2, float y2,
                   ThreadType type, float alpha = 0.9f, float width = 1.0f);
    void addDewdrop(float x, float y, float size, float alpha = 0.6f);
    void moveSpider(float x, float y);
    void updateMateria();
    aranea::SilkMateria baseMateria(ThreadType type) const;
    float m_humidity = 0.0f;
    void applyLadderDistort(float &x, float &y) const;
    void applyDomeBulge(float &rFinal, float rBase, float radialPhase, float innerR) const;
    float catenarySag(float span, float t) const;
    float hashNoise(int index) const;
    int stepsPerTick() const;
    void applyAdaptivePacing();   /* recompute tick interval + spt for current recipe */

    WebState m_state;
    QTimer m_timer;
    SpeedMode m_speedMode = SpeedMode::NORMAL;
    int m_stepsPerTick = 1;       /* cached by applyAdaptivePacing() */

    /* Hash-derived noise */
    std::vector<float> m_noise;
    QByteArray m_hashBytes;
    QString m_hashHex;
    std::mt19937 m_rng;

    /* Construction temporaries */
    float m_auxSpiralAngle = 0.0f;
    float m_auxSpiralRadius = 0.0f;
    float m_captureAngle = 0.0f;

    /* Bundling state (Zschokke 1995) */
    int m_bundleLoopsRemaining = 0;
    int m_bundleAuxLoopIdx = 0;
    float m_bundleTargetR = 0.0f;
    std::vector<float> m_auxLoopRadii;
    bool m_captureAttachPause = false;

    /* Exit-radius ordering */
    std::vector<int> m_radialBuildOrder;

    /* Tangle-specific */
    struct TangleNode { float x, y, z; };
    std::vector<TangleNode> m_tangleAnchors;
    std::vector<TangleNode> m_tangleJunctions;
    int m_tangleEdgeIndex = 0;
    int m_tangleTotalEdges = 0;
};
