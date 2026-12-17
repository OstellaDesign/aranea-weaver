/*
 * ARMISTICE SPIDER -- Alchemical spider glyphs for Aranea Weaver
 * Three variants: Sigil, Mercury, Bindu.
 * QPainter-rendered at any size, identity-colored.
 *
 * AUTHOR: Star Seeker
 */

#ifndef ARMISTICE_SPIDER_H
#define ARMISTICE_SPIDER_H

#include <QPixmap>
#include <QColor>

namespace Armistice {

enum class SpiderVariant { SIGIL, MERCURY, BINDU };

// Paint an alchemical spider glyph at the given size.
// heading = angle in degrees (0 = facing right, 90 = facing down).
QPixmap spiderGlyph(int size, const QColor& color, SpiderVariant variant,
                    double heading = 270.0);

}  // namespace Armistice

#endif
