// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// NPC_BSSniper_Patrol makes the more accurate snipers react sooner.
// A grenadier always gets the full half-second to two-and-a-half second window.
constexpr int SpecialistDelayScale( bool sniper, int aim ) {
	return sniper ? 6 - aim : 5;
}

// Both releases use the origin-only InFOV overload here, before the muzzle trace.
constexpr bool GrenadierCone( bool melee, float yawError, float pitchError ) {
	return yawError <= ( melee ? 90 : 45 ) && pitchError <= ( melee ? 45 : 90 );
}

// A moving punch can begin at 64 units, but pursuit ends only at arm's reach.
constexpr bool GrenadierStop( float distanceSquared, float widths ) {
	return distanceSquared < ( widths + 16 ) * ( widths + 16 );
}

constexpr bool SniperSuppress( int aim, int now, int seen ) {
	return seen > 0 && now - seen < ( 5 - aim ) * 1000;
}

constexpr bool SpecialistCrouch( bool sniper, bool moving, bool ducking, bool watching ) {
	return !moving && ducking && ( !sniper || !watching );
}

constexpr bool SpecialistRelocate( bool chase, bool otherGoal, bool ducking, bool roaming, int unseen ) {
	return chase && !otherGoal && !ducking && !roaming && unseen > 3000;
}

constexpr int SpecialistHide( bool retreat, int maximum, int health ) {
	return retreat && maximum > health ? ( maximum - health ) * 100 : 0;
}

// Sniper_EvaluateShot tests weak damageables without excluding clients.
// Even an ally below 40 HP satisfies that retail branch. Grenadier_Attack
// accepts only the target or another client on the enemy team.
constexpr bool SpecialistShot( bool target, bool hostile, bool glass, bool damageable, int health, bool sniper ) {
	return target || hostile || ( sniper && ( glass || ( damageable && health < 40 ) ) );
}
}
