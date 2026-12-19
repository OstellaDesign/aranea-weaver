/*
 * WEB CANVAS -- Silk rendering implementation
 *
 * The widget and PNG export share a Qt raster painter. Three thread passes
 * build the additive bloom and iridescent haze beneath the tapered core.
 *
 * ARMISTICE Protocol // RETICULUM // THE WEB
 * AUTHOR: Star Seeker
 */

#include "web_canvas.h"
#include "weaver_propagatio.h"

#include <QImage>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QSaveFile>
#include <QTransform>
#include <QtMath>

#include <algorithm>
#include <cmath>

namespace {
constexpr float PI = 3.14159265358979f;
constexpr qreal VIEW_SCALE = 1.15;
const QColor BACKGROUND(5, 4, 4); // STYGIAN

QColor silkColor(float r, float g, float b, float alpha)
{
    return QColor::fromRgbF(r, g, b, std::clamp(alpha, 0.0f, 1.0f));
}

QTransform canvasTransform(const QSize &size)
{
    const qreal scale = std::min(size.width(), size.height()) / (2.0 * VIEW_SCALE);
    return QTransform(scale, 0.0, 0.0, -scale, size.width() / 2.0, size.height() / 2.0);
}

QPointF threadPoint(const Thread &thread, float along, float bend)
{
    const float dx = thread.x2 - thread.x1;
    const float dy = thread.y2 - thread.y1;
    const float bow = 4.0f * along * (1.0f - along) * bend;
    return {thread.x1 + dx * along - dy * bow, thread.y1 + dy * along + dx * bow};
}

void drawDot(QPainter &painter, const QPointF &center, qreal diameter, const QColor &color)
{
    painter.setBrush(color);
    painter.drawEllipse(center, diameter / 2.0, diameter / 2.0);
}
}

WebCanvas::WebCanvas(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(300, 300);
    setAttribute(Qt::WA_OpaquePaintEvent);
    m_clock.start();
    m_shimmerTimer.setInterval(33);
    connect(&m_shimmerTimer, &QTimer::timeout, this, [this]() { update(); });
}

void WebCanvas::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    m_shimmerTimer.start();
}

void WebCanvas::hideEvent(QHideEvent *event)
{
    m_shimmerTimer.stop();
    QWidget::hideEvent(event);
}

void WebCanvas::setWebState(const WebState *state)
{
    if (!state || state != m_webState || state->phase != BuildPhase::COMPLETE) {
        m_drawnThreads.clear();
        m_pluckedThread = -1;
        m_preyResponse = false;
    }
    m_webState = state;
    if (state) {
        using Armistice::SpiderVariant;
        SpiderVariant variant = SpiderVariant::BINDU;
        switch (state->recipe.algorithm) {
        case BaseAlgorithm::ORB: break;
        case BaseAlgorithm::SHEET:
        case BaseAlgorithm::FUNNEL: variant = SpiderVariant::MERCURY; break;
        case BaseAlgorithm::TANGLE:
        case BaseAlgorithm::TUBE: variant = SpiderVariant::SIGIL; break;
        }
        if (m_spiderVariant != variant) {
            m_spiderVariant = variant;
            m_spiderGlyph = QPixmap();
        }
    }
    update();
}

void WebCanvas::setPrimaryColor(float r, float g, float b)
{
    m_c1[0] = r; m_c1[1] = g; m_c1[2] = b;
    m_spiderGlyph = QPixmap();
    update();
}

void WebCanvas::setSecondaryColor(float r, float g, float b)
{
    m_c2[0] = r; m_c2[1] = g; m_c2[2] = b;
    update();
}

void WebCanvas::setBreeze(float speed)
{
    m_breeze = speed;
    update();
}

float WebCanvas::frameTime() const
{
    return m_clock.elapsed() / 1000.0f;
}

