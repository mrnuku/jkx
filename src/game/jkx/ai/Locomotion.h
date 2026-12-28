// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Academy PM_Footsteps gives hostile walkers their regular forward
// footsteps instead of the small incidental alert. Retreats and
// crouches run their own checks before the team test.
constexpr int QuietGaitOddsJK3SP( bool crouched, bool running, bool backward, bool friendly ) {
	return crouched ? 20 : running || ( !backward && !friendly ) ? 0 : 10;
}

constexpr bool QuietGaitTickJK3SP( int now, int elapsed ) {
	return elapsed > 0 && ( now < elapsed || now / 50 != ( now - elapsed ) / 50 );
}

// Outcast's original model declarations may already have a dedicated
// crouch cycle. Use the duelist's shared library when the alias is absent.
constexpr bool UseCrouchLibrary( bool academy, bool arena, bool jedi, bool alias ) {
	return academy || ( !arena && jedi && !alias );
}

// PM_Footsteps holds the last crouch frame in both campaigns. Academy
// arena requests a distinct idle clip. All use the same walking directions.
constexpr const char *HumanoidCrouchClip( bool arena, bool moving, bool backward ) {
	if ( moving ) {
		return backward ? "BOTH_CROUCH1WALKBACK" : "BOTH_CROUCH1WALK";
	}
	return arena ? "BOTH_CROUCH1IDLE" : "BOTH_CROUCH1";
}

// PM_WalkMove caps the wish speed after command scaling. A partial
// stick deflection below the limit still requests its original speed.
constexpr float DuckWishSpeed( float wish, float speed, bool crouched, bool grounded ) {
	return crouched && grounded && wish > speed * 0.5f ? speed * 0.5f : wish;
}

// Academy PM_SetAnimFinal drops the blend when it swaps a reversed
// clip's endpoints. A negative source frameLerp survives MD5 conversion.
constexpr int CampaignGaitBlend( bool academy, bool reverse, int requested ) {
	return requested <= 0 || ( academy && reverse ) ? 0 : 100;
}

// An independently resumed torso can match the current leg frame with
// a different start time. Do not copy the gait rate onto a held pose.
constexpr bool SharesGaitRate( bool sameAnim, bool loop, bool sameStart, bool samePhase ) {
	return sameAnim && loop && ( sameStart || samePhase );
}

// Academy PmoveSingle clears the animation command only after a full
// second without meaningful travel. The actual movement has already run.
constexpr bool GaitStallPoseJK3SP( bool animMove, bool forward, bool backward, bool duckWalk, bool stalled, bool idle,
								   bool duckIdle ) {
	return ( animMove && ( forward || backward || duckWalk ) ) || ( stalled && ( idle || duckIdle ) );
}

constexpr int GaitStallStartJK3SP( int now, int previous, float resultSpeed ) {
	return resultSpeed > 5.0f ? -1 : previous < 0 ? now : previous;
}

constexpr bool GaitStalledJK3SP( int now, int since, bool walking ) {
	return walking && since >= 0 && now - since > 1000;
}

constexpr float GaitSpeedOfAnimJK3SP( bool crouched, bool hazard, bool rancor, bool walking, int style ) {
	if ( crouched ) {
		return 75.0f;
	}
	if ( hazard || rancor ) {
		return hazard ? 50.0f : 173.0f;
	}
	if ( walking ) {
		return style == 6 || style == 7 ? 100.0f : 50.0f;
	}
	return style == 7 ? 250.0f : 150.0f;
}

// PM_SetAnimFinal clamps in Ghoul2's 20 Hz clock. Preserve OpenJK's full
// speed cap and convert back to a multiplier of the native clip rate.
constexpr float GaitRateJK3SP( float baseSpeed, float timeScaleMod, float resultSpeed, float moveSpeedOfAnim ) {
	const float animSpeed		 = baseSpeed * timeScaleMod * ( resultSpeed / moveSpeedOfAnim );
	const float maxPlaybackSpeed = 1.5f * timeScaleMod;
	return ( animSpeed < 0.01f ? 0.01f : animSpeed > maxPlaybackSpeed ? maxPlaybackSpeed : animSpeed ) / baseSpeed;
}

constexpr int ScriptCommandByte( int value ) {
	const int byte = value & 255;
	return byte >= 128 ? byte - 256 : byte;
}

constexpr float ScriptCommandSpeed( float speed, bool backward, bool walking, bool grounded ) {
	return backward && !walking && grounded ? speed * 0.75f : speed;
}

// Both campaign PM_CmdScale paths preserve the largest axis rather than
// the vector length, even below full stick deflection.
constexpr float NpcCommandScaleSP( float speed, int peak, float total ) {
	return peak ? speed * peak / ( 127.0f * total ) : 0.0f;
}

// Only Outcast runs ClientThink's grounded reverse penalty on a direct
// NPC command. Academy's equivalent is inside autonomous STEER::DeActivate.
constexpr float ControlledSpeedSP( bool academy, float speed, bool backward, bool walking, bool grounded ) {
	return academy ? speed : ScriptCommandSpeed( speed, backward, walking, grounded );
}

// In Academy USENEWNAVSYSTEM excludes NPCs from ClientAlterSpeed.
// Q3_GetFloat can still read a stored forced byte on those actors.
constexpr int NpcCommandAxisSP( bool academy, int command, int forced ) {
	return !academy && forced ? forced : command;
}

// NPC_CheckCombatMove separates the direction of travel from the view.
// A watch order on the goal itself doesn't require a strafe.
constexpr bool CombatMove( bool slide, bool enemyGoal, int goal, int watch ) {
	return slide || enemyGoal || ( goal != 0 && watch != 0 && goal != watch );
}

constexpr int MoveCommandByte( float dot ) {
	// G_UcmdMoveForDir floors, including negative values. Clamp before the
	// signed-byte conversion because a normalized dot can exceed one.
	const float scaled = dot < -1 ? -127.0f : dot > 1 ? 127.0f : dot * 127.0f;
	const int	value  = int( scaled );
	return value - ( scaled < value ? 1 : 0 );
}

constexpr int DesiredNPCSpeed( int desired, int current, float distance, bool slow ) {
	if ( !slow || current < 80 || distance >= 128 || desired <= 16 ) {
		return desired;
	}
	const float scaled	= desired * distance / 128.0f;
	const int	rounded = int( scaled ) + ( scaled > int( scaled ) ? 1 : 0 );
	return rounded < 16 ? 16 : rounded;
}

// Both ClientThink callers pass false for fullWalkAcc and fullRunAcc.
// Only the acceleration into a walk is gradual. Braking and running snap.
constexpr int AccelerateNPC( int current, int desired, int walk, int acceleration ) {
	return ( acceleration > 0 && desired <= walk && desired - current > acceleration ) ? current + acceleration
																					   : desired;
}

constexpr int TurnSpeedNPC( int current, float angle, float distance ) {
	if ( angle > 45.0f ) {
		return 0;
	}
	return distance < 100.0f && angle > 0 ? int( current * ( ( 180.0f - angle ) / 180.0f ) ) : current;
}

constexpr float SeekSpeedJK3( float speed, float distance, float slowingDistance ) {
	return slowingDistance > 0 && distance < slowingDistance ? speed * distance / slowingDistance : speed;
}
}
