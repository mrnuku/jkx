// Copyright (C) 2026 JKX
#include "PlayerAnimation.h"
#include "ActorPose.h"
#include "../jk3mp/LegacyFixes.h"
#include "../jk3sp/WindPose.h"
#include "../entity/Weather.h"
#include "../weapon/SaberBlade.h"
#include "../jk3/weapon/HiltAnimation.h"
#include "../movement/Gait.h"
#include "../movement/Slope.h"
#include "../script/AnimationState.h"
#include "../sp/SplitAnimation.h"
#include "../weapon/Weapon.h"

// Raven JK2 bg_panimate.cpp and cg_players.cpp, OpenJK 260c59c2907187af555a676fe0cc798893bf7757.
enum jk2MoveDirection_t {
	JK2_MOVE_FORWARD,
	JK2_MOVE_BACKWARD,
	JK2_MOVE_LEFT,
	JK2_MOVE_RIGHT,
	JK2_MOVE_DIRECTION_COUNT
};

static const char *const jk2RollClips[ JK2_MOVE_DIRECTION_COUNT ] = { "BOTH_ROLL_F", "BOTH_ROLL_B", "BOTH_ROLL_L",
																	  "BOTH_ROLL_R" };
static const char *const jk2JumpClips[ JK2_MOVE_DIRECTION_COUNT ] = { "BOTH_JUMP1", "BOTH_JUMPBACK1", "BOTH_JUMPLEFT1",
																	  "BOTH_JUMPRIGHT1" };
static const char *const jk2AirClips[ JK2_MOVE_DIRECTION_COUNT ]  = { "BOTH_INAIR1", "BOTH_INAIRBACK1",
																	  "BOTH_INAIRLEFT1", "BOTH_INAIRRIGHT1" };
static const char *const jk2LandClips[ JK2_MOVE_DIRECTION_COUNT ] = { "BOTH_LAND1", "BOTH_LANDBACK1", "BOTH_LANDLEFT1",
																	  "BOTH_LANDRIGHT1" };

static int JK2MoveDirection( const usercmd_t &cmd ) {
	if ( cmd.forwardmove != 0 ) {
		return cmd.forwardmove < 0 ? JK2_MOVE_BACKWARD : JK2_MOVE_FORWARD;
	}
	return cmd.rightmove < 0 ? JK2_MOVE_LEFT : cmd.rightmove > 0 ? JK2_MOVE_RIGHT : JK2_MOVE_FORWARD;
}

static int JK2MoveDirectionIndex( const idDict &args, const char *key ) {
	return idMath::ClampInt( JK2_MOVE_FORWARD, JK2_MOVE_RIGHT, args.GetInt( key ) );
}

#include "../sp/ForceJump.inl"
#include "../sp/Idle.inl"

static bool PlayerGaitActive( const usercmd_t &cmd, const idVec3 &velocity ) {
	// Both SP versions of PM_Footsteps return to stance as soon as lateral input ends.
	if ( cmd.forwardmove || cmd.rightmove ) {
		return true;
	}
	return gameLocal.isMultiplayer && velocity.ToVec2( ).LengthSqr( ) >= 25.0f;
}

static idCVar cg_animBlend( "cg_animBlend", "1", CVAR_GAME | CVAR_BOOL, "Blend multiplayer player animations on the client" );

// Native synced cvars carry OpenJK's CS_LEGACY_FIXES choice to both
// predicted and remote players, including changes during a match.
static idCVar g_fixRunWalkAnims( "g_fixRunWalkAnims", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL | CVAR_NETWORKSYNC,
								"Academy MP: restrict saber run and walk animations to the saber" );
static idCVar g_fixWeaponAttackAnim( "g_fixWeaponAttackAnim", "1",
									 CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL | CVAR_NETWORKSYNC,
									 "Academy MP: correct concussion rifle and old Bryar attack animations" );

const char *idPlayer::BodyLegClip( ) const {
	if ( !gameLocal.isMultiplayer && health > 0 && spawnArgs.FindKey( "monsterHolder" ) ) {
		// PM_Footsteps forces the captured player's legs while the torso
		// remains available to the weapon and pain code.
		const idActor *holder = jkx::CapturingMonsterJK3( *this );
		if ( holder && !idStr::Icmp( holder->spawnArgs.GetString( "npc_class" ), "rancor" ) &&
			 animator.GetAnim( "BOTH_SWIM_IDLE1" ) ) {
			return "BOTH_SWIM_IDLE1";
		}
	}
	const bool moving  = PlayerGaitActive( usercmd, physicsObj.GetLinearVelocity( ) );
	const bool running = ( usercmd.buttons & BUTTON_RUN ) != 0;
	if ( gameLocal.time < spawnArgs.GetInt( "roll_until" ) ) {
		return jk2RollClips[ JK2MoveDirectionIndex( spawnArgs, "roll_direction" ) ];
	}
	const int airDirection = JK2MoveDirectionIndex( spawnArgs, "air_direction" );
	if ( !physicsObj.HasWalkableSupport( ) && ( gameLocal.isMultiplayer || !spawnArgs.GetBool( "shallow_step" ) ) ) {
		if ( gameLocal.time < spawnArgs.GetInt( "jump_pose_end" ) ) {
			return spawnArgs.GetString( "jump_pose" );
		}
		if ( gameLocal.isMultiplayer && physicsObj.GetWaterLevel( ) >= WATERLEVEL_WAIST && !noclip && !spectating ) {
			// PM_Footsteps continues the swim only off the bottom. Outcast's
			// BOTH_SWIM1 is not bound in every humanoid library.
			const char *pose = jkx::SwimGaitMP( jkx::GameVariant( GetGameTitle( ), true ),
												physicsObj.GetLinearVelocity( ).ToVec2( ).Length( ) );
			if ( animator.GetAnim( pose ) ) {
				return pose;
			}
		}
		if ( !gameLocal.isMultiplayer && physicsObj.GetGravity( ) == vec3_origin && !noclip && !spectating ) {
			if ( physicsObj.IsCrouching( ) ) {
				return "BOTH_CROUCH1";
			}
			// PM_SwimFloatAnim sees the command after PM_CheckJump consumed it.
			const char *pose = usercmd.forwardmove || usercmd.rightmove || ( usercmd.upmove && usercmd.upmove < 10 )
								   ? "BOTH_SWIMFORWARD"
								   : "BOTH_SWIM_IDLE1";
			if ( animator.GetAnim( pose ) ) {
				return pose;
			}
		}
		if ( spawnArgs.GetBool( "slowMoFall" ) && spawnArgs.GetString( "jump_pose" )[ 0 ] ) {
			return "BOTH_FORCEINAIR1";
		}
		return gameLocal.time < spawnArgs.GetInt( "takeoff_until" ) ? jk2JumpClips[ airDirection ]
																	: jk2AirClips[ airDirection ];
	}
	if ( gameLocal.time < spawnArgs.GetInt( "landing_until" ) ) {
		return spawnArgs.GetString( "landing_pose", jk2LandClips[ airDirection ] );
	}
	// MP PM_Footsteps leaves the current gait alone while coasting. A released
	// run button or reverse command must not manufacture a forward walk.
	if ( moving && !usercmd.forwardmove && !usercmd.rightmove ) {
		const char *previous = spawnArgs.GetString( "body_legs" );
		if ( !idStr::Cmpn( previous, "BOTH_RUN", 8 ) || !idStr::Cmpn( previous, "BOTH_WALK", 9 ) ||
			 !idStr::Cmpn( previous, "BOTH_CROUCH1WALK", 16 ) ) {
			return previous;
		}
		return physicsObj.IsCrouching( ) ? "BOTH_CROUCH1IDLE" : "BOTH_STAND1";
	}
	if ( physicsObj.IsCrouching( ) ) {
		if ( !moving ) {
			return "BOTH_CROUCH1IDLE";
		}
		return usercmd.forwardmove < 0 ? "BOTH_CROUCH1WALKBACK" : "BOTH_CROUCH1WALK";
	}
	if ( !moving ) {
		return "BOTH_STAND1";
	}
	const jkx::gameVariant_t	variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const jkxMultiplayerPlayer *mp =
		IsType( jkxMultiplayerPlayer::Type ) ? static_cast<const jkxMultiplayerPlayer *>( this ) : NULL;
	const int	style	 = mp ? mp->SaberStyle( ) : spawnArgs.GetInt( "sab_style", "2" );
	const bool	second	 = ( spawnArgs.GetInt( "sab_mask1" ) & 2 ) || spawnArgs.GetInt( "sab_mask2" );
	const bool	backward = usercmd.forwardmove < 0;
	bool activeSaber = currentWeapon >= 0 && weaponEnabled && !hiddenWeapon && spawnArgs.GetBool( "saber_active", "1" );
	if ( activeSaber ) {
		const char *equipped = spawnArgs.GetString( va( "def_weapon%d", currentWeapon ) );
		const bool saber = !idStr::Cmp( equipped, "weapon_saber" );
		activeSaber = variant == jkx::gameVariant_t::JK3MP
						  ? jkx::UseSaberGaitJK3MP( g_fixRunWalkAnims.GetBool( ), saber, !idStr::Cmp( equipped, "weapon_melee" ),
													running, backward )
						  : saber;
	}
	const char *gait	 = jkx::WeaponGait( variant, activeSaber, style, running, backward, false,
											mp && mp->ForceSpeedActive( gameLocal.time ), second );
	if ( animator.GetAnim( gait ) ) {
		return gait;
	}
	return jkx::WeaponGait( variant, false, 0, running, backward );
}

