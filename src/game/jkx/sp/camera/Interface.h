#pragma once

namespace jkx {
bool HideCampaignStatus( );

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

constexpr float ScrollTextY( int elapsed ) {
	return 480.f - elapsed / 50.f;
}

constexpr bool ShowCenterTextSP( int elapsed, int duration, bool cinematic ) {
	return !cinematic && elapsed >= 0 && elapsed < duration;
}
} // namespace jkx
