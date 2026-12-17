/*
 * ARMISTICE SPIDER -- Implementation
 * Three alchemical spider variants, QPainter at any scale.
 * AUTHOR: Star Seeker
 */

#define _USE_MATH_DEFINES
#include <cmath>

#include "spider_glyph.h"
#include <QPainter>
#include <QPainterPath>

namespace Armistice {

// ── Leg geometry helpers ───────────────────────────────────────────────

struct LegDef {
    double baseAngle;  // angle from body center (degrees, 0=right)
    double len1, len2; // segment lengths (relative to body radius)
    double bendAngle;  // outward bend at knee (degrees)
};

// 8 legs, 4 pairs. Front legs reach forward, rear legs trail back.
// Angles are relative to heading (spider faces up by default at 270 deg).
static const LegDef LEGS[8] = {
    // Right side (angles positive = clockwise from heading)
    { 25, 1.8, 1.4,  35},  // R front 1
    { 55, 1.6, 1.3,  40},  // R front 2
    { 85, 1.5, 1.2,  45},  // R rear 1
    {115, 1.7, 1.5,  50},  // R rear 2
    // Left side (mirror)
    {-25, 1.8, 1.4, -35},
    {-55, 1.6, 1.3, -40},
    {-85, 1.5, 1.2, -45},
    {-115, 1.7, 1.5, -50},
};

static QPointF polar(double cx, double cy, double r, double angleDeg) {
    double rad = angleDeg * M_PI / 180.0;
    return QPointF(cx + r * std::cos(rad), cy + r * std::sin(rad));
}

// ══════════════════════════════════════════════════════════════════════════
// VARIANT 1: SIGIL SPIDER
// Tensor body (circle + X) + 8 straight legs with tick joints.
// Clean, geometric, Centipede arcade energy.
// ══════════════════════════════════════════════════════════════════════════

static QPixmap paintSigil(int size, const QColor& color, double heading)
{
    QPixmap pix(size, size);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);

    double cx = size / 2.0, cy = size / 2.0;
    double bodyR = size * 0.12;
    double stroke = std::max(1.0, size / 40.0);
    double legStroke = stroke * 0.7;

