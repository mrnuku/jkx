#include "../../../../idlib/LangDict.h"
#include "../../hud/Text.h"
#include "NamePaint.h"

struct arenaGlyph_t {
	int	   width;
	int	   height;
	int	   advance;
	int	   offset;
	int	   baseline;
	idVec4 uv;
};

struct arenaFont_t {
	arenaGlyph_t  glyphs[ 256 ];
	int			  point;
	int			  baseline;
	const idDict *source;
};

static const arenaFont_t *ArenaTypefaceMP( int face, const idMaterial *&material ) {
	if ( gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		return NULL;
	}
	const bool				 academy		= gameLocal.gameTitle == jkx::GAME_JK3;
	static const char *const keys[ 2 ][ 4 ] = {
		{ "jk2/hud/ocr_a", "jk2/hud/ergoec", "jk2/hud/anewhope", NULL },
		{ "jk3/hud/ocr_a", "jk3/hud/ergoec", "jk3/hud/anewhope", "jk3/hud/arialnb" } };
	static arenaFont_t fonts[ 2 ][ 4 ] = { };
	const int		   index		   = face >= 1 && face <= ( academy ? 4 : 3 ) ? face - 1 : 1;
	arenaFont_t		  &font			   = fonts[ academy ][ index ];
	const char		  *key			   = keys[ academy ][ index ];
	const idDict	  *metrics		   = gameLocal.FindEntityDefDict( key, false );
	if ( !metrics ) {
		return NULL;
	}
	if ( metrics != font.source ) {
		font.source	  = metrics;
		font.point	  = metrics->GetInt( "point" );
		font.baseline = metrics->GetInt( "baseline" );
		for ( int i = 32; i < 256; ++i ) {
			arenaGlyph_t &g = font.glyphs[ i ];
			char		  name[ 16 ];
			idStr::snPrintf( name, sizeof( name ), "glyph%d", i );
			const char *entry = metrics->GetString( name );
			if ( !*entry || sscanf( entry, "%d %d %d %d %d %f %f %f %f", &g.width, &g.height, &g.advance, &g.offset,
									&g.baseline, &g.uv.x, &g.uv.y, &g.uv.z, &g.uv.w ) != 9 ) {
				g.advance = 0;
			}
		}
	}
	material = declManager->FindMaterial( key, false );
	return material && font.point > 0 ? &font : NULL;
}

static const arenaFont_t *HudFontMP( bool smallFont, const idMaterial *&material ) {
	return ArenaTypefaceMP( smallFont ? 1 : 2, material );
}

static float TextAspectMP( ) {
	return float( SCREEN_WIDTH ) * Max( 1, renderSystem->GetScreenHeight( ) ) /
		   ( float( SCREEN_HEIGHT ) * Max( 1, renderSystem->GetScreenWidth( ) ) );
}

static float TextScaleMP( float size ) {
	return size * idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
}

static int ArenaLetterMP( const char *&text, const char *end ) {
	unsigned int letter = 0;
	const int	 count	= LangDict_DecodeUtf8( text, int( end - text ), letter );
	if ( count > 0 ) {
		text += count;
	} else {
		letter = static_cast<byte>( *text++ );
	}
	return letter < 256 ? int( letter ) : 0;
}

static float ArenaAdvanceMP( const arenaFont_t &font, const char *text, idVec2 *ink = NULL ) {
	const char *end	  = text + idStr::Length( text );
	float		width = 0;
	while ( text < end ) {
		const int escape = idStr::ColorEscapeLength( text );
		if ( escape ) {
			text += escape;
			continue;
		}
		const int letter = ArenaLetterMP( text, end );
		if ( !font.glyphs[ letter ].advance ) {
			// Preserve the native localized path for glyphs outside the atlas.
			return -1;
		}
		const arenaGlyph_t &glyph = font.glyphs[ letter ];
		if ( ink && letter != ' ' && glyph.height ) {
			const float top = float( font.baseline - glyph.baseline );
			ink->x			= Min( ink->x, top );
			ink->y			= Max( ink->y, top + glyph.height );
		}
		width += glyph.advance;
	}
	return width;
}

