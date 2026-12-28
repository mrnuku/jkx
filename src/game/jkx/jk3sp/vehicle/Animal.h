// Copyright (C) 2026 JKX
#pragma once

#include "../../jk3/vehicle/Movement.h"
#include "../../jk3/vehicle/AnimalGait.h"

namespace jkx {
enum class animalExit_t {
	Fall,
	Roll,
	Dismount
};

// UpdateRider checks signed ps.speed, so reverse travel permits a roll.
constexpr animalExit_t AnimalUseJK3SP( bool flying, int speed, int right ) {
	return flying ? animalExit_t::Fall : speed <= 600 && right ? animalExit_t::Roll : animalExit_t::Dismount;
}

// NPC_AnimalUpdateLeader keeps the first leader in pack order on a tie.
// Slots survive a save and the last pack replaces a departing pack.
constexpr bool NearerAnimalPack( float distance, int slot, float nearest, int best ) {
	return best < 0 || distance < nearest || ( distance == nearest && slot < best );
}

constexpr bool AnimalNeighboringPoint( bool same, bool walkLink, float distanceSquared ) {
	return same || ( walkLink && distanceSquared < 400.0f * 400.0f );
}

enum class animalRoam_t {
	Route,
	Wander,
	Stand
};

constexpr animalRoam_t AnimalRoam( int choice ) {
	return choice < 8 ? animalRoam_t::Route : choice == 8 ? animalRoam_t::Wander : animalRoam_t::Stand;
}

constexpr bool AnimalChooseRoam( bool hasPath, int now, int deadline ) {
	return !hasPath && now > deadline;
}

// At the exact turbo deadline the regular speed limit already applies, but
// the walk cap starts one command later. Campaign playerState stores integers.
constexpr int AnimalSpeedJK3SP( float speed, int forward, float increment, float decel, float idle, float minimum,
								float maximum, float turboSpeed, int now, int turboUntil, bool walking ) {
	float cap = now < turboUntil ? turboSpeed : maximum;
	if ( now > turboUntil && walking ) {
		cap *= 0.275f;
	}
	return int( VehicleSpeedJK3( int( speed ), forward, increment, decel, idle, minimum, cap ) );
}
} // namespace jkx
