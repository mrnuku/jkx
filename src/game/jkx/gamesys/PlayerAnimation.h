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

constexpr bool BodyShotStarted( int now, int shotTime, int weapon, int shotWeapon ) {
	return shotTime >= 0 && shotTime <= now && weapon == shotWeapon;
}

// PM_SetAnim applies RESTART to the requested attack, never to a higher-priority
// hold that kept the channel. The other channel can still accept the same shot.
constexpr bool RestartBodyShot( bool firing, bool attackChannel, int shotTime, int previousShot ) {
	return firing && attackChannel && shotTime != previousShot;
}
} // namespace jkx
