#pragma once

class idActor;

namespace jkx {
bool ConsumeWalkerShotSP( idActor &driver, bool side, bool alt );

enum class walkerExit_t {
	Keep,
	Select,
	Unarmed
};

// CG_ChangeWeapon checks possession and weapon lock, but allows an empty
// pistol or blaster. Only Academy explicitly requests WP_NONE as fallback.
constexpr walkerExit_t WalkerExitSP( bool academy, bool ownsGun, bool locked ) {
	if ( locked ) {
		return walkerExit_t::Keep;
	}
	if ( ownsGun ) {
		return walkerExit_t::Select;
	}
	return academy ? walkerExit_t::Unarmed : walkerExit_t::Keep;
}

constexpr bool WalkerFirstPersonSP( bool academy, bool ownsGun, bool autoFirst ) {
	return !academy || ( ownsGun && autoFirst );
}

constexpr bool WalkerAmmoAvailableSP( int reserve, int cost ) {
	return reserve == -1 || reserve >= cost;
}
} // namespace jkx
