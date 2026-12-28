// Copyright (C) 2026 JKX
#pragma once

// OpenJK's Academy UI allows eight directory levels below demos. Bound
// discovery work as well as result count, even for empty directory trees.
// Existing root library entries never count against a stock browser limit.
namespace jkx {

constexpr int demoScanLimit = 2048;

constexpr bool ScanDemoChildren( int depth, int folders, int recordings ) {
	return depth < 8 && folders < demoScanLimit && recordings < demoScanLimit;
}

constexpr bool DemoSubfolder( const char *path ) {
	// Caller has already validated the demos/ prefix.
	for ( int i = 0; path[ i ]; ++i ) {
		if ( i >= 6 && path[ i ] == '/' ) {
			return true;
		}
	}
	return false;
}

constexpr bool IncludeInstalledModFilters( bool jkxGame, int direction ) {
	return jkxGame && direction != 0;
}

} // namespace jkx
