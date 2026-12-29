// Copyright (C) 2026 JKX
// The retained campaign controls use lowpixel. The converted Raven atlas
// supplies the requested point size, but its advances do not fit this face.
struct controlTypeface_t {
	float px	= Max( 1, renderSystem->GetScreenWidth( ) ) / 640.f;
	float py	= Max( 1, renderSystem->GetScreenHeight( ) ) / 480.f;
	float ratio = idMath::ClampFloat( 1.f, 2.f, cvarSystem->GetCVarFloat( "ui_retainedTextScale" ) );
	idStr path;

	explicit controlTypeface_t( bool campaign ) {
		if ( !campaign ) {
			return;
		}
		path = va( "fonts/%s/lowpixel", cvarSystem->GetCVarString( "sys_lang" ) );
		renderFontMetrics_t metrics;
		if ( !renderSystem->GetRetainedFontMetrics( path, 24, metrics ) ) {
			path = "fonts/english/lowpixel";
		}
	}

	// Retained glyph advances scale linearly. Measure at one cache size
	// rather than allocating another atlas for every trial point size.
	float Advance( const char *text ) const {
		const char *end	  = text + idStr::Length( text );
		float		width = 0;
		while ( text < end ) {
			unsigned int letter;
			const int	 length = LangDict_DecodeUtf8( text, int( end - text ), letter );
			if ( length > 0 ) {
				text += length;
			} else {
				letter = static_cast<byte>( *text++ );
			}
			renderFontGlyph_t glyph;
			if ( !renderSystem->GetRetainedFontGlyph( path, 24, letter, glyph ) ) {
				return -1;
			}
			width += glyph.advance;
		}
		return width / 24;
	}

	float Pixels( float size ) const {
		return Max( 1.f, idMath::Floor( size * py * ratio + .5f ) );
	}
};

// Both campaigns and Academy MP pass the field width in pixels.
// Outcast MP instead caps the characters after paintOffset.
template<class Paint>
static void PaintEditField( Paint &draw, const char *value, int cursorPos, bool editing, bool overstrike,
							int paintOffset, int maxPaintChars, const char *label, float x, float y, float width,
							float bottom, const idVec4 &color, int face, float scale, bool pixelWidth ) {
	const idMaterial  *material = NULL;
	const arenaFont_t *font		= ArenaTypefaceMP( face, material );
	const float		   point	= font ? float( font->point ) : 18.f;
	scale						= Min( scale, ( bottom - y ) / ( point * TextScaleMP( 1 ) ) );
	const bool				campaign = !gameLocal.isMultiplayer;
	const controlTypeface_t type( campaign );
	const float				pixels		 = type.Pixels( TextScaleMP( scale * point ) );
	const float				labelAdvance = campaign ? type.Advance( label ) : -1;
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
	const float		 cursorAdvance = campaign && editing ? type.Advance( cursor ) : -1;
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
			const float retained = campaign ? type.Advance( idStr( start, 0, int( at - start ) ) ) : -1;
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
