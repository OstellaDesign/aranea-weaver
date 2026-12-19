/*
 * WEB CANVAS -- Silk-rendered spider web visualization
 * Multi-pass glow, fresnel fade, iridescent hue shift, time-based shimmer.
 * Three rendering layers: outer bloom, mid haze, inner core.
 *
 * ARMISTICE Protocol // RETICULUM // THE WEB
 * AUTHOR: Star Seeker
 */

#pragma once

#include <QWidget>
#include <QElapsedTimer>
#include <QTimer>
#include <QColor>
#include <QPixmap>
#include <QPointF>
#include <array>
#include <vector>
#include "spider_glyph.h"
#include "web_types.h"

class QPainter;
class QTransform;

class WebCanvas : public QWidget {
    Q_OBJECT
public:
    explicit WebCanvas(QWidget *parent = nullptr);

    /* Update from builder state */
    void setWebState(const WebState *state);

    /* Colors */
    void setPrimaryColor(float r, float g, float b);
    void setSecondaryColor(float r, float g, float b);
    void setBreeze(float speed);

    /* Render the canvas at display pixel density and save it to PNG. */
    bool exportPng(const QString &path);

signals:
    void threadSnipped(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    static constexpr int THREAD_SEGMENTS = 8;
    struct DrawnThread {
        size_t index;
        float width;
        int pointCount;
        std::array<QPointF, THREAD_SEGMENTS + 1> points;
    };

    void projectThreads(std::vector<DrawnThread> &threads, const QTransform &view, float time) const;
    void paintScene(QPainter &painter, const QSize &size, const QTransform &view,
                    const std::vector<DrawnThread> &threads, float time);
    void drawThreadSilk(QPainter &painter, const Thread &t, const DrawnThread &drawn, float time) const;
    void drawDewdropSilk(QPainter &painter, const Dewdrop &d, const QTransform &view, float time) const;
    void drawSpider(QPainter &painter, const SpiderAgent &s, const QTransform &view);
    float threadBend(size_t index, float time) const;
    SpiderAgent spiderAt(float time) const;
    float frameTime() const;

    /* Math helpers */
    void threadColor(const Thread &t, float *r, float *g, float *b) const;
    void hsvShift(float inR, float inG, float inB,
                  float hueShift, float *outR, float *outG, float *outB) const;

    const WebState *m_webState = nullptr;

    /* Colors */
    float m_c1[3] = {0.35f, 0.90f, 0.49f};
    float m_c2[3] = {0.49f, 0.35f, 0.90f};

    QPixmap m_spiderGlyph;
    Armistice::SpiderVariant m_spiderVariant = Armistice::SpiderVariant::BINDU;

    std::vector<DrawnThread> m_drawnThreads;
    QSize m_drawnSize;
    float m_breeze = 0.0f;
    int m_pluckedThread = -1;
    float m_pluckedAt = 0.0f;
    QPointF m_preyStart;
    QPointF m_preyTarget;
    bool m_preyResponse = false;

    /* Animation clock */
    QElapsedTimer m_clock;
    QTimer m_shimmerTimer;
};
