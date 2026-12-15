#pragma once

namespace jkx {
// codemp WP_BRYAR_PISTOL. WP_BRYAR_OLD has a separate inventory identity.
constexpr int pistolIntervalJK3MP = 800;
constexpr int pistolSpeedJK3MP	  = 1600;

constexpr int PistolDamageJK3MP( bool alternate, int charge ) {
	return !alternate ? 10 : charge <= 1 ? 15 : 17 * charge;
}
} // namespace jkx