float jkxClassicMatchHud::TextWidth( const char *text, float size ) {
	if ( !text || !*text ) {
		return 0;
	}
	const idMaterial  *material = NULL;
	const arenaFont_t *font		= HudFontMP( false, material );
	const float		   advance	= font ? ArenaAdvanceMP( *font, text ) : -1;
	if ( advance >= 0 ) {
		return advance * 15 / font->point * TextScaleMP( size ) * TextAspectMP( );
	}
	idList<uiHudPrimitive_t> glyphs;
	uiManager->BuildHudText( text, .18f, 1024, 15, glyphs );
	float left	= 1024;
	float right = 0;
	for ( int i = 0; i < glyphs.Num( ); ++i ) {
		for ( int n = 0; n < 4; ++n ) {
			left  = Min( left, glyphs[ i ].points[ n ].x );
			right = Max( right, glyphs[ i ].points[ n ].x );
		}
	}
	return Max( 0.f, right - left ) * TextScaleMP( size ) * TextAspectMP( );
}

static int TextColorEscape( const char *cursor, const idVec4 &color, bool shadow ) {
	idVec4	  ink;
	bool	  reset	 = false;
	const int escape = idStr::ColorEscapeLength( cursor, &ink, &reset );
	if ( escape && !shadow ) {
		const int index = jkx::HudColorMP( cursor[ 1 ] );
		if ( index >= 0 ) {
			ink.Set( index & 1 ? 1 : 0, index & 2 ? 1 : 0, index & 4 ? 1 : 0, color.w );
		} else {
			ink.w = color.w;
		}
		renderSystem->SetColor( reset && index < 0 ? color : ink );
	}
	return escape;
}

static bool PaintArenaTextMP( const char *text, float x, float y, float width, const idVec4 &color, float size,
							  bool alignRight, bool alignLeft, bool smallFont, bool dropShadow = true,
							  bool topAligned = false, int face = 0 ) {
	const idMaterial  *material = NULL;
	const arenaFont_t *font		= face ? ArenaTypefaceMP( face, material ) : HudFontMP( smallFont, material );
	const float		   advance	= font ? ArenaAdvanceMP( *font, text ) : -1;
	if ( advance <= 0 ) {
		return false;
	}
	const float aspect = TextAspectMP( );
	const float scale  = Min( TextScaleMP( size ) * 15 / font->point, width / ( advance * aspect ) );
	const float left   = x - advance * scale * aspect * ( alignRight ? 1 : alignLeft ? 0 : 0.5f );
	const float top	   = jkx::TextBaseline( y, font->baseline, font->point, scale, topAligned );
	const char *end	   = text + idStr::Length( text );
	for ( int shadow = dropShadow ? 1 : 0; shadow >= 0; --shadow ) {
		const float offset = shadow * int( font->point * scale * 0.075f + 0.5f );
		float		pen	   = left + offset * aspect;
		renderSystem->SetColor( shadow ? idVec4( .15f, .15f, .15f, color.w ) : color );
		const char *cursor = text;
		while ( cursor < end ) {
			const int escape = TextColorEscape( cursor, color, shadow != 0 );
			if ( escape ) {
				cursor += escape;
				continue;
			}
			const int			letter = ArenaLetterMP( cursor, end );
			const arenaGlyph_t &g	   = font->glyphs[ letter ];
			if ( letter != ' ' && g.width && g.height ) {
				renderSystem->DrawStretchPic( pen + g.offset * scale * aspect, top + offset - g.baseline * scale,
											  g.width * scale * aspect, g.height * scale, g.uv.x, g.uv.y, g.uv.z,
											  g.uv.w, material );
			}
			pen += g.advance * scale * aspect;
		}
	}
	renderSystem->SetColor( colorWhite );
	return true;
}