    p.setPen(QPen(color, stroke, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);

    // Body: tensor symbol (circle + X cross)
    p.drawEllipse(QPointF(cx, cy), bodyR, bodyR);
    double cr = bodyR * 0.65;
    p.setPen(QPen(color, stroke * 0.7, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(cx - cr, cy - cr), QPointF(cx + cr, cy + cr));
    p.drawLine(QPointF(cx + cr, cy - cr), QPointF(cx - cr, cy + cr));

    // 8 legs: two segments with tick mark at knee joint
    p.setPen(QPen(color, legStroke, Qt::SolidLine, Qt::RoundCap));
    for (int i = 0; i < 8; ++i) {
        const auto& leg = LEGS[i];
        double angle1 = heading + leg.baseAngle;
        double angle2 = angle1 + leg.bendAngle;

        // Coxa (hip) at body edge
        QPointF hip = polar(cx, cy, bodyR, angle1);
        // Knee
        QPointF knee = polar(hip.x(), hip.y(), leg.len1 * bodyR, angle1);
        // Tarsus (foot)
        QPointF foot = polar(knee.x(), knee.y(), leg.len2 * bodyR, angle2);

        p.drawLine(hip, knee);
        p.drawLine(knee, foot);

        // Tick mark at knee (perpendicular dash)
        double tickAngle = angle1 + 90;
        double tickR = bodyR * 0.15;
        p.drawLine(polar(knee.x(), knee.y(), tickR, tickAngle),
                   polar(knee.x(), knee.y(), tickR, tickAngle + 180));
    }

    // Eyes: two tiny dots on the prosoma (forward-facing)
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    double eyeR = bodyR * 0.18;
    double eyeDist = bodyR * 0.45;
    p.drawEllipse(polar(cx, cy, eyeDist, heading - 18), eyeR, eyeR);
    p.drawEllipse(polar(cx, cy, eyeDist, heading + 18), eyeR, eyeR);

    p.end();
    return pix;
}

// ══════════════════════════════════════════════════════════════════════════
// VARIANT 2: MERCURY SPIDER
// Cephalothorax = circle with cross below (Mercury ☿ silhouette).
// Legs curve outward like astroid cusps. More ornate.
// ══════════════════════════════════════════════════════════════════════════

static QPixmap paintMercury(int size, const QColor& color, double heading)
{
    QPixmap pix(size, size);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);

    double cx = size / 2.0, cy = size / 2.0;
    double bodyR = size * 0.10;
    double abdR = size * 0.08;
    double stroke = std::max(1.0, size / 40.0);
    double legStroke = stroke * 0.65;
    double headRad = heading * M_PI / 180.0;

    // Abdomen (behind head along heading vector, opposite direction)
    double abdDist = bodyR + abdR + size * 0.02;
    QPointF abdCenter(cx - abdDist * std::cos(headRad),
                      cy - abdDist * std::sin(headRad));

    // Pedicel (connecting line)
    p.setPen(QPen(color, stroke * 0.5, Qt::SolidLine, Qt::RoundCap));
    QPointF bodyEdge = polar(cx, cy, bodyR, heading + 180);
    QPointF abdEdge = polar(abdCenter.x(), abdCenter.y(), abdR, heading);
    p.drawLine(bodyEdge, abdEdge);

    // Abdomen: filled circle with cross (earth symbol ♁)
    p.setPen(QPen(color, stroke * 0.6));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(abdCenter, abdR, abdR);
    double crossR = abdR * 0.55;
    p.drawLine(QPointF(abdCenter.x(), abdCenter.y() - crossR),
               QPointF(abdCenter.x(), abdCenter.y() + crossR));
    p.drawLine(QPointF(abdCenter.x() - crossR, abdCenter.y()),
               QPointF(abdCenter.x() + crossR, abdCenter.y()));

    // Cephalothorax: circle with tiny horns (crescent cut, Mercury head)
    p.setPen(QPen(color, stroke));
    p.drawEllipse(QPointF(cx, cy), bodyR, bodyR);
    // Small crescent arc on top (like ☿ horns)
    double hornR = bodyR * 0.6;
    QPointF hornCenter = polar(cx, cy, bodyR * 0.3, heading);
    p.drawArc(QRectF(hornCenter.x() - hornR, hornCenter.y() - hornR,
                     hornR * 2, hornR * 2),
              (int)((heading + 30) * 16), (int)(120 * 16));

    // 8 curved legs (Bezier curves that arc outward)
    p.setPen(QPen(color, legStroke, Qt::SolidLine, Qt::RoundCap));
    for (int i = 0; i < 8; ++i) {
        const auto& leg = LEGS[i];
        double angle1 = heading + leg.baseAngle;

        QPointF hip = polar(cx, cy, bodyR, angle1);
        QPointF foot = polar(cx, cy, bodyR * (leg.len1 + leg.len2) * 0.85, angle1 + leg.bendAngle * 0.4);

        // Control point bows outward from body
        double ctrlAngle = angle1 + leg.bendAngle * 0.6;
        QPointF ctrl = polar(cx, cy, bodyR * leg.len1 * 1.2, ctrlAngle);

        QPainterPath legPath;
        legPath.moveTo(hip);
        legPath.quadTo(ctrl, foot);
        p.drawPath(legPath);
    }

    // Eyes
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    double eyeR = bodyR * 0.15;
    double eyeDist = bodyR * 0.5;
    p.drawEllipse(polar(cx, cy, eyeDist, heading - 22), eyeR, eyeR);
    p.drawEllipse(polar(cx, cy, eyeDist, heading + 22), eyeR, eyeR);

    p.end();
    return pix;
}

// ══════════════════════════════════════════════════════════════════════════
// VARIANT 3: BINDU SPIDER
// Two bindus (prosoma + opisthosoma) connected by pedicel.
// 8 legs built from tiny fire/earth triangles at joints.
// Most anatomically honest. Sacred geometry meets biology.
// ══════════════════════════════════════════════════════════════════════════

static QPixmap paintBindu(int size, const QColor& color, double heading)
{
    QPixmap pix(size, size);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);

    double cx = size / 2.0, cy = size / 2.0;
    double proR = size * 0.09;     // prosoma (head)
    double opisR = size * 0.12;    // opisthosoma (abdomen, larger)
    double stroke = std::max(1.0, size / 40.0);
    double legStroke = stroke * 0.65;
    double headRad = heading * M_PI / 180.0;

    // Opisthosoma (abdomen, behind)
    double opisDist = proR + opisR + size * 0.015;
    QPointF opisCenter(cx - opisDist * std::cos(headRad),
                       cy - opisDist * std::sin(headRad));

