/*
 * WEB CANVAS -- Silk rendering implementation
 *
 * Rendering pipeline (per thread, 3 passes):
 *   Pass 1: BLOOM  -- wide (4x width), very low alpha, additive
 *   Pass 2: HAZE   -- medium (2x width), low alpha, iridescent hue shift
 *   Pass 3: CORE   -- thin (1x width), full alpha, fresnel endpoint fade
 *
 * Additional effects:
 *   - Time-based shimmer: sin(time * freq + threadAngle) modulates alpha
 *   - Iridescence: thread angle maps to subtle hue rotation (thin-film optics)
 *   - Fresnel fade: threads taper to transparency at endpoints
 *   - Dewdrop refraction: bright core + offset highlight + soft halo
 *
 * ARMISTICE Protocol // RETICULUM // THE WEB
 * AUTHOR: Star Seeker
 */

#include "web_canvas.h"
#include "spider_glyph.h"

#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/gl.h>

#include <QImage>
#include <cmath>
#include <algorithm>

static constexpr float PI = 3.14159265358979f;

WebCanvas::WebCanvas(QWidget *parent)
    : QOpenGLWidget(parent)
{
    setMinimumSize(300, 300);
    m_clock.start();

    /* Shimmer timer: repaint at ~30fps for silk animation.
     * Deferred start — timer begins only after initializeGL() has been called,
     * otherwise update() triggers paintGL() on a null GL context → crash. */
    m_shimmerTimer.setInterval(33);
    connect(&m_shimmerTimer, &QTimer::timeout, this, [this]() { update(); });
    // m_shimmerTimer.start() is called in initializeGL()
}

WebCanvas::~WebCanvas() {
    if (m_spiderTex) {
        makeCurrent();
        glDeleteTextures(1, &m_spiderTex);
        doneCurrent();
    }
}

void WebCanvas::initializeGL()
{
    initializeOpenGLFunctions();
    glEnable(GL_BLEND);
    glEnable(GL_LINE_SMOOTH);

    /* GL context is now valid — safe to start the shimmer repaint timer */
    if (!m_shimmerTimer.isActive())
        m_shimmerTimer.start();
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
}

void WebCanvas::resizeGL(int w, int h)
{
    glViewport(0, 0, w, h);
}

void WebCanvas::setWebState(const WebState *state)
{
    m_webState = state;
    update();
}

void WebCanvas::setPrimaryColor(float r, float g, float b)
{
    m_c1[0] = r; m_c1[1] = g; m_c1[2] = b;
    m_spiderTexDirty = true;
}

void WebCanvas::setSecondaryColor(float r, float g, float b)
{
    m_c2[0] = r; m_c2[1] = g; m_c2[2] = b;
}

/* ================================================================ */
/* MAIN PAINT                                                       */
/* ================================================================ */

