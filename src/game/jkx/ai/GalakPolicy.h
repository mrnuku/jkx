// Copyright (C) 2026 JKX
#pragma once

namespace jk2 {
// NPC_ShotEntity accepts breakables, including damageable actors. The
// ally veto only applies to cover fire after that test has failed.
constexpr int GalakAimChange( bool visible, bool armed, bool unsafe, bool clear ) {
	if ( !visible ) {
		return clear ? 0 : -1;
	}
	return !armed ? -1 : unsafe ? 0 : clear ? 2 : 1;
}

constexpr bool GalakAdvance( bool chase, bool standing, bool visible, bool clear, bool pursuing ) {
	// A clear shot doesn't clear a previously assigned chase goal.
	return chase && !standing && ( pursuing || !visible || !clear );
}

constexpr bool GalakReachedGoal( bool pending, bool arrived, bool visible, float distanceSquared ) {
	return arrived || ( !pending && visible && distanceSquared <= 10000 );
}

constexpr bool GalakFinalExplosion( int now, int death ) {
	return now - death >= 4000;
}

// NPC_Think keeps the full 100 ms FRAMETIME on the DeadThink branch.
// Check the absolute terminal deadline even if a previous tick was late.
constexpr bool GalakCorpseDue( int now, int death, int next ) {
	return now >= next || GalakFinalExplosion( now, death );
}

constexpr const char *GalakBlastTag( int roll ) {
	const char *const tags[] = { "flasha",	   "flashc",	 "hip_fr",	   "hip_fr",	"shldr_l",
								 "shldr_l",	   "uchest_r",	 "uchest_r",   "head_eyes", "head_eyes",
								 "l_leg_knee", "r_leg_knee", "l_leg_foot", "r_leg_foot" };
	return tags[ roll - 1 ];
}

// CLine::Update traces the visible cut farther than NPC_BSGM_Attack can damage.
constexpr int GalakBeamRange( bool damageTick ) {
	return damageTick ? 1024 : 2048;
}

enum class galakCut_t {
	EMBEDDED,
	MISS,
	HIT
};

// An embedded muzzle pins the cutting loop to the hand without rolling
// a damage sound. A flush contact still participates in both decisions.
constexpr galakCut_t GalakCut( bool startSolid, float fraction ) {
	return startSolid ? galakCut_t::EMBEDDED : fraction < 1 ? galakCut_t::HIT : galakCut_t::MISS;
}

constexpr bool GalakSpark( bool cutting, bool damageTick, int remaining ) {
	return cutting && !damageTick && remaining > 0;
}

constexpr bool GalakSmack( bool shield, float distanceSquared, float facing ) {
	return !shield && distanceSquared < 80 * 80 && facing > 0.3f;
}

constexpr bool GalakLaser( int generator, float distanceSquared, float facing, bool turret, bool bothBlocked,
						   int roll ) {
	return generator > 25 && facing > 0.3f && !turret &&
		   ( bothBlocked || ( !roll && distanceSquared > 256 * 256 && distanceSquared < 448 * 448 ) );
}

constexpr bool GalakAlternate( bool current, float distanceSquared, bool sentry, bool rapid, bool lob ) {
	if ( rapid && !sentry && distanceSquared < 256 * 256 ) {
		return false;
	}
	return current || ( lob && ( sentry || distanceSquared > 448 * 448 ) );
}

constexpr bool GalakCoverFire( bool lob, int elapsed, float muzzleSquared, float missSquared ) {
	return elapsed < 10000 && muzzleSquared >= ( lob ? 256 * 256 : 128 * 128 ) &&
		   ( elapsed <= 5000 || missSquared <= ( lob ? 512 * 512 : 256 * 256 ) );
}

// WP_LobFire tests the ideal speed first. Its skip calculation then
// starts at 200 even though the caller requests a minimum of 300.
constexpr int GalakLobSpeed( int attempt ) {
	return attempt ? ( attempt + 1 ) * 100 : 1500;
}

constexpr bool GalakGloat( bool chase, float horizontalSquared, int now, int deadline ) {
	return !chase || horizontalSquared <= 64 * 64 || now > deadline;
}
}