// Raven g_trigger.cpp and g_utils.cpp start this torso clip on a valid use.
void idPlayer::StartUsePose( ) {
	if ( !IsJK2ForceWorld( ) || !spawnArgs.GetBool( "player_body" ) || health <= 0 || gameLocal.inCinematic ||
		 gameLocal.GetCamera( ) != NULL || privateCameraView != NULL || IsInVehicle( ) || torsoAnim.Disabled( ) ||
		 jkx::AnimationHoldActive( gameLocal.time, spawnArgs.GetInt( "anim_hold_until" ) ) ) {
		return;
	}

	const int hold = animator.GetAnim( "BOTH_BUTTON_HOLD" );
	if ( hold != 0 && animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != hold ) {
		animator.PlayAnim( ANIMCHANNEL_TORSO, hold, gameLocal.time, 0 );
		jkx::SetBodyPlaybackRate( animator, ANIMCHANNEL_TORSO, hold, jkx::GetTimeScaleMod( *this ) );
	}
}

const char *idPlayer::UpdateUsePose( ) {
	if ( gameLocal.inCinematic || gameLocal.GetCamera( ) != NULL || privateCameraView != NULL || IsInVehicle( ) ||
		 torsoAnim.Disabled( ) ) {
		return NULL;
	}
	const int		   hold	   = animator.GetAnim( "BOTH_BUTTON_HOLD" );
	const int		   release = animator.GetAnim( "BOTH_BUTTON_RELEASE" );
	const idAnimBlend *pose	   = animator.CurrentAnim( ANIMCHANNEL_TORSO );
	if ( hold != 0 && pose->AnimNum( ) == hold ) {
		if ( pose->IsDone( gameLocal.time ) || pose->GetEndTime( ) < 0 ) {
			if ( ( usercmd.buttons & BUTTON_USE ) == 0 ) {
				if ( release == 0 ) {
					return NULL;
				}
				animator.PlayAnim( ANIMCHANNEL_TORSO, release, gameLocal.time, 0 );
				jkx::SetBodyPlaybackRate( animator, ANIMCHANNEL_TORSO, release, jkx::GetTimeScaleMod( *this ) );
				return "BOTH_BUTTON_RELEASE";
			}
			if ( pose->GetEndTime( ) >= 0 ) {
				const int		   lastFrame = animator.NumFrames( hold ) - 1;
				const frameBlend_t held		 = { 0, lastFrame, lastFrame, 1.0f, 0.0f };
				animator.SetFrame( ANIMCHANNEL_TORSO, hold, held );
			}
		}
		return "BOTH_BUTTON_HOLD";
	}
	if ( release != 0 && pose->AnimNum( ) == release && !pose->IsDone( gameLocal.time ) ) {
		return "BOTH_BUTTON_RELEASE";
	}
	return NULL;
}

