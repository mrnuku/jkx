#pragma once

namespace jkx {
enum class cloakOrder_t {
	Keep,
	Hide,
	Reveal
};

// Academy saboteurs keep their current state while a timer is running.
// In particular, waiting out decloakwait does not itself break the cloak.
constexpr cloakOrder_t SaboteurOrderJK3( bool request, bool shields, bool cloaked, bool canCloak, bool canReveal ) {
	if ( request && !canCloak ) {
		return cloakOrder_t::Keep;
	}
	if ( request && shields ) {
		return cloaked ? cloakOrder_t::Keep : cloakOrder_t::Hide;
	}
	return cloaked && canReveal ? cloakOrder_t::Reveal : cloakOrder_t::Keep;
}

// NPC_BSSniper_Patrol makes the more accurate snipers react sooner.
// A grenadier always gets the full half-second to two-and-a-half second window.
constexpr int SpecialistDelayScaleSP( bool sniper, int aim ) {
	return sniper ? 6 - aim : 5;
}

// Both releases use the origin-only InFOV overload here, before the muzzle trace.
constexpr bool GrenadierConeSP( bool melee, float yawError, float pitchError ) {
	return yawError <= ( melee ? 90 : 45 ) && pitchError <= ( melee ? 45 : 90 );
}

// A moving punch can begin at 64 units, but pursuit ends only at arm's reach.
constexpr bool GrenadierStopSP( float distanceSquared, float widths ) {
	return distanceSquared < ( widths + 16 ) * ( widths + 16 );
}

constexpr bool SniperSuppressSP( int aim, int now, int seen ) {
	return seen > 0 && now - seen < ( 5 - aim ) * 1000;
}

constexpr bool SpecialistCrouchSP( bool sniper, bool moving, bool ducking, bool watching ) {
	return !moving && ducking && ( !sniper || !watching );
}

// CP_HORZ_DIST_COLL flattens the second search in both games. Academy
// also flattens that pass's visibility range test. Thermal always does.
constexpr bool SpecialistPointSP( bool academy, bool thermal, bool second, float collectionSquared,
								  float distanceSquared, float horizontalSquared, float visRange ) {
	const float range = thermal || ( academy && second ) ? horizontalSquared : distanceSquared;
	return collectionSquared < 512 * 512 && range <= visRange * visRange;
}

constexpr bool SpecialistRelocateSP( bool chase, bool otherGoal, bool ducking, bool roaming, int unseen ) {
	return chase && !otherGoal && !ducking && !roaming && unseen > 3000;
}

constexpr int SpecialistHideSP( bool retreat, int maximum, int health ) {
	return retreat && maximum > health ? ( maximum - health ) * 100 : 0;
}

// Sniper_EvaluateShot tests weak damageables without excluding clients.
// Even an ally below 40 HP satisfies that retail branch. Grenadier_Attack
// accepts only the target or another client on the enemy team.
constexpr bool SpecialistShotSP( bool target, bool hostile, bool glass, bool damageable, int health, bool sniper ) {
	return target || hostile || ( sniper && ( glass || ( damageable && health < 40 ) ) );
}
}