void WebCanvas::paintGL()
{
    glClearColor(m_bg[0], m_bg[1], m_bg[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (!m_webState) return;

    float time = m_clock.elapsed() / 1000.0f;

    /* Orthographic projection with aspect correction */
    float aspect = (float)width() / (float)height();
    float sx = m_viewScale, sy = m_viewScale;
    if (aspect > 1.0f) sx *= aspect;
    else sy /= aspect;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-sx, sx, -sy, sy, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    /* === PASS 1: BLOOM (additive, wide, faint) === */
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); /* Additive blending */
    for (const auto &t : m_webState->threads) {
        float r, g, b;
        threadColor(t, &r, &g, &b);

        /* Bloom: wide line, very faint */
        float bloomWidth = t.width * 4.5f;
        float bloomAlpha = t.alpha * 0.06f;

        /* Shimmer modulation on capture threads */
        if (t.type == ThreadType::CAPTURE) {
            float angle = atan2f(t.y2 - t.y1, t.x2 - t.x1);
            float shimmer = 0.5f + 0.5f * sinf(time * 1.7f + angle * 5.0f);
            bloomAlpha *= (0.7f + shimmer * 0.6f);
        }

        glLineWidth(bloomWidth);
        glColor4f(r, g, b, bloomAlpha);
        glBegin(GL_LINES);
        glVertex2f(t.x1, t.y1);
        glVertex2f(t.x2, t.y2);
        glEnd();
    }

    /* === PASS 2: HAZE (additive, medium, iridescent) === */
    for (const auto &t : m_webState->threads) {
        float r, g, b;
        threadColor(t, &r, &g, &b);

        /* Iridescence: shift hue based on thread angle (thin-film optics) */
        float angle = atan2f(t.y2 - t.y1, t.x2 - t.x1);
        float hueShift = sinf(angle * 3.0f + time * 0.3f) * 0.08f;
        float ir, ig, ib;
        hsvShift(r, g, b, hueShift, &ir, &ig, &ib);

        float hazeWidth = t.width * 2.2f;
        float hazeAlpha = t.alpha * 0.15f;

        glLineWidth(hazeWidth);
        glColor4f(ir, ig, ib, hazeAlpha);
        glBegin(GL_LINES);
        glVertex2f(t.x1, t.y1);
        glVertex2f(t.x2, t.y2);
        glEnd();
    }

    /* === PASS 3: CORE (normal blend, thin, bright, fresnel) === */
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); /* Normal blending */
    for (const auto &t : m_webState->threads) {
        drawThreadSilk(t, time);
    }

    /* === DEWDROPS === */
    for (const auto &d : m_webState->dewdrops) {
        drawDewdropSilk(d, time);
    }

    /* === SPIDER === */
    if (m_webState->spider.visible) {
        drawSpider(m_webState->spider);
    }
}

/* ================================================================ */
/* SILK THREAD (core pass)                                          */
/* ================================================================ */

void WebCanvas::drawThreadSilk(const Thread &t, float time)
{
    float r, g, b;
    threadColor(t, &r, &g, &b);

    float baseAlpha = t.alpha;

    /* Shimmer: time-varying alpha on capture, aux, and gumfoot threads */
    if (t.type == ThreadType::CAPTURE || t.type == ThreadType::AUX_SPIRAL ||
        t.type == ThreadType::GUMFOOT || t.type == ThreadType::KNOCKDOWN) {
        float angle = atan2f(t.y2 - t.y1, t.x2 - t.x1);
        float dist = sqrtf(t.x1 * t.x1 + t.y1 * t.y1);
        /* Two frequencies: slow body wave + fast sparkle */
        float wave = sinf(time * 0.9f + angle * 4.0f + dist * 8.0f);
        float sparkle = sinf(time * 4.7f + dist * 20.0f);
        baseAlpha *= (0.75f + 0.20f * wave + 0.05f * sparkle);
    }

    /* Draw the thread as multiple short segments with fresnel fade */
    int segs = 6;
    float dx = t.x2 - t.x1, dy = t.y2 - t.y1;

    glLineWidth(t.width * 1.0f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= segs; i++) {
        float frac = (float)i / (float)segs;

        /* Fresnel: fade at both endpoints */
        float fade = fresnelFade(t.x1, t.y1, t.x2, t.y2, frac);

        float px = t.x1 + dx * frac;
        float py = t.y1 + dy * frac;

        glColor4f(r, g, b, baseAlpha * fade);
        glVertex2f(px, py);
    }
    glEnd();
}

/* ================================================================ */
/* SILK DEWDROP (refraction effect)                                 */
/* ================================================================ */

