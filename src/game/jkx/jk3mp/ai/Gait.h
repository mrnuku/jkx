#pragma once

namespace jkx {

enum class wampaGait_t {
	Keep,
	Far,
	Close,
	Walk
};

constexpr wampaGait_t WampaGaitJK3MP( bool visible, float distance, int runSpeed ) {
	if ( visible && distance > 384 && runSpeed == 180 ) {
		return wampaGait_t::Far;
	}
	if ( distance > 256 && runSpeed == 300 ) {
		return wampaGait_t::Close;
	}
	return distance < 128 ? wampaGait_t::Walk : wampaGait_t::Keep;
}

constexpr const char *ForwardClipJK3MP( bool rancor, bool wampa, bool running, int runSpeed ) {
	// Rancors have no run cycle. Wampas run upright until they go on all fours.
	return rancor || !running ? "BOTH_WALK1" : wampa && runSpeed != 300 ? "BOTH_RUN2" : "BOTH_RUN1";
}

} // namespace jkx