const char *idPlayer::UpdateForcePose( bool handsFree ) {
	if ( !CanUseJK2Force( this ) || gameLocal.time < spawnArgs.GetInt( "roll_until" ) ) {
		jkx::ClearForcePoseSP( *this );
		return NULL;
	}
	const char *clip = spawnArgs.GetString( "force_pose" );
	bool		loop = false;
	int				   holdRank	 = 0;
	const idAnimBlend *torsoPose = animator.CurrentAnim( ANIMCHANNEL_TORSO );
	const char		  *active	 = spawnArgs.GetString( "force_pose_active" );
	const bool		   ownsTorso = !idStr::Cmp( active, torsoPose->AnimFullName( ) );
	const bool		   blocked	 = torsoAnim.Disabled( ) || spawnArgs.GetBool( "script_player_locked" ) ||
								   gameLocal.time < spawnArgs.GetInt( "saberPainUntil" ) ||
								   gameLocal.time < spawnArgs.GetInt( "sonicPainUntil" ) ||
								   gameLocal.time < spawnArgs.GetInt( "force_grip_until" ) ||
								   gameLocal.time < spawnArgs.GetInt( "gripTorsoUntil" );
	const bool	meditating =
		spawnArgs.GetInt( "force_heal_level" ) == 1 && spawnArgs.GetInt( "force_heal_remaining" ) > 0;
	const bool pending =
		*clip && spawnArgs.GetInt( "force_pose_start" ) != spawnArgs.GetInt( "force_pose_played", "-1" );
	if ( meditating ) {
		clip = "BOTH_FORCEHEAL_START";
	} else if ( !idStr::Cmp( spawnArgs.GetString( "force_pose_active" ), "BOTH_FORCEHEAL_START" ) &&
				!idStr::Cmp( clip, "BOTH_FORCEHEAL_START" ) ) {
		if ( !jkx::ReleaseGestureSP( ownsTorso, blocked, pending ) ) {
			jkx::ClearForcePoseSP( *this );
			return NULL;
		}
		StartJK2ForceGesture( *this, "BOTH_FORCEHEAL_STOP", 0 );
		clip = spawnArgs.GetString( "force_pose" );
	} else if ( spawnArgs.GetInt( "force_drain_until" ) > gameLocal.time ) {
		const bool grab			= spawnArgs.GetInt( "force_drain_target" ) != 0;
		clip					= grab ? "BOTH_FORCE_DRAIN_GRAB_START" : "BOTH_FORCE_DRAIN_START";
		const char		  *hold = grab ? "BOTH_FORCE_DRAIN_GRAB_HOLD" : "BOTH_FORCE_DRAIN_HOLD";
		holdRank				= spawnArgs.GetInt( "force_drain_level" );
		if ( !( grab && pending ) && jkx::DrainHoldJK3( !idStr::Icmp( torsoPose->AnimFullName( ), clip ),
														torsoPose->IsDone( gameLocal.time ) ) ) {
			clip = hold;
			loop = true;
		}
	} else if ( spawnArgs.GetInt( "force_grip_target" ) != 0 ) {
		if ( !spawnArgs.GetBool( "force_grip_pose" ) ) {
			spawnArgs.SetBool( "force_grip_pose", true );
		}
		clip = "BOTH_FORCEGRIP_HOLD";
		loop = true;
		holdRank = spawnArgs.GetInt( "force_grip_level" );
	} else if ( gameLocal.time < spawnArgs.GetInt( "force_lightning_until" ) ) {
		holdRank			  = spawnArgs.GetInt( "force_lightning_level" );
		const bool activation = !jkx::LightningReleaseSP( active );
		clip = jkx::ForceLightningAnim( *torsoPose, jkx::AcademyForce( *this ), holdRank, handsFree, activation, loop );
	} else if ( ( !idStr::Cmp( active, "BOTH_FORCEGRIP_HOLD" ) && spawnArgs.GetBool( "force_grip_pose" ) ) ||
				jkx::LightningReleaseSP( active ) || !idStr::Cmp( active, "BOTH_FORCELIGHTNING" ) ) {
		// WP_ForcePowerStop checks the actual torso before playing a release.
		// A displaced gesture must not cancel pain or a newly requested action.
		spawnArgs.Delete( "force_grip_pose" );
		if ( jkx::ReleaseGestureSP( ownsTorso, blocked, pending ) && idStr::Cmp( active, "BOTH_FORCELIGHTNING" ) ) {
			const bool grip = !idStr::Cmp( active, "BOTH_FORCEGRIP_HOLD" );
			StartJK2ForceGesture(
				*this, grip ? jkx::GripReleaseSP( jkx::AcademyForce( *this ) ) : jkx::LightningReleaseSP( active ), 0 );
			clip = spawnArgs.GetString( "force_pose" );
		} else if ( !pending ) {
			jkx::ClearForcePoseSP( *this );
			return NULL;
		}
	}
	const int animation = animator.GetAnim( clip );
	if ( animation == 0 || torsoAnim.Disabled( ) || ( holdRank && blocked ) ) {
		return NULL;
	}
	const int		   started	 = spawnArgs.GetInt( "force_pose_start" );
	const bool		   restart	 = idStr::Cmp( spawnArgs.GetString( "force_pose_active" ), clip ) != 0 ||
								   started != spawnArgs.GetInt( "force_pose_played", "-1" );
	if ( !meditating && !loop && !restart &&
		 ( torsoPose->AnimNum( ) != animation || torsoPose->IsDone( gameLocal.time ) ) ) {
		spawnArgs.Delete( "force_pose" );
		spawnArgs.Delete( "force_pose_active" );
		return NULL;
	}
	if ( restart || jkx::ResumeForceHold( holdRank, ownsTorso, blocked ) ) {
		if ( loop ) {
			animator.CycleAnim( ANIMCHANNEL_TORSO, animation, gameLocal.time, 100 );
		} else {
			animator.PlayAnim( ANIMCHANNEL_TORSO, animation, gameLocal.time, 100 );
		}
		jkx::SetBodyPlaybackRate( animator, ANIMCHANNEL_TORSO, animation, jkx::GetTimeScaleMod( *this ) );
		spawnArgs.Set( "force_pose_active", clip );
		spawnArgs.SetInt( "force_pose_played", started );
	}
	return spawnArgs.GetString( "force_pose_active" );
}

struct slopeStance_t {
	const char *stance;
	const char *left;
	const char *right;
};

static const slopeStance_t slopeStances[] = { { "BOTH_STAND1", "LEGS_S1_LUP", "LEGS_S1_RUP" },
											  { "BOTH_STAND2", "LEGS_LEFTUP", "LEGS_RIGHTUP" },
											  { "BOTH_STAND3", "LEGS_S3_LUP", "LEGS_S3_RUP" },
											  { "BOTH_STAND4", "LEGS_S4_LUP", "LEGS_S4_RUP" },
											  { "BOTH_SABERDUAL_STANCE", "LEGS_S6_LUP", "LEGS_S6_RUP" },
											  { "BOTH_SABERSTAFF_STANCE", "LEGS_S7_LUP", "LEGS_S7_RUP" } };

static const slopeStance_t *StandingPose( const char *clip, bool academySP ) {
	if ( !idStr::Cmp( clip, "BOTH_SABERFAST_STANCE" ) || !idStr::Cmp( clip, "BOTH_SABERSLOW_STANCE" ) ||
		 !idStr::Cmp( clip, "BOTH_CROUCH1IDLE" ) ) {
		return &slopeStances[ 1 ];
	}
	for ( int i = 0; i < ( academySP ? 6 : 4 ); ++i ) {
		if ( !idStr::Cmp( clip, slopeStances[ i ].stance ) ) {
			return &slopeStances[ i ];
		}
	}
	return NULL;
}

static const slopeStance_t *CurrentSlopePose( const char *clip, bool academySP, int &current ) {
	current = 0;
	if ( idStr::Cmpn( clip, "LEGS_", 5 ) ) {
		return StandingPose( clip, academySP );
	}
	const int length = idStr::Length( clip ) - 1;
	if ( clip[ length ] < '1' || clip[ length ] > '5' ) {
		return NULL;
	}
	for ( int i = 0; i < ( academySP ? 6 : 4 ); ++i ) {
		const slopeStance_t &stance = slopeStances[ i ];
		const bool			 left = idStr::Length( stance.left ) == length && !idStr::Cmpn( clip, stance.left, length );
		const bool right = idStr::Length( stance.right ) == length && !idStr::Cmpn( clip, stance.right, length );
		if ( left || right ) {
			current = clip[ length ] - '0' + ( right ? 5 : 0 );
			return &stance;
		}
	}
	return NULL;
}

static int FootSlopeTrace( idPlayer &actor, idAnimator &animator ) {
	// Use the converted joint bindings. MP characters share the Academy
	// talus hierarchy even when they have no continuous walk IK settings.
	const char		*feet[]	 = { actor.spawnArgs.GetString( "ik_foot1", "ltalus" ),
								 actor.spawnArgs.GetString( "ik_foot2", "rtalus" ) };
	const idPhysics *physics = actor.GetPhysics( );
	const float		 bottom	 = physics->GetOrigin( ).z + physics->GetBounds( )[ 0 ].z;
	const idBounds	 sole( idVec3( -3, -3, 0 ), idVec3( 3, 3, 1 ) );
	float			 floor[ 2 ];
	for ( int i = 0; i < 2; ++i ) {
		const jointHandle_t joint = animator.GetJointHandle( feet[ i ] );
		idVec3				point;
		idMat3				axis;
		if ( joint == INVALID_JOINT || !actor.GetJointWorldTransform( joint, gameLocal.time, point, axis ) ||
			 FLOAT_IS_NAN( point.x ) || FLOAT_IS_NAN( point.y ) || FLOAT_IS_NAN( point.z ) ) {
			return 0;
		}
		// The bolt supplies horizontal placement only. Using the animated
		// height here would feed the previous slope pose into the next one.
		point.z = bottom + 1.0f;
		trace_t trace;
		gameLocal.TraceBounds( &actor, trace, point, point - idVec3( 0, 0, 40 ), sole, physics->GetClipMask( ),
							   &actor );
		floor[ i ] = trace.endpos.z;
	}
	return jkx::FootSlopePose( floor[ 0 ] - floor[ 1 ] );
}

