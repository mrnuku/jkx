// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// ai_main.c BotAimLeading uses the sum of absolute velocity components
// for the lead distance, but projects along the normalized 3D direction.
constexpr int BotLeadUnits( float distance, float amount, float speed ) {
	return int( distance * 0.9 * amount * ( ( speed > 400 ? 400 : speed ) * 0.0012 ) );
}

constexpr int BotAimError( float accuracy, float skill, bool tricked, int revenge, bool visible, bool moving,
						   bool selfMoving ) {
	float error = accuracy / skill;
	if ( tricked ) {
		// The bot has to judge position by sound. Anger still improves its aim.
		error *= 7;
		if ( error < 30 ) {
			error = 30;
		}
	}
	error /= revenge;
	if ( visible ) {
		if ( !moving ) {
			return 0;
		}
		error += error * 0.25f;
		if ( selfMoving ) {
			error += error * 0.15f;
		}
	}
	return error < 1 ? 0 : error > 90 ? 90 : int( error );
}

constexpr float BotTurnFactor( bool academy, bool combat, float speed, float skill ) {
	if ( combat ) {
		if ( academy ) {
			speed *= skill <= 1 ? 0.4f : skill <= 2 ? 0.6f : skill <= 3 ? 0.8f : 1.0f;
		}
		speed *= skill;
	}
	return speed < 0.001f ? 0.001f : speed > 1 ? 1 : speed;
}

// q_math.c AngleMod truncates before masking, including for negative pitch.
constexpr float BotAngleMod( float angle ) {
	return ( int( angle * ( 65536 / 360.0 ) ) & 65535 ) * ( 360.0f / 65536 );
}

constexpr float BotTurnAxis( float angle, float goal, float &speed, float factor, float limit ) {
	angle	   = BotAngleMod( angle );
	float diff = angle - BotAngleMod( goal );
	if ( diff > 180 ) {
		diff -= 360;
	} else if ( diff < -180 ) {
		diff += 360;
	}
	// The command is capped, but Raven damps the unbounded speed for
	// the next frame unless the accumulated step exceeds a half turn.
	speed += speed - diff * factor;
	if ( speed > 180 ) {
		speed = limit;
	} else if ( speed < -180 ) {
		speed = -limit;
	}
	angle += speed > limit ? limit : speed < -limit ? -limit : speed;
	speed *= 0.45f * ( 1 - factor );
	return BotAngleMod( angle );
}
}