float WebCanvas::threadBend(size_t index, float time) const {
    const auto &thread = m_webState->threads[index];
    const auto &material = m_webState->threadMateria[index];
    float bend = 0.0f;
    if (m_breeze > 0.0f) {
        const float load = aranea::PropagatioEngine::sagMultiplier(m_breeze, thread.type, material) - 1.0f;
        const float phase = thread.x1 * 7.0f + thread.y1 * 5.0f;
        bend += load * (1.4f - aranea::effectivePrestress(material))
                * (0.035f + 0.022f * std::sin(time * (2.0f * PI * 3.0f) + phase));
    }
    const float elapsed = time - m_pluckedAt;
    if (int(index) == m_pluckedThread && elapsed < 1.2f) {
        // The prey signal is 80 Hz. Draw a slower envelope the 30 Hz canvas can resolve.
        bend += 0.17f * std::exp(-4.3f * elapsed) * std::sin(elapsed * (2.0f * PI * 8.0f));
    }
    return bend;
}

SpiderAgent WebCanvas::spiderAt(float time) const {
    SpiderAgent spider = m_webState->spider;
    const float elapsed = time - m_pluckedAt;
    if (!m_preyResponse || elapsed >= 1.8f) return spider;

    const QPointF hub(spider.x, spider.y);
    constexpr float outward = 0.38f;
    constexpr float pause = 0.48f;
    const bool returning = elapsed >= outward + pause;
    const QPointF direction = returning ? hub - m_preyTarget : m_preyTarget - m_preyStart;
    const float progress = returning ? (elapsed - outward - pause) / (1.8f - outward - pause)
                                     : std::min(elapsed / outward, 1.0f);
    const float ease = progress * progress * (3.0f - 2.0f * progress);
    const QPointF position = (returning ? m_preyTarget : m_preyStart) + direction * ease;
    spider.x = float(position.x());
    spider.y = float(position.y());
    if (!direction.isNull()) spider.angle = float(std::atan2(direction.y(), direction.x()));
    return spider;
}

void WebCanvas::mousePressEvent(QMouseEvent *event)
{
    if (!m_webState || m_webState->phase != BuildPhase::COMPLETE || size() != m_drawnSize
        || (event->button() != Qt::LeftButton && event->button() != Qt::RightButton)) {
        QWidget::mousePressEvent(event);
        return;
    }

    const QPointF cursor = event->position();
    qreal nearestDistance = 9.0 * 9.0;
    int nearest = -1;
    QPointF impact;
    // Use the screen geometry last painted, including its animation phase.
    for (const auto &drawn : m_drawnThreads) {
        if (drawn.index >= m_webState->threadMateria.size()
            || drawn.index >= m_webState->threads.size()
            || m_webState->threadMateria[drawn.index].prestress == 0.0f)
            continue;

        for (int i = 1; i < drawn.pointCount; ++i) {
            const QPointF a = drawn.points[i - 1];
            const QPointF delta = drawn.points[i] - a;
            const qreal lengthSq = QPointF::dotProduct(delta, delta);
            const qreal along = lengthSq > 0
                ? std::clamp(QPointF::dotProduct(cursor - a, delta) / lengthSq, 0.0, 1.0)
                : 0.0;
            const QPointF candidate = a + along * delta;
            const QPointF offset = candidate - cursor;
            const qreal distance = QPointF::dotProduct(offset, offset);
            if (distance < nearestDistance) {
                nearestDistance = distance;
                nearest = int(drawn.index);
                impact = candidate;
            }
        }
    }
    if (nearest < 0) {
        QWidget::mousePressEvent(event);
        return;
    }

    event->accept();
    if (event->button() == Qt::RightButton || event->modifiers().testFlag(Qt::ControlModifier)) {
        emit threadSnipped(nearest);
        return;
    }

    const float time = frameTime();
    const SpiderAgent spider = spiderAt(time);
    m_preyStart = QPointF(spider.x, spider.y);
    m_preyTarget = canvasTransform(m_drawnSize).inverted().map(impact);
    m_pluckedThread = nearest;
    m_pluckedAt = time;
    m_preyResponse = aranea::Vibratio::isPreyEvent(80.0f, 0.17f);
    update();
}

void WebCanvas::paintEvent(QPaintEvent *)
{
    const float time = frameTime();
    m_drawnSize = size();
    const QTransform view = canvasTransform(m_drawnSize);
    projectThreads(m_drawnThreads, view, time);
    QPainter painter(this);
    paintScene(painter, m_drawnSize, view, m_drawnThreads, time);
}