void WebCanvas::drawDewdropSilk(const Dewdrop &d, float time)
{
    /* Layer 1: Soft halo (additive) */
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glPointSize(d.size * 3.0f);
    glColor4f(m_c1[0], m_c1[1], m_c1[2], d.alpha * 0.08f);
    glBegin(GL_POINTS);
    glVertex2f(d.x, d.y);
    glEnd();

    /* Layer 2: Core droplet (normal blend) */
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glPointSize(d.size * 1.2f);

    /* Subtle pulse */
    float pulse = 0.85f + 0.15f * sinf(time * 2.3f + d.x * 10.0f + d.y * 7.0f);
    glColor4f(m_c1[0] * pulse, m_c1[1] * pulse, m_c1[2] * pulse, d.alpha * 0.7f);
    glBegin(GL_POINTS);
    glVertex2f(d.x, d.y);
    glEnd();

    /* Layer 3: Specular highlight (bright white offset) */
    float hlOff = d.size * 0.003f;
    glPointSize(d.size * 0.5f);
    glColor4f(1.0f, 1.0f, 1.0f, d.alpha * 0.4f * pulse);
    glBegin(GL_POINTS);
    glVertex2f(d.x - hlOff, d.y + hlOff);
    glEnd();
}

/* ================================================================ */
/* SPIDER GLYPH (Bindu variant, rendered as GL texture)             */
/* ================================================================ */

void WebCanvas::rebuildSpiderTexture()
{
    /* Render the Bindu spider via QPainter, then upload as GL texture */
    QColor spiderColor = QColor::fromRgbF(m_c1[0], m_c1[1], m_c1[2]);
    QPixmap pix = Armistice::spiderGlyph(
        m_spiderTexSize, spiderColor,
        Armistice::SpiderVariant::BINDU, 270.0);

    QImage img = pix.toImage().convertToFormat(QImage::Format_RGBA8888);

    if (m_spiderTex == 0)
        glGenTextures(1, &m_spiderTex);

    glBindTexture(GL_TEXTURE_2D, m_spiderTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, img.width(), img.height(),
                 0, GL_RGBA, GL_UNSIGNED_BYTE, img.constBits());
    glBindTexture(GL_TEXTURE_2D, 0);

    m_spiderTexDirty = false;
}

void WebCanvas::drawSpider(const SpiderAgent &s)
{
    if (m_spiderTexDirty || m_spiderTex == 0)
        rebuildSpiderTexture();

    /* Quad half-size in world coordinates */
    float sz = 0.055f;

    /* Soft glow underneath (additive) */
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glPointSize(sz * 60.0f);
    glColor4f(m_c1[0], m_c1[1], m_c1[2], 0.04f);
    glBegin(GL_POINTS);
    glVertex2f(s.x, s.y);
    glEnd();

    /* Textured quad (normal blend, pre-multiplied alpha) */
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, m_spiderTex);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(s.x - sz, s.y + sz);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(s.x + sz, s.y + sz);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(s.x + sz, s.y - sz);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(s.x - sz, s.y - sz);
    glEnd();

    glDisable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
}

/* ================================================================ */
/* COLOR HELPERS                                                    */
/* ================================================================ */

