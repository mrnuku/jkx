// Copyright (C) 2026 JKX
#pragma once

// Raven's Outcast AI_Stormtrooper.cpp, NPC_CheckEnemyStealth and NPC_BSST_Attack.
namespace jk2 {
enum class sleepAction_t {
	STIR,
	CHECK_SIGHT,
	WAIT
};

constexpr sleepAction_t SleepShuffle( int now, int shuffleUntil, int sleepUntil ) {
	if ( shuffleUntil < now ) {
		return sleepAction_t::STIR;
	}
	if ( sleepUntil < now ) {
		return sleepAction_t::CHECK_SIGHT;
	}
	return sleepAction_t::WAIT;
}

enum class notice_t {
	NONE,
	CAUTIOUS,
	REALIZED
};

constexpr float TrooperVisibilityLoss( bool swamp, bool targetUnderwater, bool observerUnderwater, bool fog ) {
	if ( targetUnderwater ) {
		if ( swamp ) {
			return observerUnderwater ? 0.0f : 0.1f;
		}
		return observerUnderwater ? 0.15f : 0.35f;
	}
	return fog ? 0.15f : 0.0f;
}

constexpr notice_t RateTrooperSight( float distanceRatio, float horizontal, float vertical, float light,
									 float speedRatio, float turningRatio, float visibilityLoss, bool crouching,
									 bool swamp = false, bool look = true ) {
	if ( light < 0.1f || distanceRatio > 1.0f ) {
		return notice_t::NONE;
	}
	if ( distanceRatio < 0.075f ) {
		return notice_t::REALIZED;
	}
	float rating = 0.35f * ( 1 - distanceRatio ) +
				   0.2f * ( horizontal * horizontal * horizontal + vertical * vertical ) + 0.25f * ( light - 0.5f );
	rating *= 1 - visibilityLoss;
	rating += 0.25f * ( speedRatio > 1 ? 1 : speedRatio ) + 0.25f * turningRatio;
	if ( crouching ) {
		rating *= 0.9f;
	}
	if ( look && rating > ( swamp ? 0.6f * 0.75f : 0.6f ) ) {
		return notice_t::REALIZED;
	}
	return rating > 0.6f * 0.75f * 0.75f ? notice_t::CAUTIOUS : notice_t::NONE;
}

inline bool InTrooperFiringCone( float distanceSquared, float forwardDot ) {
	return forwardDot > 0.5f || distanceSquared * ( 1 - forwardDot ) < 10000.0f;
}

enum class blockedShot_t {
	DUCK_SQUADMATE,
	STAND,
	SEEK_CLEAR_SHOT
};

inline blockedShot_t ResolveBlockedShot( bool ducking, bool standing, bool sameSquad, bool blockerDucking,
										 bool blockerStanding ) {
	if ( !ducking && sameSquad && !blockerDucking && !blockerStanding ) {
		return blockedShot_t::DUCK_SQUADMATE;
	}
	if ( ducking && !standing ) {
		return blockedShot_t::STAND;
	}
	return blockedShot_t::SEEK_CLEAR_SHOT;
}
}
