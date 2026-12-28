// Copyright (C) 2026 JKX
#pragma once

// OpenJK's developer menu uses JPEG, TGA, PNG in that order. The normal
// renderer setting instead numbers TGA, PNG, JPEG. Keep both independent.
namespace jkx {
void UpdateScreenshot( );

constexpr int CAMPAIGN_SHOT_SIZE = 256;

// R_LevelShot samples a 4 by 3 grid per output pixel. Native readback
// already supplies bottom-up RGB rows, matching TGA's default origin.
constexpr void CampaignShotPixel( const unsigned char *rgb, int width, int height, int x, int y, unsigned char *bgr ) {
	const float xScale	 = width / ( 4.0f * CAMPAIGN_SHOT_SIZE );
	const float yScale	 = height / ( 3.0f * CAMPAIGN_SHOT_SIZE );
	int			sum[ 3 ] = { };
	for ( int yy = 0; yy < 3; ++yy ) {
		const int row = static_cast<int>( ( y * 3 + yy ) * yScale );
		for ( int xx = 0; xx < 4; ++xx ) {
			const int			 column = static_cast<int>( ( x * 4 + xx ) * xScale );
			const unsigned char *src	= rgb + 3 * ( row * width + column );
			for ( int i = 0; i < 3; ++i ) {
				sum[ i ] += src[ 2 - i ];
			}
		}
	}
	for ( int i = 0; i < 3; ++i ) {
		bgr[ i ] = static_cast<unsigned char>( sum[ i ] / 12 );
	}
}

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
