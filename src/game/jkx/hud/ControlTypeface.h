// Copyright (C) 2026 JKX
#pragma once
#include "../../../idlib/LangDict.h"

// The converted Raven atlas supplies the requested point size. Use the
// retained face's advances when fitting labels to their actual columns.
struct controlTypeface_t {
	float px	= Max( 1, renderSystem->GetScreenWidth( ) ) / 640.f;
	float py	= Max( 1, renderSystem->GetScreenHeight( ) ) / 480.f;
	float ratio = idMath::ClampFloat( 1.f, 2.f, cvarSystem->GetCVarFloat( "ui_retainedTextScale" ) );
	idStr path;

	explicit controlTypeface_t( bool retained, const char *face = "lowpixel" ) {
		if ( !retained ) {
			return;
		}
		path = va( "fonts/%s/%s", cvarSystem->GetCVarString( "sys_lang" ), face );
		renderFontMetrics_t metrics;
		if ( !renderSystem->GetRetainedFontMetrics( path, 24, metrics ) ) {
			path = va( "fonts/english/%s", face );
		}
	}

	// A fitted 640x480 canvas has the same physical scale along both axes.
	void FitCanvas( ) {
		px = py = Min( px, py );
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

	// Fit the projected width while leaving room for RmlUi to snap each
	// physical edge. Scaling the font atlas for every trial would be costly.
	float Fit( const char *text, float width, float size ) const {
		const float advance = Advance( text );
		if ( advance <= 0 ) {
			return size;
		}
		const float limit = Max( 1.f, idMath::Floor( ( width * px - 2 ) / advance ) );
		return Min( size, limit / ( py * ratio ) );
	}
};