static bool AdjustStandAnimForSlope( idPlayer &actor, idAnimator &animator, const char *desired, bool standing,
									 bool saber, idStr &name, bool &returning ) {
	const bool academy = actor.GetGameTitle( ) == jkx::GAME_JK3;
	const bool mp	   = gameLocal.isMultiplayer;
	if ( mp && !academy ) {
		return false;
	}
	const bool			 academySP = academy && !mp;
	const char			*previous  = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	int					 current;
	const slopeStance_t *stance = CurrentSlopePose( previous, academySP, current );
	if ( !stance ) {
		return false;
	}
	if ( mp && !standing && !actor.usercmd.forwardmove && !actor.usercmd.rightmove ) {
		// Still coasting. PM_Footsteps leaves the current legs alone.
		if ( !current ) {
			return false;
		}
		name = previous;
		return true;
	}
	const bool stand  = StandingPose( desired, academySP ) != NULL;
	const int  recalc = actor.spawnArgs.GetInt( "slopeRecalcTime" );
	int		   target = 0;
	if ( stand && standing && ( !mp || saber ) ) {
		target = FootSlopeTrace( actor, animator );
	}
	jkx::slopePose_t result = jkx::AdjustStandAnimForSlope( current, target, gameLocal.time, recalc, mp );
	if ( mp && !target &&
		 ( stand || !idStr::Cmpn( desired, "BOTH_RUN", 8 ) || !idStr::Cmpn( desired, "BOTH_WALK", 9 ) ) ) {
		result	  = jkx::LegsSlopeBackTransition( current, gameLocal.time, recalc );
		returning = result.pose != 0;
	}
	if ( !result.pose ) {
		return false;
	}
	name = va( "%s%d", result.pose > 5 ? stance->right : stance->left, ( result.pose - 1 ) % 5 + 1 );
	if ( !animator.GetAnim( name ) ) {
		return false;
	}
	if ( result.recalcTime != recalc ) {
		actor.spawnArgs.SetInt( "slopeRecalcTime", result.recalcTime );
	}
	return true;
}

bool jkx::TorsoAgainstWindTest( idActor &actor, const idAngles &angles ) {
	idVec3 wind;
	if ( actor.health <= 0 || actor.IsInVehicle( ) ||
		 actor.spawnArgs.GetInt( "force_drained_until" ) > gameLocal.time ||
		 !jkxWeather::GustingAt( OutcastActorOrigin( actor ), &wind ) ||
		 jk2::InKnockdown( *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) ) {
		return false;
	}
	// Raven exempts the Wedge mission, even outside and facing into a gust.
	idStr map = gameLocal.GetMapName( );
	map.StripPath( );
	map.StripFileExtension( );
	map.StripLeading( "campaign_" );
	return FacingGust( angles.ToForward( ) * -wind, !map.Icmp( "t2_wedge" ) ) &&
		   actor.GetAnimator( )->GetAnim( "BOTH_WIND" ) != 0;
}

static bool WindPoseJK3( idPlayer &actor, const idAngles &angles, rvWeapon &weapon, bool saber, int shotAge ) {
	if ( weapon.GetNextAttackTime( ) > gameLocal.time || weapon.ChargeStart( ) >= 0 ||
		 ( weapon.IsType( jkxWeapon::Type ) && static_cast<jkxWeapon &>( weapon ).NetworkChargeStart( ) >= 0 ) ) {
		return false;
	}
	jkxWeaponSaber *blade =
		saber && weapon.IsType( jkxWeaponSaber::Type ) ? static_cast<jkxWeaponSaber *>( &weapon ) : NULL;
	idVec3 position;
	idVec3 direction;
	return jkx::WindWeaponReady( saber, blade && blade->HeldMoves( ).Current( ) == jkx::LS_READY,
								 blade && blade->ReadThrow( position, direction, true ), shotAge ) &&
		   jkx::TorsoAgainstWindTest( actor, angles );
}

