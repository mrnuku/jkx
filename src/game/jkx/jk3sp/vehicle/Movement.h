// Copyright (C) 2026 JKX
#pragma once
#include "../../jk3/vehicle/Movement.h"

namespace jkx {
// PM_CheckWaterJump measures both probes from the original -24 hull origin.
template<class Probe> constexpr bool WaterJumpLedgeJK3SP( int level, bool timed, int forward, int up, Probe probe ) {
	return level == 2 && !timed && ( forward > 0 || up > 0 ) && probe( 24 ) && !probe( 40 );
}

constexpr float WaterJumpSpeedJK3SP( float depth ) {
	return 350 + 2 * ( depth - 24 );
}

constexpr float SwimVerticalJK3SP( float headClearance, float request ) {
	if ( headClearance >= 12 ) {
		return request > 120 ? 0 : request - 120;
	}
	return headClearance < 0 ? request : request > 90 ? 30 : request - 60;
}

constexpr float SwimAccelerationJK3SP( float current, float wish, float seconds ) {
	const float step = 4 * seconds * wish;
	return current >= wish ? 0 : step < wish - current ? step : wish - current;
}

// AI_Animal keeps ten leaders, with distinct joining and leaving radii.
constexpr bool JoinAnimalPack( float distanceSquared ) {
	return distanceSquared < 800.0f * 800.0f;
}

constexpr bool LeaveAnimalPack( float distanceSquared ) {
	return distanceSquared > 1000.0f * 1000.0f;
}

constexpr bool CanLeadPack( int leaders ) {
	return leaders < 10;
}

enum class animalReaction_t {
	APPROACH,
	STOP,
	FLEE,
	NORMAL
};

constexpr animalReaction_t AnimalReaction( int now, int charm, int confusion, int alert ) {
	return now < charm		 ? animalReaction_t::APPROACH
		   : now < confusion ? animalReaction_t::STOP
		   : now < alert	 ? animalReaction_t::FLEE
							 : animalReaction_t::NORMAL;
}

constexpr bool VehicleTurboReadyJK3( int now, int turboTime, int recharge, int duration, float turboSpeed ) {
	return turboSpeed > 0.0f && duration > 0 && now - turboTime > recharge;
}

// SP Pilot_Steer_Vehicle. Only restart the deadline when the previous minimum has elapsed.
constexpr int PilotHoldDirection( int now, int until, bool enemySlideBreak ) {
	return now < until ? until : enemySlideBreak ? now + 500 : 0;
}

// SP PM_SetVehicleAngles applies side slip after the terrain angle.
// bankingSpeed gates the branch. Retail disabled the interpolation loop.
constexpr float VehicleBankRoll( float terrain, float rightSpeed, float maximum, float limit, bool sliding ) {
	const float bank = maximum > 0 ? terrain - rightSpeed * ( sliding ? 225.0f : 75.0f ) / maximum : terrain;
	return bank < -limit ? -limit : bank > limit ? limit : bank;
}

constexpr bool StartSlideBrake( int now, int turboUntil, bool flying, int forward, float roll ) {
	return now > turboUntil && !flying && forward < 0 && ( roll > 25.0f || roll < -25.0f );
}

// SpeederNPC::AnimateRiders checks use + strafe before turbo, flight and
// bank. A saber keeps its current hand's idle pose when looking behind.
constexpr const char *SpeederLookJK3SP( bool use, int right, bool saber ) {
	if ( !use || !right ) {
		return nullptr;
	}
	return saber ? "BOTH_VS_IDLE" : right < 0 ? "BOTH_VS_LOOKLEFT" : "BOTH_VS_LOOKRIGHT";
}

// AnimateRiders lets a turboing animal override either strafe key. Otherwise
// a neutral saber swing has no blaster-style dead zone. Without an enemy,
// zero asks RiderAttack to keep the weapon in its current hand.
constexpr int RiderSaberSideJK3SP( bool animalTurbo, int strafe, bool hasEnemy, float enemyRight ) {
	if ( animalTurbo ) {
		return 1;
	}
	return strafe || !hasEnemy ? strafe : enemyRight < 0.0f ? -1 : 1;
}

constexpr int RiderPoseBlendJK3SP( bool look, bool turbo, bool airborne ) {
	return look ? 400 : turbo ? 50 : airborne ? 800 : 300;
}

constexpr bool SpeederSlideJK3SP( bool braking, int now, int lastMove, int turboUntil, bool flying, int forward,
								  float roll ) {
	return braking ? forward < 0 && now - lastMove <= 500 : StartSlideBrake( now, turboUntil, flying, forward, roll );
}

// The Raven release scales only the positive throttle cap, even outside
// Xbox builds. OpenJK drops this step. The stored playerState speed is integral.
constexpr int SpeederSpeedJK3SP( float speed, int forward, float acceleration, float deceleration, float idle,
								 float minimum, float maximum ) {
	const float cap = forward > 0 ? maximum * ( forward / 127.0f ) : maximum;
	return int( VehicleSpeedJK3( speed, forward, acceleration, deceleration, idle, minimum, cap ) );
}

constexpr float SpeederSpinJK3SP( bool flying, float spin, float delta ) {
	if ( !flying ) {
		return 0.0f;
	}
	if ( spin == 0.0f ) {
		spin = delta < -15.0f ? -15.0f : delta > 15.0f ? 15.0f : delta;
	}
	return spin * 0.95f;
}

constexpr float SpeederRamRollJK3SP( int frames ) {
	return frames < 0 ? ( frames < -4 ? -8.0f : 8.0f ) : frames > 4 ? 8.0f : frames > 0 ? -8.0f : 0.0f;
}

enum class pilotAttack_t {
	NONE,
	FORWARD,
	AIM_SIDE,
	FIRE_SIDE
};

// AI_GalakMech.cpp Pilot_Steer_Vehicle. Aim and fire have distinct cones.
constexpr pilotAttack_t PilotAttack( float distance, float accuracy ) {
	if ( distance >= 2000 ) {
		return pilotAttack_t::NONE;
	}
	if ( accuracy > 0.95f ) {
		return pilotAttack_t::FORWARD;
	}
	if ( accuracy <= -0.60f || accuracy >= 0.60f ) {
		return pilotAttack_t::NONE;
	}
	return accuracy > -0.20f && accuracy < 0.20f ? pilotAttack_t::FIRE_SIDE : pilotAttack_t::AIM_SIDE;
}

// Allow one combined hull length of free space behind a stopped leader.
// At cruise reserve another half braking interval of travel in case the
// leader hits an obstacle and loses all speed before the next tick.
constexpr float PilotFollowSpeed( float gap, float contact, float leaderSpeed, float horizon ) {
	const float room = gap - 2.0f * contact;
	return ( leaderSpeed > 0 ? leaderSpeed * 0.5f : 0 ) + ( room > 0 && horizon > 0 ? room / horizon : 0 );
}

// Keep tactical throttle independent of a native heading reversal. A
// flanking pilot already owns a speed match and a ram owns the heading.
constexpr bool PilotBrakeForTurn( float alignment, bool hold, bool flank, bool avoiding, bool flying, bool ramming ) {
	return alignment < 0 && !hold && !flank && !avoiding && !flying && !ramming;
}

constexpr bool PilotAccelerate( float distance, float enemySpeed, float accuracy, bool riding ) {
	return ( !riding && accuracy > 0.99f && distance < 500.0f ) || ( distance > 500.0f && enemySpeed > 20.0f ) ||
		   distance > 1000.0f;
}

// SP G_CanJumpToEnemyVeh. All limits are strict.
constexpr bool CanJumpToEnemyVeh( float distance, float height, float speed, float otherSpeed, int side, float rightDot,
								  float alignment ) {
	return height < 50 && height > -50 && distance < 70 && speed > 100 && speed - otherSpeed < 100 &&
		   otherSpeed - speed < 100 && alignment > 0.2f &&
		   ( ( side > 0 && rightDot > 0.2f ) || ( side < 0 && rightDot < -0.2f ) );
}

constexpr float PilotFlankSpeed( float maximum, bool turbo, float distance, float enemySpeed, float alignment ) {
	float speed = maximum * ( turbo ? 1.35f : 1.15f );
	if ( distance < 1000.0f ) {
		speed = speed * ( distance / 1000.0f ) + enemySpeed;
		if ( speed < 5.0f && enemySpeed < 5.0f ) {
			speed = enemySpeed;
		}
		if ( alignment < 0.0f ) {
			speed *= 1.0f + alignment;
		}
	}
	return speed;
}

// Academy DoImpact, occupied speeder against world geometry.
constexpr float SpeederImpact( float magnitude, float hitPercent, float normalZ, float toughness, bool turbo ) {
	if ( magnitude < 80.0f ) {
		return 0.0f;
	}
	magnitude *= toughness > 0.0f ? hitPercent / toughness : hitPercent;
	if ( turbo ) {
		return magnitude * 5.0f;
	}
	return normalZ > 0.75f && hitPercent < 0.2f ? magnitude / 10.0f : magnitude;
}

constexpr bool CanStrafeRam( int held, float speed ) {
	return held >= 0 && held < 300 && speed > 400.0f;
}

constexpr bool PilotTurbo( float distance, float enemySpeed ) {
	return distance > 3000.0f && enemySpeed > 20.0f;
}
} // namespace jkx