idVec2 jkxClassicMatchHud::FontMetrics( const char *text, bool smallFont ) {
	const idMaterial  *material = NULL;
	const arenaFont_t *font		= HudFontMP( smallFont, material );
	const float		   advance	= font && text ? ArenaAdvanceMP( *font, text ) : -1;
	const float		   height	= font ? font->point : 15.f;
	const float width = advance >= 0 ? advance * TextScaleMP( 1 ) * TextAspectMP( ) : TextWidth( text, height / 15 );
	return idVec2( width, TextScaleMP( height ) );
}

void jkxClassicMatchHud::FontLine( const char *text, float x, float y, const idVec4 &color ) {
	Proportional( text, x, y, 640, color );
}

void jkxClassicMatchHud::Proportional( const char *text, float x, float y, float width, const idVec4 &color,
									   float scale, bool centered, bool smallFont, bool shadow, bool blink ) {
	if ( !text || !*text || !jkx::ShowProportionalText( gameLocal.realClientTime, shadow, blink ) ) {
		return;
	}
	const idMaterial  *material = NULL;
	const arenaFont_t *font		= HudFontMP( smallFont, material );
	const float		   height	= font ? font->point : ( smallFont ? 18.f : 20.f );
	Text( text, x, y, width, color, height * scale / 15, false, !centered, smallFont, shadow, true );
}

static float SetupLabelWidth( const char *text, int face ) {
	const idMaterial  *material = NULL;
	const arenaFont_t *font		= ArenaTypefaceMP( face, material );
	const float		   advance	= font ? ArenaAdvanceMP( *font, text ) : -1;
	return advance > 0 ? advance * TextScaleMP( 1 ) * TextAspectMP( ) : jkxClassicMatchHud::TextWidth( text, 1 );
}

static void SetupTextMP( const char *text, float x, float y, float width, const idVec4 &color, int face, float scale,
						 int align, float upper, float lower, bool caption ) {
	if ( !text || !*text || width <= 0 ) {
		return;
	}
	const idMaterial  *material = NULL;
	const arenaFont_t *font		= ArenaTypefaceMP( face, material );
	idVec2			   ink( 256, -256 );
	float			   advance	= font ? ArenaAdvanceMP( *font, text, &ink ) : -1;
	const bool		   native	= advance > 0;
	const float		   point	= native ? float( font->point ) : 15.f;
	const float		   hudScale = TextScaleMP( 1 );
	if ( !native ) {
		// Localized glyphs outside the western atlas use the same measured
		// native HUD primitives as the fallback in Text().
		idList<uiHudPrimitive_t> glyphs;
		uiManager->BuildHudText( text, .18f, 1024, 15, glyphs );
		float left	= 1024;
		float right = 0;
		ink.Set( 256, -256 );
		for ( int i = 0; i < glyphs.Num( ); ++i ) {
			for ( int n = 0; n < 4; ++n ) {
				const idVec2 &v = glyphs[ i ].points[ n ];
				left			= Min( left, v.x );
				right			= Max( right, v.x );
				ink.x			= Min( ink.x, v.y );
				ink.y			= Max( ink.y, v.y );
			}
		}
		advance = right - left + 4;
		scale *= ( font ? font->point : 18.f ) / point;
	}
	if ( ink.y <= ink.x || advance <= 0 ) {
		return;
	}
	const jkx::setupCaptionMP_t fit = jkx::SetupCaptionMP( y, scale * hudScale, advance * TextAspectMP( ), width,
														   caption ? point : 0, ink.x, ink.y, upper, lower );
	if ( fit.scale <= 0 ) {
		return;
	}
	const float size = point * fit.scale / ( 15 * hudScale );
	if ( !native ||
		 !PaintArenaTextMP( text, x, fit.y, width, color, size, align == 2, align == 0, false, false, true, face ) ) {
		jkxClassicMatchHud::Text( text, x, fit.y, width, color, size, align == 2, align == 0, false, false, true );
	}
}

