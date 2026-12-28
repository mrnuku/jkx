// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// ProcessOrientCommands and ProcessMoveCommands use the same inclusive
// drop deadline. An unpiloted ship uses its own orientation as rider input.
constexpr bool FighterDroppingJK3( int now, int until ) {
	return until > 0 && now <= until;
}

constexpr bool FighterLookOverrideJK3( bool arena, bool scaleCampaign, bool alternate ) {
	return arena ? !alternate : scaleCampaign;
}

// In SP a landed pilot can still pivot above one tenth of the ground
// trace. Arena FighterYawAdjust needs nonzero speed even during landing.
constexpr bool FighterYawInputJK3( bool arena, bool landing, float fraction, float speed ) {
	return landing ? fraction > 0.1f && ( !arena || speed != 0 ) : speed > 0;
}

// PM_SetWaterLevel probes from MINS_Z, not the banked fighter's hull.
// The campaign sets viewheight from the NPC's half height. Arena vehicles
// retain DEFAULT_VIEWHEIGHT from their unoccupied PM_CheckDuck.
template<typename InWater> constexpr int FighterWaterLevelJK3( bool arena, float halfHeight, InWater inWater ) {
	if ( !inWater( -23 ) ) {
		return 0;
	}
	const int viewHeight = arena ? 36 : static_cast<int>( halfHeight - 4 );
	if ( !inWater( -24 + ( viewHeight + 24 ) / 2 ) ) {
		return 1;
	}
	return inWater( viewHeight ) ? 3 : 2;
}

// PM_Friction runs both the profile and FLY_VEHICLE branches in the
// campaign. The arena skips the former and uses pm_friction without
// pm_stopspeed. Its client support exception only applies out of water.
// PMF_TIME_KNOCKBACK suppresses both campaign contributions and the
// arena's flight drag. Water still slows a ship during that interval.
constexpr float FighterFrictionJK3( bool arena, float length, float profile, float seconds, bool onPlayer,
									int waterLevel = 0, bool knockback = false ) {
	if ( length < 1 ) {
		return 0;
	}
	if ( arena && onPlayer && !waterLevel ) {
		return 1;
	}
	float drop = 0;
	if ( !knockback ) {
		drop = arena ? length * 6.0f * seconds : ( length < 100 ? 100 : length ) * profile * seconds * 2;
	}
	drop += length * waterLevel * seconds;
	return drop >= length ? 0 : ( length - drop ) / length;
}

constexpr bool FighterSuspendedJK3( int flags, bool occupied, float speed, int forward ) {
	return ( flags & 2 ) && !occupied && speed == 0.0f && forward <= 0;
}

constexpr bool FighterThrottleReadyJK3( float fraction, bool grounded, float speed, int forward, int up ) {
	return fraction >= 0.05f && ( speed != 0.0f || !grounded || forward != 0 || up > 0 );
}

constexpr bool FighterGroundJK3( float fraction, float normalZ ) {
	return fraction < 1.0f && normalZ >= 0.8f;
}

constexpr bool FighterLandedJK3( bool valid, float speed ) {
	return valid && speed == 0.0f;
}

constexpr bool FighterLandingJK3( bool occupied, bool ground, float speed, int forward, int up ) {
	return occupied && ground && speed <= 200.0f && ( forward < 0 || up < 0 );
}

constexpr bool FighterLaunchingJK3( bool occupied, bool ground, float speed, int up ) {
	return occupied && ground && speed <= 200.0f && up > 0;
}

constexpr bool FighterVerticalJK3( bool occupied, bool ground, float speed, int forward, int up, float fraction ) {
	// A pilot may accelerate away only once the ship clears the takeoff height.
	return ( forward <= 0 || fraction <= 0.7f ) && ( FighterLandingJK3( occupied, ground, speed, forward, up ) ||
													 FighterLaunchingJK3( occupied, ground, speed, up ) );
}

constexpr float FighterDecrementJK3( float scale, float timeMod, float value ) {
	// Raven's minimum step avoids spending bandwidth on tiny adjustments.
	const float amount = ( value < 0.0f ? -value : value ) * 0.05f * ( 1.0f + ( 1.0f - scale ) );
	const float step   = ( amount < 0.1f ? 0.1f : amount ) * ( timeMod * 0.1f );
	return value > step ? value - step : value < -step ? value + step : 0.0f;
}

