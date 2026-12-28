// Copyright (C) 2026 JKX
#include "src/renderer/ScreenshotFormat.h"

constexpr bool CheckCampaignShotPixel( ) {
	unsigned char		bgr[ 3 ]	= { };
	const unsigned char corner[ 6 ] = { 1, 2, 3, 42, 17, 8 };
	jkx::CampaignShotPixel( corner, 2, 1, 255, 255, bgr );
	if ( bgr[ 0 ] != 8 || bgr[ 1 ] != 17 || bgr[ 2 ] != 42 ) {
		return false;
	}
	// At 1024x768, the first output sample spans exactly four columns
	// and three rows. Include the first and last texels in the mean.
	unsigned char source[ 3 * 1024 * 3 ] = { };
	source[ 0 ]							 = 120;
	source[ ( 2 * 1024 + 3 ) * 3 + 2 ]	 = 143;
	jkx::CampaignShotPixel( source, 1024, 768, 0, 0, bgr );
	return bgr[ 0 ] == 11 && bgr[ 1 ] == 0 && bgr[ 2 ] == 10;
}

static_assert( CheckCampaignShotPixel( ) );

constexpr bool CheckScreenshotFormat( const char *token, int number, const char *expected, bool normalize,
									  bool valid ) {
	const jkx::uiScreenshot_t result = jkx::MenuScreenshotFormat( token, number );
	return result.extension[ 0 ] == '.' && jkx::ScreenshotToken( result.extension + 1, expected ) &&
		   result.normalize == normalize && result.valid == valid;
}

static_assert( CheckScreenshotFormat( "jpg", 0, "jpg", false, true ) );
static_assert( CheckScreenshotFormat( "JpEg", 0, "jpg", false, true ) );
static_assert( CheckScreenshotFormat( "TGA", 0, "tga", false, true ) );
static_assert( CheckScreenshotFormat( "png", 0, "png", false, true ) );
static_assert( CheckScreenshotFormat( "0", 0, "jpg", true, true ) );
static_assert( CheckScreenshotFormat( "1", 1, "tga", true, true ) );
static_assert( CheckScreenshotFormat( "2", 2, "png", true, true ) );
static_assert( CheckScreenshotFormat( "-1", -1, "jpg", true, false ) );
static_assert( CheckScreenshotFormat( "3", 3, "jpg", true, false ) );
static_assert( CheckScreenshotFormat( "png2", 0, "jpg", true, false ) );
