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

// Only Academy SP shrinks the weapon and Force labels. Inventory
// continues to use the full small font in all four variants.
constexpr float SelectorTextScale( bool academy, bool multiplayer, bool inventory ) {
	return academy && !multiplayer && !inventory ? .9f : 1.f;
}

constexpr float SelectorTextTop( bool multiplayer, float scale ) {
	return 480.f - ( multiplayer ? 25.f : 24.f ) * scale;
}

}
