#pragma once

// OpenJK's developer menu uses JPEG, TGA, PNG in that order. The normal
// renderer setting instead numbers TGA, PNG, JPEG. Keep both independent.
namespace jkx {
void UpdateScreenshot( );

struct uiScreenshot_t {
	const char *extension;
	bool		normalize;
	bool		valid;
};

constexpr bool ScreenshotToken( const char *text, const char *lower ) {
	while ( *lower ) {
		if ( *text != *lower && *text != *lower - 'a' + 'A' ) {
			return false;
		}
		++lower;
		++text;
	}
	return !*text;
}

// UI_UpdateScreenshot preserves recognized spelling (including "jpeg").
// The cvar's integer value is used only for nonalphabetic input.
constexpr uiScreenshot_t MenuScreenshotFormat( const char *text, int number ) {
	if ( ( text[ 0 ] >= 'a' && text[ 0 ] <= 'z' ) || ( text[ 0 ] >= 'A' && text[ 0 ] <= 'Z' ) ) {
		if ( ScreenshotToken( text, "png" ) ) {
			return { ".png", false, true };
		}
		if ( ScreenshotToken( text, "tga" ) ) {
			return { ".tga", false, true };
		}
		const bool jpeg = ScreenshotToken( text, "jpg" ) || ScreenshotToken( text, "jpeg" );
		return { ".jpg", !jpeg, jpeg };
	}
	return { number == 1 ? ".tga" : number == 2 ? ".png" : ".jpg", true, number >= 0 && number <= 2 };
}
}
