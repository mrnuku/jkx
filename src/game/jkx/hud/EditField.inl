// Copyright (C) 2026 JKX
#include "ControlTypeface.h"

// Both campaigns and Academy MP pass the field width in pixels.
// Outcast MP instead caps the characters after paintOffset.
template<class Paint>
static void PaintEditField( Paint &draw, const char *value, int cursorPos, bool editing, bool overstrike,
							int paintOffset, int maxPaintChars, const char *label, float x, float y, float width,
							float bottom, const idVec4 &color, int face, float scale, bool pixelWidth,
							bool retainedMP = false ) {
	const idMaterial  *material = NULL;
	const arenaFont_t *font		= ArenaTypefaceMP( face, material );
	const float		   point	= font ? float( font->point ) : 18.f;
	scale						= Min( scale, ( bottom - y ) / ( point * TextScaleMP( 1 ) ) );
	const bool				retainedField = retainedMP || !gameLocal.isMultiplayer;
	const controlTypeface_t type( retainedField );
	const float				pixels		 = type.Pixels( TextScaleMP( scale * point ) );
	const float				labelAdvance = retainedField ? type.Advance( label ) : -1;
	const float				labelWidth	 = labelAdvance > 0 ? ( idMath::Ceil( labelAdvance * pixels ) + 2 ) / type.px
															: SetupLabelWidth( label, face ) * scale;
	draw( "fieldLabel", label, x, y, labelWidth, color, face, scale, 0, y, bottom, false );
	const float offset = labelWidth + jkx::EditLabelGap( gameLocal.isMultiplayer, *label != '\0' );
	x += offset;
	if ( !pixelWidth ) {
		width -= offset;
	}
	if ( width <= 0 || scale <= 0 ) {
		return;
	}
	const char		*cursor		 = overstrike ? "_" : "|";
	const float		 cursorAdvance = retainedField && editing ? type.Advance( cursor ) : -1;
	const float		 cursorWidth   = !editing			  ? 0
									 : cursorAdvance >= 0 ? cursorAdvance * pixels / type.px
														  : SetupLabelWidth( cursor, face ) * scale;
	jkx::editGlyph_t glyphs[ 64 ];
	int				 count = 0;
	const char		*end   = value + idStr::Length( value );
	const float		 units = TextScaleMP( scale ) * TextAspectMP( );
	for ( const char *at = value; at < end && count < 64; ) {
		const char *start	= at;
		const int	escape	= idStr::ColorEscapeLength( at );
		float		advance = 0;
		if ( escape ) {
			at += escape;
		} else {
			const int letter = ArenaLetterMP( at, end );
			const float retained = retainedField ? type.Advance( idStr( start, 0, int( at - start ) ) ) : -1;
			advance				 = retained >= 0 ? retained * pixels / type.px
								   : font && font->glyphs[ letter ].advance
									   ? font->glyphs[ letter ].advance * units
									   : SetupLabelWidth( idStr( start, 0, int( at - start ) ), face ) * scale;
		}
		glyphs[ count++ ] = { int( at - value ), advance };
	}

	const jkx::editPaint_t paint = jkx::EditPaint( glyphs, count, paintOffset, editing ? cursorPos : -1,
												   pixelWidth ? 0 : maxPaintChars, width, cursorWidth );
	const idStr			   visible( value, paint.begin, paint.end );
	draw( "fieldValue", visible, x, y, width, color, face, scale, 0, y, bottom, false );
	// Text_PaintWithCursor overlays a blinking glyph at the measured prefix.
	// Inserting it in the string would move the entire suffix each blink.
	const int clock = gameLocal.isMultiplayer ? gameLocal.realClientTime : Sys_Milliseconds( );
	if ( editing && jkx::ShowProportionalText( clock, false, true ) ) {
		draw( "caret", cursor, x + paint.cursorX, y, width - paint.cursorX, color, face, scale, 0, y, bottom, false );
	}
}

static void SetupEditField( const char *value, int cursorPos, bool editing, bool overstrike, int paintOffset,
							int maxPaintChars, const char *label, float x, float y, float width, float bottom,
							const idVec4 &color, int face, float scale, bool pixelWidth ) {
	auto native = []( const char *, auto... args ) {
		SetupTextMP( args... );
	};
	PaintEditField( native, value, cursorPos, editing, overstrike, paintOffset, maxPaintChars, label, x, y, width,
					bottom, color, face, scale, pixelWidth );
}
