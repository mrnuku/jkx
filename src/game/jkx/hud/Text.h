// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Each glyph uses half a column but the full height of its row.
struct gridGlyph_t {
	float s;
	float t;
	float s2;
	float t2;

	constexpr explicit gridGlyph_t( int code )
		: s( ( code & 15 ) / 16.f ), t( ( ( code >> 4 ) & 15 ) / 16.f ), s2( s + 1.f / 32 ), t2( t + 1.f / 16 ) {
	}
};

// UI_DrawProportionalString maps both pulse and blink to the renderer
// blink bit. A requested drop shadow takes precedence over that bit.
constexpr bool ShowProportionalText( int milliseconds, bool shadow, bool blink ) {
	return shadow || !blink || !( milliseconds & 128 );
}

constexpr float TextBaseline( float y, int baseline, int point, float scale, bool topAligned ) {
	return y + ( baseline - ( topAligned ? 0.f : point * .5f ) ) * scale;
}

// RE_Font_StrLenPixels measures the widest line. RE_Font_DrawString
// returns to the original pen and advances one point size on LF only.
struct classicTextRun_t {
	float pen	  = 0;
	float widest  = 0;
	float lineTop = 0;

	constexpr bool Break( int letter, float point ) {
		if ( letter == '\n' ) {
			pen = 0;
			lineTop += point;
		}
		return letter == '\n' || letter == '\r';
	}

	constexpr void Advance( float width ) {
		pen += width;
		if ( pen > widest ) {
			widest = pen;
		}
	}
};

// The SP edit field reserves its gap even without a label. Both
// multiplayer versions reserve it only for non-empty captions.
constexpr float EditLabelGap( bool multiplayer, bool labeled ) {
	return !multiplayer || labeled ? 8.f : 0.f;
}

// Q4's localized text path builds at 15 units with four units of
// trailing padding. Measure with the same scale used to paint it.
constexpr float LocalizedLabelAdvance( float inkWidth, float point ) {
	return inkWidth > 0 ? ( inkWidth + 4.f ) * point / 15.f : 0.f;
}

// Only Academy SP shrinks the weapon and Force labels. Inventory
// continues to use the full small font in all four variants.
constexpr float SelectorTextScale( bool academy, bool multiplayer, bool inventory ) {
	return academy && !multiplayer && !inventory ? .9f : 1.f;
}

constexpr float SelectorTextTop( bool multiplayer, float scale ) {
	return 480.f - ( multiplayer ? 25.f : 24.f ) * scale;
}

}
