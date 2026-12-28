// Copyright (C) 2026 JKX
// Outcast SP bg_pmove.cpp (PM_CheckJump, PM_GetLandingAnim) and bg_pangles.cpp
// (PM_AdjustAngleForWallRun), Raven Software. Q4 integrates the resulting velocity.
#include "../common/gamesys/Animation.h"
#include "../gamesys/Jump.h"
#include "../weapon/SpecialContact.h"
#include "../movement/Movement.h"
#include "../jk3sp/Movement.h"
#include "force/Jump.h"
#include "ItemFeedback.h"

namespace jkx {
static bool SetJumpPose( idPlayer &player, const char *clip ) {
	idAnimator &animator = *player.GetAnimator( );
	const int	anim	 = animator.GetAnim( clip );
	if ( animator.GetAnim( anim ) ) {
		player.spawnArgs.Set( "jump_pose", clip );
		const rvWeapon *weapon = player.weapon;
		const bool		busy   = weapon && ( weapon->nextAttackTime > gameLocal.time || !weapon->IsReady( ) );
		player.spawnArgs.SetBool( "jump_legs_only",
								  busy || gameLocal.time < player.spawnArgs.GetInt( "force_weapon_until" ) );
		// Academy PM_CheckJump sets the long-leap hold before stopping Speed.
		// The leap exclusion tests the previous legs, not the incoming clip.
		const float timeScaleMod = GetTimeScaleMod( player );
		if ( !idStr::Cmp( clip, "BOTH_FORCELONGLEAP_START" ) ) {
			player.spawnArgs.SetFloat( "long_leap_rate", timeScaleMod );
		}
		player.spawnArgs.SetInt( "jump_pose_end",
								 gameLocal.time + CampaignAnimHold( animator.AnimLength( anim ), timeScaleMod ) );
		return true;
	}
	return false;
}

static bool JumpCameraAllowsFlip( idPlayer &player ) {
	return pm_thirdPerson.GetBool( ) && !player.IsZoomed( ) && !player.spawnArgs.GetBool( "binoculars_active" ) &&
		   !player.spawnArgs.GetBool( "goggles_active" ) && !player.spawnArgs.GetBool( "disruptor_zoom" );
}

static const char *ForceLandingClip( const char *clip ) {
	if ( !idStr::Icmpn( clip, "BOTH_FORCEJUMP", 14 ) ) {
		return va( "BOTH_FORCELAND%s", clip + 14 );
	}
	if ( !idStr::Icmpn( clip, "BOTH_FORCEINAIR", 15 ) ) {
		return va( "BOTH_FORCELAND%s", clip + 15 );
	}
	return NULL;
}

static void LandFromJump( idPlayer &player, int direction ) {
	idDict	   &args	  = player.spawnArgs;
	idAnimator &animator  = *player.GetAnimator( );
	const char *airClip	  = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	const int	remaining = args.GetInt( "jump_pose_end" ) - gameLocal.time;
	const bool	finishRun = remaining > 500 && ( !idStr::Cmp( airClip, "BOTH_WALL_RUN_RIGHT" ) ||
												 !idStr::Cmp( airClip, "BOTH_WALL_RUN_LEFT" ) );
	const char *land	  = ForceLandingClip( airClip );
	if ( !idStr::Icmpn( args.GetString( "jump_pose" ), "BOTH_FORCELONGLEAP_", 19 ) ) {
		land = "BOTH_FORCELONGLEAP_LAND";
	} else if ( finishRun ) {
		land = airClip;
	} else if ( !land ) {
		land = jk2LandClips[ direction ];
		if ( args.GetString( "jump_pose" )[ 0 ] ) {
			land = direction == JK2_MOVE_BACKWARD ? "BOTH_LANDBACK1" : "BOTH_LAND1";
		}
	}
	const int hold =
		finishRun ? remaining
				  : CampaignAnimHold( animator.AnimLength( animator.GetAnim( land ) ), GetTimeScaleMod( player ) );
	args.Set( "landing_pose", land );
	args.SetInt( "landing_until", gameLocal.time + hold );
	args.Delete( "wall_direction" );
	args.Delete( "jump_pose" );
	args.Delete( "jump_pose_end" );
	args.Delete( "long_leap_rate" );
	args.Delete( "jump_legs_only" );
	args.Delete( "takeoff_until" );
	args.Delete( "jump_start_height" );
	args.Delete( "jump_extend" );
	args.Delete( "jump_played_cue" );
	args.Delete( "jump_drain_at" );
}

static void SelectRisingPose( idPlayer &player, int rank, const idVec3 &velocity, const idAngles &angles ) {
	const usercmd_t &input = player.usercmd;
	const idAnimBlend &legs	   = *player.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *clip	   = legs.AnimFullName( );
	const bool		   academy = player.GetGameTitle( ) == GAME_JK3;
	if ( academy && HoldAirKickJK3( clip, legs.GetEndTime( ) - gameLocal.time ) ) {
		return;
	}
	if ( CanFlipOnAscent( clip, academy ) && JumpCameraAllowsFlip( player ) &&
		 !jkxWeaponSaber::RestrictsMovement( player, "no_flips" ) && ( input.forwardmove || input.rightmove ) ) {
		SetJumpPose( player, jkx::DirectionalJumpClip( input.forwardmove, input.rightmove, true, true ) );
	} else if ( rank > 1 ) {
		const idMat3 yaw	 = idAngles( 0, angles.yaw, 0 ).ToMat3( );
		const float	 forward = velocity * yaw[ 0 ];
		const float	 right	 = velocity * -yaw[ 1 ];
		if ( idMath::Fabs( right ) > 1.5f * idMath::Fabs( forward ) ) {
			if ( idMath::Fabs( right ) > 150.0f ) {
				SetJumpPose( player, right > 0 ? "BOTH_FORCEJUMPRIGHT1" : "BOTH_FORCEJUMPLEFT1" );
			}
		} else if ( idMath::Fabs( forward ) > 150.0f ) {
			SetJumpPose( player, forward > 0 ? "BOTH_FORCEJUMP1" : "BOTH_FORCEJUMPBACK1" );
		}
	}
}

static bool JumpBlockedSP( idPlayer &actor, bool academy ) {
	if ( PlayerPosture( actor ) != playerPosture_t::Free ) {
		return true;
	}
	const idAnimBlend &legs = *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *clip = legs.AnimFullName( );
	if ( legs.GetEndTime( ) > gameLocal.time &&
		 ( !idStr::Icmp( clip, "BOTH_ROLL_F" ) || !idStr::Icmp( clip, "BOTH_ROLL_B" ) ||
		   !idStr::Icmp( clip, "BOTH_ROLL_R" ) || !idStr::Icmp( clip, "BOTH_ROLL_L" ) ) ) {
		return true;
	}
	return academy && GroundKickJK3( clip );
}

static void ExtendForceJump( idPlayer &player, idPhysics_Player &physics, int rank, int energy, bool eligible,
							 const idAngles &angles ) {
	idDict &args = player.spawnArgs;
	if ( !rank || !args.FindKey( "jump_start_height" ) ) {
		if ( args.FindKey( "jump_extend" ) ) {
			args.Delete( "jump_extend" );
		}
		return;
	}
	const idVec3 up		  = -physics.GetGravityNormal( );
	const idVec3 velocity = physics.GetLinearVelocity( );
	const float	 ascent	  = velocity * up;
	const float	 start	   = args.GetFloat( "jump_start_height" );
	const float	 height	   = physics.GetOrigin( ) * up - start;
	const float	 cap	  = JK2_JUMP_HEIGHTS[ rank ];
	const bool	 airborne  = !physics.HasWalkableSupport( ) && ascent > 0;
	const bool	 extending = args.GetBool( "jump_extend" );
	const int	 deadline  = args.GetInt( "jump_drain_at" );
	float		 speed	   = ascent;
	// PM_ForceJumpingUp is stricter than PM_AirMove's coasting height cap.
	const char *legs	= player.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	const bool	special = InSpecialJump( legs ) || ( player.GetGameTitle( ) == GAME_JK3 && SpecialJumpJK3( legs ) );
	if ( extending && airborne && !special && !args.GetBool( "trigger_pushed" ) &&
		 JumpHeldSP( player.usercmd.upmove, deadline != 0 ) && args.GetBool( "lock_player_weapons" ) ) {
		LockedWeaponSpeechSP( player, true );
	}
	if ( extending && airborne && eligible && !special && !args.GetBool( "trigger_pushed" ) &&
		 JumpHeldSP( player.usercmd.upmove, deadline != 0 ) && physics.GetWaterLevel( ) < WATERLEVEL_HEAD &&
		 !args.GetBool( "lock_player_weapons" ) && !args.GetBool( "slowMoFall" ) &&
		 physics.GetGravity( ).LengthSqr( ) > 0 ) {
		const bool active = args.GetBool( "jump_played_cue" );
		if ( gameLocal.isNewFrame && JumpDrainDueSP( active, player.usercmd.upmove, gameLocal.time, deadline ) ) {
			energy = Max( 0, energy - JK2_JUMP_ENERGY_COST );
			SpendForcePower( args, energy );
			args.SetInt( "jump_drain_at", gameLocal.time + JK2_JUMP_DRAIN_INTERVAL );
		}
		if ( ExtendAscentSP( height, JK2_JUMP_HEIGHTS[ 0 ], cap, energy ) ) {
			if ( height > JK2_JUMP_HEIGHTS[ 0 ] && gameLocal.isNewFrame ) {
				if ( !active ) {
					// Raven PM_CheckJump chooses the flip after clearing ordinary jump height.
					// Read direction here so a player can steer after takeoff.
					SelectRisingPose( player, rank, velocity, angles );
					RecordPower( player, "jump", true );
					jkx::PlayForceCue( player, "snd_jump" );
					args.SetBool( "jump_played_cue", true );
				}
				if ( gameLocal.time >= args.GetInt( "jump_pose_end" ) ) {
					const char *land = ForceLandingClip( args.GetString( "jump_pose" ) );
					if ( land ) {
						SetJumpPose( player, land );
					}
				}
			}
			speed = JumpSpeedSP( height, cap, JK2_JUMP_STRENGTHS[ rank ], JK2_JUMP_VELOCITY );
		} else {
			// WP_ForcePowerAvailable always accepts levitation. A held,
			// depleted jump still blocks recovery while rising.
			speed = JumpCoastSP( height, JK2_JUMP_HEIGHTS[ 0 ], cap, ascent, JK2_JUMP_VELOCITY );
		}
	} else if ( extending ) {
		args.Delete( "jump_extend" );
		args.Delete( "jump_drain_at" );
	}
	// PM_AirMove checks the result of PM_CheckJump, including released jumps.
	if ( eligible && airborne && JumpAtCapSP( start, height, speed, MS2SEC( gameLocal.msec ), cap ) ) {
		speed = 0.0f;
	}
	if ( speed != ascent ) {
		physics.SetLinearVelocity( velocity + up * ( speed - ascent ) );
	}
}

static trace_t JumpTrace( idPlayer &player, const idBounds &hull, const idVec3 &from, const idVec3 &delta, int mask ) {
	trace_t trace;
	gameLocal.TraceBounds( &player, trace, from, from + delta, hull, mask, &player );
	return trace;
}

#include "../jk3sp/Acrobatics.inl"

static void UpdateAcrobatics( idPlayer &player, idPhysics_Player &physics, const usercmd_t &input,
							  const idAngles &angles, int rank, bool takeoff, bool pressed, bool eligible,
							  const idVec3 &from, const movementState_t &state, const idVec3 &incoming ) {
	idDict &args = player.spawnArgs;
	if ( state.Academy( ) && eligible && rank && physics.GetWaterLevel( ) < WATERLEVEL_HEAD &&
		 CheckJumpJK3( player, physics, input, angles, rank, takeoff, pressed, from, state, incoming ) ) {
		return;
	}
	if ( !eligible || !rank || !JumpCameraAllowsFlip( player ) || args.GetBool( "lock_player_weapons" ) ||
		 physics.GetWaterLevel( ) >= WATERLEVEL_WAIST ) {
		return;
	}
	const char *pose	 = args.GetString( "jump_pose" );
	const bool	runRight = !idStr::Cmp( pose, "BOTH_WALL_RUN_RIGHT" );
	const bool	wallRun	 = runRight || !idStr::Cmp( pose, "BOTH_WALL_RUN_LEFT" );
	if ( !wallRun && !pressed ) {
		return;
	}
	const idMat3 yaw	   = idAngles( 0, angles.yaw, 0 ).ToMat3( );
	const idVec3 forward   = yaw[ 0 ];
	const idVec3 right	   = -yaw[ 1 ];
	const bool	 rightSide = wallRun ? runRight : input.rightmove > 0;
	const idVec3 side	   = rightSide ? right : -right;
	idBounds	 hull	   = physics.GetBounds( );
	hull[ 0 ].z			   = state.Academy( ) ? 24 : 0;
	hull[ 1 ].z			   = hull[ 0 ].z + 24;
	idVec3		velocity   = physics.GetLinearVelocity( );
	const char *next	   = NULL;
	int			kickTarget = ENTITYNUM_NONE;
	bool		charge	   = true;
	if ( wallRun && !takeoff ) {
		const int remaining = args.GetInt( "jump_pose_end" ) - gameLocal.time;
		const idAnimator &animator	= *player.GetAnimator( );
		const int		  length	= NominalAnimLength( animator, animator.GetAnim( pose ) );
		if ( pressed && remaining > 400 && remaining < length - 400 &&
			 JumpTrace( player, hull, from, side * 16, CONTENTS_SOLID | CONTENTS_BODY ).fraction < 1 ) {
			velocity = idVec3( velocity.x * 0.5f, velocity.y * 0.5f, velocity.z ) - side * 150;
			next	 = rightSide ? "BOTH_WALL_RUN_RIGHT_FLIP" : "BOTH_WALL_RUN_LEFT_FLIP";
		} else if ( remaining > 500 ) {
			const trace_t wall = JumpTrace( player, hull, from, side * 128, MASK_PLAYERSOLID );
			if ( wall.fraction < 1 &&
				 ( state.Academy( ) ? WallRunSurfaceJK3( wall.c.normal.z ) : wall.c.normal.z == 0 ) ) {
				idAngles facing = angles;
				facing.yaw		= wall.c.normal.ToYaw( ) + ( rightSide ? -90 : 90 );
				if ( state.Academy( ) ) {
					const idVec3  along = idAngles( 0, facing.yaw, 0 ).ToForward( );
					const trace_t block = JumpTrace( player, hull, from, along * 32, MASK_PLAYERSOLID );
					if ( WallRunBlockedJK3( block.fraction, block.fraction < 1 ? block.c.normal * along : 0 ) ) {
						SetJumpPose( player, rightSide ? "BOTH_WALL_RUN_RIGHT_STOP" : "BOTH_WALL_RUN_LEFT_STOP" );
						return;
					}
				}
				player.SetViewAngles( facing );
				const float speed = WallRunSpeed( input.forwardmove );
				const float z	  = Min( velocity.z, 295.0f );
				velocity		  = ( state.Academy( ) ? forward : idAngles( 0, facing.yaw, 0 ).ToForward( ) ) * speed -
									wall.c.normal * 128;
				velocity.z		  = z;
				physics.SetLinearVelocity( velocity );
				return;
			}
			next = rightSide ? "BOTH_WALL_RUN_RIGHT_STOP" : "BOTH_WALL_RUN_LEFT_STOP";
		}
		charge = false;
	} else if ( takeoff && input.rightmove && rank > 1 ) {
		if ( input.forwardmove < 0 ) {
			return;
		}
		const trace_t wall = JumpTrace( player, hull, from, side * 16, CONTENTS_SOLID );
		// Outcast deliberately omits CONTENTS_BODY here. Only a solid
		// non-brush entity can supply a takeoff kick without a wall normal.
		idEntity  *hit	 = wall.fraction < 1 ? gameLocal.GetTraceEntity( wall ) : NULL;
		const bool actor = state.variant == gameVariant_t::JK2SP && hit && hit->IsType( idActor::Type );
		if ( wall.fraction >= 1 || ( !actor && wall.c.normal * -side <= 0.7f ) ) {
			return;
		}
		if ( input.forwardmove > 0 && ( state.Academy( ) || wall.c.normal.z == 0 ) ) {
			next	   = rightSide ? "BOTH_WALL_RUN_RIGHT" : "BOTH_WALL_RUN_LEFT";
			velocity.z = JK2_JUMP_STRENGTHS[ 2 ] / 2;
		} else if ( !input.forwardmove ) {
			const trace_t across = JumpTrace( player, hull, from, -side * 128, CONTENTS_SOLID );
			if ( JumpTrace( player, hull, across.endpos, idVec3( 0, 0, -384 ), CONTENTS_SOLID ).fraction >= 1 ) {
				return;
			}
			next	   = rightSide ? "BOTH_WALL_FLIP_RIGHT" : "BOTH_WALL_FLIP_LEFT";
			if ( actor ) {
				kickTarget = hit->entityNumber;
			}
			velocity   = -side * 150;
			velocity.z = JK2_JUMP_STRENGTHS[ 2 ] / 2.25f;
		}
	} else if ( takeoff && input.forwardmove < 0 && !jkxWeaponSaber::RestrictsMovement( player, "no_flips" ) &&
				!( input.buttons & BUTTON_ATTACK ) ) {
		next	   = va( "BOTH_FLIP_BACK%d", 1 + gameLocal.random.RandomInt( 3 ) );
		velocity   = -forward * 150;
		velocity.z = JK2_JUMP_VELOCITY;
	} else if ( state.variant == gameVariant_t::JK2SP && !takeoff && input.forwardmove > 0 && rank > 1 &&
				gameLocal.time - args.GetInt( "last_ground" ) <= 500 ) {
		const char *legs = player.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
		if ( idStr::Cmp( legs, "BOTH_JUMP1" ) && idStr::Cmp( legs, "BOTH_INAIR1" ) ) {
			return;
		}
		const trace_t wall = JumpTrace( player, hull, from, forward * 32, CONTENTS_SOLID );
		if ( wall.fraction < 1 && wall.c.normal * -forward > 0.7f ) {
			next	 = "BOTH_WALL_FLIP_BACK1";
			velocity = -forward * 150 + idVec3( 0, 0, velocity.z );
		}
	}
	// Preserve the animation variant draw during selection. The chosen clip
	// must also load before committing the impulse and Force cost.
	if ( next && player.GetAnimator( )->GetAnim( next ) && SetJumpPose( player, next ) ) {
		if ( kickTarget != ENTITYNUM_NONE ) {
			// Raven measures the rebound before applying vertPush.
			WallKickJK2( player, kickTarget, -side * 150 + idVec3( 0, 0, incoming.z ) );
		}
		physics.SetLinearVelocity( velocity );
		args.SetBool( "slowMoFall", true );
		args.Delete( "jump_extend" );
		if ( charge ) {
			SpendForcePower( args, LevitationBalance( args.GetInt( "forcePower", "100" ) ) );
			jkx::PlayForceCue( player, "snd_jump" );
		}
	}
}
} // namespace jkx