void idPlayer::UpdateAnimState( ) {
	if ( health > 0 && jkxSaberMoveController::IsPaired( this ) ) {
		return;
	}
	jkxMultiplayerPlayer *networkPlayer = IsType( jkxMultiplayerPlayer::GetClassType( ) ) ? static_cast<jkxMultiplayerPlayer *>( this ) : NULL;
	if ( ( !IsJK2ForceWorld( ) && ( !networkPlayer || health <= 0 ) ) || !spawnArgs.GetBool( "player_body" ) ) {
		idActor::UpdateAnimState( );
		return;
	}
	// ClientPrediction replays commands against the snapshot, but the live
	// animator still holds the leading frame. Do not rewind its one-shots.
	if ( networkPlayer && gameLocal.isClient && !gameLocal.isNewFrame ) {
		networkPlayer->StopOnSlopeReturn( physicsObj, false );
		return;
	}
	if ( networkPlayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		networkPlayer->UpdateScriptAnimationJK3MP( );
	}
	if ( health <= 0 ) {
		if ( !IsActiveAF( ) && !spawnArgs.GetBool( "saber_hand_finisher" ) && !spawnArgs.GetBool( "body_dead" ) ) {
			animator.ClearAllAnims( gameLocal.time, 0 );
			const char *selected = jkx::DeathPoseName( SelectedDeathPose( ) );
            const char *clip = spawnArgs.GetBool( "guiltDeath" ) ? "BOTH_FORCEHEAL_START" : ( selected ? selected : "BOTH_DEATH1" );
			const int animation = animator.GetAnim( clip );
			animator.PlayAnim( ANIMCHANNEL_ALL, animation, gameLocal.time, 100 );
			spawnArgs.SetBool( "body_dead", true );
			if ( animation && jkx::UsesAcademyCharacter( *this ) && !spawnArgs.GetBool( "guiltDeath" ) &&
				 !idStr::Icmp( spawnArgs.GetString( "death_af" ), "jk3_humanoid" ) ) {
				spawnArgs.SetInt( "death_anim_index", animation );
			}
		}
		const int deathAnim = spawnArgs.GetInt( "death_anim_index" );
		if ( deathAnim && jkx::UsesAcademyCharacter( *this ) && FinishAuthoredDeath( deathAnim ) ) {
			spawnArgs.Delete( "death_anim_index" );
		}
		return;
	}
	spawnArgs.SetBool( "body_dead", false );
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const bool armed =
		currentWeapon >= 0 && weaponEnabled && !hiddenWeapon && weapon && !spawnArgs.GetBool( "script_unarmed" );
	const char *held	   = armed ? spawnArgs.GetString( va( "def_weapon%d", currentWeapon ) ) : "";
	const bool	pistol = idStr::Cmp( held, "weapon_bryar" ) == 0 || idStr::Cmp( held, "weapon_blaster_pistol" ) == 0;
	const bool	saber	   = idStr::Cmp( held, "weapon_saber" ) == 0;
	const bool	thermal	   = idStr::Cmp( held, "weapon_thermal" ) == 0;
	const bool	deployable = idStr::Cmp( held, "weapon_tripmine" ) == 0 || idStr::Cmp( held, "weapon_detpack" ) == 0;
	const bool	heavy	 = idStr::Cmp( held, "weapon_bowcaster" ) == 0 || idStr::Cmp( held, "weapon_repeater" ) == 0 ||
						   idStr::Cmp( held, "weapon_flechette" ) == 0 || idStr::Cmp( held, "weapon_rocket" ) == 0;
	const bool	disruptor = idStr::Cmp( held, "weapon_disruptor" ) == 0;
	const bool	scoped	  = disruptor && ( networkPlayer ? networkPlayer->ScopeActive( ) : zoomed );
	const bool	melee	 = !idStr::Cmp( held, "weapon_melee" );
	// PM_Weapon selects the attack at release. The next movement command
	// can close the scope before the animator presents that shot.
	const bool	scopedShot = disruptor && weapon && weapon->IsType( jkxWeapon::Type ) &&
							 static_cast<jkxWeapon *>( weapon )->AlternateShot( );
	const char *fireClip   = pistol ? "BOTH_ATTACK2" : scopedShot ? "BOTH_ATTACK4" : "BOTH_ATTACK3";
	if ( melee ) {
		fireClip = spawnArgs.GetString( "melee_clip", "BOTH_MELEE1" );
	} else if ( thermal ) {
		fireClip = "BOTH_THERMAL_THROW";
	} else if ( armed && variant == jkx::gameVariant_t::JK3MP ) {
		fireClip = jkx::WeaponAttackClipJK3MP( currentWeapon, g_fixWeaponAttackAnim.GetBool( ), fireClip );
	}
	const int  shotTime		  = spawnArgs.GetInt( "body_shot_time", "-1" );
	const int  shotAge		  = gameLocal.time - shotTime;
	const int  previousShot	  = spawnArgs.GetInt( "body_pose_shot", "-1000" );
	const int  scaledShotEnd  = spawnArgs.GetInt( "body_pose_shot_end" );
	const bool sameWeaponShot =
		jkx::BodyShotStarted( gameLocal.time, shotTime, currentWeapon, spawnArgs.GetInt( "body_shot_weapon", "-1" ) );
	bool firing = armed && !saber && sameWeaponShot && shotAge < animator.AnimLength( animator.GetAnim( fireClip ) ) &&
				  ( !scaledShotEnd || previousShot != shotTime || gameLocal.time < scaledShotEnd );
	jkx::RecoverPlayerGripPose( *this, legsAnim, torsoAnim );
	const jkx::animationHold_t script = variant == jkx::gameVariant_t::JK2MP
											? jkx::animationHold_t{ }
											: jkx::ReadAnimationHold( spawnArgs ).Pending( gameLocal.time );
	const bool handsFree =
		jkx::ForceLightningCheck2Handed( armed, melee, saber, spawnArgs.GetBool( "saber_active", "1" ) );
	// Take the lower-channel decision before UpdateForcePose consumes the
	// torso request. A legs-only stop must never become the default torso.
	const idAnimBlend *lowerPose = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const bool		   healRecovery =
		!networkPlayer &&
		jkx::HealLegRecoverySP( !spawnArgs.GetInt( "force_heal_remaining" ) &&
									!idStr::Cmp( spawnArgs.GetString( "force_pose_active" ), "BOTH_FORCEHEAL_START" ),
								!idStr::Icmp( lowerPose->AnimFullName( ), "BOTH_FORCEHEAL_START" ),
								!idStr::Icmp( lowerPose->AnimFullName( ), "BOTH_FORCEHEAL_STOP" ) &&
									!lowerPose->IsDone( gameLocal.time ),
								script.lower || legsAnim.Disabled( ) ||
									gameLocal.time < spawnArgs.GetInt( "roll_until" ) || !CanUseJK2Force( this ) );
	const char *forcePose	 = script.upper ? NULL : UpdateForcePose( handsFree );
	const bool	healFullBody = forcePose && ( !idStr::Cmp( forcePose, "BOTH_FORCEHEAL_START" ) ||
											  !idStr::Cmp( forcePose, "BOTH_FORCEGRIP_RELEASE" ) ||
											  !idStr::Cmpn( forcePose, "BOTH_FORCE_DRAIN_GRAB_", 22 ) ||
											  !idStr::Cmp( forcePose, "BOTH_FORCE_PROTECT_FAST" ) ||
											  spawnArgs.GetInt( "force_stand_until" ) > gameLocal.time );
	const bool	forceFullBody =
		forcePose != NULL &&
		( idStr::Cmp( forcePose, "BOTH_FORCEPUSH" ) == 0 || idStr::Cmp( forcePose, "BOTH_FORCEPULL" ) == 0 ) &&
		physicsObj.HasGroundContacts( ) && !physicsObj.IsCrouching( ) &&
		physicsObj.GetLinearVelocity( ).LengthSqr( ) < 1.0f;
	const bool resistFullBody =
		forcePose && !idStr::Cmp( forcePose, "BOTH_RESISTPUSH" ) && spawnArgs.GetBool( "force_resist_both" );
	int jumpStart = 0;
	bool legsOnly = spawnArgs.GetBool( "jump_legs_only" );
	const char *airClip	  = networkPlayer ? networkPlayer->JumpPose( jumpStart, legsOnly ) : NULL;
	const bool	rangedMP  = networkPlayer && armed && !saber && !melee;
	if ( rangedMP && networkPlayer->WeaponLanding( ).Interrupts( shotTime ) ) {
		firing = false;
	}
	const bool landingReady =
		rangedMP && networkPlayer->WeaponLanding( ).Ready( gameLocal.time, airClip ? jumpStart : -1 );
	const char *legs = ( forceFullBody || resistFullBody || healFullBody ) ? forcePose : ( airClip ? airClip : BodyLegClip( ) );
	const char *torso	 = legs;
	const bool	rolling	 = gameLocal.time < spawnArgs.GetInt( "roll_until" );
	const bool jumpPose = networkPlayer ? airClip != NULL : !physicsObj.HasWalkableSupport( ) && gameLocal.time < spawnArgs.GetInt( "jump_pose_end" );
	const bool meleeBoth	 = firing && melee && spawnArgs.GetBool( "melee_standing" );
	bool legTransition = meleeBoth || jumpPose || forceFullBody || resistFullBody || healFullBody || healRecovery ||
						 rolling || gameLocal.time < spawnArgs.GetInt( "takeoff_until" ) ||
						 gameLocal.time < spawnArgs.GetInt( "landing_until" );
	// Despite its name TORSO_WEAPONREADY4 has a valid lower-body pose.
	// Both MP versions of PM_Footsteps use it for the stationary scope.
	if ( networkPlayer && scoped && !legTransition && !physicsObj.IsCrouching( ) && physicsObj.HasWalkableSupport( ) &&
		 !PlayerGaitActive( usercmd, physicsObj.GetLinearVelocity( ) ) ) {
		legs = "TORSO_WEAPONREADY4";
	}
	if ( rolling ) {
		torso = legs;
	} else if ( firing ) {
		torso = fireClip;
		if ( meleeBoth ) {
			legs = torso;
		}
	} else if ( landingReady ) {
		torso = pistol					? "TORSO_WEAPONREADY2"
				: scoped				? "TORSO_WEAPONREADY4"
				: thermal || deployable ? "TORSO_WEAPONREADY10"
										: "TORSO_WEAPONREADY3";
	} else if ( jumpPose && !legsOnly && ( !armed || weapon->IsReady( ) ) ) {
		torso = legs;
	} else if ( saber && spawnArgs.GetBool( "saber_active", "1" ) && !spawnArgs.GetBool( "sab_removed" ) &&
				!IsInVehicle( ) && physicsObj.HasGroundContacts( ) ) {
		if ( jkx::SaberTorsoGait( legs, variant ) ) {
			torso = legs;
		} else {
			const int style =
				networkPlayer ? networkPlayer->SaberStyle( )
				: jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK3SP
					? spawnArgs.GetInt( "sab_style", "2" )
					: cvarSystem->GetCVarInteger( "saberStyle" );
			const int  ready  = jkx::ReadyStyle( variant, style );
			const bool flying = spawnArgs.GetBool( "saber_inflight" );
			const bool guiding =
				flying && !networkPlayer && !spawnArgs.GetInt( "sab_mask2" ) &&
				!idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), "BOTH_SABERPULL" );
			torso = GetGameTitle( ) == jkx::GAME_JK3 ? jkx::HiltReadyJK3( *this, ready, !networkPlayer )
													 : jkx::ReadyStance( ready );
			if ( idStr::Cmp( legs, "BOTH_STAND1" ) == 0 ) {
				if ( !flying || guiding || networkPlayer ) {
					legs = jkx::StandingSaberLegs( variant, ready, torso, guiding );
				}
			}
		}
	} else if ( armed && !saber && !melee ) {
		const bool attackInput = ( usercmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ) ) != 0;
		const bool busy = attackInput || scoped || physicsObj.IsCrouching( ) || ( sameWeaponShot && shotAge < 3000 );
		const bool locomotion =
			!physicsObj.HasGroundContacts( ) ||
			( !physicsObj.IsCrouching( ) &&
			  ( jkx::RunningAnim( legs, variant ) || jkx::WalkingAnim( legs, variant ) ||
				( variant == jkx::gameVariant_t::JK2MP &&
				  ( !idStr::Cmp( legs, "BOTH_WALK1" ) || !idStr::Cmp( legs, "BOTH_WALKBACK1" ) ) ) ) );
		if ( thermal && attackInput && weapon->IsReady( ) ) {
			torso = "BOTH_THERMAL_READY";
		} else if ( busy || !locomotion || heavy ) {
			if ( thermal ) {
				torso = busy ? "TORSO_WEAPONREADY10" : "BOTH_STAND1";
			} else if ( deployable ) {
				torso = busy && !locomotion ? "TORSO_WEAPONIDLE3" : legs;
			} else if ( busy ) {
				torso = pistol ? "TORSO_WEAPONREADY2" : scoped ? "TORSO_WEAPONREADY4" : "TORSO_WEAPONREADY3";
			} else {
				torso = pistol ? "TORSO_WEAPONIDLE2" : "TORSO_WEAPONIDLE3";
			}
		}
	}
	const char *usePose = forcePose != NULL ? forcePose : networkPlayer || firing || rolling || script.upper ? NULL : UpdateUsePose( );
	const bool	leaning = !networkPlayer && gameLocal.time < spawnArgs.GetInt( "leanDodgeUntil" );
	// Idle selection follows PM_Footsteps. A slope pose is not a level
	// standing animation and must not draw a random idle on top of it.
	const bool	slopeHeld = !idStr::Cmpn( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ), "LEGS_", 5 );
	const char *spIdle	= NULL;
	bool		windPose  = false;
	if ( !networkPlayer ) {
		const bool busy = leaning || !script.Done( ) || firing || legTransition || usePose || gameLocal.inCinematic ||
						  gameLocal.GetCamera( ) || privateCameraView || IsInVehicle( ) || spectating ||
						  legsAnim.Disabled( ) || torsoAnim.Disabled( ) ||
						  gameLocal.time < spawnArgs.GetInt( "saberPainUntil" ) ||
						  gameLocal.time < spawnArgs.GetInt( "sonicPainUntil" ) ||
						  gameLocal.time < spawnArgs.GetInt( "force_grip_until" ) ||
						  gameLocal.time < spawnArgs.GetInt( "gripTorsoUntil" ) ||
						  gameLocal.time < spawnArgs.GetInt( "saberThrowLegEnd" );
		windPose = variant == jkx::gameVariant_t::JK3SP && armed && !rolling && !firing && !leaning && !script.upper &&
				   !torsoAnim.Disabled( ) && !usePose && !gameLocal.inCinematic && !spectating &&
				   WindPoseJK3( *this, viewAngles, *weapon, saber, gameLocal.time - Max( shotTime, 0 ) );
		spIdle	 = CheckClientIdle( legs, busy || slopeHeld || windPose );
		if ( spIdle ) {
			legs  = spIdle;
			torso = spIdle;
		} else if ( windPose ) {
			torso = "BOTH_WIND";
		}
	}
	int armStart = gameLocal.time;
	const char *armPain = networkPlayer ? networkPlayer->ArmPainJK3( armStart ) : NULL;
	const char *handPose = armPain ? armPain : networkPlayer ? networkPlayer->ForceHandPose( ) : NULL;
	int			grappleStart = gameLocal.time;
	const bool	grapple		 = networkPlayer && networkPlayer->GrappleHoldMP( grappleStart ) && !armPain;
	const bool	getupPush = !armPain && networkPlayer && networkPlayer->GetupPushJK3MP( );
	if ( handPose ) {
		torso = handPose;
		// Academy takes both channels while suspended. Ground contact returns
		// the legs to locomotion without restarting the upper-body choke.
		const bool suspended = !idStr::Cmp( handPose, "BOTH_CHOKE3" ) &&
							   jkx::ChokeLegsMP( GetGameTitle( ) == jkx::GAME_JK3, physicsObj.HasWalkableSupport( ) );
		if ( armPain || suspended || !idStr::Cmpn( handPose, "BOTH_DODGE_", 11 ) ||
			 networkPlayer->FullBodyTaunt( handPose ) || !idStr::Cmp( handPose, "BOTH_KNOCKDOWN1" ) ||
			 !idStr::Cmp( handPose, "BOTH_GETUP1" ) || !idStr::Cmpn( handPose, "BOTH_FORCE_GETUP_", 17 ) ) {
			legs = handPose;
		}
		if ( getupPush ) {
			torso = "BOTH_FORCEPUSH";
		}
	}
	int			idleStart = gameLocal.time;
	const bool	idleBusy  = networkPlayer && ( handPose || usePose || firing || legTransition || legsAnim.Disabled( ) ||
											   torsoAnim.Disabled( ) );
	const char *mpIdle =
		networkPlayer ? networkPlayer->CheckClientIdleJK3( legs, idleBusy || slopeHeld, melee, idleStart ) : NULL;
	if ( mpIdle ) {
		legs  = mpIdle;
		torso = mpIdle;
	}
	const bool		  thermalReady = idStr::Cmp( torso, "BOTH_THERMAL_READY" ) == 0;
	const int		  channels[]   = { ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO };
	idStr			  slopeClip;
	bool			  slopeActive = false;
	// PM_Weapon reserves the torso only. E-Web operators strafe around
	// the tripod, while the ordinary gun keeps the driver's leg pose.
	if ( networkPlayer && networkPlayer->OperatingGun( ) ) {
		torso			 = "BOTH_GUNSIT1";
		const char *step = networkPlayer->EWebLegs( );
		if ( step ) {
			legs		  = step;
			legTransition = true;
		}
	}
	if ( healRecovery && !meleeBoth && !healFullBody && !forceFullBody && !resistFullBody ) {
		legs = "BOTH_FORCEHEAL_STOP";
	}
	const char *clips[] = { legs, torso };
	// Both requested channels use the same pre-transition legs, including
	// Academy's long-leap exception. Keep animation ownership checks below.
	const float		  timeScaleMod = jkx::GetTimeScaleMod( *this );
	bool			  legsAccepted = false;
	bool			  legsStarted  = false;
	bool			  playedShot   = false;
	for ( int index = 0; index < 2; ++index ) {
		const int  channel		= channels[ index ];
		const bool torsoChannel = channel == ANIMCHANNEL_TORSO;
		if ( ( torsoChannel ? script.upper : script.lower ) ||
			 ( leaning && ( torsoChannel || !usercmd.upmove ) &&
			   !idStr::Icmpn( animator.CurrentAnim( channel )->AnimFullName( ), "BOTH_DODGE_", 11 ) ) ) {
			continue;
		}
		if ( torsoChannel && networkPlayer && !landingReady && !airClip && !handPose && !firing && !usePose &&
			 !thermalReady && networkPlayer->KeepSpeedJumpTorso( animator.CurrentAnim( channel )->AnimFullName( ) ) ) {
			continue;
		}
		// PM_ForceLegsAnim leaves the independent torso alone. Do not copy
		// the default legs pointer back over it when no weapon pose was selected.
		if ( torsoChannel && airClip && legsOnly && torso == airClip ) {
			continue;
		}
		if ( !torsoChannel ) {
			const int end = spawnArgs.GetInt( "saberThrowLegEnd" );
			if ( end ) {
				// Outcast guides the thrown saber with the torso while the special finishes on the legs.
				if ( saber && !rolling && !forceFullBody && !resistFullBody && gameLocal.time < end &&
					 animator.CurrentAnim( channel )->GetEndTime( ) == end ) {
					continue;
				}
				spawnArgs.Delete( "saberThrowLegEnd" );
			}
		}
		if ( !networkPlayer && gameLocal.time < spawnArgs.GetInt( "saberPainUntil" ) &&
			 !idStr::Icmpn( animator.CurrentAnim( channel )->AnimFullName( ), "BOTH_PAIN", 9 ) ) {
			continue;
		}
		if ( gameLocal.time < spawnArgs.GetInt( "sonicPainUntil" ) &&
			 !idStr::Icmpn( animator.CurrentAnim( channel )->AnimFullName( ), "BOTH_SONICPAIN_", 15 ) ) {
			continue;
		}
		if ( gameLocal.time < spawnArgs.GetInt( "force_grip_until" ) &&
			 ( torsoChannel || spawnArgs.GetInt( "gripRank" ) > 1 ) ) {
			continue;
		}
		if ( torsoChannel && gameLocal.time < spawnArgs.GetInt( "gripTorsoUntil" ) &&
			 idStr::Icmpn( animator.CurrentAnim( channel )->AnimFullName( ), "BOTH_CHOKE", 10 ) == 0 ) {
			continue;
		}
		if ( torsoChannel ? ( torsoAnim.Disabled( ) || usePose != NULL ) : legsAnim.Disabled( ) ) {
			continue;
		}
		if ( !torsoChannel && !legTransition && !spIdle && !mpIdle && !handPose && !IsInVehicle( ) &&
			 physicsObj.HasWalkableSupport( ) && !gameLocal.inCinematic && !gameLocal.GetCamera( ) &&
			 !privateCameraView && !spectating && !noclip &&
			 ( networkPlayer ? !physicsObj.IsCrouching( ) && !scoped
							 : pm_thirdPerson.GetBool( ) && !zoomed && !spawnArgs.GetBool( "binoculars_active" ) &&
								   !spawnArgs.GetBool( "goggles_active" ) ) ) {
			const bool standing =
				!usercmd.forwardmove && !usercmd.rightmove &&
				( !networkPlayer || physicsObj.GetLinearVelocity( ).ToVec2( ).LengthSqr( ) < Square( 5.0f ) );
			bool returning = false;
			if ( AdjustStandAnimForSlope( *this, animator, legs, standing, saber, slopeClip, returning ) ) {
				if ( networkPlayer && returning ) {
					networkPlayer->StopOnSlopeReturn( physicsObj, true );
				}
				slopeActive	   = true;
				legs		   = slopeClip.c_str( );
				clips[ index ] = legs;
			}
		}
		const int  animation = animator.GetAnim( clips[ index ] );
		const bool newShot	 = jkx::RestartBodyShot( firing, clips[ index ] == fireClip, shotTime, previousShot );
		const idAnimBlend *current	 = animator.CurrentAnim( channel );
		const bool		   newJump	 = airClip && clips[ index ] == airClip &&
									   networkPlayer->RestartJump( current->GetStartTime( ), current->GetEndTime( ) );
		const bool pushOff	= !torsoChannel && !networkPlayer && physicsObj.HasJumped( ) &&
							  physicsObj.GetGravity( ) == vec3_origin && jumpPose &&
							  current->GetStartTime( ) != gameLocal.time;
		const bool starting = animation != 0 && ( newShot || newJump || pushOff || current->AnimNum( ) != animation );
		const bool sameBody = torsoChannel && torso == legs && legsAccepted;
		// A fresh full-body command shares the new pose. Returning the torso
		// to an ongoing stride is a separate PM_SetAnim request.
		const bool copyBody = sameBody && ( networkPlayer || legsStarted );
		if ( starting ) {
			const int blend = networkPlayer ? jkx::BodyBlendMP( current->AnimFullName( ), clips[ index ],
															  variant == jkx::gameVariant_t::JK3MP,
															  gameLocal.isServer, cg_animBlend.GetBool( ) )
											: 100;
			if ( torsoChannel && windPose && !handPose ) {
				// The authored non-looping clip holds its final pose. Keep walking
				// independently and do not restart the torso on successive gusts.
				animator.PlayAnim( channel, animation, gameLocal.time, 400 );
			} else if ( !torsoChannel && slopeActive ) {
				animator.PlayAnim( channel, animation, gameLocal.time, blend );
			} else if ( mpIdle || spIdle ) {
				const int idleBlend = spIdle ? 100 : 0;
				if ( copyBody ) {
					animator.SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, gameLocal.time, idleBlend );
					animator.CurrentAnim( channel )->AllowFrameCommands( false );
				} else {
					animator.PlayAnim( channel, animation, gameLocal.time, idleBlend );
					if ( mpIdle ) {
						animator.CurrentAnim( channel )->SetStartTime( idleStart );
					}
				}
			} else if ( clips[ index ] == handPose || ( torsoChannel && getupPush && clips[ index ] == torso ) ) {
				// Lightning holds loop for the full input window. Grip and choke
				// stop on their last frame as specified by the animation library.
				const idAnim *pose = animator.GetAnim( animation );
				if ( pose && pose->UsesAuthoredLoop( ) ) {
					animator.CycleAnim( channel, animation, gameLocal.time, blend );
				} else {
					const int handBlend = !idStr::Cmp( handPose, "BOTH_MEDITATE_END" ) ? 0 : blend;
					animator.PlayAnim( channel, animation, gameLocal.time, handBlend );
					if ( armPain || grapple ) {
						animator.CurrentAnim( channel )->SetStartTime( armPain ? armStart : grappleStart );
					}
				}
			} else if ( copyBody ) {
				animator.SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, gameLocal.time, blend );
				animator.CurrentAnim( channel )->AllowFrameCommands( false );
			} else if ( ( legTransition && ( !torsoChannel || torso == legs ) ) ||
						( torsoChannel && ( firing || thermalReady ) ) ) {
				if ( airClip && clips[ index ] == airClip ) {
					animator.PlayAnim( channel, animation, gameLocal.time, blend );
					animator.CurrentAnim( channel )->SetStartTime( jumpStart );
				} else {
					animator.PlayAnim( channel, animation, gameLocal.time, 0 );
				}
			} else {
				animator.CycleAnim( channel, animation, gameLocal.time, blend );
			}
			if ( newShot && animator.CurrentAnim( channel )->AnimNum( ) == animation ) {
				playedShot = true;
			}
			if ( sameBody && !copyBody ) {
				animator.CurrentAnim( channel )->AllowFrameCommands( false );
			}
		} else if ( torsoChannel && thermalReady && animation != 0 ) {
			const idAnimBlend *pose = animator.CurrentAnim( channel );
			if ( pose->GetEndTime( ) >= 0 && pose->IsDone( gameLocal.time ) ) {
				const int		   lastFrame = animator.NumFrames( animation ) - 1;
				const frameBlend_t held		 = { 0, lastFrame, lastFrame, 1.0f, 0.0f };
				animator.SetFrame( channel, animation, held );
			}
		}
		// Raven checks the two timers independently. Syncing an unchanged,
		// protected lower channel here would replace the torso with its hold.
		if ( !torsoChannel ) {
			legsAccepted = animation != 0 && animator.CurrentAnim( channel )->AnimNum( ) == animation;
			legsStarted	 = legsAccepted && starting;
		}
		if ( networkPlayer && animation && ( starting || animator.CurrentAnim( channel )->GetCycleCount( ) < 0 ) ) {
			const bool academy = variant == jkx::gameVariant_t::JK3MP;
			if ( jkx::AcceptBodyRateMP( academy, gameLocal.isServer, starting, animator.NumFrames( animation ),
										animator.CurrentAnim( channel )->GetFrameNumber( gameLocal.time ) ) ) {
				// Rage takes precedence over Speed. Academy restricts both
				// leg accelerations to walk and run, but not the torso boost.
				const bool	rage = networkPlayer->RageActiveMP( );
				const float legRate =
					torsoChannel ? 1.0f
								 : jkx::LegSpeedMP( clips[ index ], variant,
													rage || networkPlayer->ForceSpeedActive( gameLocal.time ) );
				const float rate = jkx::BodyRateMP( torsoChannel, rage, legRate );
				jkx::SetBodyPlaybackRate( animator, channel, animation, rate );
			}
		}
		// PM_SetAnimFinal fixes a one-shot's hold at acceptance. A cycle,
		// unlike a one-shot, must keep tracking Speed without restarting.
		if ( !gameLocal.isMultiplayer && !gameLocal.inCinematic && animation &&
			 ( starting || animator.CurrentAnim( channel )->GetCycleCount( ) < 0 ) ) {
			// Speed has already stopped by the time the accepted leap reaches
			// the animator. Keep its original hold and both channels in phase.
			const bool	leap = starting && jumpPose && !idStr::Cmp( clips[ index ], "BOTH_FORCELONGLEAP_START" );
			const float rate = leap ? spawnArgs.GetFloat( "long_leap_rate", "1" ) : timeScaleMod;
			jkx::SetBodyPlaybackRate( animator, channel, animation, rate );
			if ( !copyBody && !armPain && !handPose && !slopeActive && !windPose &&
				 ( starting || ( sameBody && variant == jkx::gameVariant_t::JK3SP ) ) &&
				 animator.CurrentAnim( channel )->AnimNum( ) == animation ) {
				jkx::AlignSplitSP( *this, animator, channel, newShot || pushOff,
								   spIdle || ( legTransition && torso == legs ) );
			}
			if ( newShot && animator.CurrentAnim( channel )->AnimNum( ) == animation ) {
				if ( timeScaleMod != 1.0f ) {
					spawnArgs.SetInt( "body_pose_shot_end", animator.CurrentAnim( channel )->GetEndTime( ) );
				} else {
					spawnArgs.Delete( "body_pose_shot_end" );
				}
			}
		}
	}
	if ( networkPlayer && gameLocal.isNewFrame && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		const idAnimBlend *lower = animator.CurrentAnim( ANIMCHANNEL_LEGS );
		if ( mpIdle && lower->GetStartTime( ) == idleStart ) {
			const idAnimBlend *upper = animator.CurrentAnim( ANIMCHANNEL_TORSO );
			gameLocal.Printf( "JKX_IDLE slot=%d time=%d start=%d legs=%s torso=%s cycles=%d\n", entityNumber,
							  gameLocal.time, idleStart, lower->AnimFullName( ), upper->AnimFullName( ),
							  lower->GetCycleCount( ) );
		}
		gameLocal.Printf( "JKX_GAIT slot=%d time=%d forward=%d right=%d ground=%d speed=%.3f legs=%s frame=%d\n",
						  entityNumber, gameLocal.time, int( usercmd.forwardmove ), int( usercmd.rightmove ),
						  int( physicsObj.HasWalkableSupport( ) ), physicsObj.GetLinearVelocity( ).ToVec2( ).Length( ),
						  lower->AnimFullName( ), lower->GetFrameNumber( gameLocal.time ) );
	}
	if ( handPose && gameLocal.isNewFrame && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		const idAnimBlend *upper = animator.CurrentAnim( ANIMCHANNEL_TORSO );
		gameLocal.Printf( "JKX_HAND slot=%d pose=%s legs=%s ground=%d weapon=%d cycles=%d frame=%d\n", entityNumber,
						  upper->AnimFullName( ), animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ),
						  int( physicsObj.HasWalkableSupport( ) ), currentWeapon, upper->GetCycleCount( ),
						  upper->GetFrameNumber( gameLocal.time ) );
	}
	if ( airClip && gameLocal.isNewFrame && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_AIR slot=%d time=%d start=%d request=%s legs=%s torso=%s\n", entityNumber, gameLocal.time, jumpStart, airClip,
						  animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ), animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
	}
	if ( networkPlayer && melee && playedShot && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_PUNCH_POSE slot=%d time=%d torso=%s legs=%s\n", entityNumber, shotTime,
						  animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
						  animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) );
	}
	if ( networkPlayer && !melee && playedShot && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_BODY_SHOT slot=%d time=%d weapon=%d torso=%s legs=%s\n", entityNumber, shotTime,
						  currentWeapon, animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
						  animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) );
	}
	if ( playedShot ) {
		spawnArgs.SetInt( "body_pose_shot", shotTime );
	}
	spawnArgs.Set( "body_legs",
				   script.lower || leaning ? animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) : legs );
	spawnArgs.Set( "body_torso", script.upper || leaning ? animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( )
								 : usePose != NULL		 ? usePose
														 : torso );
}