void WebCanvas::threadColor(const Thread &t, float *r, float *g, float *b) const
{
    switch (t.type) {
    case ThreadType::FRAME:
        *r = m_c2[0] * 0.45f; *g = m_c2[1] * 0.45f; *b = m_c2[2] * 0.45f;
        break;
    case ThreadType::RADIAL:
        *r = m_c1[0] * 0.35f + m_c2[0] * 0.20f;
        *g = m_c1[1] * 0.35f + m_c2[1] * 0.20f;
        *b = m_c1[2] * 0.35f + m_c2[2] * 0.20f;
        break;
    case ThreadType::AUX_SPIRAL:
        *r = m_c2[0] * 0.25f; *g = m_c2[1] * 0.25f; *b = m_c2[2] * 0.25f;
        break;
    case ThreadType::CAPTURE:
        *r = m_c1[0]; *g = m_c1[1]; *b = m_c1[2];
        break;
    case ThreadType::SIGNAL:
        *r = 0.90f; *g = 0.76f; *b = 0.35f; /* OPHANIM */
        break;
    case ThreadType::HUB:
        *r = m_c2[0] * 0.6f; *g = m_c2[1] * 0.6f; *b = m_c2[2] * 0.6f;
        break;
    case ThreadType::STABILIMENTUM:
        /* Bright white-silver -- decorative silk overlay */
        *r = 0.85f; *g = 0.82f; *b = 0.88f;
        break;
    case ThreadType::KNOCKDOWN:
        /* Very dim -- barely visible barrier threads above sheet */
        *r = m_c2[0] * 0.18f; *g = m_c2[1] * 0.18f; *b = m_c2[2] * 0.18f;
        break;
    case ThreadType::GUMFOOT:
        /* Pendant sticky lines -- slightly brighter than radials */
        *r = m_c1[0] * 0.6f; *g = m_c1[1] * 0.6f; *b = m_c1[2] * 0.6f;
        break;
    case ThreadType::TUBE:
        /* Tube wall silk -- structural, warm muted tone */
        *r = m_c2[0] * 0.35f + 0.12f;
        *g = m_c2[1] * 0.35f + 0.08f;
        *b = m_c2[2] * 0.35f + 0.05f;
        break;
    case ThreadType::TRIP:
        /* Trip wires -- thin, taut, slightly brighter than frame */
        *r = m_c1[0] * 0.3f + m_c2[0] * 0.15f;
        *g = m_c1[1] * 0.3f + m_c2[1] * 0.15f;
        *b = m_c1[2] * 0.3f + m_c2[2] * 0.15f;
        break;
    case ThreadType::DRAGLINE:
        /* Safety line -- subtle, thin */
        *r = m_c2[0] * 0.3f; *g = m_c2[1] * 0.3f; *b = m_c2[2] * 0.3f;
        break;
    default:
        *r = m_c1[0]; *g = m_c1[1]; *b = m_c1[2];
        break;
    }
}

float WebCanvas::fresnelFade(float x1, float y1, float x2, float y2,
                             float t) const
{
    /* Smooth fade at both endpoints of a thread.
       Uses a raised cosine: peaks at center, fades at 0 and 1.
       The exponent controls the fade sharpness.
       f(t) = sin(pi*t)^0.3  -- gentle, silk-like taper */
    float s = sinf(t * PI);
    if (s <= 0.0f) return 0.01f; /* Never fully invisible */
    return powf(s, 0.3f);
}

void WebCanvas::hsvShift(float inR, float inG, float inB,
                         float hueShift,
                         float *outR, float *outG, float *outB) const
{
    /* Approximate hue rotation via Rodrigues' rotation in RGB space.
       Rotates around the (1,1,1) axis (grey line) by hueShift radians.
       Faster than RGB->HSV->RGB round-trip. */
    float cosA = cosf(hueShift * PI * 2.0f);
    float sinA = sinf(hueShift * PI * 2.0f);

    /* Rodrigues formula for rotation around (1,1,1)/sqrt(3) */
    float k = (1.0f - cosA) / 3.0f;
    float sq = 0.57735026919f; /* 1/sqrt(3) */

    *outR = inR * (cosA + k) + inG * (k - sq * sinA) + inB * (k + sq * sinA);
    *outG = inR * (k + sq * sinA) + inG * (cosA + k) + inB * (k - sq * sinA);
    *outB = inR * (k - sq * sinA) + inG * (k + sq * sinA) + inB * (cosA + k);

    /* Clamp */
    *outR = std::max(0.0f, std::min(1.0f, *outR));
    *outG = std::max(0.0f, std::min(1.0f, *outG));
    *outB = std::max(0.0f, std::min(1.0f, *outB));
}

/* ================================================================ */
/* PNG EXPORT                                                       */
/* ================================================================ */

bool WebCanvas::exportPng(const QString &path)
{
    /* grabFramebuffer() composites the QOpenGLWidget's internal FBO into a
       QImage with correct device-pixel-ratio, row alignment, and orientation.
       Doing glReadPixels directly is fragile: it ignores DPR on HiDPI
       displays (half-size exports), and on some drivers reads stale back
       buffer contents. Let Qt handle it. */
    QImage img = grabFramebuffer();
    if (img.isNull()) return false;
    return img.save(path, "PNG");
}