void WebCanvas::projectThreads(std::vector<DrawnThread> &threads, const QTransform &view, float time) const
{
    threads.clear();
    if (!m_webState) return;

    const size_t count = std::min(m_webState->threads.size(), m_webState->threadMateria.size());
    threads.reserve(count);
    for (size_t index = 0; index < count; ++index) {
        const auto &material = m_webState->threadMateria[index];
        if (material.prestress == 0.0f) continue;

        const auto &t = m_webState->threads[index];
        const float bend = threadBend(index, time);
        const int segments = bend == 0.0f ? 1 : THREAD_SEGMENTS;
        auto &drawn = threads.emplace_back();
        drawn.index = index;
        drawn.width = t.width * aranea::widthModifier(material);
        drawn.pointCount = segments + 1;
        for (int i = 0; i <= segments; ++i)
            drawn.points[i] = view.map(threadPoint(t, float(i) / segments, bend));
    }
}

void WebCanvas::paintScene(QPainter &painter, const QSize &size, const QTransform &view,
                           const std::vector<DrawnThread> &threads, float time)
{
    painter.fillRect(QRect(QPoint(), size), BACKGROUND);
    if (!m_webState || size.isEmpty()) return;

    painter.setRenderHint(QPainter::Antialiasing);
    QPen pen;
    pen.setCapStyle(Qt::FlatCap);
    pen.setJoinStyle(Qt::RoundJoin);

    // Additive bloom and iridescent haze, layered over the entire web.
    painter.setCompositionMode(QPainter::CompositionMode_Plus);
    for (const auto &drawn : threads) {
        const auto &t = m_webState->threads[drawn.index];
        float r, g, b;
        threadColor(t, &r, &g, &b);
        float alpha = t.alpha * 0.06f;
        if (t.type == ThreadType::CAPTURE) {
            const float angle = atan2f(t.y2 - t.y1, t.x2 - t.x1);
            const float shimmer = 0.5f + 0.5f * sinf(time * 1.7f + angle * 5.0f);
            alpha *= 0.7f + shimmer * 0.6f;
        }
        pen.setColor(silkColor(r, g, b, alpha));
        pen.setWidthF(drawn.width * 4.5f);
        painter.setPen(pen);
        painter.drawPolyline(drawn.points.data(), drawn.pointCount);
    }

    for (const auto &drawn : threads) {
        const auto &t = m_webState->threads[drawn.index];
        float r, g, b;
        threadColor(t, &r, &g, &b);
        const float angle = atan2f(t.y2 - t.y1, t.x2 - t.x1);
        const float hueShift = sinf(angle * 3.0f + time * 0.3f) * 0.08f;
        float ir, ig, ib;
        hsvShift(r, g, b, hueShift, &ir, &ig, &ib);
        pen.setColor(silkColor(ir, ig, ib, t.alpha * 0.15f));
        pen.setWidthF(drawn.width * 2.2f);
        painter.setPen(pen);
        painter.drawPolyline(drawn.points.data(), drawn.pointCount);
    }

    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    for (const auto &drawn : threads)
        drawThreadSilk(painter, m_webState->threads[drawn.index], drawn, time);

    painter.setPen(Qt::NoPen);
    for (const auto &droplet : m_webState->dewdrops)
        drawDewdropSilk(painter, droplet, view, time);
    if (m_webState->spider.visible)
        drawSpider(painter, spiderAt(time), view);
}