float jkxClassicMatchHud::MenuLabelWidth( const char *text, int face ) {
	return renderSystem && uiManager && text && *text ? SetupLabelWidth( text, face ) : 0.f;
}

void jkxClassicMatchHud::MenuLabel( const char *text, float x, float y, float width, const idVec4 &color, int face,
									float scale, float height ) {
	if ( renderSystem && uiManager ) {
		SetupTextMP( text, x, y, width, color, face, scale, 0, y, y + height, false );
	}
}

static void SetupNameMP( const jkx::nameFieldMP_t &name, const char *label, float x, float y, float width, float bottom,
						 const idVec4 &color, int face, float scale, bool focused, bool academy ) {
	const idMaterial  *material = NULL;
	const arenaFont_t *font		= ArenaTypefaceMP( face, material );
	const float		   point	= font ? float( font->point ) : 18.f;
	scale						= Min( scale, ( bottom - y ) / ( point * TextScaleMP( 1 ) ) );
	const float labelWidth		= SetupLabelWidth( label, face ) * scale;
	SetupTextMP( label, x, y, labelWidth, color, face, scale, 0, y, bottom );
	const float offset = labelWidth + ( *label ? 8.f : 0.f );
	x += offset;
	if ( !academy ) {
		width -= offset;
	}
	if ( width <= 0 || scale <= 0 ) {
		return;
	}

	const bool		   editing	   = focused && name.editing;
	const char		  *cursor	   = name.overstrike ? "_" : "|";
	const float		   cursorWidth = editing ? SetupLabelWidth( cursor, face ) * scale : 0;
	jkx::nameGlyphMP_t glyphs[ sizeof( name.value ) ];
	int				   count = 0;
	const char		  *end	 = name.value + name.Length( );
	const float		   units = TextScaleMP( scale ) * TextAspectMP( );
	for ( const char *at = name.value; at < end; ) {
		const char *start	= at;
		const int	escape	= idStr::ColorEscapeLength( at );
		float		advance = 0;
		if ( escape ) {
			at += escape;
		} else {
			const int letter = ArenaLetterMP( at, end );
			advance			 = font && font->glyphs[ letter ].advance
								   ? font->glyphs[ letter ].advance * units
								   : SetupLabelWidth( idStr( start, 0, int( at - start ) ), face ) * scale;
		}
		glyphs[ count++ ] = { int( at - name.value ), advance };
	}
	// Outcast passes maxPaintChars. Academy passes the item's pixel width.
	const jkx::namePaintMP_t paint = jkx::NamePaintMP( glyphs, count, name.paintOffset, editing ? name.cursor : -1,
													   academy ? 0 : name.maxPaintChars, width, cursorWidth );
	const idStr				 value( name.value, paint.begin, paint.end );
	SetupTextMP( value, x, y, width, color, face, scale, 0, y, bottom );
	// Text_PaintWithCursor overlays a blinking glyph at the measured prefix.
	// Inserting it in the string would move the entire suffix each blink.
	if ( editing && jkx::ShowProportionalText( gameLocal.realClientTime, false, true ) ) {
		SetupTextMP( cursor, x + paint.cursorX, y, width - paint.cursorX, color, face, scale, 0, y, bottom );
	}
}

void jkxClassicMatchHud::CenterMenuLine( const char *text, float y, float width, float height, const idVec4 &color,
										 int face, float scale, bool caption ) {
	const float sx	= Min( 1.f, TextAspectMP( ) );
	const float sy	= Min( 1.f, 1.f / TextAspectMP( ) );
	const float top = 240 + ( y - 240 ) * sy;
	SetupTextMP( text, 320, top, width * sx, color, face, scale * sy, 1, top, top + height * sy, caption );
}
