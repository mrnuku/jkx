// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct editGlyph_t {
	int	  end;
	float advance;
};

struct editPaint_t {
	int	  begin;
	int	  end;
	float cursorX;
};

// Item_TextField_Paint starts at paintOffset. Keep whole glyphs when the
// native UTF-8 input or a color escape occupies several source bytes.
constexpr editPaint_t EditPaint( const editGlyph_t *glyphs, int count, int offset, int cursor, int limit, float width,
								 float cursorWidth ) {
	editPaint_t paint = { };
	int			first = 0;
	while ( first < count && paint.begin < offset ) {
		paint.begin = glyphs[ first++ ].end;
	}
	for ( int i = first; i < count && glyphs[ i ].end <= cursor; ++i ) {
		paint.cursorX += glyphs[ i ].advance;
		// Campaigns and Academy MP clip in pixels. Scroll far enough to retain the insertion
		// point even with wide glyphs. Blink must never shift the text.
		while ( first <= i && paint.cursorX + cursorWidth > width ) {
			paint.cursorX -= glyphs[ first ].advance;
			paint.begin = glyphs[ first++ ].end;
		}
	}
	paint.end = paint.begin;
	for ( int i = first; i < count; ++i ) {
		if ( glyphs[ i ].advance > width || ( limit > 0 && glyphs[ i ].end - paint.begin > limit ) ) {
			break;
		}
		width -= glyphs[ i ].advance;
		paint.end = glyphs[ i ].end;
	}
	return paint;
}
}