void WebCanvas::drawThreadSilk(QPainter &painter, const Thread &t, const DrawnThread &drawn, float time) const
{
    float r, g, b;
    threadColor(t, &r, &g, &b);
    float baseAlpha = t.alpha;
    if (t.type == ThreadType::CAPTURE || t.type == ThreadType::AUX_SPIRAL ||
        t.type == ThreadType::GUMFOOT || t.type == ThreadType::KNOCKDOWN) {
        const float angle = atan2f(t.y2 - t.y1, t.x2 - t.x1);
        const float dist = sqrtf(t.x1 * t.x1 + t.y1 * t.y1);
        const float wave = sinf(time * 0.9f + angle * 4.0f + dist * 8.0f);
        const float sparkle = sinf(time * 4.7f + dist * 20.0f);
        baseAlpha *= 0.75f + 0.20f * wave + 0.05f * sparkle;
    }

    // The same seven samples of sin(pi * t)^0.3 that tapered the original strip.
    static const float fade[] = {0.01f, powf(0.5f, 0.3f), powf(sqrtf(0.75f), 0.3f),
                                 1.0f, powf(sqrtf(0.75f), 0.3f), powf(0.5f, 0.3f), 0.01f};
    const QColor core = silkColor(r, g, b, baseAlpha).toRgb();
    const int alpha = core.alpha();
    QLinearGradient gradient(drawn.points.front(), drawn.points[drawn.pointCount - 1]);
    QGradientStops stops;
    stops.reserve(7);
    for (int i = 0; i < 7; ++i) {
        QColor color = core;
        color.setAlpha(qRound(alpha * fade[i]));
        stops.append({i / 6.0, color});
    }
    gradient.setStops(stops);
    painter.setPen(QPen(QBrush(gradient), drawn.width, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
    painter.drawPolyline(drawn.points.data(), drawn.pointCount);
}

void WebCanvas::drawDewdropSilk(QPainter &painter, const Dewdrop &d,
                               const QTransform &view, float time) const
{
    const QPointF center = view.map(QPointF(d.x, d.y));
    painter.setCompositionMode(QPainter::CompositionMode_Plus);
    drawDot(painter, center, d.size * 3.0, silkColor(m_c1[0], m_c1[1], m_c1[2], d.alpha * 0.08f));

    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    const float pulse = 0.85f + 0.15f * sinf(time * 2.3f + d.x * 10.0f + d.y * 7.0f);
    drawDot(painter, center, d.size * 1.2,
            silkColor(m_c1[0] * pulse, m_c1[1] * pulse, m_c1[2] * pulse, d.alpha * 0.7f));
    const float offset = d.size * 0.003f;
    const QPointF highlight = view.map(QPointF(d.x - offset, d.y + offset));
    drawDot(painter, highlight, d.size * 0.5, silkColor(1.0f, 1.0f, 1.0f, d.alpha * 0.4f * pulse));
}

void WebCanvas::drawSpider(QPainter &painter, const SpiderAgent &spider, const QTransform &view)
{
    if (m_spiderGlyph.isNull()) {
        m_spiderGlyph = Armistice::spiderGlyph(
            128, silkColor(m_c1[0], m_c1[1], m_c1[2], 1.0f),
            m_spiderVariant, 0.0);
    }

    const QPointF center = view.map(QPointF(spider.x, spider.y));
    constexpr qreal halfSize = 0.055;
    const qreal radius = halfSize * view.m11();
    painter.setCompositionMode(QPainter::CompositionMode_Plus);
    drawDot(painter, center, halfSize * 60.0, silkColor(m_c1[0], m_c1[1], m_c1[2], 0.04f));
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter.save();
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.translate(center);
    painter.rotate(-spider.angle * (180.0 / PI)); // World Y points up, screen Y points down.
    const QRectF bounds(-radius, -radius, radius * 2, radius * 2);
    painter.drawPixmap(bounds, m_spiderGlyph, m_spiderGlyph.rect());
    painter.restore();
}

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

bool WebCanvas::exportPng(const QString &path)
{
    if (size().isEmpty()) return false;
    const qreal ratio = devicePixelRatioF();
    QImage image(QSize(qCeil(width() * ratio), qCeil(height() * ratio)),
                 QImage::Format_RGB32);
    if (image.isNull()) return false;

    image.setDevicePixelRatio(ratio);
    image.fill(BACKGROUND);
    {
        const float time = frameTime();
        const QTransform view = canvasTransform(size());
        std::vector<DrawnThread> threads;
        projectThreads(threads, view, time);
        QPainter painter(&image);
        paintScene(painter, size(), view, threads, time);
    }

    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && image.save(&file, "PNG") && file.commit();
}
