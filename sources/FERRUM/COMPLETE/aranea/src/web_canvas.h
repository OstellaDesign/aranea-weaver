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
#include "web_types.h"

class QPainter;
class QTransform;
class QLineF;

class WebCanvas : public QWidget {
public:
    explicit WebCanvas(QWidget *parent = nullptr);

    /* Update from builder state */
    void setWebState(const WebState *state);

    /* Colors */
    void setPrimaryColor(float r, float g, float b);
    void setSecondaryColor(float r, float g, float b);

    /* Render the canvas at display pixel density and save it to PNG. */
    bool exportPng(const QString &path);

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void paintScene(QPainter &painter, const QSize &size, float time);
    void drawThreadSilk(QPainter &painter, const Thread &t, const QLineF &line, float time) const;
    void drawDewdropSilk(QPainter &painter, const Dewdrop &d, const QTransform &view, float time) const;
    void drawSpider(QPainter &painter, const SpiderAgent &s, const QTransform &view);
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

    /* Animation clock */
    QElapsedTimer m_clock;
    QTimer m_shimmerTimer;
};
