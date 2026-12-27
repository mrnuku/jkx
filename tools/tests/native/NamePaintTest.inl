#include "../../../src/game/jkx/mp/hud/NamePaint.h"

namespace {
// A two-byte color escape, two proportional glyphs, a two-byte character
// and a final narrow glyph. Source offsets count bytes, advances do not.
constexpr jkx::nameGlyphMP_t nameGlyphsMP[] = { { 2, 0 }, { 3, 10 }, { 4, 4 }, { 6, 9 }, { 7, 4 } };
constexpr jkx::namePaintMP_t insertNameMP	= jkx::NamePaintMP( nameGlyphsMP, 5, 0, 3, 0, 27, 3 );
static_assert( insertNameMP.begin == 0 && insertNameMP.end == 7 && insertNameMP.cursorX == 10 );
constexpr jkx::namePaintMP_t scrollNameMP = jkx::NamePaintMP( nameGlyphsMP, 5, 0, 7, 0, 20, 3 );
static_assert( scrollNameMP.begin == 3 && scrollNameMP.end == 7 && scrollNameMP.cursorX == 17 );
constexpr jkx::namePaintMP_t limitedNameMP = jkx::NamePaintMP( nameGlyphsMP, 5, 2, 4, 3, 40, 4 );
static_assert( limitedNameMP.begin == 2 && limitedNameMP.end == 4 && limitedNameMP.cursorX == 14 );
constexpr jkx::namePaintMP_t clippedNameMP = jkx::NamePaintMP( nameGlyphsMP, 5, 5, -1, 0, 40, 0 );
static_assert( clippedNameMP.begin == 6 && clippedNameMP.end == 7 && clippedNameMP.cursorX == 0 );
static_assert( jkx::NamePaintMP( nullptr, 0, 0, 0, 0, 5, 3 ).cursorX == 0 );
}