    // Pedicel
    p.setPen(QPen(color, stroke * 0.4, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(polar(cx, cy, proR, heading + 180),
               polar(opisCenter.x(), opisCenter.y(), opisR, heading));

    // Opisthosoma: filled bindu with radial glow
    p.setPen(QPen(color, stroke * 0.6));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(opisCenter, opisR, opisR);
    // Inner bindu dot
    p.setPen(Qt::NoPen);
    QColor dimColor = color; dimColor.setAlpha(80);
    p.setBrush(dimColor);
    p.drawEllipse(opisCenter, opisR * 0.35, opisR * 0.35);

    // Prosoma: bindu (circle with center dot)
    p.setPen(QPen(color, stroke));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QPointF(cx, cy), proR, proR);
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawEllipse(QPointF(cx, cy), proR * 0.25, proR * 0.25);

    // 8 legs with triangle joints
    p.setPen(QPen(color, legStroke, Qt::SolidLine, Qt::RoundCap));
    for (int i = 0; i < 8; ++i) {
        const auto& leg = LEGS[i];
        double angle1 = heading + leg.baseAngle;
        double angle2 = angle1 + leg.bendAngle;

        QPointF hip = polar(cx, cy, proR, angle1);
        QPointF knee = polar(hip.x(), hip.y(), leg.len1 * proR, angle1);
        QPointF foot = polar(knee.x(), knee.y(), leg.len2 * proR, angle2);

        p.drawLine(hip, knee);
        p.drawLine(knee, foot);

        // Triangle joint at knee (tiny fire/earth element)
        double triR = proR * 0.22;
        bool upward = (i < 4);  // right legs get fire (up), left get earth (down)
        double triBase = upward ? (angle1 - 90) : (angle1 + 90);
        QPointF t1 = polar(knee.x(), knee.y(), triR, triBase);
        QPointF t2 = polar(knee.x(), knee.y(), triR, triBase + 120);
        QPointF t3 = polar(knee.x(), knee.y(), triR, triBase + 240);
        QPainterPath tri;
        tri.moveTo(t1); tri.lineTo(t2); tri.lineTo(t3); tri.closeSubpath();
        p.setPen(QPen(color, legStroke * 0.5));
        p.setBrush(Qt::NoBrush);
        p.drawPath(tri);
        p.setPen(QPen(color, legStroke, Qt::SolidLine, Qt::RoundCap));
    }

    // Chelicerae (tiny forward pincers)
    double chelAngle = 12;
    double chelLen = proR * 0.7;
    p.setPen(QPen(color, legStroke * 0.8, Qt::SolidLine, Qt::RoundCap));
    QPointF chelBase1 = polar(cx, cy, proR, heading - chelAngle);
    QPointF chelBase2 = polar(cx, cy, proR, heading + chelAngle);
    p.drawLine(chelBase1, polar(chelBase1.x(), chelBase1.y(), chelLen, heading - chelAngle * 2));
    p.drawLine(chelBase2, polar(chelBase2.x(), chelBase2.y(), chelLen, heading + chelAngle * 2));

    // Eyes: 4 pairs (AME, ALE, PME, PLE — like a real spider)
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    double eyeR = proR * 0.12;
    for (double spread : {12.0, 28.0}) {
        double dist = proR * (spread < 20 ? 0.55 : 0.40);
        p.drawEllipse(polar(cx, cy, dist, heading - spread), eyeR, eyeR);
        p.drawEllipse(polar(cx, cy, dist, heading + spread), eyeR, eyeR);
    }

    // Spinnerets: tiny lines at opisthosoma rear
    double spinAngle = heading + 180;
    double spinLen = opisR * 0.4;
    p.setPen(QPen(color, legStroke * 0.4, Qt::SolidLine, Qt::RoundCap));
    QPointF spinBase = polar(opisCenter.x(), opisCenter.y(), opisR, spinAngle);
    p.drawLine(spinBase, polar(spinBase.x(), spinBase.y(), spinLen, spinAngle - 15));
    p.drawLine(spinBase, polar(spinBase.x(), spinBase.y(), spinLen, spinAngle));
    p.drawLine(spinBase, polar(spinBase.x(), spinBase.y(), spinLen, spinAngle + 15));

    p.end();
    return pix;
}

// ══════════════════════════════════════════════════════════════════════════
// PUBLIC API
// ══════════════════════════════════════════════════════════════════════════

QPixmap spiderGlyph(int size, const QColor& color, SpiderVariant variant, double heading)
{
    switch (variant) {
    case SpiderVariant::SIGIL:   return paintSigil(size, color, heading);
    case SpiderVariant::MERCURY: return paintMercury(size, color, heading);
    case SpiderVariant::BINDU:   return paintBindu(size, color, heading);
    }
    return paintSigil(size, color, heading);
}

}  // namespace Armistice