constexpr float FighterTurnRollJK3( float roll, float yawDelta, float modifier, float limit, int strafe ) {
	// Raven's turn bank lives in curRoll. A strafe (including its recovery)
	// uses the pre-turn orientation instead, so the two banks never stack.
	if ( strafe ) {
		return roll;
	}
	const float turn = yawDelta > 8 ? 8 : yawDelta < -8 ? -8 : yawDelta;
	roll			 = FighterDecrementJK3( 0.93f, modifier * 2, roll - turn );
	// The capped bank contributes to yaw on this same command.
	if ( limit >= 0 ) {
		return roll > limit ? limit : roll < -limit ? -limit : roll;
	}
	return roll;
}

constexpr void FighterLiftJK3( float &speed, float &pitch, float &vertical, float fraction, int up, float increment,
							   float modifier ) {
	if ( up > 0 ) {
		vertical += increment;
	} else if ( up < 0 ) {
		vertical -= increment;
	} else {
		// Backing down alone softens the touchdown. Crouch keeps pushing down.
		if ( fraction != 0.0f ) {
			vertical -= increment;
		}
		if ( fraction <= 0.7f ) {
			vertical = FighterDecrementJK3( fraction, modifier * 5.0f, vertical );
			speed	 = 0.0f;
		}
	}
	pitch = FighterDecrementJK3( 0.7f, modifier * 10.0f, pitch );
}

constexpr int FighterGravityJK3( int gravity, bool inSpace, bool ground, float speed, float idle, int up ) {
	if ( ( !speed || speed < idle ) && up <= 0 ) {
		return inSpace && !ground ? gravity : int( ( idle - speed ) / 4.0f );
	}
	return 0;
}

// SP and the arena server run QAGAME. Predicted flight leaves gravity
// at zero, even when a server-side descent is in progress.
constexpr int FighterDescentJK3( bool server, bool damaged, int number, bool suspended, int gravity, bool inSpace,
								 bool ground, float speed, float idle, int up, float &vertical ) {
	if ( !server ) {
		return 0;
	}
	if ( damaged ) {
		// In space Raven distributes the loss of control by entity number.
		if ( inSpace && !( number & 3 ) ) {
			return 0;
		}
		if ( inSpace && !( number & 2 ) ) {
			vertical = 80.0f;
			return -500;
		}
		vertical = -80.0f;
		return 500;
	}
	return suspended ? 0 : FighterGravityJK3( gravity, inSpace, ground, speed, idle, up );
}

constexpr float FighterThrottleJK3( float speed, int forward, int up, float increment, float decel, float idleAccel,
									float idle, float minimum, float brake, bool sticky, bool ground ) {
	if ( forward > 0 && increment != 0.0f ) {
		return speed + increment;
	}
	if ( forward < 0 || up < 0 ) {
		if ( up < 0 ) {
			// Braking alone replaces both rates. With reverse input it adds
			// to them, without another frame scale on the brake command.
			increment = forward ? increment + brake : brake;
			decel	  = forward ? decel + brake : brake;
		}
		if ( speed > idle ) {
			return speed - increment;
		}
		if ( speed <= minimum ) {
			return speed;
		}
		if ( ground ) {
			return speed - increment;
		}
		// Braking below idle cannot stop a fighter in midair.
		return speed - decel < 200.0f ? 200.0f : speed - decel;
	}
	if ( sticky && speed > 200.0f ) {
		return speed;
	}
	if ( !ground && ( sticky || idle > 0.0f ) ) {
		if ( speed < idle ) {
			return speed + idleAccel > idle ? idle : speed + idleAccel;
		}
		if ( !sticky && speed > 0.0f ) {
			return speed - decel < idle ? idle : speed - decel;
		}
		return speed;
	}
	return speed > 0.0f ? speed - decel : speed < 0.0f ? speed + decel : speed;
}

// Both m_fStrafeTime and arena's hackingTime are integer fields.
// Exhausting a side requires releasing or reversing.
constexpr float FighterStrafeJK3( int &time, int right, float currentRight, float strafeSpeed, float modifier ) {
	const float step = 50.0f * modifier;
	if ( !right ) {
		time = int( time > step ? time - step : time < -step ? time + step : 0.0f );
		return 0.0f;
	}
	const float sign = right > 0 ? 1.0f : -1.0f;
	if ( time * sign <= -2000.0f ) {
		return 0.0f;
	}
	time = int( time - sign * step );
	// Do not compound velocity already carried in the requested direction.
	if ( currentRight * sign > 0.0f ) {
		strafeSpeed -= currentRight * sign;
	}
	return strafeSpeed > 0.0f ? sign * strafeSpeed * modifier : 0.0f;
}
} // namespace jkx
