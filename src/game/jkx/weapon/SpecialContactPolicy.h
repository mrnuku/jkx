// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
enum class kickPose_t {
	NONE,
	FRONT,
	BACK,
	RIGHT,
	LEFT,
	SPIN,
	BF,
	RL,
	AIR_FRONT,
	AIR_BACK,
	AIR_RIGHT,
	AIR_LEFT,
	HILT,
	GETUP,
	SOULCAL,
	ARIAL_FORWARD,
	ARIAL_LEFT,
	ARIAL_RIGHT,
	CART_LEFT,
	CART_RIGHT,
	BACKFLIP,
	BUTTERFLY_FL,
	BUTTERFLY_FR,
	BUTTERFLY_LEFT,
	BUTTERFLY_RIGHT
};

// G_CheckClampUcmd and G_KickSomeMofos. Bit zero is the first trace,
// bit one the second. The campaign can trace both feet on the same tick.
constexpr int KickWindowsJK3( kickPose_t pose, int elapsed, int remaining, bool multiplayer, bool bolt, bool odd ) {
	if ( remaining <= 0 || pose == kickPose_t::NONE || ( multiplayer && pose > kickPose_t::GETUP ) ) {
		return 0;
	}
	switch ( pose ) {
		case kickPose_t::SPIN:
			return bolt ? elapsed >= 550 && elapsed <= 1050 : elapsed >= 400 && elapsed < 1200;
		case kickPose_t::BF:
			return bolt ? ( elapsed >= 750 && elapsed < 850 ) || ( elapsed >= 1400 && elapsed < 1500 )
						: elapsed >= 250 && elapsed < 450;
		case kickPose_t::RL:
			// Raven alternates continuously in MP because the short windows often missed.
			return multiplayer ? ( odd ? 1 : 2 ) : elapsed >= 250 && elapsed < 450 ? ( elapsed < 350 ? 1 : 2 ) : 0;
		case kickPose_t::AIR_FRONT:
			return elapsed >= 100 && remaining >= ( multiplayer ? 250 : 500 );
		case kickPose_t::AIR_BACK:
			return elapsed >= 100 && remaining >= ( multiplayer ? 250 : 400 );
		case kickPose_t::AIR_RIGHT:
		case kickPose_t::AIR_LEFT:
			return elapsed >= ( multiplayer ? 100 : 150 ) && remaining >= ( multiplayer ? 250 : 300 );
		case kickPose_t::SOULCAL:
			return elapsed >= 1400 && elapsed <= 1500;
		case kickPose_t::ARIAL_FORWARD:
			return ( elapsed >= 550 && elapsed <= 1000 ) + 2 * ( elapsed >= 800 && elapsed <= 1200 );
		case kickPose_t::ARIAL_LEFT:
		case kickPose_t::ARIAL_RIGHT:
			return ( elapsed >= 200 && elapsed <= 600 ) + 2 * ( elapsed >= 400 && elapsed <= 850 );
		case kickPose_t::CART_LEFT:
		case kickPose_t::CART_RIGHT:
			return ( elapsed >= 200 && elapsed <= 600 ) + 2 * ( elapsed >= 350 && elapsed <= 650 );
		case kickPose_t::BACKFLIP:
			return ( elapsed >= 300 && elapsed <= 900 ) + 2 * ( elapsed >= 600 && elapsed <= 900 );
		case kickPose_t::BUTTERFLY_FL:
		case kickPose_t::BUTTERFLY_FR:
			return ( elapsed >= 950 && elapsed <= 1300 ) + 2 * ( elapsed >= 1150 && elapsed <= 1600 );
		case kickPose_t::BUTTERFLY_LEFT:
		case kickPose_t::BUTTERFLY_RIGHT:
			return ( ( elapsed >= 100 && elapsed <= 450 ) || ( elapsed >= 1100 && elapsed <= 1350 ) ) +
				   2 * ( elapsed >= 900 && elapsed <= 1600 );
		default:
			return elapsed >= 250 && remaining >= 250;
	}
}

