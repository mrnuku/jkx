#pragma once

namespace jkx {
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

// ProcessMoveCommands uses increments per 60 Hz reference frame in all three families.
constexpr float VehicleSpeedJK3( float speed, int forward, float speedInc, float speedIdleDec, float speedIdle,
								 float speedMin, float speedMax ) {
	if ( forward > 0 && speedInc > 0.0f ) {
		speed += speedInc;
	} else if ( forward < 0 ) {
		if ( speed > speedIdle ) {
			speed -= speedInc;
		} else if ( speed > speedMin ) {
			speed -= speedIdleDec;
		}
	} else if ( speed > 0.0f ) {
		speed = speed > speedIdleDec ? speed - speedIdleDec : 0.0f;
	} else if ( speed < 0.0f ) {
		speed = speed < -speedIdleDec ? speed + speedIdleDec : 0.0f;
	}
	return speed > speedMax ? speedMax : speed < speedMin ? speedMin : speed;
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

// G_ValidateBoard uses the right vector. Q4 axis 1 points left.
constexpr const char *BoardingAnimJK3( bool animal, float rightDot ) {
	if ( rightDot >= 0.5f ) {
		return animal ? "BOTH_VT_MOUNT_R" : "BOTH_VS_MOUNT_R";
	}
	if ( rightDot <= -0.5f ) {
		return animal ? "BOTH_VT_MOUNT_L" : "BOTH_VS_MOUNT_L";
	}
	return animal ? "BOTH_VT_MOUNT_B" : "BOTH_VS_MOUNTJUMP_L";
}

constexpr int BoardingDurationJK3( bool animal, int length ) {
	return length * ( animal ? 7 : 4 ) / 10;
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
