// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
bool HideCampaignStatus( );
bool CenterPrintSP( const char *message, int y = 120 );
void ExitViewPromptSP( bool vehicle = false );

constexpr int ExitViewYSP( bool vehicle ) {
	return vehicle ? 412 : 456;
}

constexpr int CenterDurationSP( bool academy, float seconds ) {
	return academy ? 3000 : int( seconds * 1000.f );
}

// Raven treats punctuation as a legal line end, including East Asian full-width marks.
constexpr bool ScrollBreakSP( unsigned int c ) {
	return c == ' ' || c == '!' || c == '?' || c == ',' || c == '.' || c == ';' || c == ':' || c == 0x3000 ||
		   c == 0x3001 || c == 0x3002 || c == 0xff01 || c == 0xff1f || c == 0xff0c || c == 0xff0e || c == 0xff1b ||
		   c == 0xff1a || c == 0x30fb;
}

struct cameraBars_t {
	float alpha;
	float top;
	float bottom;
};

constexpr cameraBars_t CameraBarsSP( bool academy, bool opening, int elapsed ) {
	const float progress = elapsed <= 0 ? 0.f : elapsed >= 1000 ? 1.f : elapsed * .001f;
	const float alpha	 = opening ? progress : 1.f - progress;
	// CGCam_Disable uses 480/10 even though Academy opens to 480/6.
	const float height = alpha * ( academy && opening ? 80.f : 48.f );
	return { alpha, academy ? height * .7f : height, height };
}

// Both CG_DrawScrollText implementations leave room for the taller
// Asian glyphs by spacing all scripts at 1.5 medium font heights.
constexpr int ScrollLineHeightSP( float height ) {
	return height >= 1 ? int( 1.5f * height ) : 1;
}

constexpr bool ScrollFinishedSP( int y, int lines, int height ) {
	return y + lines * height < 1;
}

constexpr float ScrollTextY( int elapsed ) {
	return float( int( 480.f - elapsed / 50.f ) );
}

constexpr bool ShowCenterTextSP( int elapsed, int duration, bool cinematic ) {
	return !cinematic && elapsed >= 0 && elapsed < duration;
}
} // namespace jkx
