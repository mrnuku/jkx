#pragma once

namespace jkx {
constexpr bool ScaleCampaignGait( bool multiplayer, bool transitioning, bool cinematic, bool locked ) {
	return !multiplayer && !transitioning && !cinematic && !locked;
}

// WP_ForcePowerRun reasserts sustained Grip and Lightning. Rank one
// starts a short gesture and does not request another hold each tick.
constexpr bool ResumeForceHold( int rank, bool ownsTorso, bool blocked ) {
	return rank > 1 && !ownsTorso && !blocked;
}
} // namespace jkx
