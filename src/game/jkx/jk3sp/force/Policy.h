// Copyright (C) 2026 JKX
#pragma once
#include "../../force/Rage.h"

namespace jkx {
// Drain starts its grab on both channels. Ranged Drain never requests
// START on activation, so the first held command normally selects HOLD.
constexpr bool DrainHoldJK3( bool playingStart, bool finished ) {
	return !playingStart || finished;
}

// Academy SP wp_saber.cpp. These IDs are internal and never sent on the wire.
constexpr bool LightningInFOV( float yaw, float pitch ) {
	return yaw >= -20 && yaw <= 20 && pitch >= -35 && pitch <= 35;
}

enum class campaignPower_t {
	Rage,
	Protect,
	Absorb,
	Drain,
	Sight,
	Count
};

// Academy permits defensive toggles in a lock while the contest owns both channels.
constexpr bool ForceGestureJK3( campaignPower_t power, int rank, bool paired ) {
	return !paired && rank < 3 &&
		   ( power == campaignPower_t::Protect || power == campaignPower_t::Absorb || power == campaignPower_t::Rage );
}

struct campaignPowerDef_t {
	const char *name;
	const char *level;
	const char *until;
	int			cost;
	int			duration[ 3 ];
};

constexpr campaignPowerDef_t campaignPowers[] = {
	{ "rage", "force_rage_level", "force_rage_until", 50, { 10000, 7500, 5000 } },
	{ "protect", "force_protect_level", "force_protect_until", 30, { 10000, 15000, 20000 } },
	{ "absorb", "force_absorb_level", "force_absorb_until", 30, { 20000, 20000, 20000 } },
	{ "drain", "force_drain_level", "force_drain_until", 1, { 1000, 500, 500 } },
	{ "sight", "force_sight_level", "force_sight_until", 20, { 5000, 10000, 20000 } } };
static_assert( sizeof( campaignPowers ) / sizeof( campaignPowers[ 0 ] ) == int( campaignPower_t::Count ) );

constexpr int HealAmountJK3( int skill ) {
	return skill == 0 ? 3 : skill == 1 ? 2 : 1;
}

constexpr bool SightVisible( int rank, bool actor, bool hint, float distance, float dot ) {
	const float range = rank == 1 ? 1024.0f : rank == 2 ? 2048.0f : 4096.0f;
	return rank > 0 &&
		   ( hint || ( ( actor || rank >= 2 ) &&
					   ( distance < 128.0f || ( distance <= range && dot >= 0.25f + 0.74f * distance / range ) ) ) );
}

constexpr int ProtectDamage( int damage, int rank ) {
	return rank <= 0 ? damage : damage <= 1 ? 0 : ( damage * ( 4 - rank ) + 3 ) / 4;
}

constexpr int AbsorbGain( int spent, int rank ) {
	return spent <= 0 || !rank ? 0 : spent < 3 ? 1 : ( spent / 3 ) * rank;
}

constexpr int AbsorbBalanceJK3( int energy, int maximum, int spent, int rank ) {
	// WP_AbsorbConversion clamps even a zero-cost Drain ray.
	const int gain = AbsorbGain( spent, rank );
	return energy >= maximum || gain >= maximum - energy ? maximum : energy + gain;
}

constexpr bool RageReadyJK3( bool player, int health, int recovery, int now ) {
	return recovery < now && health >= ( player ? 25 : 10 );
}

constexpr bool ForceGestureLegsJK3( campaignPower_t power, int rank ) {
	// Raven passes SETANIM_BOTH for fast Protect despite computing parts.
	// OpenJK later uses parts and plays that rank on the torso alone.
	return rank == 1 || ( rank == 2 && power == campaignPower_t::Protect );
}

// Academy SP WP_SaberDamageTrace and PM_Weapon. Leave idle and returning blades alone.
constexpr int RageAttackPower( int power, int rank, bool tired ) {
	return power == 0 ? 0 : tired ? 1 : power + rank;
}

constexpr float RageDamage( float damage, int rank, bool tired ) {
	return damage <= 0.1f ? damage : rank ? damage + rank * 5.0f : tired ? damage * 0.5f : damage;
}

constexpr int RageInterval( int rank ) {
	return rank == 1 ? 100 : rank == 2 ? 250 : 500;
}

constexpr int RageRecovery( int now, int end ) {
	return now + 10000 - ( end > now ? end - now : 0 );
}

// WP_ForcePowerRun rolls once per held check. ForceShootDrain rolls per eligible trace.
constexpr int BreakForceBound( int evasion, int skill, bool drain, bool grab ) {
	const int bound = 101 - evasion * ( grab ? 8 : 10 ) - skill * ( !drain ? 20 : grab ? 15 : 12 );
	return bound > 0 ? bound : 1;
}

constexpr int DrainAmount( int rank, bool grabbed, int absorb ) {
	return absorb ? ( rank > absorb ? rank - absorb : 0 ) : rank + ( grabbed ? 4 : 1 );
}
} // namespace jkx