constexpr bool KickLeftJK3( kickPose_t pose, bool multiplayer, bool second ) {
	const bool left = pose == kickPose_t::LEFT || pose == kickPose_t::ARIAL_RIGHT || pose == kickPose_t::CART_RIGHT ||
					  pose == kickPose_t::BUTTERFLY_FR || pose == kickPose_t::BUTTERFLY_LEFT ||
					  ( !multiplayer && ( pose == kickPose_t::AIR_LEFT || pose == kickPose_t::AIR_RIGHT ) );
	return second != left;
}

constexpr bool KickStrongJK3( kickPose_t pose, bool multiplayer ) {
	return ( pose >= kickPose_t::SPIN && pose <= kickPose_t::RL ) ||
		   ( !multiplayer && ( ( pose >= kickPose_t::AIR_FRONT && pose <= kickPose_t::AIR_LEFT ) ||
							   pose == kickPose_t::GETUP || pose == kickPose_t::SOULCAL ) );
}

// G_GrabClient maps forward to LOCK_KYLE_GRAB3 which actually uses PA_2.
constexpr int GrapplePairJK3( bool multiplayer, int forward ) {
	return multiplayer ? ( forward > 0 ? 1 : forward < 0 ? 2 : 0 ) : ( forward > 0 ? 2 : forward < 0 ? 3 : 1 );
}

constexpr bool GrappleHeightJK3( bool multiplayer, float dz ) {
	return multiplayer ? dz > -4 && dz < 4 : dz >= -8 && dz <= 8;
}

// G_CanBeEnemy checks private duels before team mode. OnSameTeam never
// groups a player with a nonvehicle NPC, even if their factions agree.
constexpr bool GrappleEnemyMP( bool npc, bool isolated, bool teams, bool sameTeam, bool friendlyFire ) {
	return !isolated && ( npc || !teams || !sameTeam || friendlyFire );
}

constexpr bool GrapplePairIntactMP( bool mutual, bool bothHeld, float dz, float distanceSquared ) {
	return mutual && bothHeld && GrappleHeightJK3( true, dz ) && distanceSquared <= 64 * 64;
}

constexpr int GrappleBeatMP( int pair, int stage, int remaining ) {
	if ( stage < 0 || stage > 2 || remaining <= 0 ) {
		return 0;
	}
	const int deadline = pair == 1 ? ( stage == 0	? 3400
									   : stage == 1 ? 2550
													: 1300 )
								   : ( stage == 0	? 3200
									   : stage == 1 ? 2000
													: 1000 );
	// PA_2's second beat is voice only.
	return remaining >= deadline ? 0 : stage == 2 ? 30 : pair == 1 ? 10 : stage == 0 ? 20 : -1;
}

struct grappleBeat_t {
	int	 time;
	int	 minimum;
	int	 maximum;
	bool lethal;
};

// G_CheckClampUcmd, NPC victim. OpenJK 9671dd72 fixes the unreachable
// second PA_1 hit by changing the lower bound from 10500 to 1050.
constexpr grappleBeat_t GrappleBeatSP( int pair, int remaining ) {
	constexpr grappleBeat_t beats[][ 4 ] = {
		{ { 3150, 3, 5, false }, { 1150, 5, 8, false }, { 100, 10, 20, true } },
		{ { 5700, 7, 10, false }, { 5200, 3, 5, false }, { 4550, 10, 15, false }, { 3550, 10, 20, true } },
		{ { 3800, 5, 8, false }, { 3100, 5, 8, false }, { 1650, 7, 12, false } },
		{ { 100, 10, 20, true } } };
	if ( pair >= 1 && pair <= 4 && remaining >= 0 ) {
		for ( const grappleBeat_t &beat : beats[ pair - 1 ] ) {
			if ( beat.time && remaining <= beat.time && ( beat.time == 100 || remaining > beat.time - 100 ) ) {
				return beat;
			}
		}
	}
	return { };
}
} // namespace jkx
