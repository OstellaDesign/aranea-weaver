/*
 * WEB CANVAS -- Silk-rendered OpenGL spider web visualization
 * Multi-pass glow, fresnel fade, iridescent hue shift, time-based shimmer.
 * Three rendering layers: outer bloom, mid haze, inner core.
 *
 * ARMISTICE Protocol // RETICULUM // THE WEB
 * AUTHOR: Star Seeker
 */

#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QElapsedTimer>
#include <QTimer>
#include <QColor>
#include <vector>
#include "web_types.h"

class WebCanvas : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT
public:
    explicit WebCanvas(QWidget *parent = nullptr);
    ~WebCanvas();

    /* Update from builder state */
    void setWebState(const WebState *state);

    /* Colors */
    void setPrimaryColor(float r, float g, float b);
    void setSecondaryColor(float r, float g, float b);

    /* Export current framebuffer to PNG */
    bool exportPng(const QString &path);

protected:
    void initializeGL() override;
    void paintGL() override;
    void resizeGL(int w, int h) override;

private:
    /* Silk rendering passes */
    void drawThreadSilk(const Thread &t, float time);
    void drawDewdropSilk(const Dewdrop &d, float time);
    void drawSpider(const SpiderAgent &s);

    /* Math helpers */
    void threadColor(const Thread &t, float *r, float *g, float *b) const;
    float fresnelFade(float x1, float y1, float x2, float y2,
                      float t) const;
    void hsvShift(float inR, float inG, float inB,
                  float hueShift, float *outR, float *outG, float *outB) const;

    /* Spider glyph texture */
    void rebuildSpiderTexture();

    const WebState *m_webState = nullptr;

    /* Colors */
    float m_c1[3] = {0.35f, 0.90f, 0.49f};
    float m_c2[3] = {0.49f, 0.35f, 0.90f};

    /* Background */
    float m_bg[3] = {0.02f, 0.016f, 0.016f}; /* STYGIAN #050404 */

    /* Viewport padding */
    float m_viewScale = 1.15f;

    /* Spider glyph as GL texture (Bindu variant from spider_glyph.cpp) */
    GLuint m_spiderTex = 0;
    bool m_spiderTexDirty = true;
    int m_spiderTexSize = 128;

    /* Animation clock */
    QElapsedTimer m_clock;
    QTimer m_shimmerTimer;
};
