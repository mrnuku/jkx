#include "src/renderer/ScreenshotFormat.h"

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
