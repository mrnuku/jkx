// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../gamesys/Timer.h"
#include "../movement/Gait.h"
#include "../weapon/SaberPickup.h"
#include "../common/gamesys/Animation.h"
#include "../movement/Crouch.h"
#include "../jk3sp/Character.h"
#include "../jk3sp/ai/EffectLoop.inl"
#include "../sp/script/ScriptAnimation.h"
#include "../sp/script/Invincibility.h"
#include "../sp/Door.h"
#include "../sp/Roll.h"
#include "../sp/camera/TimeView.h"
#include "../sp/ai/AttackRoll.h"
#include "../sp/ai/JediSpawn.h"
#include "../sp/SplitAnimation.h"
#include "JediEvents.h"
#include "Reaction.h"
#include "../sp/ai/JediPursuit.h"
#include "../sp/ai/JediPower.h"
#include "../sp/ai/JediWall.h"
#include "../sp/ai/JediDefense.h"
#include "../jk3sp/Movement.h"
#include "../jk3sp/weapon/SaberCombat.h"
#include "../weapon/ForceSpeed.h"
#include "../force/ChargedJump.h"
#include "AlertEvents.h"
#include "../weapon/SaberBlade.h"
#include "../weapon/SaberWrist.h"
#include "../weapon/SaberFlightContact.h"
#include "../weapon/BoltProjectile.h"
#include "../weapon/LooseSaber.h"
#include "../weapon/ForcePresentation.h"
#include "../sp/weapon/ForceGrip.h"
#include "../sp/force/Counter.h"
#include "../sp/weapon/ForceLightning.h"
#include "../weapon/SaberOffense.h"
#include "../weapon/SaberSweep.h"
#include "../weapon/WeaponSaber.h"
#include "../jk3/gamesys/Taunt.h"
#include "../jk3/weapon/HiltAnimation.h"
#include "../weapon/JK2CombatPolicy.h"
#include "../weapon/WeaponFire.h"
#include "Jedi.h"
#include "ClearPath.h"
#include "../jk3sp/weapon/SaberControl.inl"
#include "../jk3sp/weapon/HiltStyles.inl"
#include "../sp/StrongMomentum.h"
#include "../sp/weapon/MissileImpact.inl"
#include "../sp/weapon/SaberMissile.inl"
#include "../sp/weapon/SaberTarget.inl"
#include "../sp/weapon/SaberResponse.inl"
#include "../weapon/SaberSuperBreak.h"
#include "../jk3sp/ai/Alora.h"
#include "JediAmbush.h"
#include "../jk3sp/ai/Specialist.h"
#include "../jk3sp/ai/JediTactics.h"
#include "../jk3sp/ai/JediAttack.h"
#include "../jk3sp/weapon/Kick.h"
#include "../jk3/weapon/SaberEquipment.h"
#include "JediJump.h"
#include "JediPrediction.h"
#include "../jk3/ai/JediRage.h"
#include "../jk3sp/ai/JediKnockdown.h"
#include "JediMotion.h"
#include "Capture.h"
#include "../jk3sp/ai/JediLanding.h"
#include "JediDirection.h"
#include "JediThreat.h"
#include "../sp/ai/NavigationJump.h"
#include "../jk3sp/force/Reserve.h"
#include "../jk3sp/force/ThrowDefense.h"
#include "../sp/force/Eligibility.h"
#include "../sp/force/Gesture.h"
#include "../sp/ai/ForceCounter.h"
#include "../sp/force/ActorTarget.h"
#include "../jk3sp/force/ScriptThrow.h"
#include "../combat/LedgeDive.h"
#include "../sp/ai/GalakMech.h"
#include "PortableSentry.h"
#include "../../ai/AI_Manager.h"
#include "../OutcastRandom.h"

// Source behavior reference: Raven Software's Outcast AI_Jedi.cpp and bg_pmove.cpp.
// Native SDK choreography for Outcast saber duelists.


// Powers and ranks are supplied by the retail actor definitions. The combat
// scheduler adapts Outcast's distance and availability checks to SDK AI.


CLASS_DECLARATION( jkxNPC, jkxJedi )
END_CLASS

CLASS_STATES_DECLARATION( jkxJedi )
STATE( "Torso_SaberMove", jkxJedi::State_Torso_SaberMove )
STATE( "Legs_SaberDuck", jkxJedi::State_Legs_SaberDuck )
STATE( "Legs_SaberEvasion", jkxJedi::State_Legs_SaberEvasion )
STATE( "Legs_JediJump", jkxJedi::State_Legs_JediJump )
STATE( "Legs_SaberSpin", jkxJedi::State_Legs_SaberSpin )
STATE( "Legs_ForceThrow", jkxJedi::State_Legs_ForceThrow )
STATE( "Legs_SaberPain", jkxJedi::State_Legs_SaberPain )
END_CLASS_STATES

// Draw from the saved game stream using the integer distribution used by Outcast.
static int JediRandomInt( int bound ) {
	return jk2::RandomInteger( gameLocal.random, bound );
}

jkxJedi::phase_t jkxJedi::CombatPhase( ) const {
	if ( saberMoves.Current( ) == jkx::LS_DRAW || saberMoves.Current( ) == jkx::LS_PUTAWAY ) {
		return RECOVER;
	}
	switch ( saberMoves.Phase( ) ) {
		case jkxSaberMoveController::PHASE_START:
			return WINDUP;
		case jkxSaberMoveController::PHASE_STRIKE:
			return STRIKE;
		case jkxSaberMoveController::PHASE_SPECIAL:
			return FLIP_ATTACK;
		case jkxSaberMoveController::PHASE_TRANSITION:
			return TRANSITION;
		case jkxSaberMoveController::PHASE_RETURN:
			return RECOVER;
		case jkxSaberMoveController::PHASE_GUARD:
			return saberMoves.Current( ) >= jkx::LS_PARRY_UP ? GUARD : RECOVER;
		case jkxSaberMoveController::PHASE_RECOIL:
			return ATTACK_BOUNCE;
		default:
			return tactic == WALL_EVASION ? RECOVER : tactic;
	}
}

stateResult_t jkxJedi::State_Legs_SaberDuck( const stateParms_t &parms ) {
	if ( !move.fl.crouching || aifl.scripted || !spawnArgs.GetInt( "saberDuckUntil" ) ) {
		return SRESULT_DONE;
	}
	const char *clip = "BOTH_CROUCH1";
	if ( move.fl.moving ) {
		clip = ( move.moveDest - GetPhysics( )->GetOrigin( ) ) * viewAxis[ 0 ] < 0.0f ? "BOTH_CROUCH1WALKBACK"
																					  : "BOTH_CROUCH1WALK";
	}
	const int anim = GetAnim( ANIMCHANNEL_LEGS, clip );
	if ( anim != 0 && animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) != anim ) {
		if ( move.fl.moving ) {
			PlayCycle( ANIMCHANNEL_LEGS, clip, parms.blendFrames );
		} else {
			PlayAnim( ANIMCHANNEL_LEGS, clip, parms.blendFrames );
		}
	}
	return SRESULT_WAIT;
}

bool jkxJedi::LateralEvasionActive( ) {
	const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *pose = legs->AnimFullName( );
	return ( idStr::Icmpn( pose, "BOTH_ARIAL_", 11 ) == 0 || idStr::Icmpn( pose, "BOTH_CARTWHEEL_", 15 ) == 0 ) &&
		   !legs->IsDone( gameLocal.time );
}

static int WallRunSide( const idAnimBlend &legs ) {
	if ( idStr::Icmp( legs.AnimFullName( ), "BOTH_WALL_RUN_LEFT" ) == 0 ) {
		return -1;
	}
	return idStr::Icmp( legs.AnimFullName( ), "BOTH_WALL_RUN_RIGHT" ) == 0 ? 1 : 0;
}

static int SpeederRollSide( const idAnimBlend &legs, const idDict &args ) {
	if ( gameLocal.time >= args.GetInt( "roll_until" ) || legs.IsDone( gameLocal.time ) ) {
		return 0;
	}
	const char *clip = legs.AnimFullName( );
	return !idStr::Icmp( clip, "BOTH_ROLL_L" ) ? 1 : !idStr::Icmp( clip, "BOTH_ROLL_R" ) ? -1 : 0;
}

static bool InChaseRoll( const idAnimBlend &legs, int now );

static bool ForwardRollJK3( const idAnimBlend &legs, const idDict &args ) {
	return gameLocal.time < args.GetInt( "roll_until" ) && !legs.IsDone( gameLocal.time ) &&
		   !idStr::Icmp( legs.AnimFullName( ), "BOTH_ROLL_F" );
}

bool jkxJedi::StartSpeederRollJK3( const char *clip, int hold ) {
	return StartRollJK3( clip, hold );
}

// PM_Footsteps and PM_CrashLand use an actual moving crouch command.
// G_StartRoll from a speeder cut bypasses all of these voluntary checks.
bool jkxJedi::TryForwardRollJK3( bool landing, bool running ) {
	if ( !AcademyBehavior( ) || health <= 0 || !physicsObj.OnGround( ) || !move.fl.crouching || !move.fl.moving ||
		 aifl.scripted || cinematic || gameLocal.inCinematic || SaberUnavailable( ) || saberMoves.Paired( ) ||
		 !spawnArgs.GetBool( "saber_equipped", "1" ) || spawnArgs.GetBool( "no_acrobatics" ) ||
		 !jk2::JediCanDodge( Rank( ) ) || jkx::ForceClass( *this, "saber_droid" ) ) {
		return false;
	}
	const idAnimBlend		  &legs	 = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const char				  *clip	 = legs.AnimFullName( );
	const char				  *torso = animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	const jkx::saberMoveName_t held	 = saberMoves.Current( );
	if ( InChaseRoll( legs, gameLocal.time ) || jk2::InKnockdown( legs, gameLocal.time ) ||
		 ( !landing && !running && !jkx::RunningAnim( clip, jkx::gameVariant_t::JK3SP ) &&
		   idStr::Icmp( clip, "BOTH_FORCEHEAL_START" ) ) ||
		 ( held >= jkx::LS_A_TL2BR && held <= jkx::LS_A_FLIP_SLASH ) || jkx::AcademyAttack( held ) ||
		 jkx::SpecialAttackForVariant( torso, jkx::gameVariant_t::JK3SP ) ||
		 jkx::SpinningSaberMovement( clip, true ) ) {
		return false;
	}
	const idVec3 origin	 = physicsObj.GetOrigin( );
	const idVec3 forward = idAngles( 0, move.current_yaw, 0 ).ToForward( );
	if ( ( move.seekPos - origin ) * forward <= 0.0f ) {
		return false;
	}
	const idDict *primary	= jkx::SaberDefinition( spawnArgs.GetString( "saber", "reborn" ) );
	const idDict *secondary = jkx::SaberDefinition( spawnArgs.GetString( "saber2" ) );
	if ( ( primary && primary->GetBool( "noRolls" ) ) || ( secondary && secondary->GetBool( "noRolls" ) ) ) {
		return false;
	}
	const idVec3 end  = origin + forward * 192.0f;
	idBounds	 hull = physicsObj.GetBounds( );
	hull[ 0 ].z += 18.0f;
	trace_t trace;
	gameLocal.TraceBounds( this, trace, origin, end, hull, CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_AAS_SOLID,
						   this );
	const bool blocked = trace.fraction < 1.0f;
	if ( !blocked ) {
		gameLocal.TraceBounds( this, trace, end, end + physicsObj.GetGravityNormal( ) * 256.0f, hull, CONTENTS_SOLID,
							   this );
	}
	if ( !jkx::RollClearanceJK3( blocked, ( trace.c.contents & CONTENTS_AAS_SOLID ) != 0, trace.fraction < 1.0f ) ) {
		return false;
	}
	const int anim	 = GetAnim( ANIMCHANNEL_LEGS, "BOTH_ROLL_F" );
	const int length = jkx::RollHold( animator.AnimLength( anim ), jkx::GetTimeScaleMod( *this ) );
	if ( length <= 0 || !StartRollJK3( "BOTH_ROLL_F", length ) ) {
		return false;
	}
	// PM_CmdForRoll replaces steering with full forward movement until
	// the roll finishes or the stab takes its place.
	StopMove( MOVE_STATUS_DONE );
	// Only a roll accepted in PM_Footsteps produces the immediate
	// movement alert. PM_CrashLand and forced evasions bypass it.
	if ( !landing ) {
		jkx::AddAlertEvent( *this, jkx::OutcastActorOrigin( *this ), 128, jkx::alertLevel_t::MINOR,
							jkx::alertType_t::SOUND, true );
	}
	jkx::PlayAnimationVoice( *this, "snd_jk3frame_0_jump1", 0 );
	StartSoundShader( declManager->FindSound( "jk3/anim/player/roll1" ), SND_CHANNEL_BODY, 0, false, NULL );
	return true;
}

bool jkxJedi::StartRollJK3( const char *clip, int hold ) {
	if ( !AcademyBehavior( ) || health <= 0 || aifl.scripted || !StartPhase( RECOVER, clip, false, true ) ) {
		return false;
	}
	// G_StartRoll sets both channels and clears the active saber move.
	// Keep the full leg timer even after the shorter weapon delay elapses.
	SetAnimState( ANIMCHANNEL_LEGS, "Legs_SaberEvasion", 0 );
	PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 2 );
	animator.SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, gameLocal.time, 0 );
	phaseEnd		= phaseStart + jkx::RollWeaponTimeJK3( hold );
	const int until = phaseStart + hold;
	spawnArgs.SetInt( "roll_until", until );
	spawnArgs.SetInt( "saberDuckUntil", Max( until, spawnArgs.GetInt( "saberDuckUntil" ) ) );
	SetCombatPointCrouch( true );
	return true;
}

stateResult_t jkxJedi::State_Legs_SaberEvasion( const stateParms_t &parms ) {
	const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const bool		   wallFlip =
		idStr::Icmpn( legs->AnimFullName( ), "BOTH_WALL_FLIP_", 15 ) == 0 && !legs->IsDone( gameLocal.time );
	const bool wallRun =
		idStr::Icmpn( legs->AnimFullName( ), "BOTH_WALL_RUN_", 14 ) == 0 && !legs->IsDone( gameLocal.time );
	const bool flip = AcademyBehavior( ) && !idStr::Icmpn( legs->AnimFullName( ), "BOTH_ALORA_FLIP_", 16 ) &&
					  !legs->IsDone( gameLocal.time );
	return ( flip || wallFlip || wallRun || LateralEvasionActive( ) || ForwardRollJK3( *legs, spawnArgs ) ||
			 SpeederRollSide( *legs, spawnArgs ) ) &&
				   !aifl.scripted
			   ? SRESULT_WAIT
			   : SRESULT_DONE;
}

stateResult_t jkxJedi::State_Legs_JediJump( const stateParms_t &parms ) {
	const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	if ( aifl.scripted || health <= 0 ) {
		PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 2 );
		return SRESULT_DONE;
	}
	if ( spawnArgs.GetBool( "duelJumping" ) &&
		 idStr::Icmp( legs->AnimFullName( ), spawnArgs.GetString( "jumpLegs" ) ) == 0 ) {
		// PM_JumpForDir plays the ordinary takeoff without HOLD. PM_Footsteps
		// can therefore put its legs into a crouch while the torso keeps swinging.
		if ( !physicsObj.OnGround( ) && move.fl.crouching && !spawnArgs.GetBool( "chargedTakeoff" ) &&
			 spawnArgs.GetInt( "saberDuckUntil" ) > 0 && !idStr::Icmpn( legs->AnimFullName( ), "BOTH_JUMP", 9 ) ) {
			const int anim = GetAnim( ANIMCHANNEL_LEGS, "BOTH_CROUCH1" );
			if ( anim ) {
				if ( DebugActions( ) ) {
					gameLocal.Printf( "DUEL_AIR_DUCK t=%d actor=%s from=%s\n", gameLocal.time, GetName( ),
									  legs->AnimFullName( ) );
				}
				animator.PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, 100 );
				spawnArgs.Set( "jumpLegs", "BOTH_CROUCH1" );
				spawnArgs.Set( "jumpLanding", spawnArgs.GetBool( "backwardsJump" ) ? "BOTH_LANDBACK1" : "BOTH_LAND1" );
			}
		}
		return SRESULT_WAIT;
	}
	if ( physicsObj.OnGround( ) && move.fl.crouching && spawnArgs.GetInt( "saberDuckUntil" ) > 0 ) {
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_LAND_DUCK t=%d actor=%s from=%s until=%d\n", gameLocal.time, GetName( ),
							  legs->AnimFullName( ), spawnArgs.GetInt( "saberDuckUntil" ) );
		}
		PostAnimState( ANIMCHANNEL_LEGS, "Legs_SaberDuck", 2 );
		PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 2 );
		return SRESULT_DONE;
	}
	const bool moving = physicsObj.OnGround( ) && move.fl.moving && CanMove( );
	if ( idStr::Icmp( legs->AnimFullName( ), spawnArgs.GetString( "jumpLanding" ) ) == 0 ) {
		if ( !moving && !legs->IsDone( gameLocal.time ) ) {
			return SRESULT_WAIT;
		}
		if ( moving && DebugActions( ) ) {
			gameLocal.Printf( "DUEL_LAND_MOVE t=%d actor=%s from=%s\n", gameLocal.time, GetName( ),
							  legs->AnimFullName( ) );
		}
	}
	PostAnimState( ANIMCHANNEL_LEGS, moving ? "Legs_Move" : "Legs_Idle", 2 );
	return SRESULT_DONE;
}

stateResult_t jkxJedi::State_Legs_SaberSpin( const stateParms_t &parms ) {
	return saberMoves.FullBody( saberMoves.Current( ), saberAnimLevel ) && saberMoves.Committed( ) ? SRESULT_WAIT
																								   : SRESULT_DONE;
}

stateResult_t jkxJedi::State_Legs_SaberPain( const stateParms_t &parms ) {
	const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	return !legs->IsDone( gameLocal.time ) && !idStr::Icmp( legs->AnimFullName( ), painAnim ) ? SRESULT_WAIT
																							  : SRESULT_DONE;
}

stateResult_t jkxJedi::State_Legs_ForceThrow( const stateParms_t &parms ) {
	const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *clip = legs->AnimFullName( );
	return !legs->IsDone( gameLocal.time ) &&
				   ( !idStr::Icmp( clip, "BOTH_FORCEPUSH" ) || !idStr::Icmp( clip, "BOTH_FORCEPULL" ) )
			   ? SRESULT_WAIT
			   : SRESULT_DONE;
}

stateResult_t jkxJedi::State_Torso_SaberMove( const stateParms_t &parms ) {
	// The SDK evaluates this state before UpdatePhase selects the next clip.
	// Keep the channel through a chained cut, including its boundary frame.
	const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	if ( !legs->IsDone( gameLocal.time ) && ( !idStr::Icmp( legs->AnimFullName( ), "BOTH_PAIN2" ) ||
											  !idStr::Icmp( legs->AnimFullName( ), "BOTH_PAIN3" ) ) ) {
		return SRESULT_WAIT;
	}
	return CombatPhase( ) == READY ? SRESULT_DONE : SRESULT_WAIT;
}

const jkxJedi::forceMove_t jkxJedi::forceMoves[ FORCE_POWER_COUNT ] = {
	{ "force_push_level", "snd_push", "BOTH_FORCEPUSH", 36.0f, 512.0f, 15 },
	{ "force_pull_level", "snd_pull", "BOTH_FORCEPULL", 75.0f, 448.0f, 15 },
	{ "force_speed_level", "snd_speed", NULL, 48.0f, 550.0f, 50 },
	{ "force_grip_level", "snd_grip", "BOTH_FORCEGRIP_HOLD", 52.0f, 512.0f, 1 },
	{ "force_lightning_level", "snd_lightning", "BOTH_FORCELIGHTNING_START", 56.0f, 512.0f, 1 },
	{ "force_saber_throw_level", NULL, "BOTH_SABERPULL", 68.0f, 512.0f, 20 } };

static jkx::saberStylesSP_t NPCHiltStylesJK3( const idDict &args, const idDict *primary, const idDict *secondary ) {
	if ( args.GetBool( "scepter" ) ) {
		return { jkx::StyleBitSP( 6 ), 6 };
	}
	const int blades = primary && primary->GetInt( "numBlades", "1" ) > 1 ? 3 : 1;
	return jkx::HiltStylesSP( primary, secondary, blades, secondary != NULL );
}

static int NPCProfileStyleJK3( idDict &args, int current ) {
	const idDict *primary	= jkx::SaberDefinition( args.GetString( "saber", "reborn" ) );
	const idDict *secondary = jkx::SaberDefinition( args.GetString( "saber2" ) );
	args.SetInt( "saberStylesKnown", args.GetInt( "saberStylesKnown" ) | jkx::HiltStylesLearnedJK3( primary ) |
										 jkx::HiltStylesLearnedJK3( secondary ) );
	return jkx::SelectStyleSP( NPCHiltStylesJK3( args, primary, secondary ), current, current );
}

void jkxJedi::SetMatchedSaberStyleSP( int style ) {
	saberAnimLevel = idMath::ClampInt( 1, AcademyBehavior( ) ? 7 : 5, style );
	spawnArgs.SetInt( "saberAnimLevel", saberAnimLevel );
}

static void InitNPCBladeColorsJK3( idDict &args );

void jkxJedi::Spawn( ) {
	if ( AcademyBehavior( ) && !spawnArgs.FindKey( "forcePower" ) ) {
		spawnArgs.SetInt( "forcePower", jkx::ForceMaximumJK3( spawnArgs.GetInt( "forcePowerMax" ) ) );
	}
	// NPC_Begin schedules NPC_Think one FRAMETIME plus 0..100 ms after initialization.
	const int firstThink = gameLocal.time + 100 + JediRandomInt( 101 );
	spawnArgs.SetInt( "firstThinkTime", firstThink );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_SPAWN_CLOCK t=%d actor=%s due=%d\n", gameLocal.time, GetName( ), firstThink );
	}
	// Outcast starts NPCs with SCF_LOOK_FOR_ENEMIES; scripts may clear it later.
	combat.fl.aware = true;
	const bool	academy		= AcademyBehavior( );
	const char *kind		= spawnArgs.GetString( "npc_class", GetEntityDefName( ) );
	const char *type		= spawnArgs.GetString( "npc_type", GetEntityDefName( ) );
	const bool	copyPlayer	= !idStr::Icmp( kind, academy ? "player" : "kyle" );
	int			playerStyle = cvarSystem->GetCVarInteger( "saberStyle" );
	if ( copyPlayer ) {
		idPlayer *player = gameLocal.GetLocalPlayer( );
		if ( player && player->weapon && player->weapon->IsType( jkxWeaponSaber::Type ) ) {
			playerStyle = static_cast<jkxWeaponSaber *>( player->weapon )->MoveStyle( );
		} else if ( player && academy ) {
			playerStyle = player->spawnArgs.GetInt( "sab_style", "2" );
		}
		playerStyle = idMath::ClampInt( 1, academy ? 7 : 5, playerStyle );
	}
	// WP_SaberInitBladeData keeps an authored Academy stance. Unspecified
	// styles use the class overrides before the shared enemy rank rules.
	int fixedStyle = academy ? idMath::ClampInt( 0, 7, spawnArgs.GetInt( "saber_style" ) ) : FixedSaberStyle( );
	if ( academy ) {
		if ( !idStr::Icmp( kind, "desann" ) || !idStr::Icmp( kind, "tavion" ) || !idStr::Icmp( kind, "luke" ) ||
			 !idStr::Icmp( kind, "kyle" ) || !idStr::Icmp( type, "tavion_scepter" ) ||
			 !idStr::Icmp( type, "alora_dual" ) ) {
			spawnArgs.SetBool( "boss_character", true );
		} else if ( !idStr::Icmp( type, "alora" ) || !idStr::Icmp( type, "rosh_dark" ) ) {
			spawnArgs.SetBool( "subboss_character", true );
		}
		if ( !fixedStyle ) {
			if ( !spawnArgs.GetBool( "saber_equipped", "1" ) || spawnArgs.FindKey( "matchedOpeningStyle" ) ) {
				// No blade initialization or random style draw for an empty hand.
				fixedStyle = 1;
			} else if ( !idStr::Icmp( kind, "desann" ) ) {
				fixedStyle = 4;
			} else if ( !idStr::Icmp( kind, "tavion" ) ) {
				fixedStyle = 5;
			} else if ( !idStr::Icmp( kind, "alora" ) ) {
				fixedStyle = 6;
			} else if ( !idStr::Icmpn( type, "cultist", 7 ) ) {
				fixedStyle = 1 + JediRandomInt( 3 );
			}
		}
	}
	saberAnimLevel = jk2::JediOpeningStyle( JediRandomInt, fixedStyle, team == TEAM_STROGG, Rank( ), IsShadowtrooper( ),
											copyPlayer, playerStyle );
	if ( AcademyBehavior( ) && spawnArgs.GetBool( "saber_equipped", "1" ) ) {
		saberAnimLevel = NPCProfileStyleJK3( spawnArgs, saberAnimLevel );
	}
	// NPC_Begin may have already copied the player's stance before
	// this derived spawn initializes the hilt.
	if ( spawnArgs.FindKey( "matchedOpeningStyle" ) ) {
		SetMatchedSaberStyleSP( spawnArgs.GetInt( "matchedOpeningStyle" ) );
		spawnArgs.Delete( "matchedOpeningStyle" );
	} else {
		spawnArgs.SetInt( "saberAnimLevel", saberAnimLevel );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_OPENING_STYLE actor=%s rank=%s style=%d\n", GetName( ),
						  spawnArgs.GetString( "npc_rank" ), saberAnimLevel );
	}
	move.fl.allowDirectional = true;
	if ( academy ) {
		// NPC_SetMiscDefaultData assigns SCF_DONT_FIRE by archetype. Losing
		// a saber does not turn an ordinary Reborn into a Force specialist.
		if ( !idStr::Icmp( type, "emperor" ) || !idStr::Icmp( type, "cultist_grip" ) ||
			 !idStr::Icmp( type, "cultist_drain" ) || !idStr::Icmp( type, "cultist_lightning" ) ) {
			spawnArgs.SetBool( "no_ranged_fire", true );
		}
		if ( !idStr::Icmp( type, "cultist_destroyer" ) ) {
			spawnArgs.SetBool( "ignore_alerts", true );
			spawnArgs.SetBool( "ignore_pain", true );
		}
	}
	// A scripted WP_NONE recipient has no hilt until Pickup_Weapon equips it.
	if ( !spawnArgs.GetBool( "saber_equipped", "1" ) ) {
		if ( spawnArgs.GetBool( "matchPlayerWeapon" ) ) {
			return;
		}
		if ( academy || spawnArgs.GetBool( "weapon_none" ) ) {
			return;
		}
	}
	const bool outcastJedi =
		team == TEAM_MARINE
			? ( !idStr::Icmp( kind, "jedi" ) || !idStr::Icmp( kind, "luke" ) )
			: team == TEAM_STROGG && ( !idStr::Icmp( kind, "tavion" ) || !idStr::Icmp( kind, "reborn" ) ||
									   !idStr::Icmp( kind, "desann" ) || IsShadowtrooper( ) );
	if ( academy || outcastJedi ) {
		jkx::JediClearTimers( spawnArgs, jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ), gameLocal.time );
	}
	if ( academy && !gameLocal.isMultiplayer ) {
		InitNPCBladeColorsJK3( spawnArgs );
	} else if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2 && !idStr::Icmp( kind, "jedi" ) &&
				spawnArgs.FindKey( "saber_color" ) ) {
		spawnArgs.SetVector( "saber_tint", jkx::SaberNameTint( spawnArgs.GetString( "saber_color" ) ) );
	}
	hilt = CreateSaberHilts( );
	if ( AcademyBehavior( ) && spawnArgs.GetBool( "sithSword" ) ) {
		// NPC_spawn protects the sword bearer until her first recharge,
		// even on easy where the initial charge count is zero.
		spawnArgs.SetBool( "script_undying", true );
		spawnArgs.SetInt( "swordCharges", 2 * idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) );
	}
}

// OpenJK equips wrist-mounted claws and shields on the forearm cap.
// Author the native binding in joint space, including any blended cap rotation.
void jkxNPC::UpdateWristHiltsJK3( ) {
	const int mask = spawnArgs.GetInt( "wristHilts" );
	for ( int slot = 0; slot < 2; ++slot ) {
		if ( !( mask & ( 1 << slot ) ) ) {
			continue;
		}
		idEntityPtr<idAnimatedEntity> attachment;
		attachment.SetSpawnId( spawnArgs.GetInt( slot ? "offhandHilt" : "pickupHilt" ) );
		idAnimatedEntity *weapon = IsType( jkxJedi::Type ) ? static_cast<jkxJedi *>( this )->SaberMarkHilt( slot * 8 )
														   : attachment.GetEntity( );
		if ( !weapon || weapon->GetBindMaster( ) != this ) {
			continue;
		}
		jointHandle_t joint;
		idVec3		  offset;
		idMat3		  axis;
		if ( !jkx::SaberWristLocalPose( *this, slot, joint, offset, axis ) || weapon->GetBindJoint( ) != joint ) {
			continue;
		}
		weapon->GetPhysics( )->SetOrigin( offset );
		weapon->GetPhysics( )->SetAxis( axis );
		weapon->UpdateVisuals( );
	}
}

idAnimatedEntity *jkxNPC::CreateSaberHilts( ) {
	idAnimatedEntity *primary = NULL;
	idDict args;
	args.Set( "classname", "duelist_hilt" );
	args.Set( "title", jkx::GameTitleName( GetGameTitle( ) ) );
	args.SetFloat( "s_diversity", 0.0f );
	args.Set( "spawnclass", "idAnimatedEntity" );
	const char *npcClass = spawnArgs.GetString( "npc_class", GetEntityDefName( ) );
	const char *hiltDef	 = "saber_hilt_reborn";
	const bool	academy	 = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK3SP;
	idStr		academyHilt;
	if ( academy ) {
		academyHilt = "jk3_saber_";
		academyHilt += spawnArgs.GetString( "saber", "reborn" );
		hiltDef = academyHilt;
	} else if ( !idStr::Icmp( npcClass, "kyle" ) ) {
		hiltDef = "weapon_saber";
	} else if ( !idStr::Icmp( npcClass, "luke" ) ) {
		hiltDef = "saber_hilt_luke";
	} else if ( !idStr::Icmp( npcClass, "desann" ) ) {
		hiltDef = "saber_hilt_desann";
	}
	const idDict *definition = gameLocal.FindEntityDefDict( hiltDef, false );
	if ( definition == NULL && spawnArgs.FindKey( "pickupNoRanged" ) ) {
		gameLocal.Warning( "Missing pickup hilt %s on %s", hiltDef, GetName( ) );
		return NULL;
	}
	if ( definition == NULL ) {
		gameLocal.Error( "Missing saber hilt definition %s for %s", hiltDef, GetName( ) );
		return primary;
	}
	if ( academy ) {
		spawnArgs.SetInt( "sab_maxChain", definition->GetInt( "maxChain" ) );
		spawnArgs.SetBool( "sithSword", !idStr::Icmp( definition->GetString( "saberType" ), "SABER_SITH_SWORD" ) );
		if ( definition->GetInt( "numBlades", "1" ) == 2 ) {
			spawnArgs.SetInt( "secondBladeIndex", 1 );
		}
		spawnArgs.SetFloat( "saberLengthMax", definition->GetFloat( "saberLength", "32" ) );
		if ( definition->FindKey( "soundOn" ) ) {
			spawnArgs.Set( "snd_saber_on", definition->GetString( "soundOn" ) );
		}
	}
	const bool	  wrist	 = academy && definition->GetBool( "boltToWrist" );
	jointHandle_t joint	 = animator.GetJointHandle( spawnArgs.GetString( "saber_hand", "rhang_tag_bone" ) );
	idVec3		  offset = spawnArgs.GetVector( "saber_hand_origin" );
	idMat3		  handAxis;
	spawnArgs.GetMatrix( "saber_hand_axis", "1 0 0 0 1 0 0 0 1", handAxis );
	if ( wrist && !jkx::SaberWristLocalPose( *this, 0, joint, offset, handAxis ) ) {
		gameLocal.Warning( "Missing right wrist binding %s on %s", hiltDef, GetName( ) );
		return NULL;
	}
	if ( joint == INVALID_JOINT ) {
		return NULL;
	}
	args.Set( "model", definition->GetString( academy ? "hilt" : "model_world" ) );
	args.Set( "throw_hilt_def", hiltDef );
	idEntity *entity = NULL;
	if ( gameLocal.SpawnEntityDef( args, &entity, false ) && entity != NULL ) {
		primary = static_cast<idAnimatedEntity *>( entity );
		if ( wrist ) {
			spawnArgs.SetInt( "wristHilts", 1 );
		}
		entity->BindToJoint( this, joint, true );
		entity->GetPhysics( )->SetOrigin( offset );
		entity->GetPhysics( )->SetAxis( handAxis );
		entity->GetPhysics( )->SetContents( 0 );
		if ( DebugActions( ) ) {
			const idRenderModel *model = primary->GetAnimator( )->ModelHandle( );
			gameLocal.Printf( "JEDI_HILT actor=%s definition=%s mesh=%s\n", GetName( ), hiltDef,
							  model != NULL ? model->Name( ) : "<missing>" );
		}
	}
	if ( academy && ( spawnArgs.FindKey( "saber2" ) || spawnArgs.GetBool( "scepter" ) ) ) {
		const bool	scepter = spawnArgs.GetBool( "scepter" );
		const idStr secondDef =
			scepter ? idStr( "academy_scepter_held" ) : idStr( "jk3_saber_" ) + spawnArgs.GetString( "saber2" );
		const idDict *second = gameLocal.FindEntityDefDict( secondDef, false );
		const bool	  leftWrist = second && !scepter && second->GetBool( "boltToWrist" );
		joint					= animator.GetJointHandle( "lhang_tag_bone" );
		offset.Zero( );
		handAxis = mat3_identity;
		if ( !second || ( leftWrist && !jkx::SaberWristLocalPose( *this, 1, joint, offset, handAxis ) ) ||
			 joint == INVALID_JOINT ) {
			gameLocal.Warning( "Missing left saber binding %s on %s", secondDef.c_str( ), GetName( ) );
			return primary;
		}
		args.Set( "model", second->GetString( scepter ? "model" : "hilt" ) );
		args.Set( "throw_hilt_def", secondDef );
		idEntity *left = NULL;
		if ( gameLocal.SpawnEntityDef( args, &left, false ) && left ) {
			if ( leftWrist ) {
				spawnArgs.SetInt( "wristHilts", spawnArgs.GetInt( "wristHilts" ) | 2 );
			}
			left->BindToJoint( this, joint, true );
			left->GetPhysics( )->SetOrigin( offset );
			left->GetPhysics( )->SetAxis( handAxis );
			left->GetPhysics( )->SetContents( 0 );
			spawnArgs.SetInt( "offhandHilt", gameLocal.GetSpawnId( left ) );
			if ( !scepter ) {
				spawnArgs.SetInt( "secondBladeIndex", 8 );
			}
		}
	}
	return primary;
}

idAnimatedEntity *jkxJedi::OffhandHilt( ) const {
	idEntityPtr<idAnimatedEntity> left;
	left.SetSpawnId( spawnArgs.GetInt( "offhandHilt" ) );
	return left.GetEntity( );
}

#include "NPC_Saber.inl"

// WP_BreakSaber checks a weapon mesh surface, not contact with the energy blade.
// Q4 binds the hilt separately from the animated character.
bool jkxJedi::TraceBreakableHilt( const idVec3 &start, const idVec3 &end, float radius, float &fraction ) {
	idAnimatedEntity *weapon = hilt.GetEntity( );
	if ( !AcademyBehavior( ) || health <= 0 || !weapon || weapon->GetBindMaster( ) != this || weapon->IsHidden( ) ||
		 weapon->GetModelDefHandle( ) < 0 || SaberInFlight( ) || OffhandHilt( ) ||
		 !jkx::BreakableMoveJK3SP( saberMoves.Current( ) ) ) {
		return false;
	}
	const idDict *profile = jkx::SaberDefinition( spawnArgs.GetString( "saber" ) );
	if ( !profile || !*profile->GetString( "brokenSaber1" ) ) {
		return false;
	}
	modelTrace_t hit;
	if ( !gameRenderWorld->ModelTrace( hit, weapon->GetModelDefHandle( ), start, end, radius ) || !hit.surfaceName ||
		 ( idStr::Icmpn( hit.surfaceName, "w_", 2 ) && idStr::Icmpn( hit.surfaceName, "saber_", 6 ) &&
		   idStr::Icmp( hit.surfaceName, "cylinder01" ) ) ) {
		return false;
	}
	fraction = hit.fraction;
	return true;
}

void jkxJedi::ReplaceBrokenSaber( bool sword ) {
	const idDict *profile = jkx::SaberDefinition( spawnArgs.GetString( "saber" ) );
	if ( !profile || health <= 0 || OffhandHilt( ) || SaberInFlight( ) ) {
		return;
	}
	const char	 *first		= profile->GetString( "brokenSaber1" );
	const char	 *second	= profile->GetInt( "numBlades", "1" ) > 1 ? profile->GetString( "brokenSaber2" ) : "";
	const idDict *primary	= jkx::SaberDefinition( first );
	const idDict *secondary = jkx::SaberDefinition( second );
	if ( !jkx::ValidHilt( primary ) || ( *second && !jkx::ValidHilt( secondary ) ) ||
		 !jkx::HiltBreakRollJK3SP( sword, sword ? 0 : JediRandomInt( 51 ) ) ) {
		return;
	}
	spawnArgs.Set( "saber", first );
	if ( secondary ) {
		spawnArgs.Set( "saber2", second );
		const int offset = primary->GetInt( "numBlades", "1" );
		for ( int i = 1; i <= secondary->GetInt( "numBlades", "1" ) && offset + i <= 8; ++i ) {
			const char *color = spawnArgs.GetString( va( "sab_color1_%d", offset + i ) );
			if ( *color ) {
				spawnArgs.Set( va( "sab_color2_%d", i ), color );
			}
		}
	}
	const int style = NPCProfileStyleJK3( spawnArgs, spawnArgs.GetInt( "pickupSingleStyle", "2" ) );
	spawnArgs.SetInt( "saber_style", style );
	spawnArgs.SetInt( "saberStylesKnown", spawnArgs.GetInt( "saberStylesKnown" ) | jkx::StyleBitSP( style ) );
	spawnArgs.SetBool( "saber_equipped", true );
	RefreshPickupHilts( false );
}

jkxJedi::~jkxJedi( ) {
	ClearThrownSaber( );
	jkx::ClearForceArc( forceArcHandle );
	presentation.Clear( );
}

void jkxJedi::Event_PostSpawn( ) {
	InitAllyBehavior( );
	const char *kind = spawnArgs.GetString( "npc_class", GetEntityDefName( ) );
	const char *type = spawnArgs.GetString( "npc_type", GetEntityDefName( ) );
	// Older Outcast definitions identify Reborn variants by name and carry
	// the NPC-table increment separately, without a class key.
	const bool reborn = !idStr::Icmp( kind, "reborn" ) || ( !AcademyBehavior( ) && !spawnArgs.FindKey( "npc_class" ) &&
															!idStr::Icmpn( kind, "reborn", 6 ) );
	const bool exempt = IsShadowtrooper( ) || reborn || !idStr::Icmp( kind, "jedi" );
	const bool boss =
		AcademyBehavior( ) && ( !idStr::Icmp( type, "tavion_sith_sword" ) || !idStr::Icmp( type, "tavion_scepter" ) ||
								!idStr::Icmp( type, "kyle_boss" ) || !idStr::Icmp( type, "alora_dual" ) ||
								!idStr::Icmp( type, "alora_boss" ) );
	const int profile	= spawnArgs.GetInt( "health" );
	const int mapHealth = spawnArgs.GetInt( "map_health" );
	const int skill		= idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	int		  increment;
	health = spawnArgs.GetInt( "health_per_skill", "0", increment )
				 ? jkx::JediHealthSP( mapHealth, profile, skill, exempt, boss, increment )
				 : jkx::JediHealthSP( mapHealth, profile, skill, exempt, boss );
	spawnArgs.SetInt( "max_health", health );
	if ( team == TEAM_STROGG &&
		 jkx::JediCloakSP( AcademyBehavior( ), IsShadowtrooper( ), !idStr::Icmpn( type, "shadowtrooper", 13 ) ) ) {
		gameLocal.FindEntityDef( "ammo_force", false );
		SetCloaked( true );
	}
	// NPC_Begin hangs Jedi with JSF_AMBUSH at their authored origin.
	const int JSF_AMBUSH = 16;
	const bool ally		  = team == TEAM_MARINE && ( !idStr::Icmp( kind, "jedi" ) || !idStr::Icmp( kind, "luke" ) ||
													 ( AcademyBehavior( ) && !idStr::Icmp( kind, "kyle" ) ) );
	const bool enemyJedi =
		team == TEAM_STROGG &&
		( IsShadowtrooper( ) || !idStr::Icmp( kind, "tavion" ) || !idStr::Icmp( kind, "desann" ) ||
		  ( AcademyBehavior( ) && !idStr::Icmp( kind, "alora" ) ) ||
		  ( reborn && ( !AcademyBehavior( ) || jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER ) ) );
	if ( ( ally || enemyJedi ) && ( spawnArgs.GetInt( "spawnflags" ) & JSF_AMBUSH ) &&
		 StartPhase( READY, "BOTH_CEILING_CLING", true ) ) {
		spawnArgs.SetBool( "ignore_alerts", true );
		spawnArgs.SetInt( "ambushMoveType", move.moveType );
		SetMoveType( MOVETYPE_STATIC );
		physicsObj.SetLinearVelocity( vec3_zero );
	}
}

bool jkxJedi::CheckAmbushPlayer( idPlayer &player ) {
	if ( !ValidOpponentSP( &player ) || !IsAllowedTarget( &player ) ) {
		return false;
	}
	const bool cloaked = spawnArgs.GetBool( "cloaked" );
	if ( !cloaked && UnderPlayerCrosshair( player ) ) {
		return true;
	}
	if ( !SharesPVS( player ) ) {
		return false;
	}
	if ( !cloaked ) {
		lookTarget = &player;
	}
	const idVec3 offset		= jkx::OutcastActorOrigin( *this ) - jkx::OutcastActorOrigin( player );
	const float	 horizontal = offset.ToVec2( ).LengthSqr( );
	const bool	 inView =
		horizontal > 4096.0f && jk2::ActorInFOV( *this, player, viewAxis[ 0 ], cloaked ? 30.0f : 45.0f, 90.0f );
	return jkx::JediAmbushRange( offset.z, horizontal, inView ) && TargetVisibleSP( player, false );
}

// Patrol detection and NPC_Use release the same suspended pose.
// Only patrol has to acquire an enemy before dropping.
void jkxJedi::AmbushSP( ) {
	ReleaseCeilingHold( );
	StartPhase( RECOVER, "BOTH_CEILING_DROP" );
	IgniteBlade( GetEnemy( ), false );
	SetCloaked( false );
	const int anger = 1 + JediRandomInt( 3 );
	if ( !spawnArgs.GetBool( "no_combat_talk" ) && !IsSpeaking( ) &&
		 gameLocal.time >= spawnArgs.GetInt( "voice_next" ) ) {
		const int duration = PlayNumberedVoice( "snd_anger", anger );
		spawnArgs.SetInt( "voice_next", gameLocal.time + 1000 );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_AMBUSH_ANGER t=%d actor=%s event=%d sound=%d until=%d\n", gameLocal.time,
							  GetName( ), anger, duration, gameLocal.time + 1000 );
		}
	}
	spawnArgs.SetBool( "slowMoFall", true );
	spawnArgs.SetBool( "duelJumping", true );
}

void jkxJedi::ReleaseCeilingHold( ) {
	SetMoveType( static_cast<moveType_t>( spawnArgs.GetInt( "ambushMoveType" ) ) );
	spawnArgs.Delete( "ambushMoveType" );
	ScriptedStop( );
	physicsObj.ForceDeltaMove( false );
	physicsObj.Activate( );
}

void jkxJedi::Save( idSaveGame *out ) const {
	hilt.Save( out );
	rangedThreat.Save( out );
	observedAttacker.Save( out );
	out->WriteVec3( observedBase );
	out->WriteVec3( observedTip );
	out->WriteInt( tactic );
	saberMoves.Save( out );
	out->WriteInt( saberAnimLevel );
	out->WriteInt( phaseStart );
	out->WriteInt( saberThrowStart );
	out->WriteInt( phaseEnd );
	out->WriteInt( nextAttack );
	out->WriteBool( counter );
}

void jkxJedi::Restore( idRestoreGame *in ) {
	hilt.Restore( in );
	rangedThreat.Restore( in );
	observedAttacker.Restore( in );
	in->ReadVec3( observedBase );
	in->ReadVec3( observedTip );
	int savedPhase;
	in->ReadInt( savedPhase );
	saberMoves.Restore( in );
	saberMoves.RestoreLockPose( *this );
	in->ReadInt( saberAnimLevel );
	in->ReadInt( phaseStart );
	in->ReadInt( saberThrowStart );
	in->ReadInt( phaseEnd );
	in->ReadInt( nextAttack );
	in->ReadBool( counter );
	if ( savedPhase < READY || savedPhase > WALL_EVASION || saberAnimLevel < 1 ||
		 saberAnimLevel > ( AcademyBehavior( ) ? 7 : 5 ) ) {
		in->Error( "Invalid JKX duelist saber sequence" );
		return;
	}
	if ( AcademyBehavior( ) && spawnArgs.GetBool( "saber_equipped", "1" ) ) {
		const int style = NPCProfileStyleJK3( spawnArgs, saberAnimLevel );
		if ( style != saberAnimLevel ) {
			saberAnimLevel = style;
			spawnArgs.SetInt( "saberAnimLevel", style );
		}
	}
	tactic = static_cast<phase_t>( savedPhase );
	if ( AcademyBehavior( ) ) {
		jkx::RestoreBoltLoopJK3SP( spawnArgs, "scepterBeamEnd", "scepterBeamNext" );
		spawnArgs.Delete( "swordArcNext" );
		jkx::RestoreBoltLoopJK3SP( spawnArgs, "swordRechargeEnd", "swordRechargeNext" );
		jkx::RestoreBoltLoopJK3SP( spawnArgs, "swordShieldEnd", "swordShieldNext" );
		jkx::RestoreBoltLoopJK3SP( spawnArgs, "twinShieldEnd", "twinShieldNext" );
	}
	if ( AcademyBehavior( ) && spawnArgs.GetBool( "waitingForTwins" ) && gameLocal.time >= phaseEnd &&
		 animator.ModelDef( ) ) {
		// Restore the exact pose without drawing another random animation.
		HoldTwinPoseJK3( animator.ModelDef( )->GetSpecificAnim( "BOTH_FORCEHEAL_START" ), true );
	}
}

bool jkxJedi::IsShadowtrooper( ) const {
	return idStr::Icmp( spawnArgs.GetString( "npc_class" ), "shadowtrooper" ) == 0;
}

void jkxJedi::SetCloaked( bool active ) {
	if ( active == spawnArgs.GetBool( "cloaked" ) ) {
		return;
	}
	spawnArgs.SetBool( "cloaked", active );
	spawnArgs.SetInt( "uncloaking", gameLocal.time + 2000 );
	const char *cue = AcademyBehavior( ) ? spawnArgs.GetString( active ? "snd_cloak" : "snd_decloak" )
										 : ( active ? "sound/jk2/shadow_cloak.wav" : "sound/jk2/shadow_decloak.wav" );
	int			length = 0;
	const bool	played = *cue && StartSoundShader( declManager->FindSound( cue ), SND_CHANNEL_ITEM, 0, false, &length );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_CLOAK t=%d actor=%s active=%d duration=%d sound=%d\n", gameLocal.time, GetName( ),
						  int( active ), 2000, played ? length : 0 );
	}
}

void jkxJedi::CheckCloak( ) {
	if ( !jkx::JediCloakSP( AcademyBehavior( ), IsShadowtrooper( ),
							!idStr::Icmpn( spawnArgs.GetString( "npc_type" ), "shadowtrooper", 13 ) ) ) {
		return;
	}
	SetCloaked( jkx::JediCloakedSP( AcademyBehavior( ), spawnArgs.GetBool( "cloaked" ),
									spawnArgs.GetBool( "saber_active" ), SaberInFlight( ), health,
									spawnArgs.GetInt( "force_grip_until" ), spawnArgs.GetInt( "force_drain_grabbed" ),
									GetPainDebounceTime( ), gameLocal.time ) );
}

void jkxJedi::OnDeath( ) {
	if ( CultistDestroyer( ) ) {
		StopSound( SND_CHANNEL_POWERUP, false );
	}
	EndSpecialJK3( );
	// Academy's Reborn masters share the class, but carry no cloak crystal.
	if ( jkx::JediCloakSP( AcademyBehavior( ), IsShadowtrooper( ),
						   !idStr::Icmpn( spawnArgs.GetString( "npc_type" ), "shadowtrooper", 13 ) ) ) {
		SetCloaked( false );
		idDict args;
		args.Set( "classname", "ammo_force" );
		args.Set( "title", jkx::GameTitleName( GetGameTitle( ) ) );
		args.SetBool( "dropped", true );
		args.SetVector( "origin", GetPhysics( )->GetOrigin( ) );
		args.Set( "target", spawnArgs.GetString( "opentarget" ) );
		idEntity *crystal = NULL;
		if ( gameLocal.SpawnEntityDef( args, &crystal ) && crystal != NULL ) {
			idVec3 velocity = idAngles( 0, viewAxis[ 0 ].ToYaw( ), 0 ).ToForward( ) * 150.0f;
			velocity.z		= 200.0f + gameLocal.random.CRandomFloat( ) * 50.0f;
			crystal->GetPhysics( )->SetLinearVelocity( velocity );
		}
	}
	saberMoves.UpdateSaberLock( *this, true );
	saberMoves.Reset( );
	saberMoves.ClearBladeHistory( );
	EndForceChannel( false );
	secondBlade.Clear( );
	if ( spawnArgs.GetInt( "offhandHilt" ) && OffhandHilt( ) ) {
		OffhandHilt( )->Hide( );
	}
	if ( SaberInFlight( ) && hilt.GetEntity( ) ) {
		const idVec3 position = spawnArgs.GetVector( "npc_saber_position" );
		if ( !spawnArgs.FindKey( "saberDroppedVelocity" ) ) {
			DropThrownHilt( position, spawnArgs.GetVector( "saberFlightVelocity" ) );
		}
		idDict flight;
		flight.SetVector( "throw_position", position );
		flight.SetVector( "throw_velocity", spawnArgs.GetVector( "saberDroppedVelocity" ) );
		flight.SetInt( "throw_settled", spawnArgs.GetInt( "saberSettledTime", "-1" ) );
		flight.SetAngles( "throw_angles", jkx::LooseHiltAngles( spawnArgs ) );
		flight.SetAngles( "throw_spin", spawnArgs.GetAngles( "throw_spin" ) );
		flight.SetInt( "throw_bounce_elapsed", spawnArgs.GetInt( "throw_bounce_elapsed" ) );
		flight.SetInt( "throw_spin_time", gameLocal.time );
		flight.Set( "throw_hilt_def", hilt.GetEntity( )->spawnArgs.GetString( "throw_hilt_def", "weapon_saber" ) );
		jkxLooseSaber::Release( *this, flight, hilt.GetEntity( )->spawnArgs.GetString( "model" ) );
		hilt.GetEntity( )->Hide( );
	}
	ClearThrownSaber( );
	presentation.Clear( );
	idAI::OnDeath( );
}

bool jkxJedi::RejectPhase( const char *clip, const char *reason ) const {
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_REJECT t=%d actor=%s clip=%s reason=%s\n", gameLocal.time, GetName( ), clip, reason );
	}
	return false;
}

bool jkxJedi::StartPhase( phase_t requested, const char *clip, bool loop, bool mobile, jkx::saberMoveName_t move,
						  jkxSaberMoveController::event_t event ) {
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_REQUEST t=%d actor=%s phase=%d move=%d event=%d clip=%s\n", gameLocal.time, GetName( ),
						  int( requested ), int( move ), int( event ), clip );
	}
	if ( GetAnim( ANIMCHANNEL_TORSO, clip ) == 0 ) {
		gameLocal.Warning( "Missing saber animation %s on %s", clip, GetName( ) );
		return RejectPhase( clip, "missing_animation" );
	}
	// SaberMoveController::BindPose already owns the clock for saber moves.
	const float timeScaleMod = move == jkx::LS_NONE && !loop ? jkx::GetTimeScaleMod( *this ) : 1.0f;
	if ( move != jkx::LS_NONE ) {
		if ( SaberUnavailable( ) ) {
			return RejectPhase( clip, "saber_in_flight" );
		}
		if ( aifl.scripted ) {
			return RejectPhase( clip, "scripted" );
		}
		const bool stationary = !spawnArgs.GetBool( "duelJumping" ) && !this->move.fl.crouching && legsAnim.IsIdle( ) &&
								!this->move.fl.moving && GetPhysics( )->HasGroundContacts( );
		const bool civilian	  = idStr::Icmp( spawnArgs.GetString( "npc_rank" ), "civilian" ) == 0;
		if ( !saberMoves.Play( *this, move, saberAnimLevel, stationary, civilian, event, CurrentBladeLength( ),
							   [ this, move ]( int anim, int blend, bool fullBody ) {
								   if ( !aifl.action ) {
									   PerformAction( "Torso_SaberMove", 0, false );
								   }
								   torsoAnim.idleAnim = false;
								   animator.PlayAnim( ANIMCHANNEL_TORSO, anim, gameLocal.time, blend );
								   if ( fullBody ) {
									   if ( saberMoves.FullBody( move, saberAnimLevel ) ) {
										   SetAnimState( ANIMCHANNEL_LEGS, "Legs_SaberSpin", 0 );
										   PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 2 );
									   }
									   animator.SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, gameLocal.time,
																  blend );
								   }
								   return true;
							   } ) ) {
			return RejectPhase( clip, "move_controller" );
		}
		if ( mobile && GetEnemy( ) != NULL ) {
			FaceDuelOpponent( *GetEnemy( ) );
			if ( EnemyDistance( *GetEnemy( ) ) > 0.0f ) {
				MoveToEnemy( );
			}
		}
	} else if ( mobile || requested == WALL_EVASION ) {
		if ( aifl.scripted ) {
			return RejectPhase( clip, "scripted" );
		}
		if ( !aifl.action ) {
			PerformAction( "Torso_SaberMove", 0, false );
		}
		torsoAnim.idleAnim = false;
		animator.PlayAnim( ANIMCHANNEL_TORSO, GetAnim( ANIMCHANNEL_TORSO, clip ), gameLocal.time, 0 );
		if ( requested == WALL_EVASION ) {
			SetAnimState( ANIMCHANNEL_LEGS, "Legs_SaberEvasion", 0 );
			PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 2 );
			animator.SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, gameLocal.time, 0 );
		}
	} else {
		ScriptedAnim( clip, 0, loop, true );
		if ( !aifl.scripted ) {
			return RejectPhase( clip, "scripted_anim_declined" );
		}
	}
	if ( spawnArgs.FindKey( "npc_force_target" ) ) {
		EndForceChannel( false );
	}
	tactic = move == jkx::LS_NONE ? requested : READY;
	if ( move == jkx::LS_A_FLIP_STAB || move == jkx::LS_A_FLIP_SLASH ) {
		spawnArgs.SetFloat( "flipStartYaw", viewAxis[ 0 ].ToYaw( ) );
		spawnArgs.SetInt( "flipPushTime", gameLocal.time + 50 );
	}
	if ( move == jkx::LS_NONE ) {
		jkx::SetScriptedPlaybackRate( animator, timeScaleMod, !mobile || requested == WALL_EVASION );
		saberMoves.Reset( );
		phaseStart = gameLocal.time;
		phaseEnd   = animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( );
		if ( requested == JUMP_CHASE ) {
			nextAttack = phaseEnd;
		}
	}
	if ( !mobile && ( CombatPhase( ) == WINDUP || CombatPhase( ) == STRIKE || CombatPhase( ) == FORCE_CAST ) ) {
		FaceEnemy( );
	}
	if ( move == jkx::LS_NONE &&
		 ( CombatPhase( ) == STRIKE || CombatPhase( ) == BUTTERFLY || CombatPhase( ) == FLIP_ATTACK ) ) {
		StartSound( "snd_swing", SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	if ( jkx::LogEnabled( d_ai, 2 ) ) {
		gameLocal.Printf( "JKX_DUELIST %s %s origin %s end=%d time=%d\n", GetName( ), clip,
						  GetPhysics( )->GetOrigin( ).ToString( 2 ),
						  move == jkx::LS_NONE ? phaseEnd : saberMoves.EndTime( ), gameLocal.time );
	}
	return true;
}

bool jkxJedi::StartMove( jkx::saberMoveName_t move, jkxSaberMoveController::event_t event ) {
	const int previous = saberAnimLevel;
	saberAnimLevel	   = spawnArgs.GetInt( "saberAnimLevel", va( "%d", previous ) );
	if ( AcademyBehavior( ) && saberAnimLevel == 6 ) {
		move =
			jkxSaberMoveController::DualAttackNPCJK3SP( *this, move, Rank( ), spawnArgs.GetBool( "playerControlled" ) );
	}
	const bool flip	   = move == jkx::LS_A_FLIP_STAB || move == jkx::LS_A_FLIP_SLASH;
	const bool special = ( move >= jkx::LS_KICK_F && move <= jkx::LS_KICK_L_AIR ) ||
						 ( move >= jkx::LS_DUAL_SPIN_PROTECT && move <= jkx::LS_A3_SPECIAL );
	if ( move > jkx::LS_READY &&
		 StartPhase( READY, saberMoves.Clip( move, saberAnimLevel ), false, !flip && !special, move, event ) ) {
		if ( flip && GetEnemy( ) ) {
			const idVec3 forward  = idAngles( 0, viewAxis[ 0 ].ToYaw( ), 0 ).ToForward( );
			const idVec3 velocity = jkx::FlipOverVelocity( *this, *GetEnemy( ), forward );
			GetPhysics( )->SetLinearVelocity( velocity );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "DUEL_FLIP_LAUNCH t=%d actor=%s move=%d velocity=%s\n", gameLocal.time, GetName( ),
								  int( move ), velocity.ToString( 2 ) );
			}
			spawnArgs.SetBool( "duelJumping", true );
			spawnArgs.SetBool( "slowMoFall", true );
			jkx::PlayForceCue( *this, "snd_jump" );
		}
		return true;
	}
	saberAnimLevel = previous;
	return false;
}

static idVec3 PredictedEnemyPosition( const idActor &observer, const idEntity &target ) {
	return jkx::JediEnemyInfo( observer, target, 0.0f ).destination;
}

// Academy campaign SaberLengthMax measures the longest blade on either equipped hilt,
// regardless of extension. The arena uses just the first blade of the primary hilt.
static float JediHiltReach( const idAnimatedEntity *hilt, float fallback ) {
	const idDict *profile = hilt ? jkx::SaberHiltDefinition( *hilt ) : NULL;
	if ( !profile ) {
		return fallback;
	}
	const int count	  = idMath::ClampInt( 1, 8, profile->GetInt( "numBlades", "1" ) );
	float	  longest = 0.0f;
	for ( int i = 1; i <= count; i++ ) {
		longest =
			Max( longest, profile->GetFloat( va( "saberLength%d", i ), profile->GetString( "saberLength", "32" ) ) );
	}
	return longest;
}

static float JediPredictionReach( const jkxJedi &observer, bool academy, bool destroyer, float primary ) {
	if ( destroyer ) {
		return 0.0f;
	}
	if ( !academy ) {
		return primary;
	}
	const float right = JediHiltReach( observer.SaberMarkHilt( 0 ), primary );
	const float left  = JediHiltReach( observer.SaberMarkHilt( 8 ), 0.0f );
	return Max( right, left );
}

float jkxJedi::EnemyDistance( const idEntity &target, idVec3 *direction ) const {
	const float reach = JediPredictionReach( *this, AcademyBehavior( ), CultistDestroyer( ), MaxBladeLength( ) );
	const jkx::jediEnemyInfo_t info = jkx::JediEnemyInfo( *this, target, reach );
	if ( direction ) {
		*direction = info.direction;
	}
	return info.distance;
}

void jkxJedi::Aggression( int change ) {
	const int value		 = spawnArgs.GetInt( "aggression", "3" ) + change;
	const int aggression = jkx::JediClampAggression( value, team == TEAM_MARINE, jkx::ForceClass( *this, "desann" ) );
	spawnArgs.SetInt( "aggression", aggression );
}

// PM_InRoll only tests the four cardinal rolls while their leg timer is running.
static bool InChaseRoll( const idAnimBlend &legs, int now ) {
	const char *clip = legs.AnimFullName( );
	return legs.GetEndTime( ) > now && ( !idStr::Icmp( clip, "BOTH_ROLL_F" ) || !idStr::Icmp( clip, "BOTH_ROLL_B" ) ||
										 !idStr::Icmp( clip, "BOTH_ROLL_R" ) || !idStr::Icmp( clip, "BOTH_ROLL_L" ) );
}

// Outcast NPC_ChoosePainAnimation checks the actual lower-body pose independently
// of what the torso or move controller is playing.
static bool ProtectedPainLegs( const idAnimBlend &legs, int now ) {
	const char *clip = legs.AnimFullName( );
	if ( !idStr::Icmpn( clip, "BOTH_T", 6 ) && clip[ 6 ] >= '1' && clip[ 6 ] <= '5' && clip[ 7 ] == '_' ) {
		const int style = clip[ 6 ] - '0';
		for ( int i = jkx::LS_T1_BR__R; i <= jkx::LS_T1_BL__L; ++i ) {
			const jkx::saberMoveName_t transition = static_cast<jkx::saberMoveName_t>( i );
			if ( jkxSaberMoveController::FullBody( transition, style ) &&
				 !idStr::Icmp( clip + 7, jkx::saberMoveData[ i ].anim + 7 ) ) {
				return true;
			}
		}
	}
	static const char *const protectedLegs[] = {
		"BOTH_ROLL_F",
		"BOTH_ROLL_B",
		"BOTH_ROLL_L",
		"BOTH_ROLL_R",
		"BOTH_ROLL_FR",
		"BOTH_ROLL_FL",
		"BOTH_ROLL_BR",
		"BOTH_ROLL_BL",
		"BOTH_FLIP_F",
		"BOTH_FLIP_B",
		"BOTH_FLIP_L",
		"BOTH_FLIP_R",
		"BOTH_WALL_RUN_RIGHT_FLIP",
		"BOTH_WALL_RUN_LEFT_FLIP",
		"BOTH_WALL_FLIP_RIGHT",
		"BOTH_WALL_FLIP_LEFT",
		"BOTH_FLIP_BACK1",
		"BOTH_FLIP_BACK2",
		"BOTH_FLIP_BACK3",
		"BOTH_WALL_FLIP_BACK1",
		"BOTH_WALL_RUN_RIGHT",
		"BOTH_WALL_RUN_LEFT",
		"BOTH_WALL_RUN_RIGHT_STOP",
		"BOTH_WALL_RUN_LEFT_STOP",
		"BOTH_BUTTERFLY_LEFT",
		"BOTH_BUTTERFLY_RIGHT",
		"BOTH_JUMPFLIPSLASHDOWN1",
		"BOTH_JUMPFLIPSTABDOWN",
		"BOTH_ATTACK_BACK",
		"BOTH_CROUCHATTACKBACK1",
		"BOTH_FJSS_TR_BL",
		"BOTH_FJSS_TL_BR",
	};
	for ( const char *name : protectedLegs ) {
		if ( !idStr::Icmp( clip, name ) ) {
			return true;
		}
	}
	return jk2::InKnockdown( legs, now );
}

bool jkxJedi::HasProtectedPainPose( ) {
	// A grapple hit still deals damage and may trigger the pain script.
	// Its ordinary flinch must not reset either participant's controller.
	if ( jkx::TimedLockedChannelJK3( *this, ANIMCHANNEL_TORSO ) &&
		 ( saberMoves.Paired( ) || jkx::TimedLockedChannelJK3( *this, ANIMCHANNEL_LEGS ) ) ) {
		return true;
	}
	const idAnimBlend *torso = animator.CurrentAnim( ANIMCHANNEL_TORSO );
	const char		  *clip	 = torso->AnimFullName( );
	if ( jkx::SpecialAttackForVariant( clip, jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) ) ||
		 ProtectedPainLegs( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) ) {
		return true;
	}
	const jkx::saberMoveName_t move = saberMoves.Current( );
	const int style = idStr::Length( clip ) >= 8 && clip[ 7 ] == '_' && clip[ 6 ] >= '1' && clip[ 6 ] <= '7'
						  ? clip[ 6 ] - '0'
						  : LocomotionStyle( );
	return jkx::StrongAttackMomentum( animator, *torso, move, style, GetGameTitle( ) == jkx::GAME_JK3 );
}

bool jkxJedi::CheckPainActions( ) {
	// ReactToPainSource binds the selected channels during the damage callback.
	return false;
}

static bool PainOnLegsOnly( const char *clip, bool academy ) {
	return jkx::CartwheelPainPose( clip ) || ( academy ? jkx::CrouchPoseJK3( clip ) : jk2::CrouchPose( clip ) );
}

bool jkxJedi::PlayReleaseFallJK3( const char *clip, int fall, int duration ) {
	const float timeScaleMod = jkx::GetTimeScaleMod( *this );
	if ( !AcademyBehavior( ) || aifl.scripted || health <= 0 || !StartPhase( KNOCKDOWN, clip ) ) {
		return false;
	}
	spawnArgs.SetInt( "knockdownAnim", fall );
	phaseEnd = phaseStart + jkx::CampaignAnimHold( duration + ( fall == 5 ? 250 : 0 ), timeScaleMod );
	return true;
}

// Jedi_StopKnockdown rolls or flips with the incoming push. Lower ranks
// fail more often, while bosses never need to pass the rank draw.
bool jkxJedi::StopKnockdownJK3( const idVec3 &direction ) {
	if ( !AcademyBehavior( ) || aifl.scripted || cinematic || health <= 0 ||
		 spawnArgs.GetInt( "force_jump_level" ) < 1 ) {
		return false;
	}
	if ( move.moveType == MOVETYPE_FLY ) {
		return true;
	}
	if ( !spawnArgs.GetBool( "boss_character" ) && JediRandomInt( jk2::RANK_CAPTAIN + 6 ) > Rank( ) ) {
		return false;
	}
	const int	 deadline = gameLocal.time + 1000 + JediRandomInt( 1001 );
	const idMat3 yaw	  = idAngles( 0, viewAxis[ 0 ].ToYaw( ), 0 ).ToMat3( );
	idVec3		 push	  = direction;
	push.Normalize( );
	const int  forward = jkx::JediKnockdownForwardJK3( push * yaw[ 0 ] );
	const bool lateral = !forward;
	const bool right   = push * yaw[ 1 ] < 0;
	if ( lateral ) {
		spawnArgs.SetInt( right ? "strafeRight" : "strafeLeft", deadline );
		spawnArgs.SetInt( right ? "strafeLeft" : "strafeRight", gameLocal.time - 1 );
	} else {
		spawnArgs.SetInt( forward > 0 ? "moveforward" : "moveback", deadline );
	}
	// EV_JUMP is a voice cue on either escape, independent of the Force
	// jump sound and even when the flip cannot leave the ground.
	jkx::PlayAnimationVoice( *this, "snd_jk3frame_0_jump1", 0 );
	if ( !JediRandomInt( 2 ) ) {
		const idVec3 axis = lateral ? ( right ? -yaw[ 1 ] : yaw[ 1 ] ) : ( forward > 0 ? yaw[ 0 ] : -yaw[ 0 ] );
		JumpWithClearance( 280, axis, false );
	} else {
		spawnArgs.SetInt( "saberDuckUntil", deadline );
		SetCombatPointCrouch( true );
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_SaberDuck", 2 );
		PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 2 );
	}
	// WP_ForceKnockdown has just invoked pain. Don't let that delay the escape.
	SetPainDebounceTime( 0 );
	return true;
}

bool jkxJedi::PlayStaffKnockdown( int fall ) {
	if ( aifl.scripted || health <= 0 ) {
		return false;
	}
	if ( saberMoves.Paired( ) ) {
		saberMoves.UpdateSaberLock( *this, true );
	}
	if ( !StartPhase( KNOCKDOWN, va( "BOTH_KNOCKDOWN%d", fall ) ) ) {
		return false;
	}
	spawnArgs.SetInt( "knockdownAnim", fall );
	phaseEnd += AcademyBehavior( ) ? JediRandomInt( 401 ) - 200 : JediRandomInt( 1301 ) - 300;
	return true;
}

bool jkxJedi::PlayParryKnockdown( ) {
	if ( aifl.scripted || health <= 0 ) {
		return false;
	}
	const int fall = jk2::CrouchPose( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) ) ? 4 : 1;
	if ( !StartPhase( KNOCKDOWN, va( "BOTH_KNOCKDOWN%d", fall ) ) ) {
		return false;
	}
	spawnArgs.SetInt( "knockdownAnim", fall );
	if ( gameLocal.time >= spawnArgs.GetInt( "painVoiceUntil" ) ) {
		const char *sound = health < 25	  ? "snd_pain_small"
							: health < 50 ? "snd_pain_medium"
							: health < 75 ? "snd_pain_large"
										  : "snd_pain_huge";
		StartSound( sound, SND_CHANNEL_VOICE, 0, false, NULL );
		spawnArgs.SetInt( "painVoiceUntil", gameLocal.time + 500 );
	}
	return true;
}

void jkxJedi::PlaySaberPain( int anim ) {
	const float timeScaleMod = jkx::GetTimeScaleMod( *this );
	const int  priorTorso = animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( );
	const int  priorStart = animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetStartTime( );
	const bool	legsOnly =
		PainOnLegsOnly( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ), AcademyBehavior( ) );
	const int  previous	  = saberMoves.Current( );
	const int  deadline	  = saberMoves.EndTime( );
	nextAttack			  = Max( nextAttack, deadline );
	saberMoves.Reset( );
	saberAnimLevel = AcademyBehavior( ) ? SaberStyleJK3( 1 ) : 1;
	spawnArgs.SetInt( "saberAnimLevel", saberAnimLevel );
	tactic	   = legsOnly ? READY : RECOVER;
	phaseStart = gameLocal.time;
	if ( legsOnly || priorTorso != anim ) {
		PerformAction( "Torso_SaberMove", 0, true );
		torsoAnim.idleAnim = false;
		if ( !legsOnly ) {
			animator.PlayAnim( ANIMCHANNEL_TORSO, anim, phaseStart, 100 );
			if ( timeScaleMod != 1.0f ) {
				jkx::SetBodyPlaybackRate( animator, ANIMCHANNEL_TORSO, anim, timeScaleMod );
			}
		}
	}
	if ( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) != anim ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_SaberPain", 0 );
		PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 2 );
		legsAnim.idleAnim = false;
		animator.PlayAnim( ANIMCHANNEL_LEGS, anim, phaseStart, 100 );
		if ( timeScaleMod != 1.0f ) {
			jkx::SetBodyPlaybackRate( animator, ANIMCHANNEL_LEGS, anim, timeScaleMod );
		}
	}
	const idAnimBlend *torso = animator.CurrentAnim( ANIMCHANNEL_TORSO );
	const idAnimBlend *legs	 = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	phaseEnd				 = legsOnly ? phaseStart : torso->GetEndTime( );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_PAIN_BIND t=%d actor=%s previous=%d end=%d parts=%s clip=%s style=%d torso=%s:%d "
						  "legs=%s:%d prior=%s:%d\n",
						  phaseStart, GetName( ), previous, deadline, legsOnly ? "legs" : "both", painAnim.c_str( ),
						  saberAnimLevel, torso->AnimFullName( ), torso->GetStartTime( ), legs->AnimFullName( ),
						  legs->GetStartTime( ), animator.AnimFullName( priorTorso ), priorStart );
	}
}

// A Jedi who turns on the player keeps the authored team in Outcast.
bool jkxJedi::AreAllies( const idActor &a, const idActor &b ) {
	if ( a.team != b.team ) {
		return false;
	}
	const idActor &npc	 = a.IsType( idPlayer::Type ) ? b : a;
	const idActor &other = &npc == &a ? b : a;
	return !other.IsType( idPlayer::Type ) || !npc.IsType( jkxJedi::Type ) ||
		   static_cast<const jkxJedi &>( npc ).GetEnemy( ) != &other || !npc.spawnArgs.GetBool( "locked_enemy" );
}

// Group names disambiguate multiple encounters. Empty groups use the retail NPC type lookup.
static jkxJedi *RoshPartner( const jkxJedi &self, bool twin ) {
	const char *group = self.spawnArgs.GetString( "encounter" );
	for ( idEntity *other = gameLocal.spawnedEntities.Next( ); other; other = other->spawnNode.Next( ) ) {
		if ( other != &self && other->health > 0 && other->IsType( jkxJedi::Type ) &&
			 other->GetGameTitle( ) == self.GetGameTitle( ) && static_cast<jkxJedi *>( other )->team == self.team &&
			 other->spawnArgs.GetBool( twin ? "healRosh" : "darkRosh" ) &&
			 !idStr::Icmp( group, other->spawnArgs.GetString( "encounter" ) ) ) {
			return static_cast<jkxJedi *>( other );
		}
	}
	return NULL;
}

bool jkxJedi::RoshTwinPresentJK3SP( ) const {
	return AcademyBehavior( ) && spawnArgs.GetBool( "darkRosh" ) && RoshPartner( *this, true );
}

static bool DeflectGrab( const idActor &actor ) {
	return !idStr::Icmp( actor.spawnArgs.GetString( "npc_type", actor.GetEntityDefName( ) ), "yoda" ) ||
		   jkx::ForceClass( actor, "desann" ) || jkx::ForceClass( actor, "kyle" ) || jkx::ForceClass( actor, "luke" ) ||
		   jkx::ForceClass( actor, "tavion" );
}

static bool BossCharacterJK3( const idActor &actor ) {
	const char *type = actor.spawnArgs.GetString( "npc_type", actor.GetEntityDefName( ) );
	return DeflectGrab( actor ) || !idStr::Icmp( type, "alora_dual" ) || !idStr::Icmp( type, "tavion_scepter" ) ||
		   actor.spawnArgs.GetBool( "boss_character" );
}

static void PainDefenseJK3( jkxJedi &self, idActor &attacker, const char *damageDef, int damage ) {
	const idDict *definition   = damageDef && *damageDef ? gameLocal.FindEntityDefDict( damageDef, false ) : NULL;
	const bool	  hostileForce = definition && definition->GetBool( "force_hostile" );
	if ( !hostileForce && damage <= 5 + JediRandomInt( 16 ) ) {
		return;
	}
	const jkx::campaignPower_t power  = hostileForce ? jkx::campaignPower_t::Absorb : jkx::campaignPower_t::Protect;
	const int				   skill  = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const bool				   player = attacker.IsType( idPlayer::Type );
	if ( !self.spawnArgs.GetInt( jkx::campaignPowers[ int( power ) ].level ) || jkx::ActiveRank( self, power ) ||
		 ( player && !JediRandomInt( skill + 2 ) ) || JediRandomInt( self.Rank( ) + 1 ) <= jk2::RANK_ENSIGN ||
		 JediRandomInt( hostileForce ? 6 : 2 ) ) {
		return;
	}
	if ( !hostileForce && player && ( BossCharacterJK3( self ) || jkx::ForceClass( self, "shadowtrooper" ) ) &&
		 JediRandomInt( 7 - skill ) ) {
		return;
	}
	jkx::ForcePowerStartJK3( self, power );
}

// The SDK supplies the damage definition to Damage but only its amount to Pain.
void jkxJedi::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &direction, const char *damageDef,
					  float scale, int location ) {
	const jk2::painSource_t previous = painSource;
	painSource						 = ClassifyPainSource( damageDef );
	idAI::Damage( inflictor, attacker, direction, damageDef, scale, location );
	painSource = previous;
}

// G_FriendlyFireReaction only counts deliberate direct hits outside combat.
bool jkxJedi::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) {
	if ( CultistDestroyer( ) || spawnArgs.GetBool( "waitingForTwins" ) || spawnArgs.FindKey( "grabTarget" ) ||
		 ( saberMoves.Paired( ) &&
		   !idStr::Icmpn( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), "BOTH_KYLE_PA_", 13 ) ) ) {
		return false;
	}
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player && attacker == player && ReceivesAlliedHit( attacker ) && !alliedSplash && !GetEnemy( ) &&
		 !PlayerOpponent( *player ) && spawnArgs.GetInt( "mind_trick_until" ) <= gameLocal.time &&
		 spawnArgs.GetInt( "ffireDebounce" ) < gameLocal.time ) {
		const int count = spawnArgs.GetInt( "ffireCount" ) + 1;
		spawnArgs.SetInt( "ffireCount", count );
		spawnArgs.SetInt( "ffireDebounce", gameLocal.time + 500 );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_FRIENDLY_HIT t=%d actor=%s count=%d\n", gameLocal.time, GetName( ), count );
		}
	}
	// Academy considers Absorb or Protect after the push voice and ceiling
	// release, even if a protected animation prevented a visible flinch.
	const idStr source	= painDamageName ? painDamageName : "";
	const bool	reacted = ReactToPainSource( painSource, inflictor, attacker, damage, direction, location );
	if ( health > 0 && jkx::AcademyForce( *this ) && attacker && attacker != this &&
		 attacker->IsType( idActor::Type ) && !AreAllies( *this, *static_cast<idActor *>( attacker ) ) ) {
		PainDefenseJK3( *this, *static_cast<idActor *>( attacker ), source.c_str( ), damage );
	}
	return reacted;
}

void jkxJedi::PlayPainSound( int damage ) {
	if ( !friendlyPainSound ) {
		idActor::PlayPainSound( damage );
		return;
	}
	const int delay = 2000 + JediRandomInt( 2001 );
	if ( gameLocal.time < spawnArgs.GetInt( "voice_next" ) || IsSpeaking( ) ) {
		return;
	}
	int length = 0;
	if ( *spawnArgs.GetString( friendlyPainSound ) ) {
		StartSound( friendlyPainSound, SND_CHANNEL_VOICE, SSF_IS_VO, false, &length );
	}
	spawnArgs.SetInt( "voice_next", gameLocal.time + delay );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_FRIENDLY_VOICE t=%d actor=%s cue=%s sound=%d hold=%d\n", gameLocal.time, GetName( ),
						  friendlyPainSound, length, delay );
	}
}

bool jkxJedi::ReactToPainSource( jk2::painSource_t source, idEntity *inflictor, idEntity *attacker, int damage,
								 const idVec3 &direction, int location ) {
	const bool saber  = attacker != NULL && jkx::HasEquippedSaber( *attacker );
	const bool desann = jkx::ForceClass( *this, "desann" );
	if ( saber ) {
		// NPC_Jedi_Pain tests the attacker's weapon, even for a Force hit.
		// Academy gives Yoda the same short recovery as Desann.
		const bool yoda	 = AcademyBehavior( ) && !idStr::Icmp( spawnArgs.GetString( "npc_type" ), "yoda" );
		const int  delay = jk2::JediPainDefenseDelay( desann || yoda, Rank( ), g_skill.GetInteger( ) );
		spawnArgs.SetInt( "parryTime", gameLocal.time - 1 );
		spawnArgs.SetInt( "saberDefenseDebounce", gameLocal.time + delay );
		if ( JediRandomInt( 4 ) == 0 ) {
			AdjustSaberAnimLevel( 1 + JediRandomInt( 3 ) );
		}
		if ( JediRandomInt( 2 ) == 0 ) {
			Aggression( -1 );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_PAIN t=%d actor=%s damage=%d rank=%d skill=%d defenseDelay=%d\n", gameLocal.time,
							  GetName( ), damage, Rank( ), g_skill.GetInteger( ), delay );
		}
	} else {
		Aggression( 1 );
	}
	spawnArgs.SetInt( "enemyCheckDebounceTime", 0 );
	if ( CombatPhase( ) == FORCE_CAST && spawnArgs.GetInt( "npc_force_channel", "-1" ) == FORCE_GRIP ) {
		EndForceChannel( true );
	}
	const char	   *previousSound	= friendlyPainSound;
	idPlayer	   *player			= gameLocal.GetLocalPlayer( );
	const idEntity *theirEnemy		= NULL;
	if ( player && attacker == player ) {
		theirEnemy = PlayerOpponent( *player );
	} else if ( attacker && attacker->IsType( idAI::Type ) ) {
		theirEnemy = static_cast<idAI *>( attacker )->GetEnemy( );
	}
	const bool teammate =
		attacker && attacker != this && ReceivesAlliedHit( attacker ) && GetEnemy( ) != attacker && theirEnemy != this;
	const bool accidental = attacker != player || GetEnemy( ) || theirEnemy;
	const bool charmed	  = spawnArgs.GetInt( "mind_trick_until" ) > gameLocal.time;
	const bool angry	  = spawnArgs.GetInt( "ffireCount" ) >= 3 + ( 2 - g_skill.GetInteger( ) ) * 2;
	const bool warn	  = teammate && damage != -1 && ( accidental || ( !charmed && !angry ) ) && JediRandomInt( 2 ) != 0;
	friendlyPainSound = warn ? "snd_ffwarn" : NULL;
	if ( teammate && !accidental && player && health > 0 && !charmed && angry ) {
		const char		 *callback = spawnArgs.GetString( "ffire_function" );
		const function_t *function = *callback ? FindTargetScript( callback, *this ) : NULL;
		if ( function ) {
			RunTargetScript( function, this, callback, *this );
			friendlyPainSound = previousSound;
			return false;
		}
		ScriptedStop( );
		player->fl.notarget = false;
		spawnArgs.Delete( "icarus_frozen" );
		ignorePlayer		= false;
		onlyTargets.Clear( );
		combat.fl.ignoreEnemies = false;
		move.fl.noRun			= false;
		SetCombatPointCrouch( false );
		spawnArgs.SetBool( "no_enemy_chase", false );
		spawnArgs.SetBool( "no_ranged_fire", false );
		spawnArgs.SetBool( "no_combat_talk", false );
		spawnArgs.SetBool( "no_mind_trick", true );
		if ( SetEnemy( player, true ) ) {
			spawnArgs.SetBool( "locked_enemy", true );
			spawnArgs.SetInt( "voice_next", 0 );
			friendlyPainSound = "snd_ffturn";
			gameLocal.world->spawnArgs.SetBool( "stop_icarus", true );
			player->StartGuiltDeathTimer( );
			ForceTacticalUpdate( );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JEDI_FRIENDLY_TURN t=%d actor=%s count=%d skill=%d\n", gameLocal.time, GetName( ),
								  spawnArgs.GetInt( "ffireCount" ), g_skill.GetInteger( ) );
			}
		}
	}
	const bool bypass = source == jk2::painSource_t::MELEE || source == jk2::painSource_t::ELECTROCUTION;
	bool	   flinch = false;
	if ( attacker && attacker != this && health > 0 && damage != -1 && !spawnArgs.GetBool( "ignore_pain" ) &&
		 ( bypass || gameLocal.time >= GetPainDebounceTime( ) ) ) {
		const bool	ally = team == TEAM_MARINE && attacker == gameLocal.GetLocalPlayer( );
		const float chance =
			jk2::NPCPainChance( source, saber, ally, desann, !GetEnemy( ), Rank( ), g_skill.GetInteger( ), health,
								spawnArgs.GetInt( "max_health" ), damage );
		const float draw = JediRandomInt( 32768 ) / 32768.0f;
		flinch			 = draw < chance;
		if ( DebugActions( ) ) {
			gameLocal.Printf(
				"JEDI_PAIN_CHANCE t=%d actor=%s source=%d hp=%d damage=%d chance=%.5f draw=%.5f passed=%d\n",
				gameLocal.time, GetName( ), int( source ), health, damage, chance, draw, int( flinch ) );
		}
	}
	const bool choked		 = flinch && gameLocal.time < spawnArgs.GetInt( "force_grip_until" );
	const bool protectedPose = flinch && !choked && HasProtectedPainPose( );
	if ( bypass && flinch && !protectedPose ) {
		SetPainDebounceTime( 0 );
	}
	const bool result =
		ReactToHit( inflictor, attacker, damage, direction, location, flinch && !choked && !protectedPose );
	friendlyPainSound = previousSound;
	if ( choked ) {
		// NPC_ChoosePainAnimation leaves pain_anim unset while gripped. PM_AnimLength returns zero.
		SetPainDebounceTime( gameLocal.time );
		const int event	 = 1 + JediRandomInt( 3 );
		int		  length = 0;
		if ( gameLocal.time >= spawnArgs.GetInt( "voice_next" ) && !IsSpeaking( ) ) {
			length = PlayNumberedVoice( "snd_choke", event );
			spawnArgs.SetInt( "voice_next", gameLocal.time + 5000 );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_CHOKE_PAIN t=%d actor=%s event=%d sound=%d until=%d\n", gameLocal.time, GetName( ),
							  event, length, spawnArgs.GetInt( "voice_next" ) );
		}
	}
	if ( protectedPose && DebugActions( ) ) {
		gameLocal.Printf( "JEDI_PAIN_HOLD t=%d actor=%s clip=%s damage=%d\n", gameLocal.time, GetName( ),
						  animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), damage );
	}
	if ( damage == 0 && health > 0 ) {
		// Pushed events lie outside both of the script-suppressed speech ranges.
		const int event = 1 + JediRandomInt( 3 );
		if ( gameLocal.time >= spawnArgs.GetInt( "voice_next" ) && !IsSpeaking( ) ) {
			const int length = PlayNumberedVoice( "snd_pushed", event );
			spawnArgs.SetInt( "voice_next", gameLocal.time + 2000 );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JEDI_PUSHED t=%d actor=%s event=%d sound=%d until=%d\n", gameLocal.time, GetName( ),
								  event, length, gameLocal.time + 2000 );
			}
		} else if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_PUSHED_HOLD t=%d actor=%s event=%d until=%d speaking=%d\n", gameLocal.time,
							  GetName( ), event, spawnArgs.GetInt( "voice_next" ), int( IsSpeaking( ) ) );
		}
	}
	if ( aifl.pain ) {
		// NPC_ChoosePainAnimation restricts saber wielders to these two poses.
		const char *clip = JediRandomInt( 2 ) == 0 ? "BOTH_PAIN2" : "BOTH_PAIN3";
		if ( animator.HasAnim( clip ) ) {
			painAnim = clip;
		}
		const int anim = GetAnim( ANIMCHANNEL_TORSO, painAnim );
		if ( anim ) {
			// NPC_ChoosePainAnimation uses PM_AnimLength, including the last frame's interval.
			const idMD5Anim *clip	   = animator.GetAnim( anim )->MD5Anim( 0 );
			const int		 frameMsec = ( 1000 + clip->FrameRate( ) - 1 ) / clip->FrameRate( );
			SetPainDebounceTime( gameLocal.time + clip->NumFrames( ) * frameMsec );
			if ( !cinematic && !aifl.scripted && gameLocal.time >= spawnArgs.GetInt( "force_grip_until" ) ) {
				PlaySaberPain( anim );
			}
			CheckCloak( );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JEDI_PAIN_POSE t=%d actor=%s selected=%s until=%d\n", gameLocal.time, GetName( ),
								  painAnim.c_str( ), GetPainDebounceTime( ) );
			}
		}
	}
	if ( spawnArgs.FindKey( "ambushMoveType" ) && health > 0 ) {
		const bool legs =
			idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ), "BOTH_CEILING_CLING" ) == 0;
		const bool torso =
			idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), "BOTH_CEILING_CLING" ) == 0;
		ReleaseCeilingHold( );
		if ( torso && legs ) {
			StartPhase( RECOVER, "BOTH_CEILING_DROP" );
		} else if ( torso || legs ) {
			const int channel = torso ? ANIMCHANNEL_TORSO : ANIMCHANNEL_LEGS;
			animator.PlayAnim( channel, GetAnim( channel, "BOTH_CEILING_DROP" ), gameLocal.time, 0 );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_AMBUSH_PAIN actor=%s damage=%d legs=%d torso=%d\n", GetName( ), damage, int( legs ),
							  int( torso ) );
		}
	}
	return result;
}

bool jkxJedi::ReadLitThrow( const idActor &actor, idVec3 &position, idVec3 &direction, bool includeReturning ) {
	if ( actor.IsType( idPlayer::Type ) ) {
		const rvWeapon *weapon = static_cast<const idPlayer &>( actor ).weapon;
		return weapon && weapon->IsType( jkxWeaponSaber::Type ) &&
			   static_cast<const jkxWeaponSaber *>( weapon )->ReadThrow( position, direction, includeReturning );
	}
	if ( !actor.IsType( jkxJedi::Type ) || !static_cast<const jkxJedi &>( actor ).SaberInFlight( ) ||
		 actor.spawnArgs.GetBool( "saberReturningUnlit" ) ||
		 ( !includeReturning && actor.spawnArgs.GetBool( "npc_saber_return" ) ) ) {
		return false;
	}
	position  = actor.spawnArgs.GetVector( "npc_saber_position" );
	direction = actor.spawnArgs.GetVector( "saberFlightDirection" );
	return true;
}

// Jedi_Patrol examines clients in slot order. A nearby enemy can be
// acquired through an obstruction if both actors share the PVS.
bool jkxJedi::CheckForEnemy( bool useFov, bool force ) {
	// NPC_RunBehavior hands patrol acquisition to NPC_BSSD_Default, before the
	// saber-wielder branch. Do not preempt its stealth and alert checks here.
	if ( AcademyBehavior( ) && jkx::ForceClass( *this, "saber_droid" ) ) {
		return GetEnemy( ) != NULL;
	}
	if ( gameLocal.time < spawnArgs.GetInt( "firstThinkTime" ) ) {
		return GetEnemy( ) != NULL;
	}
	if ( spawnArgs.FindKey( "gloatEnemy" ) && !GetEnemy( ) ) {
		return false;
	}
	idEntity *current = GetEnemy( );
	if ( current && current->health > 0 && !current->fl.notarget && IsAllowedTarget( current ) ) {
		// NPC_BSJedi_Default checks for a replacement after the combat decision.
		return true;
	}
	if ( gameLocal.time < spawnArgs.GetInt( "nextDuelThink" ) ) {
		return false;
	}
	if ( current ) {
		ClearEnemy( current->health <= 0 );
	}
	if ( !combat.fl.aware || combat.fl.ignoreEnemies || cinematic || aifl.scripted ||
		 spawnArgs.FindKey( "ambushMoveType" ) ) {
		spawnArgs.Delete( "watchingEnemy" );
		return false;
	}
	enemy.checkTime = gameLocal.time;
	if ( leader ) {
		return FindFollowerEnemy( );
	}
	if ( AcademyBehavior( ) && jkx::ForceClass( *this, "reborn" ) &&
		 jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_SABER ) {
		// NPC_BSJedi_Default sends a bladeless Reborn through infantry
		// stealth detection rather than waiting while a Jedi watches.
		if ( spawnArgs.GetInt( "mind_trick_until" ) > gameLocal.time ) {
			return false;
		}
		if ( spawnArgs.GetBool( "look_for_enemies", "1" ) && CheckPlayerTeamStealth( ) ) {
			return true;
		}
		idEntity *alert = AlertOpponent( false );
		return alert && SetEnemy( alert );
	}

	idActor		*best	  = NULL;
	float		 distance = idMath::INFINITY;
	int			 count	  = spawnArgs.GetInt( "investigateCount" );
	bool		 acquire  = false;
	const idVec3 origin	  = physicsObj.GetOrigin( );
	idList<int>	 slots;
	for ( idActor *actor = aiManager.GetEnemyTeam( static_cast<aiTeam_t>( team ) ); actor;
		  actor			 = actor->teamNode.Next( ) ) {
		slots.Append( actor->entityNumber );
	}
	slots.Sort( );
	const pvsHandle_t pvs = gameLocal.pvs.SetupCurrentPVS( GetPVSAreas( ), GetNumPVSAreas( ) );
	for ( int i = 0; i < slots.Num( ); ++i ) {
		idActor *actor = static_cast<idActor *>( gameLocal.FindEntity( slots[ i ] ) );
		if ( actor->health <= 0 || actor->IsHidden( ) || actor->fl.notarget || !IsAllowedTarget( actor ) ) {
			continue;
		}
		const float range = ( origin - actor->GetPhysics( )->GetOrigin( ) ).LengthSqr( );
		if ( range >= distance ||
			 !gameLocal.pvs.InCurrentPVS( pvs, actor->GetPVSAreas( ), actor->GetNumPVSAreas( ) ) ) {
			continue;
		}
		best	 = actor;
		distance = range;
		acquire	 = range < Square( 220.0f ) || ( count >= 3 && spawnArgs.GetBool( "saber_active" ) );
		if ( !acquire ) {
			idVec3 position;
			idVec3 direction;
			if ( ReadLitThrow( *actor, position, direction, true ) ) {
				idVec3 incoming = origin - position;
				const float distanceToHilt = incoming.Normalize( );
				const float heading		   = incoming * direction;
				acquire					   = distanceToHilt < 200.0f && heading > 0.5f;
				if ( acquire && DebugActions( ) ) {
					gameLocal.Printf( "JEDI_PATROL_THROW t=%d actor=%s distance=%.2f heading=%.3f\n", gameLocal.time,
									  GetName( ), distanceToHilt, heading );
				}
			}
		}
		if ( acquire ) {
			break;
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	spawnArgs.SetBool( "watchingEnemy", best != NULL );
	const int until = spawnArgs.GetInt( "watchTime", "-1" );
	if ( !best ) {
		return false;
	}
	if ( !acquire && !TargetVisibleSP( *best, false ) ) {
		if ( !jk2::JediTimerActive( until, gameLocal.time ) ) {
			lookTarget = NULL;
		}
		return false;
	}
	// NPC_spawn tests for key presence, including an explicit nodelay 0.
	const bool noDelay = AcademyBehavior( ) && spawnArgs.FindKey( "nodelay" );
	const int  patrol =
		jkx::JediPatrolAggressionSP( acquire, noDelay, best->IsType( idPlayer::Type ),
									 ( origin - best->GetPhysics( )->GetOrigin( ) ).ToVec2( ).LengthSqr( ) );
	if ( patrol == 0 ) {
		return false;
	}
	if ( patrol > 0 ) {
		if ( SetEnemy( best ) ) {
			// G_SetEnemy rates the new opponent before Jedi_Patrol sets aggression.
			RateNewEnemy( best );
			spawnArgs.SetInt( "aggression", patrol );
			spawnArgs.SetInt( "enemyCheckDebounceTime", gameLocal.time + 3000 + JediRandomInt( 7001 ) );
			return true;
		}
		return false;
	}
	if ( !jk2::JediTimerActive( until, gameLocal.time ) ) {
		if ( until == -1 ) {
			spawnArgs.SetInt( "watchTime", gameLocal.time + 3000 + JediRandomInt( 2001 ) );
			return false;
		}
		if ( !count ) {
			const int event = 1 + JediRandomInt( 3 );
			if ( gameLocal.time >= spawnArgs.GetInt( "voice_next" ) && !IsSpeaking( ) ) {
				const int length = PlayNumberedVoice( "snd_battle", event );
				spawnArgs.SetInt( "voice_next", gameLocal.time + 3000 );
				if ( DebugActions( ) ) {
					gameLocal.Printf( "JEDI_DETECTED t=%d actor=%s event=%d sound=%d until=%d\n", gameLocal.time,
									  GetName( ), event, length, gameLocal.time + 3000 );
				}
			}
		}
		spawnArgs.SetInt( "investigateCount", ++count );
		spawnArgs.SetInt( "watchTime", gameLocal.time + 4000 + JediRandomInt( 6001 ) );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_INVESTIGATE t=%d actor=%s count=%d look=%s focus=%d\n", gameLocal.time, GetName( ),
							  count, lookTarget ? lookTarget->GetName( ) : "none", int( focusType == AIFOCUS_TARGET ) );
		}
	}
	if ( distance < Square( 440.0f ) || count >= 2 ) {
		FaceChaseGoal( *best );
		if ( distance < Square( 330.0f ) && !SaberInFlight( ) ) {
			spawnArgs.SetBool( "watchIgnite", true );
		}
	} else if ( distance >= Square( 550.0f ) && count != 1 ) {
		lookTarget = best;
	}
	return false;
}

// Outcast G_Damage remembers the player's opponent for allied followers.
bool jkxJedi::FindFollowerEnemy( ) {
	idActor	  *opponent	  = static_cast<idActor *>( NearestVisibleEnemy( true ) );
	bool	   fromAlert  = false;
	if ( !opponent && !spawnArgs.GetBool( "ignore_alerts" ) ) {
		const jkx::alertEvent_t *event = jkx::CheckAlertEvents( *this );
		if ( event && event->level >= jkx::alertLevel_t::SUSPICIOUS ) {
			spawnArgs.SetInt( "lastAlertID", event->id );
			idEntityPtr<idEntity> source;
			source.SetSpawnId( event->ownerSpawnId );
			opponent  = static_cast<idActor *>( HostileEnemy( source.GetEntity( ), true ) );
			fromAlert = opponent != NULL;
			if ( fromAlert && DebugActions( ) ) {
				gameLocal.Printf( "JEDI_FOLLOW_ALERT actor=%s id=%d sense=%s radius=%.1f position=%s\n", GetName( ),
								  event->id, event->type == jkx::alertType_t::SOUND ? "sound" : "sight", event->radius,
								  event->position.ToString( 1 ) );
			}
		}
	}
	const bool fromLeader = opponent == NULL;
	if ( fromLeader ) {
		opponent = static_cast<idActor *>( LeaderOpponent( true ) );
	}
	if ( !opponent || !SetEnemy( opponent ) ) {
		return false;
	}
	RateNewEnemy( opponent );
	const int now = gameLocal.time;
	spawnArgs.SetInt( "enemyCheckDebounceTime", now + 3000 + JediRandomInt( 7001 ) );
	if ( fromLeader || fromAlert ) {
		spawnArgs.SetInt( "seenDuelEnemy", gameLocal.GetSpawnId( opponent ) );
		spawnArgs.SetInt( "enemyLastSeenTime", now );
	}
	if ( fromAlert ) {
		spawnArgs.SetInt( "attackDelay", now + 500 + JediRandomInt( 501 ) );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_FOLLOW_ENEMY t=%d actor=%s opponent=%s source=%s until=%d\n", now, GetName( ),
						  opponent->GetName( ), fromLeader ? "leader" : ( fromAlert ? "alert" : "sight" ),
						  spawnArgs.GetInt( "enemyCheckDebounceTime" ) );
	}
	return true;
}

bool jkxJedi::SaberThrowButton( ) const {
	return saberThrowStart == gameLocal.time ||
		   ( SaberInFlight( ) && !spawnArgs.GetBool( "npc_saber_return" ) &&
			 jk2::JediHoldThrow( spawnArgs.GetInt( "force_saber_throw_level" ), spawnArgs.GetBool( "no_ranged_fire" ),
								 gameLocal.time < spawnArgs.GetInt( "force_speed_until" ),
								 jkx::SaberInBrokenParry( saberMoves.Current( ) ) ) );
}

void jkxJedi::ReconsiderEnemy( idEntity &opponent, jk2::jediAttack_t request ) {
	const int  now	 = gameLocal.time;
	const bool usingPower = CombatPhase( ) == FORCE_CAST || now < spawnArgs.GetInt( "force_speed_until" ) ||
							( AcademyBehavior( ) &&
							  ( jkx::UsingCampaignPower( *this ) || spawnArgs.GetInt( "force_heal_remaining" ) > 0 ) );
	const bool busy = request != jk2::jediAttack_t::HOLD || SaberThrowButton( ) || RequestsHiltPickup( ) ||
					  jk2::JediWalkButton( spawnArgs.GetInt( "duel_forwardmove" ), now, spawnArgs.GetInt( "walking" ),
										   spawnArgs.GetInt( "taunting" ) );
	if ( combat.fl.ignoreEnemies || aifl.scripted ||
		 !jkx::JediRecheckSP( now, spawnArgs.GetInt( "enemyCheckDebounceTime" ), opponent.health <= 0, busy,
							  usingPower ) ) {
		return;
	}
	idEntity *nearest = NearestVisibleEnemy( false );
	if ( nearest && nearest != &opponent && SetEnemy( nearest ) ) {
		spawnArgs.SetInt( "lastEnemy", gameLocal.GetSpawnId( &opponent ) );
	}
	const int deadline = now + 1000 + JediRandomInt( 2001 );
	spawnArgs.SetInt( "enemyCheckDebounceTime", deadline );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_RECHECK t=%d actor=%s previous=%s selected=%s until=%d\n", now, GetName( ),
						  opponent.GetName( ), GetEnemy( ) ? GetEnemy( )->GetName( ) : "none", deadline );
	}
}

// Outcast player_die assigns the killer to the corpse's enemy before Jedi_Attack reads it.
void jkxJedi::RecordOpponentDeath( idEntity *killer, idActor &victim ) {
	if ( gameLocal.isMultiplayer || !killer || !killer->IsType( jkxNPC::Type ) ) {
		return;
	}
	jkxNPC	  &jedi	   = *static_cast<jkxNPC *>( killer );
	const bool academy = jedi.GetGameTitle( ) == jkx::GAME_JK3;
	// NPC_RunBehavior sends grounded Fett through Jedi_Attack, but
	// rocket troopers with a target always run NPC_BSRT_Default.
	const bool fett = academy && jkx::ForceClass( jedi, "bobafett" );
	if ( ( !fett && !jedi.IsType( jkxJedi::Type ) ) || jedi.GetEnemy( ) != &victim || jedi.health <= 0 ||
		 !jkx::JediVictorySide( jedi.team == TEAM_MARINE, academy && jkx::ForceClass( jedi, "kyle" ),
								jedi.spawnArgs.GetInt( "spawnflags" ), victim.IsType( idPlayer::Type ) ) ) {
		return;
	}
	jedi.spawnArgs.SetInt( "gloatEnemy", gameLocal.GetSpawnId( &victim ) );
	jedi.spawnArgs.SetInt( "gloatTime", 0 );
}

int jkxJedi::BehaviorInterval( ) const {
	return g_skill.GetInteger( ) >= 2 && Rank( ) > jk2::RANK_LT_JG ? 50 : 100;
}

void jkxJedi::VictorySpeech( ) {
	VictoryLineSP( );
}

void jkxNPC::VictoryLineSP( ) {
	const int event = 1 + JediRandomInt( 3 );
	const int until = gameLocal.time + 3000;
	if ( !spawnArgs.GetBool( "no_combat_talk" ) && !IsSpeaking( ) &&
		 gameLocal.time >= spawnArgs.GetInt( "voice_next" ) &&
		 gameLocal.time >= spawnArgs.GetInt( "blockedSpeechDebounceTime" ) &&
		 gameLocal.time >= spawnArgs.GetInt( "voiceTaskUntil" ) ) {
		const int length = PlayNumberedVoice( "snd_victory", event );
		spawnArgs.SetInt( "voice_next", until );
		spawnArgs.SetInt( "blockedSpeechDebounceTime", until );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_VICTORY t=%d actor=%s event=%d sound=%d until=%d\n", gameLocal.time, GetName( ),
							  event, length, until );
		}
	} else if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_VICTORY_SUPPRESSED t=%d actor=%s event=%d voiceNext=%d speaking=%d silent=%d\n",
						  gameLocal.time, GetName( ), event, spawnArgs.GetInt( "voice_next" ), int( IsSpeaking( ) ),
						  int( spawnArgs.GetBool( "no_combat_talk" ) ) );
	}
	if ( gameLocal.world ) {
		gameLocal.world->spawnArgs.SetInt( va( "jediSpeechDebounceTime%d", team ), until );
	}
}

static void JediHealJK3( jkxJedi &self, bool weaponBusy );

bool jkxNPC::DelayedVictoryJK3( ) {
	idEntityPtr<idActor> corpse;
	corpse.SetSpawnId( spawnArgs.GetInt( "gloatEnemy" ) );
	idActor *victim = corpse.GetEntity( );
	if ( !victim || victim->health > 0 || GetEnemy( ) || aifl.scripted ) {
		spawnArgs.Delete( "gloatEnemy" );
		return false;
	}
	const idVec3 delta	  = victim->GetPhysics( )->GetOrigin( ) - GetEyePosition( );
	const bool	 walk	  = !spawnArgs.GetBool( "no_enemy_chase" ) && delta.ToVec2( ).LengthSqr( ) > Square( 64.0f );
	int			 walkTime = spawnArgs.GetInt( "walkDebounceTime" );
	int			 deadline = spawnArgs.GetInt( "gloatTime" );
	const jkx::gloatStep_t step = jkx::JediApproachVictoryJK3( gameLocal.time, walkTime, deadline, walk );
	spawnArgs.SetInt( "walkDebounceTime", walkTime );
	spawnArgs.SetInt( "gloatTime", deadline );
	if ( step == jkx::gloatStep_t::Walk ) {
		MoveToEntity( victim, 64.0f );
		move.fl.idealRunning = false;
	} else if ( move.moveCommand == MOVE_TO_ENTITY && move.goalEntity.GetEntity( ) == victim ) {
		StopMove( MOVE_STATUS_DONE );
	}
	TurnToward( victim->GetPhysics( )->GetOrigin( ) );
	if ( step == jkx::gloatStep_t::Speak ) {
		VictoryLineSP( );
	}
	if ( step == jkx::gloatStep_t::Speak || step == jkx::gloatStep_t::Done ) {
		spawnArgs.Delete( "gloatEnemy" );
	}
	return step != jkx::gloatStep_t::Done;
}

bool jkxJedi::UpdateGloat( bool decide ) {
	int identity;
	if ( !spawnArgs.GetInt( "gloatEnemy", "-1", identity ) ) {
		return false;
	}
	if ( AcademyBehavior( ) && !spawnArgs.GetBool( "saber_equipped", "1" ) && jkx::ForceClass( *this, "reborn" ) ) {
		return !decide || DelayedVictoryJK3( );
	}
	idEntityPtr<idActor> reference;
	reference.SetSpawnId( identity );
	idActor	  *victim = reference.GetEntity( );
	const int  now	  = gameLocal.time;
	const bool armed  = spawnArgs.GetBool( "saber_active" ) || SaberInFlight( );
	if ( !victim || victim->health > 0 || GetEnemy( ) || aifl.scripted ||
		 ( !armed && !jk2::JediTimerActive( spawnArgs.GetInt( "gloatTime" ), now ) ) ) {
		if ( !aifl.scripted && move.moveCommand == MOVE_TO_ENTITY && move.goalEntity.GetEntity( ) == victim ) {
			StopMove( MOVE_STATUS_DONE );
		}
		spawnArgs.Delete( "gloatEnemy" );
		return false;
	}
	if ( !decide ) {
		return true;
	}
	if ( jk2::JediTimerActive( spawnArgs.GetInt( "parryTime" ), now ) ) {
		spawnArgs.SetInt( "parryTime", -1 );
		spawnArgs.SetInt( "saberDefenseDebounce", now + 500 );
	}
	if ( armed ) {
		if ( jkx::JediRefreshRoam( spawnArgs, now, JediRandomInt ) ) {
			Aggression( -3 );
		}
		spawnArgs.SetInt( "gloatTime", now + 10000 );
	}
	const idVec3 offset = victim->GetPhysics( )->GetOrigin( ) - GetEyePosition( );
	if ( offset.x * offset.x + offset.y * offset.y > Square( 64.0f ) && !spawnArgs.GetBool( "no_enemy_chase" ) ) {
		MoveToEntity( victim, 64.0f );
		move.fl.idealRunning = false;
	} else {
		if ( move.moveCommand == MOVE_TO_ENTITY && move.goalEntity.GetEntity( ) == victim ) {
			StopMove( MOVE_STATUS_DONE );
		}
		if ( AcademyBehavior( ) && health < spawnArgs.GetInt( "max_health", "100" ) ) {
			if ( spawnArgs.GetBool( "sithSword" ) && hilt.GetEntity( ) ) {
				RechargeSwordJK3( );
			} else if ( spawnArgs.GetInt( "force_heal_level" ) && !spawnArgs.GetInt( "force_heal_remaining" ) ) {
				JediHealJK3( *this, WeaponBusy( ) );
			}
		}
	}
	FaceChaseGoal( *victim );
	spawnArgs.SetInt( "enemyCheckDebounceTime", 0 );
	ReconsiderEnemy( *victim, jk2::jediAttack_t::HOLD );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_GLOAT t=%d actor=%s victim=%s aggression=%d until=%d goal=%s\n", now, GetName( ),
						  victim->GetName( ), spawnArgs.GetInt( "aggression" ), spawnArgs.GetInt( "gloatTime" ),
						  move.goalEntity.GetEntity( ) ? move.goalEntity->GetName( ) : "none" );
	}
	return GetEnemy( ) == NULL;
}

void jkxJedi::SaberEnemyChanged( idEntity &opponent, bool first ) {
	RateNewEnemy( &opponent );
	if ( first && health > 0 && !SaberUnavailable( ) && !spawnArgs.GetBool( "scriptSaberControl" ) ) {
		IgniteBlade( &opponent, false );
	}
}

void jkxJedi::RateNewEnemy( const idEntity *target ) {
	const int identity = target != NULL ? gameLocal.GetSpawnId( target ) : 0;
	if ( spawnArgs.GetInt( "rated_enemy" ) == identity ) {
		return;
	}
	spawnArgs.SetInt( "rated_enemy", identity );
	if ( target == NULL ) {
		return;
	}
	const jkx::weapon_t weapon	= jkxWeaponFire::Equipped( *target );
	const int			current = spawnArgs.GetInt( "aggression", "3" );
	const bool			blaster = weapon == jkx::weapon_t::WP_BLASTER;
	const float			distanceSquared =
		blaster ? ( target->GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( ) ).LengthSqr( ) : 0.0f;
	Aggression( jkx::JediRateNewEnemy( health, current, weapon == jkx::weapon_t::WP_SABER, blaster, distanceSquared ) -
				current );
	// Don't taunt immediately after acquiring an enemy.
	spawnArgs.SetInt( "chatter", gameLocal.time + 4000 + JediRandomInt( 3001 ) );
}

bool jkxJedi::ApplySpecialMoveDelta( idVec3 &delta, float speedScale ) {
	const jkx::saberMoveName_t held = saberMoves.Current( );
	const bool attack				= held >= jkx::LS_A_BACKSTAB && held <= jkx::LS_A_LUNGE && saberMoves.Committed( );
	const int  advanceUntil			= spawnArgs.GetInt( "chaseForwardUntil" );
	const bool chase = advanceUntil > 0 && gameLocal.time <= advanceUntil && GetEnemy( ) && GetEnemy( )->health > 0;
	const bool painHold = gameLocal.time <= spawnArgs.GetInt( "painMoveUntil", "-1" ) && !leader && GetEnemy( );
	const int				   rollSide = SpeederRollSide( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), spawnArgs );
	const bool				   forwardRoll = ForwardRollJK3( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), spawnArgs );
	if ( ( !attack && !chase && !painHold && !rollSide && !forwardRoll ) || aifl.scripted || health <= 0 ||
		 !physicsObj.OnGround( ) || GetPhysics( ) != &physicsObj ) {
		return false;
	}
	const int	  remaining = saberMoves.EndTime( ) - gameLocal.time;
	const bool	  advancing = attack ? jk2::JediAllowsLocomotion( held, remaining ) : !painHold;
	const idVec3 &gravity	= physicsObj.GetGravityNormal( );
	idVec3		  velocity	= physicsObj.GetLinearVelocity( );
	velocity -= gravity * ( velocity * gravity );
	const float speed = velocity.Length( );
	const float dt	  = MS2SEC( gameLocal.msec );
	float		desired = 0.0f;
	idVec3		forward = vec3_zero;
	if ( rollSide || forwardRoll ) {
		// G_CheckRollSafety checks get-up rolls only. PM_CmdForRoll supplies
		// full sidemove, then PM_WalkMove caps the crouched speed at half.
		desired = 400.0f * 0.5f;
		const idMat3 yaw = idAngles( 0.0f, viewAxis[ 0 ].ToYaw( ), 0.0f ).ToMat3( );
		forward			 = forwardRoll ? yaw[ 0 ] : yaw[ 1 ] * rollSide;
	} else if ( advancing ) {
		// The converted run cycle's root speed comes from the retail NPC definition.
		const idAnim *run = animator.GetAnim( GetAnim( ANIMCHANNEL_LEGS, "run" ) );
		if ( !run || run->Length( ) <= 0 ) {
			return false;
		}
		desired = run->TotalMovementDelta( ).Length( ) * 1000.0f * speedScale / run->Length( );
		forward = viewAxis[ 0 ] - gravity * ( viewAxis[ 0 ] * gravity );
		forward.Normalize( );
	}
	idVec3 wish = gravity * ( delta * gravity ) + forward * ( desired * dt );
	if ( ApplySaberShoveDelta( wish, 1.0f ) ) {
		delta = wish;
		return true;
	}
	// PM_Friction and PM_Accelerate on an ordinary dry, walkable combat floor.
	if ( speed < 1.0f ) {
		velocity.Zero( );
	} else {
		velocity *= Max( 0.0f, speed - Max( speed, 100.0f ) * 6.0f * dt ) / speed;
	}
	if ( advancing || rollSide || forwardRoll ) {
		velocity += forward * idMath::ClampFloat( 0.0f, 12.0f * dt * desired, desired - velocity * forward );
	}
	if ( DebugActions( ) && painHold && !attack ) {
		gameLocal.Printf( "JEDI_PAIN_COAST t=%d actor=%s cmd=%d origin=%s input=%s speed=%.3f coast=%.3f dt=%.4f\n",
						  gameLocal.time, GetName( ), int( move.moveCommand ), physicsObj.GetOrigin( ).ToString( 3 ),
						  delta.ToString( 3 ), speed, velocity.Length( ), dt );
	}
	delta = gravity * ( delta * gravity ) + velocity * dt;
	if ( DebugActions( ) && chase && !painHold ) {
		gameLocal.Printf( "DUEL_CHASE_STEP t=%d actor=%s until=%d origin=%s speed=%.2f\n", gameLocal.time, GetName( ),
						  advanceUntil, physicsObj.GetOrigin( ).ToString( 2 ), velocity.Length( ) );
	} else if ( DebugActions( ) && attack ) {
		gameLocal.Printf( "DUEL_SPECIAL_STEP t=%d actor=%s move=%d remaining=%d forward=%d speed=%.2f origin=%s\n",
						  gameLocal.time, GetName( ), int( held ), remaining, advancing ? 127 : 0, velocity.Length( ),
						  physicsObj.GetOrigin( ).ToString( 2 ) );
	}
	return true;
}

bool jkxJedi::RearAttackWatchPoint( idVec3 &point ) {
	idEntity *opponent = GetEnemy( );
	if ( !opponent || opponent->health <= 0 || aifl.dead || aifl.scripted || cinematic || SaberInFlight( ) ) {
		return false;
	}
	// Jedi_FaceEnemy tests the actual leg animation even between decision ticks.
	const char *clip = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	if ( idStr::Icmp( clip, "BOTH_A2_STABBACK1" ) && idStr::Icmp( clip, "BOTH_CROUCHATTACKBACK1" ) &&
		 idStr::Icmp( clip, "BOTH_ATTACK_BACK" ) && ( !AcademyBehavior( ) || idStr::Icmp( clip, "BOTH_A7_KICK_B" ) ) ) {
		return false;
	}
	const idVec3 target = opponent->IsType( idActor::Type ) ? jk2::ActorHeadSpot( *static_cast<idActor *>( opponent ) )
															: opponent->GetPhysics( )->GetAbsBounds( ).GetCenter( );
	point				= GetEyePosition( ) + ( jk2::ActorHeadSpot( *this ) - target );
	return true;
}

static bool MultiKickJK3( const char *clip ) {
	return !idStr::Icmp( clip, "BOTH_A7_KICK_RL" ) || !idStr::Icmp( clip, "BOTH_A7_KICK_BF" ) ||
		   !idStr::Icmp( clip, "BOTH_A7_KICK_S" );
}

// Jedi_FaceEnemy leaves angles unassigned on the lateral and sweeping
// kicks. Keep the alignment selected at launch instead of turning forward.
static bool HoldKickHeadingJK3( const char *clip ) {
	return !idStr::Icmp( clip, "BOTH_A7_KICK_R" ) || !idStr::Icmp( clip, "BOTH_A7_KICK_L" ) || MultiKickJK3( clip );
}

void jkxJedi::FaceDuelOpponent( const idEntity &target ) {
	if ( HoldingStrongGrip( ) ||
		 ( AcademyBehavior( ) && HoldKickHeadingJK3( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) ) ) ) {
		TurnToward( move.current_yaw );
		return;
	}
	idVec3 point;
	if ( RearAttackWatchPoint( point ) ) {
		TurnToward( GetPhysics( )->GetOrigin( ) + ( point - GetEyePosition( ) ) );
	} else {
		TurnToward( target.GetPhysics( )->GetOrigin( ) );
	}
}

bool jkxJedi::CanMove( ) const {
	// ClientThink_real clears NPC movement commands during rear strikes and the lunge recovery.
	return gameLocal.time >= spawnArgs.GetInt( "dodgeMoveUntil" ) &&
		   gameLocal.time >= spawnArgs.GetInt( "damageMoveUntil" ) && idAI::CanMove( ) &&
		   ( aifl.scripted || health <= 0 || !saberMoves.Committed( ) ||
			 jk2::JediAllowsLocomotion( saberMoves.Current( ), saberMoves.EndTime( ) - gameLocal.time ) );
}

bool jkxJedi::UpdateSpinFlip( float &yaw ) {
	if ( aifl.scripted || health <= 0 || cinematic || !spawnArgs.FindKey( "flipStartYaw" ) ) {
		return false;
	}
	const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *clip = legs->AnimFullName( );
	if ( idStr::Icmp( clip, "BOTH_JUMPFLIPSTABDOWN" ) && idStr::Icmp( clip, "BOTH_JUMPFLIPSLASHDOWN1" ) ) {
		return false;
	}
	const int	remaining = Max( 0, legs->GetEndTime( ) - gameLocal.time );
	const float launchYaw = spawnArgs.GetFloat( "flipStartYaw" );
	const int	due		  = spawnArgs.GetInt( "flipPushTime" );
	if ( remaining > 300 && gameLocal.time >= due ) {
		// NPC_Think supplies movement commands every FRAMETIME/2 in Outcast.
		spawnArgs.SetInt( "flipPushTime", gameLocal.time + 50 - ( gameLocal.time - due ) % 50 );
		const idVec3 forward  = idAngles( 0, launchYaw, 0 ).ToForward( );
		const idVec3 velocity = physicsObj.GetLinearVelocity( );
		const float	 along	  = velocity * forward;
		if ( along < 100.0f ) {
			physicsObj.SetLinearVelocity( velocity + forward * 10.0f );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "DUEL_FLIP_PUSH t=%d actor=%s due=%d remaining=%d before=%.2f after=%.2f\n",
								  gameLocal.time, GetName( ), due, remaining, along,
								  physicsObj.GetLinearVelocity( ) * forward );
			}
		}
	}
	return jk2::JediFlipYaw( launchYaw, legs->Length( ) - remaining, yaw );
}

bool jkxJedi::HoldingStrongGrip( ) const {
	return CombatPhase( ) == FORCE_CAST && spawnArgs.GetInt( "npc_force_channel", "-1" ) == FORCE_GRIP &&
		   spawnArgs.GetInt( "force_grip_level" ) > 1;
}

bool jkxJedi::CanTurn( ) const {
	return !applyingFlipYaw && ( aifl.scripted || !HoldingStrongGrip( ) ) && idAI::CanTurn( );
}

bool jkxJedi::MoveToEnemy( ) {
	if ( GetEnemy( ) != NULL && !aifl.scripted && !spawnArgs.GetBool( "no_enemy_chase" ) &&
		 gameLocal.time < spawnArgs.GetInt( "duel_step_until" ) && move.moveCommand == MOVE_TO_POSITION &&
		 !move.fl.done && spawnArgs.GetInt( "duel_step_enemy" ) == gameLocal.GetSpawnId( GetEnemy( ) ) ) {
		return true;
	}
	if ( !aifl.scripted && GetEnemy( ) != NULL &&
		 spawnArgs.GetInt( "duel_hold_enemy" ) == gameLocal.GetSpawnId( GetEnemy( ) ) &&
		 gameLocal.time < spawnArgs.GetInt( "duel_hold_until" ) ) {
		FaceDuelOpponent( *GetEnemy( ) );
		return true;
	}
	return idAI::MoveToEnemy( );
}

bool jkxJedi::UpdateRunStatus( ) {
	if ( !aifl.scripted && move.fl.moving && GetEnemy( ) && CultistDestroyer( ) ) {
		move.fl.idealRunning = true;
		return !move.fl.running;
	}
	if ( !aifl.scripted && move.moveCommand == MOVE_TO_ENTITY && move.goalEntity.GetEntity( ) &&
		 gameLocal.GetSpawnId( move.goalEntity.GetEntity( ) ) == spawnArgs.GetInt( "gloatEnemy", "-1" ) ) {
		move.fl.idealRunning = false;
		return move.fl.running;
	}
	const int  now	= gameLocal.time;
	const bool step = move.moveCommand == MOVE_TO_POSITION && now < spawnArgs.GetInt( "duel_step_until" ) &&
					  GetEnemy( ) && spawnArgs.GetInt( "duel_step_enemy" ) == gameLocal.GetSpawnId( GetEnemy( ) );
	const int  tauntingUntil = spawnArgs.GetInt( "taunting" );
	const bool taunt		 = jk2::JediTimerActive( tauntingUntil, now );
	if ( ( !step && !taunt ) || aifl.scripted || !move.fl.moving || move.fl.crouching || !CanMove( ) || move.fl.noRun ||
		 move.fl.noWalk || IsTethered( ) ) {
		return idAI::UpdateRunStatus( );
	}
	// Jedi_ApplyTimers adds BUTTON_WALKING to a pure timed strafe, or during a taunt.
	const int forward	 = spawnArgs.GetInt( "duel_forwardmove" );
	const int walking	 = spawnArgs.GetInt( "walking" );
	move.fl.idealRunning = !jk2::JediWalkButton( forward, now, walking, tauntingUntil );
	if ( DebugActions( ) && move.fl.running != move.fl.idealRunning ) {
		gameLocal.Printf( "DUEL_GAIT t=%d actor=%s forward=%d walking=%d taunt=%d run=%d\n", now, GetName( ), forward,
						  walking, int( taunt ), int( move.fl.idealRunning ) );
	}
	return move.fl.running != move.fl.idealRunning;
}

jk2::jediRank_t jkxJedi::Rank( ) const {
	static const char *const names[] = { "civilian", "crewman", "ensign",	 "ltjg",
										 "lt",		 "ltcomm",	"commander", "captain" };
	const char *rank = spawnArgs.GetString( "npc_rank" );
	for ( int i = jk2::RANK_CREWMAN; i <= jk2::RANK_CAPTAIN; ++i ) {
		if ( idStr::Icmp( rank, names[ i ] ) == 0 ) {
			return static_cast<jk2::jediRank_t>( i );
		}
	}
	return jk2::RANK_CIVILIAN;
}

// NPC_MoveDirClear with reset=false, used when Jedi_Strafe chooses a side.
// A Q4 movement goal denotes the actor origin with its full hull on the floor.
bool jkxJedi::StrafeDestination( int forward, int right, idVec3 &destination, bool *drop ) {
	const idPhysics *physics = GetPhysics( );
	const idVec3	 origin	 = physics->GetOrigin( );
	const idMat3	 axes	 = idAngles( 0, viewAxis[ 0 ].ToYaw( ), 0 ).ToMat3( );
	const idVec3	 probe	 = origin + axes[ 0 ] * ( forward * 0.5f ) - axes[ 1 ] * ( right * 0.5f );
	float			 travel;
	const char		*result;
	const bool clear = ProbeGroundMove( probe, move.goalEntity.GetEntity( ), GetEnemy( ), destination, travel, result,
										drop != nullptr, CONTENTS_AAS_SOLID );
	if ( drop ) {
		*drop = !clear && !idStr::Cmp( result, "drop" );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_STRAFE t=%d actor=%s forward=%d right=%d travel=%.3f result=%s\n", gameLocal.time,
						  GetName( ), forward, right, travel, result );
	}
	return clear;
}

// Only committed commands reset an order. A failed side probe in Jedi_Strafe
// must leave the opposite side available without changing the existing goal.
bool jkxJedi::MoveDuelStep( idEntity &target, int forward, int right, idVec3 &destination ) {
	bool	   drop;
	const bool clear = StrafeDestination( forward, right, destination, &drop );
	if ( clear && MoveTo( destination, 8.0f ) ) {
		return true;
	}
	const bool owned = move.moveCommand == MOVE_TO_POSITION &&
					   spawnArgs.GetInt( "duel_step_enemy" ) == gameLocal.GetSpawnId( &target ) &&
					   ( spawnArgs.GetBool( "duel_step_retreat" ) ||
						 ( spawnArgs.FindKey( "strafeGoalUntil" ) &&
						   spawnArgs.GetInt( "strafeGoalUntil" ) == spawnArgs.GetInt( "duel_step_until" ) ) );
	if ( owned ) {
		StopMove( MOVE_STATUS_DONE );
		spawnArgs.Delete( "strafeGoalUntil" );
	}
	if ( clear ) {
		return false;
	}
	spawnArgs.SetInt( "strafeLeft", 0 );
	spawnArgs.SetInt( "strafeRight", 0 );
	spawnArgs.SetInt( "duel_rightmove", 0 );
	spawnArgs.SetInt( "duel_forwardmove", 0 );
	// Reverse away from an unsupported edge. Unlike a raw command, the Q4
	// destination must itself be reachable, even between two opposing drops.
	if ( drop && StrafeDestination( -forward, -right, destination ) && MoveTo( destination, 8.0f ) ) {
		const int until = spawnArgs.GetInt( "nextDuelThink" );
		spawnArgs.SetInt( "duel_forwardmove", -forward );
		spawnArgs.SetInt( "duel_rightmove", -right );
		spawnArgs.SetInt( "duel_step_until", until );
		spawnArgs.SetInt( "duel_step_enemy", gameLocal.GetSpawnId( &target ) );
		spawnArgs.SetBool( "duel_step_retreat", forward > 0 );
		spawnArgs.Delete( "strafeGoalUntil" );
	} else if ( owned && !AcademyBehavior( ) ) {
		// Only Outcast retries macro navigation here.
		MoveToEnemy( );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_STRAFE_REJECT t=%d actor=%s owned=%d left=%d right=%d command=%d\n", gameLocal.time,
						  GetName( ), int( owned ), spawnArgs.GetInt( "strafeLeft" ), spawnArgs.GetInt( "strafeRight" ),
						  int( move.moveCommand ) );
	}
	return false;
}

// Jedi_Strafe chooses a timer from the movement probe. Navigation consumes that
// choice after combat distance, facing and evasion have contributed their commands.
int jkxJedi::RequestStrafe( idEntity &target, int forward, bool walking ) {
	const int  now		= gameLocal.time;
	const bool pressing = spawnArgs.GetInt( "lock_won_enemy" ) == gameLocal.GetSpawnId( &target ) &&
						  target.IsType( idActor::Type ) &&
						  static_cast<idActor &>( target ).GetPainDebounceTime( ) > now;
	if ( ( AcademyBehavior( ) && CultistDestroyer( ) ) || pressing ||
		 jk2::JediTimerActive( spawnArgs.GetInt( "strafeLeft" ), now ) ||
		 jk2::JediTimerActive( spawnArgs.GetInt( "strafeRight" ), now ) ) {
		return 0;
	}
	const int duration = walking ? 1000 + JediRandomInt( 2001 ) : 300 + JediRandomInt( 701 );
	int		  right	   = JediRandomInt( 2 ) ? -127 : 127;
	idVec3	  destination;
	if ( !StrafeDestination( forward, right, destination ) ) {
		right = -right;
		if ( !StrafeDestination( forward, right, destination ) ) {
			return 0;
		}
	}
	spawnArgs.SetInt( right < 0 ? "strafeLeft" : "strafeRight", now + duration );
	spawnArgs.SetInt( "noStrafe", now + duration + JediRandomInt( walking ? 4001 : 1001 ) );
	if ( walking ) {
		spawnArgs.SetInt( "walking", now + duration );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_STRAFE_TIMER t=%d actor=%s right=%d duration=%d walking=%d next=%d\n", now, GetName( ),
						  right, duration, int( walking ), spawnArgs.GetInt( "noStrafe" ) );
	}
	return right;
}

void jkxJedi::ApplyStrafe( idEntity &target, int forward, int right ) {
	const int now		  = gameLocal.time;
	int		  leftUntil	  = spawnArgs.GetInt( "moveleft" );
	int		  rightUntil  = spawnArgs.GetInt( "moveright" );
	int		  centerUntil = spawnArgs.GetInt( "movecenter" );
	const bool academy	   = AcademyBehavior( );
	int		   lastLeft	   = spawnArgs.GetInt( "lastmoveleft" );
	int		   lastRight   = spawnArgs.GetInt( "lastmoveright" );
	right				   = jk2::JediLateralCommand( JediRandomInt, now, right, leftUntil, rightUntil, centerUntil,
													  academy ? &lastLeft : nullptr, academy ? &lastRight : nullptr );
	if ( academy ) {
		spawnArgs.SetInt( "lastmoveleft", lastLeft );
		spawnArgs.SetInt( "lastmoveright", lastRight );
	}
	spawnArgs.SetInt( "moveleft", leftUntil );
	spawnArgs.SetInt( "moveright", rightUntil );
	spawnArgs.SetInt( "movecenter", centerUntil );
	const int until = right < 0 ? Max( leftUntil, spawnArgs.GetInt( "strafeLeft" ) )
								: Max( rightUntil, spawnArgs.GetInt( "strafeRight" ) );
	idVec3	  destination;
	if ( !right ) {
		if ( move.moveCommand == MOVE_TO_POSITION && spawnArgs.FindKey( "strafeGoalUntil" ) &&
			 spawnArgs.GetInt( "strafeGoalUntil" ) == spawnArgs.GetInt( "duel_step_until" ) &&
			 spawnArgs.GetInt( "duel_step_enemy" ) == gameLocal.GetSpawnId( &target ) ) {
			StopMove( MOVE_STATUS_DONE );
			spawnArgs.Delete( "strafeGoalUntil" );
		}
		return;
	}
	if ( !MoveDuelStep( target, forward, right, destination ) ) {
		return;
	}
	spawnArgs.SetInt( "strafeGoalUntil", until );
	spawnArgs.SetInt( "duel_forwardmove", forward );
	spawnArgs.SetInt( "duel_rightmove", right );
	spawnArgs.SetInt( "duel_step_until", until );
	spawnArgs.SetInt( "duel_step_enemy", gameLocal.GetSpawnId( &target ) );
	spawnArgs.SetBool( "duel_step_retreat", false );
	if ( SaberInFlight( ) && DebugActions( ) ) {
		gameLocal.Printf( "DUEL_FLIGHT_STRAFE t=%d actor=%s right=%d origin=%s goal=%s\n", now, GetName( ), right,
						  physicsObj.GetOrigin( ).ToString( 2 ), destination.ToString( 2 ) );
	}
}

static bool OpponentSpinningJK3( idEntity &opponent ) {
	if ( !opponent.IsType( idActor::Type ) ) {
		return false;
	}
	const char *clip = opponent.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	return !idStr::Icmp( clip, "BOTH_SPINATTACK6" ) || !idStr::Icmp( clip, "BOTH_SPINATTACK7" );
}

bool jkxJedi::TryFootwork( idEntity &target, bool chosePower, int forceDirection ) {
	const int now = gameLocal.time;
	const bool thrown = SaberInFlight( );
	if ( !thrown && jk2::JediTimerActive( spawnArgs.GetInt( "taunting" ), now ) ) {
		return false;
	}
	if ( !GetPhysics( )->HasGroundContacts( ) ) {
		return false;
	}
	const float distance = EnemyDistance( target );
	// Jedi_CombatDistance requests a direction; Jedi_DebounceDirectionChanges
	// can keep the previous direction or pause before a reversal.
	const int aggression = spawnArgs.GetInt( "aggression", "3" );
	const bool enemyLocked = jkxSaberMoveController::IsPaired( &target );
	const bool	canAdvance	= !jk2::JediTimerActive( spawnArgs.GetInt( "parryTime" ), now ) || Rank( ) > jk2::RANK_LT;
	int			direction;
	const bool	backingOff = AcademyBehavior( ) && jk2::JediTimerActive( spawnArgs.GetInt( "specialEvasion" ), now ) &&
							 jk2::JediTimerActive( spawnArgs.GetInt( "moveback" ), now );
	if ( backingOff ) {
		direction = -1;
	} else if ( forceDirection ) {
		direction = forceDirection;
	} else if ( thrown ) {
		const float desired = spawnArgs.GetFloat( "saberEntityDist" );
		direction			= jk2::JediThrowDirection( static_cast<int>( distance ), desired );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_THROW_DISTANCE t=%d actor=%s reach=%d desired=%.2f direction=%d returning=%d\n",
							  now, GetName( ), static_cast<int>( distance ), desired, direction,
							  int( spawnArgs.GetBool( "npc_saber_return" ) ) );
		}
	} else if ( !enemyLocked && target.IsType( jkxPortableSentry::Type ) &&
				spawnArgs.GetInt( "lock_won_enemy" ) != gameLocal.GetSpawnId( &target ) ) {
		const int reach	 = static_cast<int>( distance );
		direction		 = reach > 368 ? 1 : 0;
		const int level	 = idMath::ClampInt( 1, 3, spawnArgs.GetInt( "force_push_level" ) );
		idVec3	  toward = target.GetPhysics( )->GetOrigin( ) - GetEyePosition( );
		toward.Normalize( );
		if ( reach < 368 + 64 * ( level - 1 ) && toward * viewAxis[ 0 ] > 0.6f ) {
			static_cast<jkxPortableSentry &>( target ).KnockDown( );
			if ( spawnArgs.GetInt( "force_push_level" ) > 0 && now >= spawnArgs.GetInt( "pushDebounce" ) &&
				 StartPhase( RECOVER, forceMoves[ FORCE_PUSH ].clip, false, true ) ) {
				HoldForceThrow( false, physicsObj.GetLinearVelocity( ).LengthSqr( ) > 0.0f || move.fl.crouching );
				spawnArgs.SetInt( "pushDebounce", now + 200 );
				jkx::PlayForceCue( *this, forceMoves[ FORCE_PUSH ].cue );
			}
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JEDI_SENTRY_PUSH t=%d actor=%s target=%s reach=%d level=%d\n", now, GetName( ),
								  target.GetName( ), reach, level );
			}
		}
	} else {
		direction = jk2::JediDirection( distance, aggression, enemyLocked, spawnArgs.GetBool( "no_ranged_fire" ),
										target.GetPhysics( )->HasGroundContacts( ), canAdvance );
	}
	const bool rush =
		!forceDirection && !thrown && !enemyLocked && !backingOff &&
		jk2::JediInPowerRange( distance, spawnArgs.GetBool( "no_ranged_fire" ) ) &&
		( target.spawnArgs.GetInt( "force_grip_until" ) > now || target.spawnArgs.GetInt( "force_grip_target" ) ||
		  ( target.spawnArgs.GetInt( "npc_force_target" ) &&
			target.spawnArgs.GetInt( "npc_force_channel" ) == FORCE_GRIP ) ) &&
		jkx::JediRushGripSP( target.GetPhysics( )->HasGroundContacts( ), canAdvance, distance,
							 spawnArgs.GetBool( "no_ranged_fire" ) );
	if ( rush ) {
		// Rush a grounded victim or the opponent holding somebody else.
		direction = 1;
	} else if ( !thrown && direction > 0 &&
				( chosePower || ( AcademyBehavior( ) && distance > 256 && OpponentSpinningJK3( target ) ) ) ) {
		// Academy also holds the advance against a distant spin attack.
		direction = 0;
	}
	const bool	lockWon		= spawnArgs.GetInt( "lock_won_enemy" ) == gameLocal.GetSpawnId( &target );
	if ( !thrown && !lockWon && !enemyLocked && distance > 384.0f ) {
		PursuitSpeech( target, static_cast<int>( distance ), false );
	}
	if ( !backingOff && !thrown && lockWon ) {
		// Jedi_CombatDistance expires the strafe orders even on the tick the advantage ends.
		spawnArgs.SetInt( "strafeLeft", now - 1 );
		spawnArgs.SetInt( "strafeRight", now - 1 );
		const int reach = static_cast<int>( distance );
		direction		= reach > 0 ? 1 : 0;
		if ( reach > 128 || !target.IsType( idActor::Type ) ||
			 static_cast<idActor &>( target ).GetPainDebounceTime( ) + 2000 < now ) {
			spawnArgs.Delete( "lock_won_enemy" );
		}
	}
	if ( direction < 0 && jk2::JediTimerActive( spawnArgs.GetInt( "noRetreat" ), now ) ) {
		direction = 0;
		spawnArgs.SetInt( "moveback", 0 );
	}
	const bool academy		= AcademyBehavior( );
	int		   forwardUntil = spawnArgs.GetInt( "moveforward" );
	int		   backUntil	= spawnArgs.GetInt( "moveback" );
	int		   noneUntil	= spawnArgs.GetInt( "movenone" );
	int		   lastForward	= spawnArgs.GetInt( "lastmoveforward" );
	int		   lastBack		= spawnArgs.GetInt( "lastmoveback" );
	direction =
		jkx::JediForwardCommand( JediRandomInt, now, direction * 127, forwardUntil, backUntil, noneUntil, !enemyLocked,
								 academy ? &lastForward : nullptr, academy ? &lastBack : nullptr ) /
		127;
	spawnArgs.SetInt( "moveforward", forwardUntil );
	spawnArgs.SetInt( "moveback", backUntil );
	spawnArgs.SetInt( "movenone", noneUntil );
	if ( academy ) {
		spawnArgs.SetInt( "lastmoveforward", lastForward );
		spawnArgs.SetInt( "lastmoveback", lastBack );
	}
	spawnArgs.SetInt( "duel_forwardmove", direction * 127 );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_FOOTWORK t=%d actor=%s reach=%.2f rise=%.2f los=%d aggression=%d direction=%d\n", now,
						  GetName( ), distance, target.GetPhysics( )->GetOrigin( ).z - GetPhysics( )->GetOrigin( ).z,
						  int( CanSee( &target, false ) ), aggression, direction );
	}
	spawnArgs.SetInt( "duel_hold_enemy", gameLocal.GetSpawnId( &target ) );
	spawnArgs.SetInt( "duel_hold_until", direction > 0 ? 0 : spawnArgs.GetInt( "nextDuelThink" ) );
	if ( ( thrown || rush || forceDirection > 0 ) && direction > 0 ) {
		return MoveToEnemy( );
	}
	if ( direction <= 0 && move.moveCommand == MOVE_TO_ENEMY ) {
		StopMove( MOVE_STATUS_DONE );
	}
	if ( now < spawnArgs.GetInt( "duel_step_until" ) && move.moveCommand == MOVE_TO_POSITION && !move.fl.done ) {
		if ( direction < 0 || !spawnArgs.GetBool( "duel_step_retreat" ) ) {
			return true;
		}
		StopMove( MOVE_STATUS_DONE );
	}
	if ( direction >= 0 || jk2::JediTimerActive( spawnArgs.GetInt( "strafeLeft" ), now ) ||
		 jk2::JediTimerActive( spawnArgs.GetInt( "strafeRight" ), now ) ) {
		return false;
	}
	// Probe the next command with the raised movement hull. A single floor ray
	// at the end of a long retreat misses gaps and intervening clip brushes.
	idVec3 destination;
	if ( !MoveDuelStep( target, -127, 0, destination ) ) {
		return false;
	}
	spawnArgs.Delete( "strafeGoalUntil" );
	spawnArgs.SetInt( "duel_step_until", spawnArgs.GetInt( "nextDuelThink" ) );
	spawnArgs.SetInt( "duel_rightmove", 0 );
	spawnArgs.SetInt( "duel_step_enemy", gameLocal.GetSpawnId( &target ) );
	spawnArgs.SetBool( "duel_step_retreat", true );
	return true;
}

// Outcast client origins sit -DEFAULT_MINS_2 units above the hull bottom.

jkx::saberMoveName_t jkxJedi::AttackForEnemyPos( bool positional ) {
	const idEntity *target = GetEnemy( );
	if ( !target ) {
		return jkx::LS_NONE;
	}
	const bool academy = AcademyBehavior( );
	const bool tavion  = academy ? jkx::ForceClass( *this, "tavion" ) || jkx::ForceClass( *this, "alora" )
								 : idStr::Icmp( GetEntityDefName( ), "tavion" ) == 0;
	const bool desann =
		academy ? jkx::ForceClass( *this, "desann" ) : idStr::Icmp( GetEntityDefName( ), "desann" ) == 0;
	const idVec3 origin		 = jkx::OutcastActorOrigin( *this );
	idVec3		 targetPoint = target->GetPhysics( )->GetOrigin( );
	if ( target->IsType( idActor::Type ) ) {
		const idActor &actor = *static_cast<const idActor *>( target );
		targetPoint			 = positional ? actor.GetEyePosition( ) : jkx::OutcastActorOrigin( actor );
	}
	idVec3		delta			= targetPoint - origin;
	const float distanceSquared = delta.LengthSqr( );
	if ( positional ) {
		delta.Normalize( );
	}
	const idMat3  axes	 = idAngles( 0, viewAxis[ 0 ].ToYaw( ), 0 ).ToMat3( );
	const idVec3 &ahead	 = axes[ 0 ];
	const float	  facing = delta * ahead;
	const bool	  allowRear = !academy || GetPhysics( )->HasGroundContacts( );
	if ( allowRear && ( positional ? facing > 0.0f : facing >= 0.0f ) ) {
		const int range = jk2::JediRearTraceRange( JediRandomInt, saberAnimLevel, Rank( ), tavion, desann,
												   distanceSquared, positional, target->health <= 0 );
		if ( range ) {
			trace_t trace;
			gameLocal.TracePoint( this, trace, origin, origin - ahead * range, CONTENTS_SOLID | CONTENTS_BODY, this );
			const idEntity *hit = gameLocal.GetTraceEntity( trace );
			if ( DebugActions( ) ) {
				gameLocal.Printf(
					"DUEL_REAR_TRACE t=%d actor=%s origin=%s direction=%s range=%d fraction=%.3f hit=%s grounded=%d\n",
					gameLocal.time, GetName( ), origin.ToString( 2 ), ( -ahead ).ToString( 2 ), range, trace.fraction,
					hit ? hit->GetName( ) : "none", int( hit && hit->GetPhysics( )->HasGroundContacts( ) ) );
			}
			if ( trace.fraction < 1.0f && hit && hit->IsType( idActor::Type ) && hit->health > 0 &&
				 ( ( team == TEAM_MARINE && static_cast<const idActor *>( hit )->team == TEAM_STROGG ) ||
				   ( team == TEAM_STROGG && static_cast<const idActor *>( hit )->team == TEAM_MARINE ) ) &&
				 hit->GetPhysics( )->HasGroundContacts( ) ) {
				const jkx::saberMoveName_t rear =
					jk2::JediPickBackStab( JediRandomInt, saberAnimLevel, tavion, desann,
										   saberMoves.Current( ) == jkx::LS_READY, move.fl.crouching );
				if ( DebugActions( ) ) {
					gameLocal.Printf( "DUEL_REAR_TARGET t=%d actor=%s enemy=%s behind=%s range=%d request=%d\n",
									  gameLocal.time, GetName( ), target->GetName( ), hit->GetName( ), range,
									  int( rear ) );
				}
				return rear;
			}
		}
	}
	const jkx::saberMoveName_t rear =
		allowRear
			? jk2::JediRearAttack( JediRandomInt, saberAnimLevel, Rank( ), tavion, facing, distanceSquared,
								   move.fl.crouching, positional, target->GetPhysics( )->HasGroundContacts( ), academy )
			: jkx::LS_NONE;
	if ( rear != jkx::LS_NONE ) {
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_REAR_CUT t=%d actor=%s request=%d positional=%d facing=%.3f\n", gameLocal.time,
							  GetName( ), int( rear ), positional, facing );
		}
		return rear;
	}
	if ( positional && facing > 0.0f ) {
		const jkx::saberMoveName_t flip = ChooseFlipAttack( );
		if ( flip != jkx::LS_NONE ) {
			return flip;
		}
		const bool	lunge = jk2::JediPositionalLunge( JediRandomInt, saberAnimLevel, Rank( ), desann );
		const float side  = -( delta * axes[ 1 ] );
		return jkx::FrontalSaberCut( side, delta.z, lunge ? jkx::LS_A_LUNGE : jkx::LS_A_T2B );
	}
	return jkx::LS_NONE;
}

jkx::saberMoveName_t jkxJedi::SaberAttackFromQuad( jkx::saberQuadrant_t from ) {
	if ( ( Rank( ) != jk2::RANK_CIVILIAN && Rank( ) != jk2::RANK_ENSIGN ) ||
		 ( AcademyBehavior( ) ? jkx::ForceClass( *this, "tavion" ) || jkx::ForceClass( *this, "alora" )
							  : idStr::Icmp( GetEntityDefName( ), "tavion" ) == 0 ) ) {
		const jkx::saberMoveName_t opportunity = AttackForEnemyPos( true );
		if ( saberMoves.Phase( opportunity ) == jkxSaberMoveController::PHASE_SPECIAL ) {
			return opportunity;
		}
	}
	return jk2::JediAttackFromQuad( JediRandomInt, from, Rank( ) );
}

jkx::saberMoveName_t jkxJedi::SaberAttackForMovement( ) {
	const bool				   step	   = GetEnemy( ) && move.moveCommand == MOVE_TO_POSITION && !move.fl.done &&
										 gameLocal.time < spawnArgs.GetInt( "duel_step_until" ) &&
										 spawnArgs.GetInt( "duel_step_enemy" ) == gameLocal.GetSpawnId( GetEnemy( ) );
	const int				   right   = step ? spawnArgs.GetInt( "duel_rightmove" ) : 0;
	const int				   forward = step ? spawnArgs.GetInt( "duel_forwardmove" )
											  : ( move.moveCommand == MOVE_TO_ENEMY && !move.fl.done ? 127 : 0 );
	const jkx::saberQuadrant_t from	   = jkx::saberMoveData[ saberMoves.Current( ) ].endQuad;
	const bool				   academy = AcademyBehavior( );
	const bool				   down	   = academy && GetEnemy( ) && GetEnemy( )->IsType( idActor::Type ) &&
										 jkx::DownForCutSP( *static_cast<idActor *>( GetEnemy( ) ), true );
	const int choices = jkx::QuadrantChoicesSP( academy, saberAnimLevel, spawnArgs.GetInt( "saber_offense" ) );
	if ( jk2::JediUsesAttackQuadrant( JediRandomInt, saberAnimLevel, Rank( ), choices, down ) ) {
		return SaberAttackFromQuad( from );
	}
	if ( forward < 0 && !right ) {
		const jkx::saberMoveName_t opportunity = AttackForEnemyPos( false );
		if ( opportunity != jkx::LS_NONE ) {
			return opportunity;
		}
	}
	if ( forward || right ) {
		if ( forward > 0 && !right ) {
			const jkx::saberMoveName_t flip = ChooseFlipAttack( );
			if ( flip != jkx::LS_NONE ) {
				return flip;
			}
		}
		const jkx::saberMoveName_t cut =
			saberMoves.AttackMoveForQuad( jkx::SaberStrikeDirection( forward, right, from ) );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_MOVEMENT_CUT t=%d actor=%s forward=%d right=%d request=%d\n", gameLocal.time,
							  GetName( ), forward, right, int( cut ) );
		}
		return cut;
	}
	if ( CombatPhase( ) == ATTACK_BOUNCE ) {
		return JediRandomInt( 4 ) ? SaberAttackFromQuad( from )
								  : jkx::saberMoveData[ saberMoves.Current( ) ].chainAttack;
	}
	return CombatPhase( ) == READY || tactic == WALL_EVASION ? AttackForEnemyPos( true ) : jkx::LS_NONE;
}

#include "../jk3sp/ai/JediAttack.inl"

bool jkxJedi::CanCounter( jkx::saberMoveName_t move ) const {
	if ( move < jkx::LS_K1_T_ || move > jkx::LS_PARRY_LL ) {
		return false;
	}
	const bool fast	  = AcademyBehavior( ) ? FastParryJK3( ) : jkx::ForceClass( *this, "tavion" );
	const bool fencer = jkx::ForceClass( *this, "reborn" ) ||
						( !spawnArgs.FindKey( "npc_class" ) && !idStr::Icmpn( GetEntityDefName( ), "reborn", 6 ) );
	return fast || ( Rank( ) == jk2::RANK_LT_JG && fencer ) ||
		   ( Rank( ) == jk2::RANK_COMMANDER && jkx::ForceClass( *this, "jedi" ) );
}

jk2::jediAttack_t jkxJedi::AttackDecide( idEntity &target ) {
	if ( AcademyBehavior( ) && jk2::JediTimerActive( spawnArgs.GetInt( "allyJediDelay" ), gameLocal.time ) ) {
		return jk2::jediAttack_t::HOLD;
	}
	if ( target.health <= 0 || target.fl.notarget || target.IsHidden( ) || aifl.scripted ||
		 gameLocal.time < spawnArgs.GetInt( "saber_stagger_until" ) ) {
		return jk2::jediAttack_t::HOLD;
	}
	const bool locked = jkxSaberMoveController::IsPaired( &target );
	bool	   press  = false;
	if ( !locked && spawnArgs.GetInt( "lock_won_enemy" ) == gameLocal.GetSpawnId( &target ) ) {
		const char *type		 = spawnArgs.GetString( "npc_class", GetEntityDefName( ) );
		const bool	rebornFencer = Rank( ) == jk2::RANK_LT_JG && idStr::Icmpn( type, "reborn", 6 ) == 0;
		const int	chance =
			AcademyBehavior( )
				? jkx::JediLockPressChanceJK3(
					  Rank( ), BossCharacterJK3( *this ),
					  jkx::ForceClass( *this, "tavion" ) || jkx::ForceClass( *this, "alora" ),
					  IsShadowtrooper( ) || ( jkx::ForceClass( *this, "reborn" ) && Rank( ) == jk2::RANK_LT_JG ) )
				: jk2::JediLockPressChance( Rank( ),
											idStr::Icmp( type, "luke" ) == 0 || idStr::Icmp( type, "desann" ) == 0,
											idStr::Icmp( type, "tavion" ) == 0, rebornFencer );
		if ( JediRandomInt( 31 ) < chance ) {
			spawnArgs.Delete( "lock_won_enemy" );
			spawnArgs.SetInt( "noRetreat", gameLocal.time + 500 + JediRandomInt( 1501 ) );
			spawnArgs.SetInt( "parryTime", 0 );
			nextAttack = gameLocal.time;
			press	   = true;
		}
	}
	const float distance = EnemyDistance( target );
	bool		inRange	 = distance < 64.0f;
	if ( AcademyBehavior( ) ) {
		// Raven checks the bearing back from the enemy using OUR yaw. Only when
		// standing still do we consider the enemy's approach instead of our own.
		idVec3 toward = target.GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( );
		toward.Normalize( );
		const float	 yawDelta = idMath::AngleNormalize180( move.current_yaw - ( -toward ).ToYaw( ) );
		const idVec3 velocity = GetPhysics( )->GetLinearVelocity( );
		const float	 approach =
			target.IsType( idActor::Type ) ? -( toward * target.GetPhysics( )->GetLinearVelocity( ) ) : 0.0f;
		inRange = jkx::JediStrikeRangeJK3SP( distance, yawDelta, velocity != vec3_zero, toward * velocity, approach );
	}
	return jk2::JediAttackRequest( locked, press, CanCounter( saberMoves.Current( ) ), inRange,
								   jk2::JediTimerActive( spawnArgs.GetInt( "parryTime" ), gameLocal.time ),
								   spawnArgs.GetBool( "no_ranged_fire" ) );
}

jkx::saberMoveName_t jkxJedi::ChooseFlipAttack( ) {
	idEntity  *target = GetEnemy( );
	const bool recentGround =
		GetPhysics( )->HasGroundContacts( ) || gameLocal.time - spawnArgs.GetInt( "lastOnGround", "-1000" ) <= 500;
	if ( !target || !jk2::JediTryFlipAttack( JediRandomInt, saberAnimLevel, spawnArgs.GetInt( "force_jump_level", "3" ),
											 spawnArgs.GetBool( "script_unarmed" ), recentGround,
											 spawnArgs.GetBool( "duelJumping" ), Rank( ) ) ) {
		return jkx::LS_NONE;
	}
	const idVec3 forward = idAngles( 0, viewAxis[ 0 ].ToYaw( ), 0 ).ToForward( );
	if ( !CanFlipOver( *target, forward ) ) {
		return jkx::LS_NONE;
	}
	const jkx::saberMoveName_t flip = jkx::FlipOverMove( );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_FLIP_CHOICE t=%d actor=%s from=%d request=%d airborne=%d\n", gameLocal.time, GetName( ),
						  int( saberMoves.Current( ) ), int( flip ), int( !GetPhysics( )->HasGroundContacts( ) ) );
	}
	return flip;
}

bool jkxJedi::CanFlipOver( idEntity &target, const idVec3 &forward ) const {
	if ( target.health <= 0 || spawnArgs.GetBool( "no_acrobatics" ) || spawnArgs.GetBool( "script_unarmed" ) ||
		 target.GetPhysics( )->GetBounds( )[ 1 ].z <= 12.0f ) {
		return false;
	}
	idAnimator		  *model = target.GetAnimator( );
	const idAnimBlend *legs	 = model ? model->CurrentAnim( ANIMCHANNEL_LEGS ) : NULL;
	if ( legs && legs->AnimNum( ) ) {
		const char *pose = legs->AnimFullName( );
		const bool	rising =
			idStr::Icmpn( pose, "BOTH_GETUP", 10 ) == 0 || idStr::Icmpn( pose, "BOTH_FORCE_GETUP", 16 ) == 0;
		if ( idStr::Icmpn( pose, "BOTH_KNOCKDOWN", 14 ) == 0 ||
			 ( rising && gameLocal.time - legs->GetStartTime( ) < 500 ) ) {
			return false;
		}
	}
	idVec3		toward	 = target.GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( );
	const float distance = toward.Length( );
	toward.z			 = 0.0f;
	toward.Normalize( );
	return jk2::JediFlipTarget( saberAnimLevel, Rank( ), spawnArgs.GetInt( "force_jump_level", "3" ), distance,
								forward * toward );
}

bool jkxJedi::CanStrongJump( bool midCut, bool advance ) {
	const char *legs   = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	const bool	stance = idStr::Icmp( legs, "BOTH_STAND2" ) == 0 || idStr::Icmp( legs, "BOTH_SABERFAST_STANCE" ) == 0 ||
						 idStr::Icmp( legs, "BOTH_SABERSLOW_STANCE" ) == 0;
	return jk2::JediStrongJump(
		JediRandomInt, saberAnimLevel, idStr::Icmp( GetEntityDefName( ), "desann" ) == 0, midCut, advance,
		stance || gameLocal.time - spawnArgs.GetInt( "lastStationary", "-1000" ) <= 500,
		GetPhysics( )->HasGroundContacts( ) || gameLocal.time - spawnArgs.GetInt( "lastOnGround", "-1000" ) <= 500,
		spawnArgs.GetInt( "force_jump_level", "3" ),
		spawnArgs.GetBool( "script_unarmed" ) || spawnArgs.GetBool( "no_acrobatics" ), Rank( ) );
}

// A possessed actor skips the autonomous AI states. Keep this pose
// on the controlled command clock, independent of ICARUS tasks.
bool jkxJedi::PlayControlledTaunt( const char *clip ) {
	const int anim = animator.GetAnim( clip );
	if ( !anim ) {
		return false;
	}
	const int	now			 = gameLocal.time;
	const float timeScaleMod = jkx::GetTimeScaleMod( *this );
	const bool	both		 = idStr::Icmp( clip, "BOTH_ENGAGETAUNT" ) != 0;
	const int	channel		 = both ? ANIMCHANNEL_LEGS : ANIMCHANNEL_TORSO;
	animator.PlayAnim( channel, anim, now, 0 );
	if ( animator.CurrentAnim( channel )->AnimNum( ) != anim ) {
		return false;
	}
	jkx::SetBodyPlaybackRate( animator, channel, anim, timeScaleMod );
	if ( both ) {
		animator.SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, now, 0 );
		animator.CurrentAnim( ANIMCHANNEL_TORSO )->AllowFrameCommands( false );
	}
	int until = animator.CurrentAnim( channel )->GetEndTime( );
	if ( !AcademyBehavior( ) && timeScaleMod == 1.0f ) {
		until = now + jkx::NominalAnimLength( animator, anim );
	}
	spawnArgs.Set( "controlledTaunt", clip );
	spawnArgs.SetInt( "controlledTauntUntil", until );
	return true;
}

void jkxJedi::RequestControlledTaunt( jkx::taunt_t taunt ) {
	if ( gameLocal.isMultiplayer || health <= 0 || !spawnArgs.GetBool( "playerControlled" ) || gameLocal.inCinematic ||
		 !animator.ModelDef( ) ) {
		return;
	}
	if ( GetGameTitle( ) == jkx::GAME_JK2 ) {
		if ( taunt == jkx::TAUNT_TAUNT ) {
			spawnArgs.SetInt( "taunting", gameLocal.time + 100 );
		}
		return;
	}
	if ( !AcademyBehavior( ) || WeaponBusy( ) || saberMoves.Paired( ) || spawnArgs.FindKey( "controlledTaunt" ) ||
		 !jkx::ReadAnimationHold( spawnArgs ).Pending( gameLocal.time ).Done( ) ) {
		return;
	}
	const idAnimatedEntity *left = OffhandHilt( );
	const char *custom = jkx::HiltAnimation( animator, jkx::HiltGestureKey( taunt, true, false ),
											 hilt.GetEntity( ) ? jkx::SaberHiltDefinition( *hilt.GetEntity( ) ) : NULL,
											 left ? jkx::SaberHiltDefinition( *left ) : NULL );
	const jkx::tauntAnim_t pose = jkx::HiltGesture( taunt, custom, jkx::TauntAnimJK3( taunt, true, saberAnimLevel ) );
	if ( !pose.clip || !animator.GetAnim( pose.clip ) || ( pose.blades && !SetSaberActive( pose.blades > 0 ) ) ) {
		return;
	}
	if ( GetPhysics( )->HasGroundContacts( ) && PlayControlledTaunt( pose.clip ) &&
		 idStr::Icmp( pose.clip, "BOTH_ENGAGETAUNT" ) ) {
		physicsObj.SetLinearVelocity( vec3_zero );
	}
	jkx::TauntSoundJK3( *this, taunt, refSound.diversity );
}

void jkxJedi::ClearControlledTaunt( ) {
	spawnArgs.Delete( "taunting" );
	const idStr clip = spawnArgs.GetString( "controlledTaunt" );
	if ( clip.IsEmpty( ) ) {
		return;
	}
	spawnArgs.Delete( "controlledTaunt" );
	spawnArgs.Delete( "controlledTauntUntil" );
	if ( health <= 0 || !animator.ModelDef( ) ) {
		return;
	}
	// Never clear a pain, death or scripted pose that displaced us.
	const int channels[] = { ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO };
	for ( int channel : channels ) {
		if ( !clip.Icmp( animator.CurrentAnim( channel )->AnimFullName( ) ) ) {
			const int idle = animator.GetAnim( "idle" );
			if ( idle ) {
				animator.CycleAnim( channel, idle, gameLocal.time, 100 );
				jkx::AlignSplitSP( *this, animator, channel );
			} else {
				animator.Clear( channel, gameLocal.time, 0 );
			}
		}
	}
}

bool jkxJedi::UpdateControlledTaunt( const usercmd_t &cmd ) {
	const int now = gameLocal.time;
	if ( spawnArgs.FindKey( "taunting" ) ) {
		const idAnimBlend &legs = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
		if ( now >= spawnArgs.GetInt( "taunting" ) ) {
			spawnArgs.Delete( "taunting" );
		} else if ( !spawnArgs.FindKey( "controlledTaunt" ) && !InChaseRoll( legs, now ) &&
					!jk2::InKnockdown( legs, now ) && !WeaponBusy( ) && !saberMoves.Paired( ) &&
					jkx::ReadAnimationHold( spawnArgs ).Pending( now ).Done( ) ) {
			spawnArgs.Delete( "taunting" );
			PlayControlledTaunt( "BOTH_GESTURE1" );
		}
	}
	const char *clip = spawnArgs.GetString( "controlledTaunt" );
	if ( !*clip ) {
		return false;
	}
	const bool both		= idStr::Icmp( clip, "BOTH_ENGAGETAUNT" ) != 0;
	const bool meditate = !idStr::Icmp( clip, "BOTH_MEDITATE" );
	if ( idStr::Icmp( clip, animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) ) ||
		 ( both && idStr::Icmp( clip, animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) ) ) ||
		 ( !meditate && now >= spawnArgs.GetInt( "controlledTauntUntil" ) ) ||
		 jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_SABER ) {
		ClearControlledTaunt( );
		return false;
	}
	// g_active only locks angles and movement for Academy full-body
	// gestures. Outcast keeps its movement while both channels play.
	if ( !AcademyBehavior( ) || !both ) {
		return false;
	}
	if ( idStr::Icmp( clip, "BOTH_MEDITATE_END" ) &&
		 ( cmd.upmove || ( cmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM | BUTTON_FORCE | BUTTON_FORCE_GRIP |
										   BUTTON_FORCE_LIGHTNING ) ) ) ) {
		if ( !meditate || !PlayControlledTaunt( "BOTH_MEDITATE_END" ) ) {
			ClearControlledTaunt( );
			return false;
		}
	}
	physicsObj.SetDelta( vec3_zero );
	UpdateBlade( );
	UpdateVisuals( );
	return true;
}

// PM_WeaponLightsaber gives an attack command priority over the NPC's
// opportunistic stab. The other cardinal rolls only suspend saber input.
bool jkxJedi::AttackRollJK3( bool attack ) {
	if ( !AcademyBehavior( ) || health <= 0 || aifl.scripted || cinematic || gameLocal.inCinematic ||
		 !spawnArgs.GetBool( "saber_equipped", "1" ) || jkx::ForceClass( *this, "saber_droid" ) ||
		 SaberUnavailable( ) ) {
		return false;
	}
	const idAnimBlend &legs = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	if ( !InChaseRoll( legs, gameLocal.time ) ) {
		return false;
	}
	const int remaining = legs.GetEndTime( ) - gameLocal.time;
	if ( remaining > 250 || idStr::Icmp( legs.AnimFullName( ), "BOTH_ROLL_F" ) ) {
		return true;
	}
	if ( !attack ) {
		const int choices = jkx::AttackRollChoicesJK3( spawnArgs.GetBool( "playerControlled" ),
													   Rank( ) > jk2::RANK_CREWMAN, g_skill.GetInteger( ) );
		if ( !choices || JediRandomInt( choices ) || !enemy.ent ) {
			return true;
		}
		const idVec3   target	 = enemy.ent->IsType( idActor::Type )
									   ? jkx::OutcastActorOrigin( *static_cast<idActor *>( enemy.ent.GetEntity( ) ) )
									   : enemy.ent->GetPhysics( )->GetOrigin( );
		const idVec3   delta	 = target - jkx::OutcastActorOrigin( *this );
		const idAngles direction = delta.ToAngles( );
		attack					 = jkx::AttackRollTargetJK3( delta.z, delta.ToVec2( ).LengthSqr( ),
															 idMath::AngleDelta( move.current_yaw, direction.yaw ),
															 idMath::AngleDelta( lookAng.pitch, direction.pitch ) );
	}
	// G_EnoughPowerForSpecialMove still checks the reserve on new controls,
	// but G_DrainPowerForSpecialMove exempts NPCs. MayStart checks both
	// equipped hilts for OpenJK's noRollStab veto before committing the pose.
	if ( jkx::RollStabCost( jkx::gameVariant_t::JK3SP, cvarSystem->GetCVarBool( "g_saberNewControlScheme" ), true,
							remaining, attack, false, false, spawnArgs.GetInt( "forcePower", "100" ) ) >= 0 &&
		 StartPhase( FLIP_ATTACK, saberMoves.Clip( jkx::LS_ROLL_STAB, saberAnimLevel ), false, false, jkx::LS_ROLL_STAB,
					 jkxSaberMoveController::JUMP_ATTACK ) ) {
		IgniteBlade( NULL, false );
	}
	return true;
}

void jkxJedi::ControlledSaber( const usercmd_t &cmd ) {
	if ( spawnArgs.FindKey( "controlledTaunt" ) ) {
		UpdateBlade( );
		return;
	}
	const bool attack = ( cmd.buttons & BUTTON_ATTACK ) != 0;
	if ( AttackRollJK3( attack ) ) {
		UpdateBlade( );
		return;
	}
	if ( attack ) {
		IgniteBlade( NULL, false );
	}
	const bool clear = jkx::ClearSaberBlockSP( *this, saberMoves.Current( ), attack );
	if ( ( !saberMoves.Committed( ) || clear ) && !saberMoves.Paired( ) && !SaberUnavailable( ) ) {
		const jkx::saberQuadrant_t from		 = jkx::saberMoveData[ saberMoves.Current( ) ].endQuad;
		const jkx::saberQuadrant_t direction = jkx::SaberStrikeDirection( cmd.forwardmove, cmd.rightmove, from );
		const jkx::saberMoveName_t next		 = saberMoves.Successor( *this, attack, direction, saberAnimLevel );
		if ( next > jkx::LS_READY ) {
			StartMove( next, clear ? jkxSaberMoveController::PARRY_COUNTER : jkxSaberMoveController::ADVANCE );
		} else if ( saberMoves.Current( ) != jkx::LS_READY ) {
			saberMoves.Reset( );
			tactic = READY;
		}
	}
	UpdateBlade( );
}

void jkxJedi::TryAttack( jk2::jediAttack_t request ) {
	// PM_WeaponLightsaber returns after consuming saberBlocked, even if
	// Jedi_AttackDecide requested a counter on that same movement tick.
	if ( CombatPhase( ) == GUARD && saberMoves.StartTime( ) == gameLocal.time ) {
		return;
	}
	idEntity  *target  = GetEnemy( );
	const bool riposte = request == jk2::jediAttack_t::COUNTER && CanCounter( saberMoves.Current( ) );
	const bool wallAttack	 = tactic == WALL_EVASION && !WeaponBusy( );
	const bool cartwheelBusy = gameLocal.time < spawnArgs.GetInt( "cartwheelWeaponUntil" );
	if ( target == NULL || request == jk2::jediAttack_t::HOLD || aifl.scripted ||
		 ( !riposte && request != jk2::jediAttack_t::PRESS_LOCK && cartwheelBusy ) ||
		 ( !riposte && !wallAttack && ( CombatPhase( ) != READY || aifl.action ) ) ) {
		return;
	}
	if ( riposte || request == jk2::jediAttack_t::PRESS_LOCK || gameLocal.time >= nextAttack ) {
		if ( riposte || request == jk2::jediAttack_t::PRESS_LOCK ) {
			spawnArgs.Delete( "cartwheelWeaponUntil" );
		}
		if ( riposte ) {
			AdjustSaberAnimLevel( 1 );
		}

		counter			   = false;
		const idVec3 forward = idAngles( 0.0f, viewAxis[ 0 ].ToYaw( ), 0.0f ).ToForward( );
		if ( !riposte && spawnArgs.GetBool( "duelJumping" ) && move.moveCommand == MOVE_TO_ENEMY &&
			 CanStrongJump( false, true ) ) {
			idVec3		velocity;
			const char *clip = jkx::StrongJumpAttack( forward, velocity );
			const char *reason;
			if ( JumpTrajectoryClear( velocity, GetEnemy( ), reason, 0.5f ) &&
				 StartPhase( FLIP_ATTACK, clip, false, false, jkx::LS_A_JUMP_T__B_ ) ) {
				GetPhysics( )->SetLinearVelocity( velocity );
				spawnArgs.SetBool( "slowMoFall", true );
				jkx::PlayForceCue( *this, "snd_jump" );
				return;
			}
		}
		jkx::saberMoveName_t opening =
			riposte ? SaberAttackFromQuad( jkx::saberMoveData[ saberMoves.Current( ) ].endQuad ) : jkx::LS_NONE;
		if ( opening == jkx::LS_NONE ) {
			const jkx::saberMoveName_t intent = SaberAttackForMovement( );
			opening = saberMoves.Successor( *this, true, jkx::SABER_T, saberAnimLevel, intent, true );
		}
		StartMove( opening, riposte ? jkxSaberMoveController::PARRY_COUNTER : jkxSaberMoveController::ADVANCE );
	}
}

int jkxJedi::SaberStyleJK3( int requested ) const {
	const int	known	= spawnArgs.GetInt( "saberStylesKnown" );
	const int	current = spawnArgs.GetInt( "saberAnimLevel" );
	const char *type	= spawnArgs.GetString( "npc_type" );
	// The named cultists skip the ordinary low-rank override. Their
	// preferred stance survives only if the requested style is unknown.
	int preferred = 0;
	if ( team == TEAM_STROGG ) {
		if ( !idStr::Icmp( type, "cultist_saber" ) || !idStr::Icmp( type, "cultist_saber_throw" ) ) {
			preferred = 1;
		} else if ( !idStr::Icmp( type, "cultist_saber_med" ) || !idStr::Icmp( type, "cultist_saber_med_throw" ) ) {
			preferred = 2;
		} else if ( !idStr::Icmp( type, "cultist_saber_strong" ) ||
					!idStr::Icmp( type, "cultist_saber_strong_throw" ) ) {
			preferred = 3;
		} else if ( !idStr::Icmp( type, "cultist_saber_all" ) || !idStr::Icmp( type, "cultist_saber_all_throw" ) ) {
			preferred = current;
		}
	}
	const int fixed = jkx::JediRankStyle( team == TEAM_STROGG, Rank( ) );
	const int selected =
		fixed && !preferred ? fixed : jkx::JediSaberStyleJK3( preferred ? preferred : current, requested, known, 0 );
	if ( !spawnArgs.GetBool( "saber_equipped", "1" ) || !spawnArgs.GetBool( "saber_active", "1" ) ) {
		return selected;
	}
	const idDict *primary	= jkx::SaberDefinition( spawnArgs.GetString( "saber", "reborn" ) );
	const idDict *secondary = jkx::SaberDefinition( spawnArgs.GetString( "saber2" ) );
	return jkx::SelectStyleSP( NPCHiltStylesJK3( spawnArgs, primary, secondary ), selected, current );
}

int jkxJedi::FixedSaberStyle( ) const {
	if ( AcademyBehavior( ) ) {
		return idMath::ClampInt( 1, 7, spawnArgs.GetInt( "saber_style", "1" ) );
	}
	const char *npcClass = spawnArgs.GetString( "npc_class", GetEntityDefName( ) );
	if ( !idStr::Icmp( npcClass, "tavion" ) ) {
		return 5;
	}
	if ( !idStr::Icmp( npcClass, "desann" ) ) {
		return 4;
	}
	return idMath::ClampInt( 0, 5, spawnArgs.GetInt( "saber_style" ) );
}

void jkxJedi::AdjustSaberAnimLevel( int requested ) {
	const int authored = FixedSaberStyle( );
	const int offense  = spawnArgs.GetInt( "saber_offense" );
	const int level	   = AcademyBehavior( ) ? SaberStyleJK3( requested )
						 : authored > 0		? authored
											: jk2::JediSaberStyle( team == TEAM_STROGG, Rank( ), requested, offense );
	spawnArgs.SetInt( "saberAnimLevel", level );
	if ( !saberMoves.Committed( ) ) {
		saberAnimLevel = level;
	}
}

void jkxJedi::RecordSaberEvent( jk2::saberEventFlag_t event ) {
	spawnArgs.SetInt( "saberEventFlags", spawnArgs.GetInt( "saberEventFlags" ) | event );
}

void jkxJedi::ConsumeSaberEvents( ) {
	const int flags = spawnArgs.GetInt( "saberEventFlags" );
	if ( !flags ) {
		return;
	}
	int pending = 0;
	if ( flags & jk2::SEF_PARRIED ) {
		spawnArgs.SetInt( "parryTime", gameLocal.time - 1 );
		// Academy and maintained Outcast also advance on non-client targets.
		idEntity  *opponent = GetEnemy( );
		const bool advance =
			opponent && ( !opponent->IsType( idActor::Type ) || jkxSaberMoveController::InKnockaway( opponent ) );
		const jkx::jediClashResponse_t response = jkx::JediParryResponse( JediRandomInt, advance );
		if ( response.aggression ) {
			Aggression( response.aggression );
		}
		if ( response.style ) {
			AdjustSaberAnimLevel( spawnArgs.GetInt( "saberAnimLevel" ) + response.style );
		}
	}
	if ( flags & jk2::SEF_HITENEMY ) {
		// Preserve the hit without drawing for aggression or gloating while
		// weaponTime is still reserved, including the recovery after a lock.
		if ( WeaponBusy( ) ) {
			pending |= jk2::SEF_HITENEMY;
		} else {
			if ( JediRandomInt( 2 ) == 0 ) {
				Aggression( -1 );
				const int	now		= gameLocal.time;
				const idStr teamKey = va( "jediSpeechDebounceTime%d", team );
				const int	event =
					jk2::JediHitGloat( JediRandomInt, now, spawnArgs.GetInt( "voice_next" ),
									   gameLocal.world->spawnArgs.GetInt( teamKey.c_str( ) ), GetPainDebounceTime( ) );
				if ( event ) {
					const int sound = PlayNumberedVoice( "snd_gloat", event );
					spawnArgs.SetInt( "voice_next", now + 3000 );
					gameLocal.world->spawnArgs.SetInt( teamKey.c_str( ), now + 3000 );
					if ( DebugActions( ) ) {
						gameLocal.Printf( "JEDI_HIT_GLOAT t=%d actor=%s event=%d sound=%d\n", now, GetName( ), event,
										  sound );
					}
				}
			}
			if ( JediRandomInt( 3 ) == 0 ) {
				AdjustSaberAnimLevel( spawnArgs.GetInt( "saberAnimLevel" ) + 1 );
			}
		}
	}
	if ( flags & jk2::SEF_BLOCKED ) {
		// The contact resolver binds BLOCKED_PARRY_BROKEN as a move directly.
		const jkx::jediClashResponse_t response = jkx::JediBlockedResponse(
			JediRandomInt, jkx::SaberInBrokenParry( saberMoves.Current( ) ), SaberInFlight( ) );
		if ( response.aggression ) {
			Aggression( response.aggression );
		}
		if ( response.style ) {
			AdjustSaberAnimLevel( spawnArgs.GetInt( "saberAnimLevel" ) + response.style );
		}
	}
	if ( ( flags & jk2::SEF_DEFLECTED ) && JediRandomInt( 4 ) == 0 ) {
		AdjustSaberAnimLevel( spawnArgs.GetInt( "saberAnimLevel" ) - 1 );
	}
	if ( ( flags & jk2::SEF_HITOBJECT ) && JediRandomInt( 4 ) == 0 ) {
		AdjustSaberAnimLevel( spawnArgs.GetInt( "saberAnimLevel" ) - 1 );
	}
	if ( DebugActions( ) && pending != flags ) {
		gameLocal.Printf( "DUEL_EVENTS t=%d actor=%s consumed=%d pending=%d style=%d aggression=%d\n", gameLocal.time,
						  GetName( ), flags & ~pending, pending, spawnArgs.GetInt( "saberAnimLevel" ),
						  spawnArgs.GetInt( "aggression" ) );
	}
	spawnArgs.SetInt( "saberEventFlags", pending );
}

bool jkxJedi::WeaponBusy( ) const {
	// A wall run and a guiding pose own animation channels without reserving weaponTime.
	const bool phaseBusy =
		tactic != READY && tactic != WALL_EVASION && tactic != SABER_FLIGHT && gameLocal.time < phaseEnd;
	return phaseBusy || gameLocal.time < spawnArgs.GetInt( "navWeaponUntil" ) || saberMoves.Committed( ) ||
		   saberMoves.LockWeaponUntil( ) > gameLocal.time ||
		   spawnArgs.GetInt( "cartwheelWeaponUntil" ) > gameLocal.time;
}

void jkxJedi::CheckDecreaseSaberAnimLevel( bool attacking ) {
	const bool altAttack  = SaberThrowButton( ) && !spawnArgs.GetBool( "no_ranged_fire" ) && !heldSaberInWater;
	const bool weaponBusy = WeaponBusy( );
	if ( DebugActions( ) && GetEnemy( ) && gameLocal.time < saberMoves.LockWeaponUntil( ) ) {
		gameLocal.Printf( "JEDI_LOCK_RECOVERY t=%d actor=%s enemy=%s busy=%d until=%d\n", gameLocal.time, GetName( ),
						  GetEnemy( )->GetName( ), int( weaponBusy ), saberMoves.LockWeaponUntil( ) );
	}
	if ( attacking || altAttack || weaponBusy ) {
		spawnArgs.SetInt( "saberLevelDebounce", gameLocal.time + 1000 + JediRandomInt( 4001 ) );
		if ( DebugActions( ) && altAttack ) {
			gameLocal.Printf( "JEDI_STYLE_THROW t=%d actor=%s primary=%d weaponBusy=%d until=%d\n", gameLocal.time,
							  GetName( ), int( attacking ), int( weaponBusy ),
							  spawnArgs.GetInt( "saberLevelDebounce" ) );
		}
	} else if ( jkx::TimerDone( spawnArgs, "saberLevelDebounce", gameLocal.time ) && JediRandomInt( 11 ) == 0 ) {
		AdjustSaberAnimLevel( 1 + JediRandomInt( 3 ) );
		spawnArgs.SetInt( "saberLevelDebounce", gameLocal.time + 3000 + JediRandomInt( 7001 ) );
	}
}

bool jkxJedi::FastParryJK3( ) const {
	return jkx::ForceClass( *this, "alora" ) || jkx::ForceClass( *this, "tavion" ) || IsShadowtrooper( );
}

bool jkxJedi::QuickReactions( ) const {
	if ( AcademyBehavior( ) && FastParryJK3( ) ) {
		return true;
	}
	const int	defense	 = spawnArgs.GetInt( "saber_defense" );
	const char *npcClass = spawnArgs.GetString( "npc_class", GetEntityDefName( ) );
	const int skill	  = g_skill.GetInteger( );
	return idStr::Icmp( npcClass, "tavion" ) == 0 ||
		   ( Rank( ) == jk2::RANK_COMMANDER && idStr::Icmp( npcClass, "jedi" ) == 0 ) || ( defense > 1 && skill > 1 ) ||
		   ( defense > 2 && skill > 0 );
}

// Jedi_SaberBlock compares every lit blade to the defender's vertical axis.
// Keep the first on a tie, and never infer motion across a change of hilt.
static int ClosestBladeJK3( idAI &defender, const jkxSaberMoveController &moves, idVec3 &base, idVec3 &tip ) {
	const idBounds &bounds = defender.GetPhysics( )->GetAbsBounds( );
	idVec3			bottom = defender.GetPhysics( )->GetOrigin( );
	bottom.z			   = bounds[ 0 ].z;
	idVec3 top			   = bottom;
	top.z				   = bounds[ 1 ].z;
	idVec3 nearest;
	idVec3 axis;
	jkx::SaberClosestPoints( base, tip, bottom, top, nearest, axis );
	float best	= ( tip - base ).LengthSqr( ) > 0 ? ( nearest - axis ).LengthSqr( ) : idMath::INFINITY;
	int	  blade = 0;
	for ( int i = 1; i < 16; ++i ) {
		idVec3 start;
		idVec3 end;
		if ( !moves.ReadBladeSample( i, gameLocal.framenum, start, end ) ) {
			continue;
		}
		jkx::SaberClosestPoints( start, end, bottom, top, nearest, axis );
		const float distance = ( nearest - axis ).LengthSqr( );
		if ( distance < best ) {
			best  = distance;
			blade = i;
			base  = start;
			tip	  = end;
		}
	}
	return blade;
}

void jkxJedi::StartBackOffJK3( idEntity &opponent, int duration, bool spin ) {
	const int	now		 = gameLocal.time;
	const char *timers[] = { "roamTime", "strafeLeft", "strafeRight", "walking",	"moveforward",
							 "movenone", "moveright",  "moveleft",	  "movecenter", "duel_step_until" };
	for ( const char *timer : timers ) {
		spawnArgs.SetInt( timer, now - 1 );
	}
	spawnArgs.SetInt( "moveback", now + duration );
	spawnArgs.SetInt( "duel_forwardmove", -127 );
	if ( spin ) {
		spawnArgs.SetInt( "noRetreat", now - 1 );
		spawnArgs.SetInt( "specialEvasion", now + 1000 );
		spawnArgs.SetInt( "duel_rightmove", 0 );
		TryFootwork( opponent, false );
	}
}

bool jkxJedi::EvadeSpecialJK3( ) {
	idEntity *enemy = GetEnemy( );
	const int now	= gameLocal.time;
	if ( !AcademyBehavior( ) || !enemy || !enemy->IsType( idPlayer::Type ) || enemy->health <= 0 ||
		 !jkx::TimerDone( spawnArgs, "specialEvasion", now ) ) {
		return false;
	}
	idPlayer   &player = *static_cast<idPlayer *>( enemy );
	const char *clip   = player.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	const bool	spin   = !idStr::Icmp( clip, "BOTH_SPINATTACK6" ) || !idStr::Icmp( clip, "BOTH_SPINATTACK7" );
	const bool	stab   = !idStr::Icmp( clip, "BOTH_ROLL_STAB" );
	if ( !spin && !stab && ( idStr::Icmp( clip, "BOTH_ROLL_F" ) || !( player.usercmd.buttons & BUTTON_ATTACK ) ) ) {
		return false;
	}
	const bool expert =
		spawnArgs.GetBool( "boss_character" ) || IsShadowtrooper( ) || jkx::ForceClass( *this, "alora" );
	const int low = spin ? 0 : -3;
	if ( !expert && low + JediRandomInt( Rank( ) - low + 1 ) <= jk2::RANK_LT_JG ) {
		return false;
	}
	idVec3 eye;
	idMat3 axes;
	player.GetViewPos( eye, axes );
	const idVec3 delta = jkx::OutcastActorOrigin( *this ) - jkx::OutcastActorOrigin( player );
	const float	 reach = player.weapon && player.weapon->IsType( jkxWeaponSaber::Type )
							 ? static_cast<jkxWeaponSaber *>( player.weapon )->CurrentBladeLength( )
							 : 0.0f;
	const float	 range =
		( GetPhysics( )->GetBounds( )[ 1 ].x + player.GetPhysics( )->GetBounds( )[ 1 ].x ) * 1.5f + reach + 24.0f;
	if ( jkx::ForceFacingSP( delta, axes.ToAngles( ) ) <= ( spin ? 0.0f : 0.25f ) ||
		 delta.LengthSqr( ) >= Square( range ) ) {
		return false;
	}
	if ( spin ) {
		StartBackOffJK3( player, 1000, true );
		return true;
	}

	// An imminent stab leaves no time for a lateral roll. If that side
	// is blocked, Raven tries the jump even when a roll was preferred.
	if ( jkx::JediEvadeRollJK3( spawnArgs.GetBool( "no_acrobatics" ), stab, delta.LengthSqr( ) ) ) {
		const int side = delta * -axes[ 1 ] > 0.0f ? -127 : 127;
		spawnArgs.SetInt( "duel_forwardmove", 0 );
		const int duck = 500 + JediRandomInt( 1001 );
		if ( jkx::TimerDone( spawnArgs, "saberDuckUntil", now ) ) {
			spawnArgs.SetInt( "saberDuckUntil", now + duck );
		}
		idVec3 destination;
		if ( StrafeDestination( 0, side, destination ) ) {
			const char *timer = side < 0 ? "strafeLeft" : "strafeRight";
			const int	hold  = 500 + JediRandomInt( 1001 );
			if ( jkx::TimerDone( spawnArgs, timer, now ) ) {
				spawnArgs.SetInt( timer, now + hold );
			}
			spawnArgs.SetInt( side < 0 ? "strafeRight" : "strafeLeft", 0 );
			const char *roll = side < 0 ? "BOTH_ROLL_L" : "BOTH_ROLL_R";
			const int	anim = GetAnim( ANIMCHANNEL_LEGS, roll );
			if ( anim && physicsObj.OnGround( ) &&
				 StartRollJK3( roll, jkx::RollHold( animator.AnimLength( anim ), jkx::GetTimeScaleMod( *this ) ) ) ) {
				StartSoundShader( declManager->FindSound( "jk3/anim/player/roll1" ), SND_CHANNEL_BODY, 0, false, NULL );
			}
			spawnArgs.SetInt( "specialEvasion", now + 3000 );
			return true;
		}
	}
	const bool force =
		!jkx::HasEquippedSaber( *this ) || expert || JediRandomInt( Rank( ) + 4 ) - 3 > jk2::RANK_CREWMAN;
	const bool back = force && JediRandomInt( 3 ) != 0;
	if ( back ) {
		StartBackOffJK3( player, 500 + JediRandomInt( 501 ), false );
	}
	JumpWithClearance( force ? 320 : 225, back ? viewAxis[ 0 ] * -100.0f : vec3_zero, false, false );
	spawnArgs.SetInt( "specialEvasion", now + ( force ? 3000 : 2000 ) );
	return true;
}

void jkxJedi::ReadIncomingSwing( bool decide ) {
	idEntity *attacker = GetEnemy( );
	idVec3	  base	   = vec3_zero;
	idVec3	  tip	   = vec3_zero;
	bool	  observed = false;
	if ( attacker != NULL && attacker->health > 0 && !attacker->IsHidden( ) && !aifl.scripted ) {
		if ( attacker->IsType( idPlayer::Type ) ) {
			rvWeapon *weapon = static_cast<idPlayer *>( attacker )->weapon;
			observed		 = weapon != NULL && weapon->IsType( jkxWeaponSaber::Type ) &&
							   static_cast<jkxWeaponSaber *>( weapon )->ReadAttackingBlade( base, tip );
		} else if ( attacker->IsType( jkxJedi::Type ) ) {
			jkxJedi *opponent = static_cast<jkxJedi *>( attacker );
			trace_t	 blade;
			if ( ( opponent->CombatPhase( ) == WINDUP || opponent->CombatPhase( ) == STRIKE ||
				   opponent->CombatPhase( ) == TRANSITION || opponent->CombatPhase( ) == BUTTERFLY ||
				   opponent->CombatPhase( ) == FLIP_ATTACK ) &&
				 opponent->ReadBlade( base, blade ) ) {
				tip		 = blade.endpos;
				observed = true;
			}
		}
	}
	if ( attacker == NULL || !attacker->IsType( idActor::Type ) ||
		 ( !attacker->spawnArgs.GetBool( "saber_equipped" ) &&
		   !( attacker->IsType( idPlayer::Type ) && static_cast<idPlayer *>( attacker )->weapon != NULL &&
			  static_cast<idPlayer *>( attacker )->weapon->IsType( jkxWeaponSaber::Type ) ) ) ) {
		observedAttacker = NULL;
		return;
	}
	int blade = 0;
	if ( observed && AcademyBehavior( ) ) {
		const jkxSaberMoveController &moves =
			attacker->IsType( idPlayer::Type )
				? static_cast<jkxWeaponSaber *>( static_cast<idPlayer *>( attacker )->weapon )->HeldMoves( )
				: static_cast<jkxJedi *>( attacker )->HeldMoves( );
		blade = ClosestBladeJK3( *this, moves, base, tip );
	}
	const int  previousBlade = spawnArgs.GetInt( "observedBlade" );
	const bool continuous =
		jkx::JediSwingContinuousSP( observedAttacker.GetEntity( ) == attacker, blade == previousBlade,
									gameLocal.framenum, spawnArgs.GetInt( "observedBladeFrame", "-1" ) );
	if ( observed ) {
		spawnArgs.SetInt( "observedBladeFrame", gameLocal.framenum );
	}
	if ( blade != previousBlade ) {
		spawnArgs.SetInt( "observedBlade", blade );
	}
	const idVec3 baseDelta	= base - observedBase;
	const idVec3 tipDelta	= tip - observedTip;
	observedBase			= base;
	observedTip				= tip;
	observedAttacker		= observed ? attacker : NULL;
	// NPC_Think evaluates Jedi defense at its behavior tick. Track the blade
	// every physics frame so its motion stays valid between decisions.
	if ( !decide ) {
		return;
	}
	// A predicted threat is not a blade interception. Leave the committed
	// attack sequence to its animation timer and the contact path below.
	if ( jkxSaberMoveController::IsPaired( attacker ) ||
		 ( spawnArgs.GetInt( "lock_won_enemy" ) == gameLocal.GetSpawnId( attacker ) &&
		   static_cast<idActor *>( attacker )->GetPainDebounceTime( ) > gameLocal.time ) ||
		 gameLocal.time < spawnArgs.GetInt( "saber_stagger_until" ) || !IsEnemyVisible( ) ) {
		return;
	}
	const bool enemySaberFlying = attacker->IsType( jkxJedi::Type )
									  ? static_cast<jkxJedi *>( attacker )->SaberInFlight( )
									  : attacker->spawnArgs.GetBool( "saber_inflight" );
	if ( enemySaberFlying && jk2::JediTimerActive( spawnArgs.GetInt( "taunting" ), gameLocal.time ) ) {
		spawnArgs.SetInt( "taunting", 0 );
		if ( !SaberInFlight( ) ) {
			IgniteBlade( attacker, false );
		}
	}
	const bool canReadBlade = observed && continuous && baseDelta.LengthSqr( ) <= Square( jkx::SABER_MAX_POSE_STEP ) &&
							  tipDelta.LengthSqr( ) <= Square( jkx::SABER_MAX_POSE_STEP ) &&
							  !jk2::JediTimerActive( spawnArgs.GetInt( "parryReCalcTime" ), gameLocal.time ) &&
							  gameLocal.time >= spawnArgs.GetInt( "saberDefenseDebounce" );
	if ( canReadBlade && !SaberUnavailable( ) && SaberBlockGo( *attacker, base, tip, baseDelta, tipDelta ) ) {
		return;
	}
	if ( !observed && EvadeSpecialJK3( ) ) {
		return;
	}
	if ( EvasionSaber( *static_cast<idActor *>( attacker ), observed ) && canReadBlade ) {
		const bool acted = SaberBlockGo( *attacker, base, tip, baseDelta, tipDelta );
		if ( SaberInFlight( ) && DebugActions( ) ) {
			gameLocal.Printf( "JEDI_UNARMED_EVASION t=%d actor=%s acted=%d duckUntil=%d move=%d\n", gameLocal.time,
							  GetName( ), int( acted ), spawnArgs.GetInt( "saberDuckUntil" ),
							  int( saberMoves.Current( ) ) );
		}
	}
}

// Jedi_InNoAIAnim lets commanders interrupt an ordinary special. A locked
// torso or a simultaneous special jump and attack still takes priority.
static bool JediNoDefenseJK3( const char *legs, const char *torso, jkx::saberMoveName_t move, int rank, bool special ) {
	if ( special && ( jkx::InSpecialJump( legs ) || jkx::SpecialJumpJK3( legs ) ) ) {
		return true;
	}
	if ( rank >= jk2::RANK_COMMANDER ) {
		return false;
	}
	if ( ( move >= jkx::LS_DUAL_SPIN_PROTECT && move <= jkx::LS_A3_SPECIAL ) || jkx::ForceSuperBreakJK3( torso ) ||
		 !idStr::Icmpn( legs, "BOTH_ROLL_", 10 ) || !idStr::Icmpn( legs, "BOTH_A7_KICK_", 13 ) ||
		 !idStr::Icmpn( legs, "BOTH_STABDOWN", 13 ) || !idStr::Icmpn( legs, "BOTH_DODGE_", 11 ) ) {
		return true;
	}
	static const char *const blocked[] = { "BOTH_BUTTERFLY_LEFT",
										   "BOTH_BUTTERFLY_RIGHT",
										   "BOTH_BUTTERFLY_FL1",
										   "BOTH_BUTTERFLY_FR1",
										   "BOTH_FLIP_F",
										   "BOTH_FLIP_B",
										   "BOTH_FLIP_L",
										   "BOTH_FLIP_R",
										   "BOTH_FORCEWALLRUNFLIP_START",
										   "BOTH_JUMPATTACK6",
										   "BOTH_JUMPATTACK7",
										   "BOTH_JUMPFLIPSLASHDOWN1",
										   "BOTH_JUMPFLIPSTABDOWN",
										   "BOTH_FORCELEAP2_T__B_",
										   "BOTH_SPINATTACK6",
										   "BOTH_SPINATTACK7",
										   "BOTH_PULL_IMPALE_STAB",
										   "BOTH_PULL_IMPALE_SWING",
										   "BOTH_A6_FB",
										   "BOTH_A6_LR",
										   "BOTH_A7_HILT" };
	for ( const char *clip : blocked ) {
		if ( !idStr::Icmp( legs, clip ) ) {
			return true;
		}
	}
	return false;
}

static void EvasionViewSP( idEntity *opponent ) {
	// Jedi_SaberBlockGo checks the current enemy, even when the incoming
	// threat came from another actor. Only a committed dodge or flip qualifies.
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( !gameLocal.isMultiplayer && viewer &&
		 jkx::EvasionShotSP( cvarSystem->GetCVarInteger( "d_slowmodeath" ), opponent == viewer ) ) {
		viewer->StartMatrixEffectSP( );
	}
}

// Jedi_SaberBlock tests the predicted blade first, before Jedi_EvasionSaber
// considers a lateral step, a Force push or an evasive jump.
bool jkxJedi::SaberBlockGo( idEntity &attacker, const idVec3 &base, const idVec3 &tip, const idVec3 &baseDelta,
							const idVec3 &tipDelta ) {
	const phase_t phase = CombatPhase( );
	if ( aifl.scripted || LateralEvasionActive( ) ||
		 ( phase == FORCE_CAST && spawnArgs.GetInt( "npc_force_channel" ) != FORCE_GRIP ) || phase == JUMP_CHASE ) {
		return false;
	}
	idVec3 incoming;
	idVec3 motion;
	float  distance;
	if ( !jkx::JediIncomingSwing( *this, attacker, base, tip, baseDelta, tipDelta, incoming, motion, distance ) ) {
		spawnArgs.SetInt( "parryTime", -1 );
		return false;
	}
	if ( !SaberBlockAt( incoming, motion, distance, false ) ) {
		// Once a real threat is located, the outer block decision consumed
		// the tick even if the pose prevented a parry.
		SetDefenseTimers( jk2::jediDefense_t::NONE );
	}
	return true;
}

static bool SaberRestrictsEvasionJK3( const idDict &args, const char *key ) {
	for ( int i = 0; i < 2; ++i ) {
		const char *name = args.GetString( i ? "saber2" : "saber" );
		if ( *name ) {
			const idDict *saber = gameLocal.FindEntityDefDict( va( "jk3_saber_%s", name ), false );
			if ( saber && saber->GetBool( key ) ) {
				return true;
			}
		}
	}
	return false;
}

bool jkxJedi::SaberBlockAt( const idVec3 &incoming, const idVec3 &motion, float distance, bool missile ) {
	// Academy Jedi_SaberBlockGo declines even a missile before choosing
	// an evasion, so a failed defense cannot spend a jump or parry timer.
	if ( jkx::TimedLockedChannelJK3( *this, ANIMCHANNEL_TORSO ) ) {
		return false;
	}
	const jkx::saberMoveName_t moveName		= saberMoves.Current( );
	const bool				   spin			= saberMoves.FullBody( moveName, saberAnimLevel );
	const bool				   broken		= jkx::SaberInBrokenParry( moveName );
	// Raven Jedi_SaberBlockGo chooses a quadrant relative to the eyes.
	// It does not split that choice again by front and back.
	const idVec3 diff	   = incoming - GetEyePosition( );
	const float	 height	   = diff.z;
	const float	 side	   = diff * -viewAxis[ 1 ];
	const idAnimBlend *legPose	 = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const int		   wallTime	 = WallRunSide( *legPose ) ? legPose->GetEndTime( ) - gameLocal.time : 0;
	const bool		   grounded	 = wallTime <= 300 && GetPhysics( )->HasGroundContacts( );
	const idAnimBlend &torso	 = *animator.CurrentAnim( ANIMCHANNEL_TORSO );
	const char		  *torsoClip = torso.AnimFullName( );
	const bool		   academy	 = AcademyBehavior( );
	const bool		   specialAttack =
		jkx::SpecialAttackForVariant( torsoClip, academy ? jkx::gameVariant_t::JK3SP : jkx::gameVariant_t::JK2SP );
	if ( academy && JediNoDefenseJK3( legPose->AnimFullName( ), torsoClip, moveName, Rank( ), specialAttack ) ) {
		return false;
	}
	const bool		   special		= jkx::SpinFlipOrRollPose( torsoClip ) || specialAttack;
	const bool		   attacking = moveName >= jkx::LS_A_TL2BR && moveName <= jkx::LS_A_FLIP_SLASH;
	const bool		   starting	 = moveName >= jkx::LS_S_TL2BR && moveName <= jkx::LS_S_T2B;
	const bool legsOccupied = InChaseRoll( *legPose, gameLocal.time ) || jk2::InKnockdown( *legPose, gameLocal.time );
	const bool		   duckActive	= !jkx::TimerDone( spawnArgs, "saberDuckUntil", gameLocal.time );
	const bool		   canDodge		= grounded && !move.fl.crouching && !duckActive;
	const bool		   attackFree	= !attacking && !starting && !jkx::SpinningSaberAnim( torsoClip ) && !specialAttack;
	const bool		   strongCut	= saberAnimLevel == 3 && attacking;
	const bool		   busy =
		!missile &&
		( SaberInFlight( ) || jkx::JediSaberBusy( jkx::JediBusyBypassSP( academy, QuickReactions( ) ),
												  torso.GetEndTime( ) - gameLocal.time, strongCut, special, broken ) );
	if ( busy && DebugActions( ) ) {
		gameLocal.Printf( "JEDI_BUSY_GUARD t=%d actor=%s clip=%s move=%d torsoEnd=%d moveEnd=%d\n", gameLocal.time,
						  GetName( ), torsoClip, int( moveName ), torso.GetEndTime( ), saberMoves.EndTime( ) );
	}
	const bool dodgeEligible = ( distance > 16.0f && ( JediRandomInt( 3 ) != 0 || busy ) ) || SaberInFlight( ) ||
							   !spawnArgs.GetBool( "saber_active" );
	const bool bodyDodge =
		dodgeEligible && !busy && jk2::JediCanDodge( Rank( ) ) && canDodge && ( SaberInFlight( ) || attackFree );
	const bool dodge	 = bodyDodge && !legsOccupied;
	if ( DebugActions( ) && bodyDodge && legsOccupied ) {
		gameLocal.Printf( "JEDI_DODGE_LEGS t=%d actor=%s clip=%s end=%d height=%.1f side=%.1f\n", gameLocal.time,
						  GetName( ), legPose->AnimFullName( ), legPose->GetEndTime( ), height, side );
	}
	const char	*clip	   = "BOTH_P1_S1_T_";
	const char	*dodgeClip = NULL;
	const jk2::guardSide_t guard	 = jk2::JediGuardSide( height, side, motion.z, missile );
	const bool			   lowEvasion =
		height <= -22.0f && ( busy || ( height < -36.0f && ( height < -44.0f || JediRandomInt( 3 ) == 0 ) ) );
	const bool duckOnly		= ( busy && grounded && height > -22.0f ) || ( lowEvasion && !grounded );
	const int  duckDuration =
		duckOnly ? 500 + JediRandomInt( 1001 ) : jk2::JediDuckDuration( JediRandomInt, height, guard, dodge, grounded );
	// PM_AdjustAngleForWallRun clears a duck command while keeping wall contact.
	if ( duckDuration > 0 && wallTime > 500 ) {
		jkx::TimerStart( spawnArgs, "saberDuckUntil", gameLocal.time, duckDuration );
	} else if ( duckDuration > 0 && !aifl.scripted &&
				jkx::TimerStart( spawnArgs, "saberDuckUntil", gameLocal.time, duckDuration ) ) {
		SetCombatPointCrouch( true );
		if ( !spin && ( !dodge || guard == jk2::guardSide_t::TOP ) ) {
			SetAnimState( ANIMCHANNEL_LEGS, "Legs_SaberDuck", 2 );
			PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 2 );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_DUCK t=%d actor=%s duration=%d height=%.1f hull=%.1f\n", gameLocal.time, GetName( ),
							  duckDuration, height, GetPhysics( )->GetBounds( )[ 1 ].z );
		}
	}
	switch ( guard ) {
		case jk2::guardSide_t::UPPER_RIGHT:
			clip = "BOTH_P1_S1_TR";
			if ( dodge ) {
				dodgeClip =
					height >= -5.0f ? ( JediRandomInt( 2 ) ? "BOTH_DODGE_FL" : "BOTH_DODGE_BL" ) : "BOTH_DODGE_L";
			}
			break;
		case jk2::guardSide_t::UPPER_LEFT:
			clip = "BOTH_P1_S1_TL";
			if ( dodge ) {
				dodgeClip =
					height >= -5.0f ? ( JediRandomInt( 2 ) ? "BOTH_DODGE_FR" : "BOTH_DODGE_BR" ) : "BOTH_DODGE_R";
			}
			break;
		case jk2::guardSide_t::LOWER_RIGHT:
			clip = "BOTH_P1_S1_BL";
			break;
		case jk2::guardSide_t::LOWER_LEFT:
			clip = "BOTH_P1_S1_BR";
			break;
		case jk2::guardSide_t::TOP:
			break;
	}
	if ( dodgeClip != NULL && StartPhase( RECOVER, dodgeClip ) ) {
		EvasionViewSP( enemy.ent.GetEntity( ) );
		SetDefenseTimers( jk2::jediDefense_t::DODGE, missile );
		return true;
	}
	// Jedi_CheckFlipEvasions: clear the low obstacle hull on the side away
	// from the incoming blade before committing to a lateral aerial.
	const bool lowJumpDecision = lowEvasion && grounded;
	const bool raging		   = gameLocal.time < spawnArgs.GetInt( "force_rage_until" );
	const int  recovery		   = spawnArgs.GetInt( "force_rage_recovery" );
	const bool allowed		   = !spawnArgs.GetBool( "no_acrobatics" );
	const bool acrobatics	   = allowed && jkx::JediCanAcrobatSP( academy, raging, recovery, gameLocal.time );
	const bool flipAllowed	   = allowed && jkx::JediCanFlipSP( academy, raging, recovery, gameLocal.time );
	if ( academy && flipAllowed && lowEvasion &&
		 jkx::JediWallReleaseJK3( WallRunSide( *legPose ), side, gameLocal.time - legPose->GetStartTime( ),
								  wallTime ) &&
		 JumpOffRunningWall( WallRunSide( *legPose ), *legPose ) ) {
		EvasionViewSP( enemy.ent.GetEntity( ) );
		SetDefenseTimers( jk2::jediDefense_t::OTHER, missile );
		return true;
	}
	const bool tryLowJump	   = lowJumpDecision && acrobatics;
	const bool moveRequested = spawnArgs.GetInt( "duel_forwardmove" ) != 0 || spawnArgs.GetInt( "duel_rightmove" ) != 0;
	const int  selectedJump	 = lowJumpDecision ? jk2::JediLowJump( JediRandomInt, Rank( ), moveRequested ) : 0;
	const int  jumpCharge =
		jk2::JediEvasionCharge( selectedJump, acrobatics, jk2::InKnockdown( *legPose, gameLocal.time ) );

	// This response is to a held blade. The retail butterfly keeps horizontal velocity.
	const bool	aerialOccupied = legsOccupied || specialAttack;
	const bool	occupied	   = aerialOccupied || attacking || starting;
	const char *butterfly	   = NULL;
	if ( !missile ) {
		if ( academy ) {
			butterfly = jkx::JediButterflyJK3( JediRandomInt, FastParryJK3( ), jkx::ForceClass( *this, "alora" ),
											   jumpCharge, occupied );
		} else {
			butterfly =
				jk2::JediButterfly( JediRandomInt, spawnArgs.GetBool( "saber_butterfly" ), selectedJump, occupied );
		}
	}
	const bool startedButterfly = butterfly && StartPhase( BUTTERFLY, butterfly );
	if ( startedButterfly ) {
		idVec3 velocity = GetPhysics( )->GetLinearVelocity( );
		velocity.z		= 225.0f;
		GetPhysics( )->SetLinearVelocity( velocity );
		spawnArgs.SetBool( "slowMoFall", true );
		jkx::PlayForceCue( *this, "snd_jump" );
	}
	const bool	left		 = side >= 0.0f;
	const bool	flipOccupied = startedButterfly || aerialOccupied;
	const char *lateralClip	 = lowJumpDecision && flipAllowed && !WallRunSide( *legPose )
								   ? jk2::JediLateralFlip( JediRandomInt,
														   academy ? jkx::ForceClass( *this, "desann" )
																   : idStr::Icmp( GetEntityDefName( ), "desann" ) == 0,
														   Rank( ), flipOccupied, left )
								   : NULL;
	if ( lateralClip != NULL ) {
		const idMat3 axes	 = idAngles( 0.0f, viewAxis[ 0 ].ToYaw( ), 0.0f ).ToMat3( );
		const idVec3 lateral = axes[ 1 ] * ( left ? 1.0f : -1.0f );
		const idVec3 origin	 = jkx::OutcastActorOrigin( *this );
		idBounds	 hull	 = GetPhysics( )->GetBounds( );
		// Academy raises the hull floor one step from the feet. Outcast
		// uses a zero lower extent relative to the elevated actor origin.
		hull[ 0 ].z = academy ? GetPhysics( )->GetAbsBounds( )[ 0 ].z - origin.z + 18.0f : 0.0f;
		hull[ 1 ].z = 24.0f;
		trace_t clearance;
		gameLocal.TraceBounds( this, clearance, origin, origin + lateral * 128.0f, hull,
							   MASK_MONSTERCLIP | CONTENTS_AAS_SOLID, this );
		const char *flip	 = NULL;
		bool		legsOnly = false;
		idVec3		launch;
		const bool	wall = clearance.fraction < 1.0f;
		if ( !wall && ( !academy || !SaberRestrictsEvasionJK3( spawnArgs, "noCartwheels" ) ) ) {
			flip	 = lateralClip;
			legsOnly = attacking || starting;
			launch	 = lateral * 200.0f + idVec3( 0, 0, 200 );
		} else if ( wall ) {
			const idEntity *hit		 = gameLocal.GetTraceEntity( clearance );
			const bool		nonBrush = hit && hit != gameLocal.world && hit->GetPhysics( )->GetClipModel( ) &&
									   hit->GetPhysics( )->GetClipModel( )->IsTraceModel( );
			const float speed = GetPhysics( )->GetLinearVelocity( ) * axes[ 0 ];
			if ( jk2::JediCanUseWall( ( clearance.c.contents & CONTENTS_AAS_SOLID ) != 0, nonBrush,
									  -clearance.c.normal * lateral, speed ) ) {
				trace_t opposite;
				gameLocal.TraceBounds( this, opposite, origin, origin - lateral * 128.0f, hull,
									   MASK_MONSTERCLIP | CONTENTS_AAS_SOLID, this );
				const jk2::jediWallMove_t action =
					jk2::JediWallMove( left ? -128.0f : 128.0f, clearance.fraction, opposite.fraction, speed );
				if ( ( action == jk2::jediWallMove_t::RUN_LEFT || action == jk2::jediWallMove_t::RUN_RIGHT ) &&
					 ( !academy || !SaberRestrictsEvasionJK3( spawnArgs, "noWallRuns" ) ) ) {
					flip	 = action == jk2::jediWallMove_t::RUN_LEFT ? "BOTH_WALL_RUN_LEFT" : "BOTH_WALL_RUN_RIGHT";
					legsOnly = WeaponBusy( );
					launch	 = GetPhysics( )->GetLinearVelocity( );
					launch.z = 590.0f / 2.25f;
				} else if ( action == jk2::jediWallMove_t::FLIP &&
							( !academy || !SaberRestrictsEvasionJK3( spawnArgs, "noWallFlips" ) ) ) {
					flip	 = side > 0.0f ? "BOTH_WALL_FLIP_LEFT" : "BOTH_WALL_FLIP_RIGHT";
					legsOnly = WeaponBusy( );
					launch	 = axes[ 1 ] * ( side > 0.0f ? -150.0f : 150.0f );
					launch.z = 590.0f / 2.25f;
				}
			}
		}
		if ( flip ) {
			const int anim = GetAnim( ANIMCHANNEL_LEGS, flip );
			if ( legsOnly && anim ) {
				SetAnimState( ANIMCHANNEL_LEGS, "Legs_SaberEvasion", 0 );
				PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 2 );
				animator.PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, 0 );
				if ( DebugActions( ) && !wall ) {
					gameLocal.Printf( "DUEL_EVASION t=%d actor=%s legs=%s until=%d torso=%s move=%d\n", gameLocal.time,
									  GetName( ), flip, animator.CurrentAnim( ANIMCHANNEL_LEGS )->GetEndTime( ),
									  animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), int( moveName ) );
				}
			}
			if ( legsOnly ? anim != 0 : StartPhase( wall ? WALL_EVASION : RECOVER, flip ) ) {
				if ( !wall ) {
					spawnArgs.SetInt( "cartwheelWeaponUntil", animator.CurrentAnim( ANIMCHANNEL_LEGS )->GetEndTime( ) );
				}
				if ( !legsOnly && !wall && DebugActions( ) ) {
					gameLocal.Printf( "JEDI_AERIAL t=%d actor=%s previousMove=%d clip=%s height=%.2f\n", gameLocal.time,
									  GetName( ), int( moveName ), flip, height );
				}
				GetPhysics( )->SetLinearVelocity( launch );
				if ( wall ) {
					spawnArgs.SetBool( "slowMoFall", true );
				}
				const bool wallRun = idStr::Icmpn( flip, "BOTH_WALL_RUN_", 14 ) == 0;
				if ( wallRun ) {
					spawnArgs.SetInt( "wallRunSide", idStr::Icmp( flip, "BOTH_WALL_RUN_LEFT" ) == 0 ? -1 : 1 );
				}
				if ( wall && DebugActions( ) ) {
					gameLocal.Printf( "%s t=%d actor=%s clip=%s legsOnly=%d fraction=%.3f side=%.3f velocity=%s\n",
									  wallRun ? "DUEL_WALL_RUN" : "DUEL_WALL", gameLocal.time, GetName( ), flip,
									  int( legsOnly ), clearance.fraction, side, launch.ToString( 2 ) );
				}
				jkx::PlayForceCue( *this, "snd_jump" );
				EvasionViewSP( enemy.ent.GetEntity( ) );
				SetDefenseTimers( wall ? jk2::jediDefense_t::OTHER : jk2::jediDefense_t::CARTWHEEL, missile );
				return true;
			}
		}
	}

	// The low-swing branch assigns the result of Jedi_CheckFlipEvasions back to
	// evasionType. A butterfly is already a special, so that check returns NONE.
	if ( startedButterfly ) {
		SetDefenseTimers( jk2::jediDefense_t::NONE );
		return true;
	}
	const bool jumped = jumpCharge != 0 && JumpWithClearance( jumpCharge, vec3_zero, false, false );
	if ( busy && !jumped && !duckOnly ) {
		return false;
	}
	const jkx::saberMoveName_t parry = saberMoves.Defense( clip, false, false );
	const jkx::saberMoveName_t block =
		missile ? static_cast<jkx::saberMoveName_t>( jkx::LS_REFLECT_UP + ( parry - jkx::LS_PARRY_UP ) ) : parry;
	if ( !busy && ( CombatPhase( ) != GUARD || saberMoves.Current( ) != block ) ) {
		if ( !StartMove( block, missile ? jkxSaberMoveController::INCOMING_MISSILE
										: jkxSaberMoveController::PREDICTED_GUARD ) &&
			 !jumped && duckDuration <= 0 ) {
			return false;
		}
	}
	jk2::jediDefense_t defense = jk2::jediDefense_t::PARRY;
	if ( tryLowJump ) {
		defense = busy ? jk2::jediDefense_t::NONE : jk2::jediDefense_t::PARRY;
	} else if ( duckDuration > 0 ) {
		defense = busy ? jk2::jediDefense_t::DUCK : jk2::jediDefense_t::DUCK_PARRY;
	}
	SetDefenseTimers( defense, missile );
	return true;
}

int jkxJedi::ReCalcParryTime( jk2::jediDefense_t defense, int torsoRemaining ) const {
	const int skill = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	if ( AcademyBehavior( ) ) {
		return jkx::JediReCalcParryTimeJK3( JediRandomInt, skill, Rank( ), FastParryJK3( ), defense, torsoRemaining,
											SaberInFlight( ) );
	}
	return jk2::JediReCalcParryTime( JediRandomInt, skill, Rank( ), jkx::ForceClass( *this, "tavion" ), defense,
									 torsoRemaining, SaberInFlight( ),
									 cvarSystem->GetCVarBool( "g_saberRealisticCombat" ) );
}

void jkxJedi::SetDefenseTimers( jk2::jediDefense_t defense, bool missile ) {
	const int torsoRemaining = Max( 0, animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) - gameLocal.time );
	const jk2::jediRank_t rank			 = Rank( );
	// Academy does not restart the parry clocks for a rejected evasion.
	if ( AcademyBehavior( ) && defense == jk2::jediDefense_t::NONE ) {
		if ( !missile ) {
			EvadeSpecialJK3( );
		}
		return;
	}
	if ( defense != jk2::jediDefense_t::NONE ) {
		if ( AcademyBehavior( ) ) {
			spawnArgs.SetInt( "draining", 0 );
			if ( jkx::ActiveRank( *this, jkx::campaignPower_t::Drain ) ) {
				jkx::ForcePowerStopJK3( *this, jkx::campaignPower_t::Drain );
			}
		}
		spawnArgs.SetInt( "gripping", 0 );
		if ( spawnArgs.GetInt( "npc_force_channel", "-1" ) == FORCE_GRIP && spawnArgs.GetInt( "npc_force_target" ) ) {
			ReleaseGripTarget( );
			if ( CombatPhase( ) == FORCE_CAST ) {
				tactic = READY;
			}
		}
		const int defenseDelay = ReCalcParryTime( defense, torsoRemaining );
		spawnArgs.SetInt( "saberDefenseDebounce",
						  Max( spawnArgs.GetInt( "saberDefenseDebounce" ), gameLocal.time + defenseDelay ) );
		spawnArgs.SetInt( "taunting", 0 );
	}

	if ( missile ) {
		return;
	}
	if ( defense == jk2::jediDefense_t::DODGE ) {
		const int until = gameLocal.time + torsoRemaining -
						  ( jkx::JediShortDodgeSP( rank, jkx::ForceClass( *this, "desann" ) ) ? 200 : 0 );
		spawnArgs.SetInt( "parryReCalcTime", until );
		spawnArgs.SetInt( "parryTime", until );
		EvadeSpecialJK3( );
		return;
	}
	if ( !SaberInFlight( ) ) {
		IgniteBlade( GetEnemy( ), false );
	}
	const int debounce = ReCalcParryTime( defense, torsoRemaining );
	spawnArgs.SetInt( "parryReCalcTime", gameLocal.time + JediRandomInt( debounce + 1 ) );
	if ( !jk2::JediTimerActive( spawnArgs.GetInt( "parryTime" ), gameLocal.time ) ) {
		int hold = debounce;
		if ( AcademyBehavior( ) ? FastParryJK3( ) : jkx::ForceClass( *this, "tavion" ) ) {
			hold = debounce / 2 + JediRandomInt( 3 * debounce / 2 - debounce / 2 + 1 );
		} else if ( rank < jk2::RANK_LT_JG ) {
			hold *= 1 + JediRandomInt( 2 );
		}
		spawnArgs.SetInt( "parryTime", gameLocal.time + hold );
	}
	if ( defense == jk2::jediDefense_t::PARRY || defense == jk2::jediDefense_t::OTHER ||
		 defense == jk2::jediDefense_t::CARTWHEEL ) {
		EvadeSpecialJK3( );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_PARRY t=%d actor=%s defenseUntil=%d rethinkUntil=%d holdUntil=%d\n", gameLocal.time,
						  GetName( ), spawnArgs.GetInt( "saberDefenseDebounce" ), spawnArgs.GetInt( "parryReCalcTime" ),
						  spawnArgs.GetInt( "parryTime" ) );
	}
}

bool jkxJedi::EvasionJumpClear( const idVec3 &launch, const char *&reason ) {
	return jkx::JediJumpSafe( *this, launch, reason );
}

bool jkxJedi::JumpTrajectoryClear( const idVec3 &launch, const idEntity *landingTarget, const char *&reason,
								   float gravityScale ) {
	idPhysics	*physics  = GetPhysics( );
	const idVec3 origin	  = physics->GetOrigin( );
	idVec3		previous = origin;
	bool		safe	 = false;
	reason				  = "no_landing";
	for ( int ms = 100; ms <= 4000; ms += 100 ) {
		const float	 t	   = MS2SEC( ms );
		const idVec3 point = origin + launch * t + physics->GetGravity( ) * ( 0.5f * gravityScale * t * t );
		if ( origin.z - point.z > 400.0f ) {
			reason = "drop";
			break;
		}
		trace_t tr;
		gameLocal.TraceBounds( this, tr, previous, point, physics->GetBounds( ), MASK_MONSTERSOLID, this );
		if ( tr.fraction < 1.0f ) {
			const idEntity *hit		 = gameLocal.GetTraceEntity( tr );
			const bool		opponent = landingTarget != NULL && hit == landingTarget;
			const bool		floor =
				point.z < previous.z && tr.c.normal.z >= 0.7f && ( hit == NULL || !hit->IsType( idActor::Type ) );
			safe = tr.fraction > 0.0f && ( floor || opponent );
			reason =
				safe ? "landing" : ( tr.c.entityNum == ENTITYNUM_WORLD ? "world_obstruction" : "entity_obstruction" );
			break;
		}
		previous = point;
	}
	return safe;
}

bool jkxJedi::JumpOffRunningWall( int side, const idAnimBlend &legs ) {
	if ( !jk2::JediWallJumpEligible( Rank( ), spawnArgs.GetInt( "force_jump_level", "3" ),
									 gameLocal.time - legs.GetStartTime( ), legs.GetEndTime( ) - gameLocal.time ) ||
		 spawnArgs.GetBool( "no_acrobatics" ) || physicsObj.GetGravity( ).z >= 0.0f ) {
		return false;
	}
	const idVec3 origin = physicsObj.GetOrigin( );
	idBounds	 hull	= physicsObj.GetBounds( );
	const float	 bottom = origin.z + hull[ 0 ].z;
	const idVec3 feet( origin.x, origin.y, bottom + 1.0f );
	if ( gameLocal.LiquidContentsAtPoint( feet, this ) & MASK_WATER ) {
		const int	 waistHeight = static_cast<int>( GetEyePosition( ).z - bottom ) / 2;
		const idVec3 waist( origin.x, origin.y, bottom + waistHeight );
		const bool	 waistWet = ( gameLocal.LiquidContentsAtPoint( waist, this ) & MASK_WATER ) != 0;
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_WALL_WATER t=%d actor=%s feetZ=%.2f waistZ=%.2f waistWet=%d\n", gameLocal.time,
							  GetName( ), feet.z, waist.z, int( waistWet ) );
		}
		if ( waistWet ) {
			return false;
		}
	}
	hull[ 0 ].z			= 0;
	hull[ 1 ].z			= 24;
	trace_t wall;
	gameLocal.TraceBounds( this, wall, origin, origin - viewAxis[ 1 ] * ( 16.0f * side ), hull,
						   CONTENTS_SOLID | CONTENTS_BODY, this );
	if ( wall.fraction >= 1.0f ) {
		return false;
	}
	const char *clip = side < 0 ? "BOTH_WALL_RUN_LEFT_FLIP" : "BOTH_WALL_RUN_RIGHT_FLIP";
	const int	anim = GetAnim( ANIMCHANNEL_LEGS, clip );
	if ( !anim ) {
		return false;
	}
	const bool legsOnly = WeaponBusy( );
	if ( legsOnly ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_SaberEvasion", 0 );
		PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 2 );
		animator.PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, 0 );
	} else if ( !StartPhase( WALL_EVASION, clip ) ) {
		return false;
	}
	const idVec3 current = physicsObj.GetLinearVelocity( );
	idVec3		 launch	 = current * 0.5f + viewAxis[ 1 ] * ( side * 150.0f );
	launch.z			 = current.z;
	physicsObj.SetLinearVelocity( launch );
	spawnArgs.SetBool( "slowMoFall", true );
	spawnArgs.Delete( "wallRunSide" );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_WALL_RELEASE t=%d actor=%s clip=%s velocity=%s\n", gameLocal.time, GetName( ), clip,
						  launch.ToString( 2 ) );
	}
	return true;
}

void jkxJedi::PlayJumpTakeoff( int forward, int right, bool charged ) {
	const char *clip = jk2::JediTakeoffClip( forward, right, charged, Rank( ) );
	const int	anim = GetAnim( ANIMCHANNEL_LEGS, clip );
	if ( !anim ) {
		gameLocal.Warning( "Missing jump animation %s on %s", clip, GetName( ) );
		return;
	}
	const bool both	 = charged && !saberMoves.Committed( );
	const int  blend = charged ? 0 : 100;
	SetAnimState( ANIMCHANNEL_LEGS, "Legs_JediJump", 0 );
	animator.PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, blend );
	spawnArgs.Set( "jumpLegs", clip );
	if ( !charged ) {
		spawnArgs.SetBool( "backwardsJump", forward < 0 );
	}
	spawnArgs.Set( "jumpLanding",
				   jk2::JediLandingClip( forward, right, charged, Rank( ), spawnArgs.GetBool( "backwardsJump" ) ) );
	spawnArgs.SetBool( "chargedTakeoff", charged );
	spawnArgs.SetFloat( "jumpStartHeight", physicsObj.GetOrigin( ).z );
	if ( both ) {
		animator.SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, gameLocal.time, blend );
	}
	if ( DebugActions( ) ) {
		traceTakeoffTime = gameLocal.time;
		gameLocal.Printf( "DUEL_TAKEOFF t=%d actor=%s clip=%s both=%d forward=%d right=%d charged=%d\n", gameLocal.time,
						  GetName( ), clip, int( both ), forward, right, int( charged ) );
	}
}

// Outcast ClientThink_real handles a live client underfoot after the Jedi has issued its commands.
void jkxJedi::JumpOffGroundActor( ) {
	if ( !physicsObj.OnGround( ) || aifl.scripted || cinematic || jkxSaberMoveController::IsPaired( this ) ||
		 spawnArgs.GetBool( "duelJumping" ) || gameLocal.time < spawnArgs.GetInt( "force_grip_until" ) ) {
		return;
	}
	idEntity *support = physicsObj.GetGroundEntity( );
	if ( !support || !support->IsType( idActor::Type ) || support->health <= 0 ||
		 !support->GetPhysics( )->HasGroundContacts( ) ) {
		return;
	}
	idActor			  &actor	 = *static_cast<idActor *>( support );
	const bool		   academy	 = AcademyBehavior( );
	const idAnimBlend *underLegs = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	if ( actor.IsInVehicle( ) || ( academy && jkx::CapturedJK3( actor ) ) ||
		 ( !underLegs->IsDone( gameLocal.time ) &&
		   idStr::Icmpn( underLegs->AnimFullName( ), "BOTH_ROLL_", 10 ) == 0 ) ) {
		return;
	}
	const char *clip = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	if ( idStr::Icmpn( clip, "BOTH_JUMPFLIP", 13 ) == 0 ) {
		return;
	}
	const bool hostile		  = ActorSideSP( actor ) != ActorSideSP( *this );
	const bool spinning		  = academy && !idStr::Icmp( clip, "BOTH_JUMPATTACK6" );
	idVec3	   impactVelocity = physicsObj.GetLinearVelocity( );
	bool	   forced		  = false;
	if ( academy && spawnArgs.GetInt( "force_jump_level", "3" ) > 0 ) {
		// Academy ClientThink_real avoids a second leap near ledges. Keep
		// horizontal momentum and only nudge a stationary jumper forward.
		forced = jkx::JediForceLandingJK3( JediRandomInt, hostile, Rank( ) );
		if ( impactVelocity.x == 0 && impactVelocity.y == 0 ) {
			const idVec3 forward = idAngles( 0, move.current_yaw, 0 ).ToForward( );
			impactVelocity.x	 = forward.x * 10;
			impactVelocity.y	 = forward.y * 10;
			physicsObj.SetLinearVelocity( impactVelocity );
		}
		spawnArgs.SetInt( "supportSlideUntil", gameLocal.time + 100 );
	} else {
		JumpFromSupport( actor, clip );
	}
	jkxJedi *under = actor.IsType( jkxJedi::Type ) ? static_cast<jkxJedi *>( &actor ) : NULL;
	jkxNPC	*npc   = actor.IsType( jkxNPC::Type ) ? static_cast<jkxNPC *>( &actor ) : NULL;
	if ( under ) {
		under->ReactToPainSource( jk2::painSource_t::CRUSH, this, this, 0, vec3_zero, INVALID_JOINT );
	} else if ( npc ) {
		const char *previous = npc->painDamageName;
		npc->painDamageName	 = "damage_crush";
		actor.Pain( this, this, 0, vec3_zero, INVALID_JOINT );
		npc->painDamageName = previous;
	}
	const bool desann = jkx::ForceClass( *this, "desann" );
	// A player's view of an NPC is not a possession order. The normal player
	// support is eligible here only through a forced hit or Desann.
	bool knock = forced;
	if ( !forced && npc ) {
		const bool controlled = actor.spawnArgs.GetBool( "playerControlled" );
		idPlayer  *viewer	  = controlled ? gameLocal.GetLocalPlayer( ) : NULL;
		const bool third	  = viewer && pm_thirdPerson.GetBool( ) && !viewer->IsZoomed( ) &&
								!viewer->spawnArgs.GetBool( "binoculars_active" ) &&
								!viewer->spawnArgs.GetBool( "goggles_active" ) &&
								!viewer->spawnArgs.GetBool( "disruptor_zoom" );
		knock				  = jk2::JediLandingKnockdown( JediRandomInt, jkx::ForceClass( actor, "desann" ),
														   jkx::ForceClass( *this, "luke" ), desann,
														   jkxWeaponFire::Equipped( actor ) == jkx::weapon_t::WP_SABER,
														   under ? under->Rank( ) : actor.spawnArgs.GetInt( "rank" ),
														   hostile && !spinning, academy, controlled, third );
	} else if ( !npc && desann ) {
		knock = true;
	}
	if ( !knock || actor.health <= 0 || jkxSaberMoveController::IsPaired( &actor ) ) {
		return;
	}
	const idVec3 facing = idAngles( 0, actor.viewAxis[ 0 ].ToYaw( ), 0 ).ToForward( );
	const int	 fall = jk2::CrouchPose( underLegs->AnimFullName( ) ) ? 4 : ( impactVelocity * facing > 50.0f ? 3 : 1 );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_LANDING_FALL t=%d actor=%s jumper=%s clip=BOTH_KNOCKDOWN%d\n", gameLocal.time,
						  actor.GetName( ), GetName( ), fall );
	}
	if ( !under ) {
		PlayFallPose( actor, fall );
	} else if ( !under->cinematic && !under->aifl.scripted &&
				under->StartPhase( KNOCKDOWN, va( "BOTH_KNOCKDOWN%d", fall ) ) ) {
		under->spawnArgs.SetInt( "knockdownAnim", fall );
	}
}

void jkxJedi::JumpFromSupport( const idActor &actor, const char *clip ) {
	if ( idStr::Icmpn( clip, "BOTH_ROLL_", 10 ) == 0 || idStr::Icmpn( clip, "BOTH_FLIP_", 10 ) == 0 ||
		 idStr::Icmpn( clip, "BOTH_WALL_", 10 ) == 0 || idStr::Icmpn( clip, "BOTH_BUTTERFLY_", 15 ) == 0 ||
		 idStr::Icmpn( clip, "BOTH_ARIAL_", 11 ) == 0 || idStr::Icmpn( clip, "BOTH_CARTWHEEL_", 15 ) == 0 ) {
		return;
	}
	int forward = spawnArgs.GetInt( "duel_forwardmove" );
	int right	= spawnArgs.GetInt( "duel_rightmove" );
	jk2::JediJumpOffDirection( JediRandomInt, forward, right );
	// WP_GetVelocityForForceJump writes velocity + right input after computing the forward animation.
	idVec3 launch = physicsObj.GetLinearVelocity( );
	if ( right ) {
		const float speed = forward ? 50.0f : 100.0f;
		launch += viewAxis[ 1 ] * ( right > 0 ? -speed : speed );
	}
	launch.z += 320.0f;
	physicsObj.SetLinearVelocity( launch );
	spawnArgs.SetBool( "duelJumping", true );
	PlayJumpTakeoff( forward, right, true );
	jkx::PlayForceCue( *this, "snd_jump" );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_SUPPORT_JUMP t=%d actor=%s support=%s forward=%d right=%d velocity=%s\n",
						  gameLocal.time, GetName( ), actor.GetName( ), forward, right, launch.ToString( 2 ) );
	}
}

bool jkxJedi::JumpWithClearance( int charge, const idVec3 &horizontal, bool chase, bool delayChase,
								 const idEntity *landingTarget ) {
	idPhysics *physics = GetPhysics( );
	// PM_CheckJump consumes ordinary up input in zero gravity before checking wall runs.
	if ( charge == 225 && physics->GetGravity( ).z >= 0.0f ) {
		const idVec3 forward = idAngles( lookAng.pitch, move.current_yaw, 0.0f ).ToForward( );
		const idVec3 origin	 = physics->GetOrigin( );
		trace_t		 support;
		gameLocal.TraceBounds( this, support, origin, origin - forward * 8.0f, physics->GetBounds( ),
							   physics->GetClipMask( ), this );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_ZERO_G_JUMP t=%d actor=%s fraction=%.4f forward=%s prior=%s\n", gameLocal.time,
							  GetName( ), support.fraction, forward.ToString( 3 ),
							  physics->GetLinearVelocity( ).ToString( 2 ) );
		}
		if ( support.fraction >= 1.0f ) {
			return false;
		}
		const jumpCommand_t command = { physics->GetLinearVelocity( ) + forward * 112.0f, 0, 0, charge };
		if ( combatJump && !chase ) {
			*combatJump = command;
		} else {
			ApplyJumpCommand( command, chase, false );
		}
		return true;
	}
	const idAnimBlend *legs		= animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const int		   wallSide = spawnArgs.GetInt( "wallRunSide" );
	if ( charge == 225 && wallSide && WallRunSide( *legs ) == wallSide &&
		 ( !physicsObj.OnGround( ) || legs->GetEndTime( ) - gameLocal.time > 300 ) ) {
		const bool released = JumpOffRunningWall( wallSide, *legs );
		if ( chase && delayChase ) {
			spawnArgs.SetInt( "jumpChaseDebounce", gameLocal.time + 2000 + JediRandomInt( 3001 ) );
		}
		return released;
	}

	if ( !chase && !physicsObj.OnGround( ) ) {
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_JUMP t=%d actor=%s request=evasion charge=%d safe=0 reason=airborne\n",
							  gameLocal.time, GetName( ), charge );
		}
		return false;
	}

	// PM_CheckJump excludes special jump legs before starting another Force jump.
	static const char *const specialJumps[] = {
		"BOTH_WALL_RUN_RIGHT",	 "BOTH_WALL_RUN_RIGHT_STOP", "BOTH_WALL_RUN_RIGHT_FLIP",
		"BOTH_WALL_RUN_LEFT",	 "BOTH_WALL_RUN_LEFT_STOP",	 "BOTH_WALL_RUN_LEFT_FLIP",
		"BOTH_WALL_FLIP_RIGHT",	 "BOTH_WALL_FLIP_LEFT",		 "BOTH_FLIP_BACK1",
		"BOTH_FLIP_BACK2",		 "BOTH_FLIP_BACK3",			 "BOTH_WALL_FLIP_BACK1",
		"BOTH_BUTTERFLY_LEFT",	 "BOTH_BUTTERFLY_RIGHT",	 "BOTH_FJSS_TR_BL",
		"BOTH_FJSS_TL_BR",		 "BOTH_FORCELEAP2_T__B_",	 "BOTH_JUMPFLIPSLASHDOWN1",
		"BOTH_JUMPFLIPSTABDOWN", "BOTH_ARIAL_LEFT",			 "BOTH_ARIAL_RIGHT",
		"BOTH_ARIAL_F1",		 "BOTH_CARTWHEEL_LEFT",		 "BOTH_CARTWHEEL_RIGHT" };
	if ( !legs->IsDone( gameLocal.time ) ) {
		for ( const char *clip : specialJumps ) {
			if ( idStr::Icmp( legs->AnimFullName( ), clip ) == 0 ) {
				if ( DebugActions( ) ) {
					gameLocal.Printf( "DUEL_JUMP t=%d actor=%s request=%s charge=%d safe=0 reason=special_jump\n",
									  gameLocal.time, GetName( ), chase ? "pursuit" : "evasion", charge );
				}
				return false;
			}
		}
	}

	// Chase supplies forward/up. Evasion uses its requested movement, independent of drift velocity.
	int forward = chase ? 1 : 0;
	int right	= 0;
	if ( !chase ) {
		idVec3 wish = horizontal == vec3_zero && move.fl.moving ? move.moveDest - physics->GetOrigin( ) : horizontal;
		wish.z		= 0.0f;
		wish.Normalize( );
		forward = int( 127.0f * ( wish * viewAxis[ 0 ] ) );
		right	= int( -127.0f * ( wish * viewAxis[ 1 ] ) );
	}
	idVec3 launch = physics->GetLinearVelocity( ) + horizontal;
	if ( chase || charge == 225 ) {
		launch.z = charge;
	} else {
		// NPCs bypass WP_ForcePowerDrain in both campaigns.
		if ( !jkx::ChargedJumpReadySP( spawnArgs.GetInt( "force_jump_level", "3" ), physicsObj.OnGround( ),
									   saberMoves.Paired( ), health ) ) {
			return false;
		}
		launch = physics->GetLinearVelocity( ) - viewAxis[ 1 ] * jkx::ChargedJumpRight( forward, right );
		launch.z += charge;
	}
	const char *reason;
	const bool safe = chase ? JumpTrajectoryClear( launch, landingTarget, reason ) : EvasionJumpClear( launch, reason );
	const char *flip = NULL;
	if ( safe && charge == 225 && saberMoves.Committed( ) && gameLocal.time - saberMoves.StartTime( ) < 500 &&
		 ( saberMoves.Phase( ) == jkxSaberMoveController::PHASE_STRIKE ||
		   saberMoves.Phase( ) == jkxSaberMoveController::PHASE_TRANSITION ) &&
		 !saberMoves.FullBody( saberMoves.Current( ), saberAnimLevel ) && GetEnemy( ) != NULL &&
		 animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) ==
			 GetAnim( ANIMCHANNEL_TORSO, saberMoves.Clip( saberMoves.Current( ), saberAnimLevel ) ) ) {
		const idVec3 forward = idAngles( 0.0f, viewAxis[ 0 ].ToYaw( ), 0.0f ).ToForward( );
		idVec3		 velocity;
		if ( CanFlipOver( *GetEnemy( ), forward ) ) {
			flip = jkx::FlipOverAttack( *this, *GetEnemy( ), forward, velocity );
		} else if ( CanStrongJump( true, chase || move.moveCommand == MOVE_TO_ENEMY || horizontal * forward > 0.0f ) ) {
			flip = jkx::StrongJumpAttack( forward, velocity );
		}
		if ( flip != NULL ) {
			const char *flipReason;
			if ( JumpTrajectoryClear( velocity, GetEnemy( ), flipReason, 0.5f ) &&
				 StartPhase( FLIP_ATTACK, flip, false, false, saberMoves.Special( flip ),
							 jkxSaberMoveController::JUMP_ATTACK ) ) {
				launch = velocity;
				spawnArgs.SetBool( "slowMoFall", true );
			} else {
				flip = NULL;
			}
		}
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_JUMP t=%d actor=%s request=%s charge=%d safe=%d reason=%s\n", gameLocal.time,
						  GetName( ), chase ? "pursuit" : "evasion", charge, int( safe ), reason );
	}
	if ( delayChase ) {
		spawnArgs.SetInt( "jumpChaseDebounce", gameLocal.time + 2000 + JediRandomInt( 3001 ) );
	}
	if ( !safe ) {
		return false;
	}
	const jumpCommand_t command = { launch, forward, right, charge };
	if ( combatJump && !chase && !flip ) {
		*combatJump = command;
		return true;
	}
	ApplyJumpCommand( command, chase, flip != NULL );
	return true;
}

void jkxJedi::ApplyJumpCommand( const jumpCommand_t &command, bool chase, bool specialAttack ) {
	// A deferred evasion can lose support or enter a lock during combat arbitration.
	if ( command.charge != 225 && !jkx::ChargedJumpReadySP( spawnArgs.GetInt( "force_jump_level", "3" ),
															physicsObj.OnGround( ), saberMoves.Paired( ), health ) ) {
		return;
	}
	GetPhysics( )->SetLinearVelocity( command.velocity );
	spawnArgs.SetBool( "duelJumping", true );
	if ( command.charge == 225 && GetPhysics( )->GetGravity( ).z >= 0.0f ) {
		const char *clip = "BOTH_FORCEJUMP1";
		const int	anim = GetAnim( ANIMCHANNEL_LEGS, clip );
		if ( anim ) {
			SetAnimState( ANIMCHANNEL_LEGS, "Legs_JediJump", 0 );
			animator.PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, 0 );
			spawnArgs.Set( "jumpLegs", clip );
		}
		spawnArgs.SetFloat( "jumpStartHeight", 0.0f );
		spawnArgs.Delete( "jumpLanding" );
		int length = 0;
		if ( !IsSpeaking( ) ) {
			StartSound( "snd_jump", SND_CHANNEL_ANY, 0, false, &length );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_ZERO_G_RELEASE t=%d actor=%s legs=%s velocity=%s sound=%d\n", gameLocal.time,
							  GetName( ), animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ),
							  GetPhysics( )->GetLinearVelocity( ).ToString( 2 ), length );
		}
		return;
	}
	const idAnimBlend *legs		 = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const bool special	 = CombatPhase( ) == FLIP_ATTACK || CombatPhase( ) == BUTTERFLY || LateralEvasionActive( ) ||
						   idStr::Icmpn( legs->AnimFullName( ), "BOTH_WALL_", 10 ) == 0;
	const bool gettingUp = idStr::Icmpn( legs->AnimFullName( ), "BOTH_GETUP", 10 ) == 0 ||
						   idStr::Icmpn( legs->AnimFullName( ), "BOTH_FORCE_GETUP", 16 ) == 0;
	if ( !specialAttack && !aifl.scripted && ( command.charge != 225 || ( !special && !gettingUp ) ) ) {
		PlayJumpTakeoff( command.forward, command.right, command.charge != 225 );
	}
	if ( !chase || specialAttack ) {
		jkx::PlayForceCue( *this, "snd_jump" );
	}
}

jk2::lockInput_t jkxJedi::LockInput( int remaining, bool held ) const {
	const char *npcClass = spawnArgs.GetString( "npc_class", GetEntityDefName( ) );
	const bool	heavy	 = !idStr::Icmp( npcClass, "desann" ) ||
						   ( AcademyBehavior( ) && !idStr::Icmp( spawnArgs.GetString( "npc_type" ), "yoda" ) );
	const bool	skilled =
		!idStr::Icmp( npcClass, "tavion" ) ||
		( AcademyBehavior( ) && ( !idStr::Icmp( npcClass, "shadowtrooper" ) || !idStr::Icmp( npcClass, "alora" ) ||
								  ( !idStr::Icmp( npcClass, "kyle" ) && ( spawnArgs.GetInt( "spawnflags" ) & 1 ) ) ) );
	return jk2::JediLockInput( remaining, spawnArgs.GetInt( "force_push_level" ), held, Rank( ),
							   idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ), heavy, skilled, JediRandomInt, []( ) {
								   return gameLocal.random.RandomFloat( );
							   } );
}

bool jkxJedi::PushLockOpponent( idActor &opponent ) {
	return spawnArgs.GetInt( "forcePower", "100" ) >= forceMoves[ FORCE_PUSH ].energyRequired &&
		   StartForcePower( FORCE_PUSH, opponent, spawnArgs.GetInt( "force_push_level" ) );
}

void jkxJedi::RequestEvasionPush( idActor &opponent ) {
	const int level = spawnArgs.GetInt( "force_push_level" );
	if ( level > 0 && CombatPhase( ) == READY &&
		 spawnArgs.GetInt( "forcePower", "100" ) >= forceMoves[ FORCE_PUSH ].energyRequired &&
		 ForceTrace( opponent, forceMoves[ FORCE_PUSH ].maxRange ) ) {
		StartForcePower( FORCE_PUSH, opponent, level );
	}
}

bool jkxJedi::EvasionSaber( idActor &opponent, bool attacking ) {
	idVec3 throwPosition  = vec3_zero;
	idVec3 throwDirection = vec3_zero;
	bool   shootingLightning = false;
	bool   throwingSaber	 = false;
	if ( opponent.IsType( idPlayer::Type ) ) {
		shootingLightning = opponent.spawnArgs.GetInt( "force_lightning_until" ) > gameLocal.time;
	} else if ( opponent.IsType( jkxJedi::Type ) ) {
		const phase_t phase = static_cast<jkxJedi &>( opponent ).CombatPhase( );
		shootingLightning =
			phase == FORCE_CAST && opponent.spawnArgs.GetInt( "npc_force_channel", "-1" ) == FORCE_LIGHTNING;
	}
	throwingSaber	  = ReadLitThrow( opponent, throwPosition, throwDirection, false );
	const bool ranged = shootingLightning || throwingSaber;
	if ( JediRandomInt( 101 ) >= ( shootingLightning ? 50 : attacking ? 90 : 30 ) ) {
		return false;
	}
	idVec3 dirEnemyToMe = GetPhysics( )->GetOrigin( ) - opponent.GetPhysics( )->GetOrigin( );
	dirEnemyToMe.Normalize( );
	const float reach = JediPredictionReach( *this, AcademyBehavior( ), CultistDestroyer( ), MaxBladeLength( ) );
	const jkx::jediEnemyInfo_t info	   = jkx::JediEnemyInfo( *this, opponent, reach );
	idVec3					   heading = info.moveDirection;
	const bool				   moving  = info.speed > 0.0f;
	if ( !moving || ranged ) {
		idVec3 eye;
		idMat3 axes;
		opponent.GetViewPos( eye, axes );
		heading = axes[ 0 ];
	}
	if ( 0.25f + JediRandomInt( 32768 ) * ( 0.75f / 32768.0f ) >= heading * dirEnemyToMe ) {
		return false;
	}
	const int	aggression = spawnArgs.GetInt( "aggression", "3" );
	const idVec3 &enemyDirection = info.direction;
	const float	  distance		 = static_cast<int>( info.distance );
	int			whichDefense = 100;
	if ( WeaponBusy( ) || SaberInFlight( ) ) {
		if ( JediRandomInt( 11 ) < aggression ) {
			return false;
		}
	} else if ( !shootingLightning ) {
		whichDefense = 0;
		if ( throwingSaber ) {
			idVec3		saberDirToMe = GetPhysics( )->GetOrigin( ) - throwPosition;
			const float saberDist	 = saberDirToMe.Normalize( );
			if ( JediRandomInt( 4 ) == 0 ) {
				Aggression( 1 );
			}
			if ( throwDirection * saberDirToMe > 0.5f ) {
				if ( saberDist < 100.0f ) {
					whichDefense = 3 + JediRandomInt( 4 );
				} else if ( saberDist < 200.0f ) {
					whichDefense = JediRandomInt( 9 );
				}
			}
		}
		if ( whichDefense == 0 && ( distance > 80.0f || !( attacking || throwingSaber ) ) ) {
			if ( !moving || JediRandomInt( 11 ) < aggression ) {
				return false;
			}
			whichDefense = 100;
		} else if ( whichDefense == 0 ) {
			const idAngles view( lookAng.pitch, move.current_yaw, 0.0f );
			const float	   facing = view.ToForward( ) * enemyDirection;
			whichDefense		  = jk2::JediCloseDefense( JediRandomInt, facing, distance, aggression );
			if ( DebugActions( ) ) {
				gameLocal.Printf(
					"DUEL_CLOSE_DEFENSE t=%d actor=%s facing=%.5f reach=%.4f aggression=%d choice=%d grounded=%d\n",
					gameLocal.time, GetName( ), facing, distance, aggression, whichDefense,
					int( physicsObj.OnGround( ) ) );
			}
		}
	}
	const jk2::jediRank_t rank = Rank( );
	spawnArgs.SetInt( "taunting", 0 );
	spawnArgs.SetInt( "walking", 0 );
	if ( whichDefense <= 3 ) {
		if ( AcademyBehavior( ) && DecideKickJK3( opponent, true ) ) {
			return false;
		}
		if ( ( rank == jk2::RANK_ENSIGN || rank > jk2::RANK_LT_JG ) &&
			 !jk2::JediTimerActive( spawnArgs.GetInt( "parryTime" ), gameLocal.time ) ) {
			RequestEvasionPush( opponent );
		}
		return false;
	}
	if ( whichDefense <= 12 ) {
		return true;
	}
	const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const bool		   down = jk2::InKnockdown( *legs, gameLocal.time );
	const bool		   acrobat =
		!down && !spawnArgs.GetBool( "no_acrobatics" ) && ( rank == jk2::RANK_CREWMAN || rank > jk2::RANK_LT_JG ) &&
		jkx::JediCanAcrobatSP( AcademyBehavior( ), gameLocal.time < spawnArgs.GetInt( "force_rage_until" ),
							   spawnArgs.GetInt( "force_rage_recovery" ), gameLocal.time );
	if ( JediRandomInt( 6 ) != 0 ) {
		const int right = RequestStrafe( opponent, spawnArgs.GetInt( "duel_forwardmove" ), false );
		if ( right != 0 ) {
			if ( acrobat && JediRandomInt( 6 ) == 0 ) {
				JumpWithClearance( 320, viewAxis[ 1 ] * ( right < 0 ? 100.0f : -100.0f ), false );
			}
			return false;
		}
	}
	if ( AcademyBehavior( ) && DecideKickJK3( opponent, false ) ) {
		return false;
	}
	const jk2::jediEvade_t fallback = jk2::JediFailedStrafe(
		JediRandomInt, shootingLightning, throwingSaber, distance, attacking, spawnArgs.GetInt( "aggression", "3" ),
		!jk2::JediTimerActive( spawnArgs.GetInt( "parryTime" ), gameLocal.time ),
		rank == jk2::RANK_ENSIGN || rank > jk2::RANK_LT_JG, acrobat );
	if ( fallback == jk2::jediEvade_t::PUSH ) {
		RequestEvasionPush( opponent );
	} else if ( fallback == jk2::jediEvade_t::JUMP ) {
		const jk2::jediJumpGuard_t intent = jk2::JediJumpGuard( JediRandomInt );
		spawnArgs.SetInt( "jumpChaseDebounce", gameLocal.time + intent.chaseDelay );
		const bool jumped =
			JumpWithClearance( 480, viewAxis[ 0 ] * ( intent.forward > 0 ? 100.0f : -100.0f ), false, false );
		const jkx::saberMoveName_t guard	= intent.lowerRight ? jkx::LS_PARRY_LR : jkx::LS_PARRY_LL;
		const bool				   accepted = StartMove( guard, jkxSaberMoveController::PREDICTED_GUARD );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_JUMP_GUARD t=%d actor=%s forward=%d delay=%d jumped=%d move=%d accepted=%d\n",
							  gameLocal.time, GetName( ), intent.forward, intent.chaseDelay, int( jumped ),
							  int( guard ), int( accepted ) );
		}
	}
	return fallback == jk2::jediEvade_t::BLOCK;
}

bool jkxJedi::CanGuardHeldBlade( ) const {
	// Rosh cannot guard while the twins save him, even before the first healing pulse.
	if ( AcademyBehavior( ) && spawnArgs.GetBool( "darkRosh" ) &&
		 ( ( health == 1 && RoshPartner( *this, true ) ) || jkx::ForceInvincibleSP( spawnArgs, gameLocal.time ) ) ) {
		return false;
	}
	const phase_t phase = CombatPhase( );
	return !SaberUnavailable( ) && !aifl.scripted && !cinematic && !gameLocal.inCinematic && !IsHidden( ) &&
		   gameLocal.time >= spawnArgs.GetInt( "force_grip_until" ) &&
		   gameLocal.time >= spawnArgs.GetInt( "saber_stagger_until" ) &&
		   ( phase == READY || phase == GUARD || phase == TRANSITION || phase == RECOVER ||
			 ( QuickReactions( ) && ( phase == WINDUP || phase == STRIKE ) ) );
}

bool jkxJedi::PlayBladeReaction( jkx::saberMoveName_t move, bool broken ) {
	if ( !StartMove( move, jkxSaberMoveController::BLADE_CONTACT ) ) {
		return false;
	}
	RecordSaberEvent( broken || ( move >= jkx::LS_B1_BR && move <= jkx::LS_B1_BL ) ? jk2::SEF_BLOCKED
																				   : jk2::SEF_PARRIED );
	counter = !broken && CanCounter( move );
	if ( !broken ) {
		spawnArgs.SetInt( "parryTime", 0 );
	}
	nextAttack = gameLocal.time;
	return true;
}

bool jkxJedi::TrySaberMeleeParry( idActor &attacker, const idVec3 &start, const idVec3 &contact ) {
	if ( SaberInFlight( ) || gameLocal.time < spawnArgs.GetInt( "force_grip_until" ) ) {
		return false;
	}
	idVec3	   guard;
	idVec3	   crossing;
	trace_t	   solid;
	const bool quickReaction = CombatPhase( ) == TRANSITION || CombatPhase( ) == RECOVER ||
							   ( QuickReactions( ) && ( CombatPhase( ) == WINDUP || CombatPhase( ) == STRIKE ) );
	if ( ( CombatPhase( ) != READY && CombatPhase( ) != GUARD && !quickReaction ) || !ReadBlade( guard, solid ) ||
		 !jkx::SaberIntercepts( start, contact, guard, solid.endpos, jkx::SaberContactTolerance( ), &crossing ) ) {
		return false;
	}
	const bool	broken = jkx::BreaksOrdinaryGuard( attacker, *this );
	const bool	recoil				= !broken && CombatPhase( ) == STRIKE;
	const idStr clip				= recoil ? saberMoves.Clip( saberMoves.Bounce( ), saberAnimLevel ).c_str( )
											 : jkx::MeleeParryClip( *this, viewAxis[ 0 ].ToYaw( ), crossing, broken );
	idVec3		source				= attacker.GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( );
	source.z						= 0.0f;
	const jkx::saberMoveName_t move = recoil ? saberMoves.Bounce( ) : saberMoves.Defense( clip, broken, false );
	if ( saberMoves.Blocking( ) == jkx::BLK_NO || health <= 0 || IsHidden( ) || gameLocal.inCinematic || cinematic ||
		 AreAllies( *this, attacker ) || !spawnArgs.GetBool( "saber_active" ) ||
		 gameLocal.time < spawnArgs.GetInt( "saber_stagger_until" ) || source.Normalize( ) == 0.0f ||
		 viewAxis[ 0 ] * source <= 0.2f || move == jkx::LS_NONE ||
		 !StartPhase( recoil ? ATTACK_BOUNCE : RECOVER, clip, false, false, move,
					  jkxSaberMoveController::BLADE_CONTACT ) ) {
		return false;
	}
	StartSound( "snd_saber_block", SND_CHANNEL_WEAPON, 0, false, NULL );
	if ( !broken ) {
		attacker.spawnArgs.SetInt( "saber_stagger_until", gameLocal.time + jkx::SABER_STAGGER_MSEC );
	}
	if ( jkx::LogEnabled( d_weapon, 2 ) ) {
		gameLocal.Printf( "JKX_SABER_%s %s %s %d %d\n", broken ? "GUARD_BREAK" : "PARRY", GetName( ),
						  attacker.GetName( ), saberMoves.EndTime( ),
						  attacker.spawnArgs.GetInt( "saber_stagger_until" ) );
	}
	jkx::BladeClashEffect( crossing );
	RecordSaberEvent( broken || recoil ? jk2::SEF_BLOCKED : jk2::SEF_PARRIED );
	counter = !broken && !recoil && CanCounter( saberMoves.Current( ) );
	if ( !broken ) {
		spawnArgs.SetInt( "parryTime", 0 );
	}
	nextAttack = gameLocal.time;
	return !broken;
}

// Jedi_DodgeEvasion and G_GetHitLocFromSurfName (MOD_UNKNOWN).
static bool ShotDodgePoseSP( jkxNPC &target, const idVec3 &start, const idVec3 &end, const char *&surface,
							 const char *&clip, bool &low ) {
	const int	  now  = gameLocal.time;
	const idDict &args = target.spawnArgs;
	if ( target.health <= 0 || !target.GetPhysics( )->HasGroundContacts( ) ||
		 !jkx::JediDodgeReadySP( now, args.GetInt( "dodgeMoveUntil" ), args.GetInt( "damageMoveUntil" ),
								 args.GetInt( "scriptVelocityUntil" ) ) ||
		 target.GetModelDefHandle( ) < 0 ) {
		return false;
	}
	modelTrace_t hit;
	if ( !gameRenderWorld->ModelTrace( hit, target.GetModelDefHandle( ), start, end, 0.0f ) || !hit.surfaceName ) {
		return false;
	}
	surface								  = hit.surfaceName;
	clip								  = NULL;
	low									  = !idStr::Cmpn( surface, "hips", 4 ) || !idStr::Cmpn( surface, "r_leg", 5 ) ||
											!idStr::Cmpn( surface, "l_leg", 5 );
	static const char *const dodgeClips[] = { "BOTH_DODGE_FL", "BOTH_DODGE_FR", "BOTH_DODGE_BL",
											  "BOTH_DODGE_BR", "BOTH_DODGE_L",	"BOTH_DODGE_R" };
	if ( !idStr::Cmpn( surface, "torso", 5 ) ) {
		idVec3				chest = target.GetPhysics( )->GetOrigin( );
		idMat3				axis  = target.viewAxis;
		idVec3				jointOrigin;
		idMat3				jointAxis;
		const jointHandle_t joint = target.GetAnimator( )->GetJointHandle( "thoracic" );
		if ( joint != INVALID_JOINT && target.GetJointWorldTransform( joint, now, jointOrigin, jointAxis ) ) {
			chest = jointOrigin;
			axis  = ( -jointAxis[ 2 ] ).ToAngles( ).ToMat3( );
		}
		const idVec3 delta = hit.point - chest;
		const float	 side  = delta * -axis[ 1 ];
		const bool	 front = delta * axis[ 0 ] > 0.0f;
		if ( delta * axis[ 2 ] < -10.0f ) {
			low = true;
		} else if ( side > 4.0f ) {
			clip = "BOTH_DODGE_L";
		} else if ( side < -4.0f ) {
			clip = "BOTH_DODGE_R";
		} else if ( side > 2.0f ) {
			clip = front ? "BOTH_DODGE_BL" : "BOTH_DODGE_FL";
		} else if ( side < -2.0f ) {
			clip = front ? "BOTH_DODGE_BR" : "BOTH_DODGE_FR";
		} else {
			clip = dodgeClips[ JediRandomInt( 6 ) ];
		}
	} else if ( !idStr::Cmpn( surface, "head", 4 ) ) {
		clip = dodgeClips[ JediRandomInt( 4 ) ];
	} else if ( !idStr::Cmpn( surface, "r_arm", 5 ) || !idStr::Cmpn( surface, "r_hand", 6 ) ||
				!idStr::Cmpn( surface, "w_", 2 ) ) {
		clip = "BOTH_DODGE_L";
	} else if ( !idStr::Cmpn( surface, "l_arm", 5 ) || !idStr::Cmpn( surface, "l_hand", 6 ) ) {
		clip = "BOTH_DODGE_R";
	}
	return low || clip;
}

bool jkxJedi::DodgeShotSP( idEntity &target, idEntity &shooter, const idVec3 &start, const idVec3 &end ) {
	if ( gameLocal.isMultiplayer || !target.IsType( jkxNPC::Type ) ) {
		return false;
	}
	jkxNPC	  &npc	   = static_cast<jkxNPC &>( target );
	const bool academy = npc.GetGameTitle( ) == jkx::GAME_JK3;
	const bool boba	   = jkx::ForceClass( npc, "bobafett" );
	if ( !jkx::JediShotTargetSP( academy, jkxWeaponFire::Equipped( npc ) == jkx::weapon_t::WP_SABER, boba,
								 jkx::ForceClass( npc, "reborn" ) ) ) {
		return false;
	}
	if ( npc.IsType( jkxJedi::Type ) ) {
		return static_cast<jkxJedi &>( npc ).DodgeEvasion( shooter, start, end );
	}
	// Academy dispatches Boba through the trooper, not the saber controller.
	const char *surface;
	const char *clip;
	bool		low;
	if ( !ShotDodgePoseSP( npc, start, end, surface, clip, low ) ) {
		return false;
	}
	const int now = gameLocal.time;
	if ( !npc.GetEnemy( ) && npc.ValidOpponentSP( &shooter ) ) {
		npc.SetEnemy( &shooter );
	}
	if ( low ) {
		if ( npc.spawnArgs.GetBool( "no_acrobatics" ) ||
			 jk2::InKnockdown( *npc.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS ), now ) ||
			 now < npc.spawnArgs.GetInt( "force_rage_until" ) || now < npc.spawnArgs.GetInt( "force_rage_recovery" ) ||
			 ( boba && !JediRandomInt( 2 ) ) ) {
			return false;
		}
		idVec3 velocity = npc.GetPhysics( )->GetLinearVelocity( );
		velocity.z += 280;
		npc.GetPhysics( )->SetLinearVelocity( velocity );
		return true;
	}
	idAnimator &rig	 = *npc.GetAnimator( );
	const int	anim = rig.GetAnim( clip );
	if ( !anim ) {
		return false;
	}
	rig.PlayAnim( ANIMCHANNEL_TORSO, anim, now, 0 );
	rig.SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, now, 0 );
	const int until = rig.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( );
	npc.spawnArgs.SetInt( "damageMoveUntil", until + 100 + JediRandomInt( 901 ) );
	npc.spawnArgs.SetInt( "force_speed_until", until );
	jkx::PlayForceCue( npc, "snd_speed" );
	return true;
}

bool jkxJedi::DodgeEvasion( idEntity &shooter, const idVec3 &start, const idVec3 &end ) {
	const int	now	  = gameLocal.time;
	const bool	saber = jkx::HasEquippedSaber( *this );
	const char *surface;
	const char *clip;
	bool		low;
	if ( !ShotDodgePoseSP( *this, start, end, surface, clip, low ) ) {
		return false;
	}
	if ( low ) {
		if ( !GetEnemy( ) && ( !AcademyBehavior( ) || ValidOpponentSP( &shooter ) ) ) {
			SetEnemy( &shooter );
		}
		if ( spawnArgs.GetBool( "no_acrobatics" ) || CombatPhase( ) == KNOCKDOWN || CombatPhase( ) == GETTING_UP ) {
			return false;
		}
		// DodgeEvasion checks recovery strictly after now, unlike the held
		// saber acrobatics test which waits through the deadline.
		if ( AcademyBehavior( ) &&
			 ( now < spawnArgs.GetInt( "force_rage_until" ) || now < spawnArgs.GetInt( "force_rage_recovery" ) ) ) {
			return false;
		}
	} else if ( !clip ) {
		return false;
	}
	const bool shortJump = low && AcademyBehavior( ) && !saber && jkx::ForceClass( *this, "reborn" );
	if ( !shortJump && CombatPhase( ) == FORCE_CAST && spawnArgs.GetInt( "npc_force_channel" ) == FORCE_GRIP ) {
		EndForceChannel( false );
	}
	if ( low ) {
		// The dodge is credited before movement safety consumes the jump request.
		JumpWithClearance( shortJump ? 280 : 320, vec3_zero, false, false );
	} else {
		if ( !StartPhase( RECOVER, clip ) ) {
			return false;
		}
		spawnArgs.SetInt( "dodgeMoveUntil", phaseEnd + 100 + JediRandomInt( 901 ) );
		spawnArgs.SetInt( "force_speed_until", phaseEnd );
		jkx::PlayForceCue( *this, "snd_speed" );
		if ( !GetEnemy( ) && ( !AcademyBehavior( ) || ValidOpponentSP( &shooter ) ) && SetEnemy( &shooter ) ) {
			Aggression( 10 );
		}
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_SHOT_DODGE t=%d actor=%s surface=%s action=%s\n", now, GetName( ), surface,
						  low ? "jump" : clip );
	}
	return true;
}

void jkxJedi::SaberStartMissileBlockCheck( ) {
	if ( aifl.scripted || cinematic || gameLocal.inCinematic || SaberInFlight( ) || CombatPhase( ) == FORCE_CAST ||
		 !jkx::MissilePoseAllowedSP( *this ) ) {
		return;
	}
	jkxBoltProjectile *incoming = jkxBoltProjectile::IncomingSP( *this, move.current_yaw );
	if ( incoming == NULL ) {
		return;
	}
	idEntity *shooter = incoming->GetOwner( );
	if ( !GetEnemy( ) && shooter && shooter->IsType( idActor::Type ) &&
		 static_cast<idActor *>( shooter )->team != team ) {
		SetEnemy( shooter );
	}
	idVec3 motion = incoming->GetPhysics( )->GetLinearVelocity( );
	motion.Normalize( );
	if ( SaberBlockAt( incoming->GetPhysics( )->GetOrigin( ), motion, 0.0f, true ) ) {
		IgniteBlade( GetEnemy( ), false );
	}
}

idAI::saberBoltContact_t jkxJedi::TrySaberBoltParry( idEntity *attacker, const trace_t &contact, const idVec3 &incoming,
													 idVec3 &outgoing, bool canReflect ) {
	if ( health <= 0 || IsHidden( ) ) {
		return saberBoltContact_t::MISS;
	}
	if ( GetEnemy( ) == NULL && attacker != NULL && attacker->IsType( idActor::Type ) &&
		 static_cast<idActor *>( attacker )->team != team && SetEnemy( attacker ) ) {
		ForceTacticalUpdate( );
	}
	if ( attacker != NULL && GetEnemy( ) == attacker && rangedThreat.GetEntity( ) != attacker ) {
		rangedThreat = attacker;
		if ( jkx::LogEnabled( d_ai, 2 ) ) {
			gameLocal.Printf( "JKX_DUELIST_BOLT_ALERT %s %s\n", GetName( ), attacker->GetName( ) );
		}
	}
	const float reflectCone = 0.2f; // Outcast's SABER_REFLECT_MISSILE_CONE.
	if ( !spawnArgs.GetBool( "saber_active" ) || SaberInFlight( ) ) {
		return saberBoltContact_t::MISS;
	}
	if ( DebugActions( ) && contact.c.contents == jkxSaberMoveController::HELD_GUARD_CONTENTS ) {
		const float gap = GetPhysics( )->GetAbsBounds( ).ShortestDistance( contact.endpos );
		gameLocal.Printf( "JEDI_BLADE_IMPACT t=%d actor=%s move=%d bodyGap=%.2f\n", gameLocal.time, GetName( ),
						  int( saberMoves.Current( ) ), gap );
	}
	const jkx::saberMoveName_t reflect = jkx::MissileBlockSP( *this, contact.endpos, move.current_yaw );
	if ( CombatPhase( ) == READY && !aifl.scripted && GetEnemy( ) != NULL && viewAxis[ 0 ] * -incoming > reflectCone &&
		 gameLocal.time >= spawnArgs.GetInt( "force_grip_until" ) && jkx::MissilePoseAllowedSP( *this ) &&
		 StartPhase( RECOVER, saberMoves.Clip( reflect, saberAnimLevel ), false, false, reflect,
					 jkxSaberMoveController::BOLT_CONTACT ) ) {
		spawnArgs.SetInt( "saberDefenseDebounce", gameLocal.time + ReCalcParryTime( jk2::jediDefense_t::PARRY, 0 ) );
	} else {
		if ( contact.c.contents != jkxSaberMoveController::HELD_GUARD_CONTENTS ) {
			return saberBoltContact_t::MISS;
		}
		if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET ) {
			idVec3 source = contact.endpos - jkx::OutcastActorOrigin( *this );
			source.Normalize( );
			canReflect = canReflect && viewAxis[ 0 ] * source > reflectCone;
		}
	}
	if ( contact.c.contents == jkxSaberMoveController::HELD_GUARD_CONTENTS && !gameLocal.isMultiplayer &&
		 GetGameTitle( ) != jkx::TITLE_UNSET ) {
		canReflect = canReflect && jkx::InGuardConeSP( *this, contact.endpos );
	}
	const int rank = spawnArgs.GetInt( "saber_defense" );
	if ( !canReflect || !jkx::ReflectBoltSP( *this, JediRandomInt, rank ) ) {
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_BOLT_NO_REFLECTION t=%d actor=%s rank=%d\n", gameLocal.time, GetName( ), rank );
		}
		return saberBoltContact_t::IMPACT;
	}
	outgoing = saberMoves.ReflectedBoltDirection( *this, GetEnemy( ), attacker, contact.endpos, incoming,
												  idAngles( lookAng.pitch, move.current_yaw, 0.0f ).ToForward( ), rank,
												  DebugActions( ) );
	StartSound( "snd_saber_block", SND_CHANNEL_WEAPON, 0, false, NULL );
	RecordSaberEvent( jk2::SEF_DEFLECTED );
	jkx::PlaySaberEntitySparks( contact, *this, incoming, false );
	return saberBoltContact_t::REFLECT;
}

void jkxJedi::UpdatePhase( jk2::jediAttack_t request ) {
	// The mission and the combat system may each request a full-body clip.
	// Once the script binds another clip, the previous blade sweep has ended.
	if ( aifl.scripted && saberMoves.Current( ) != jkx::LS_READY &&
		 idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimName( ),
					  saberMoves.Clip( saberMoves.Current( ), saberAnimLevel ) ) != 0 ) {
		saberMoves.Reset( );
		tactic		  = READY;
		saberMoves.ClearBladeHistory( );
		return;
	}
	if ( CombatPhase( ) == JUMP_CHASE ) {
		// Jedi_TryJump sets weaponTime to the torso animation timer at takeoff.
		if ( gameLocal.time >= phaseEnd ) {
			tactic = READY;
		}
		return;
	}
	// A disarmed Jedi must finish the broken parry before retrieving the hilt.
	if ( gameLocal.time < spawnArgs.GetInt( "cartwheelWeaponUntil" ) || CombatPhase( ) == READY ||
		 CombatPhase( ) == FORCE_CAST || ( SaberUnavailable( ) && !jkx::SaberInBrokenParry( saberMoves.Current( ) ) ) ||
		 ( saberMoves.Current( ) == jkx::LS_READY ? gameLocal.time < phaseEnd : saberMoves.Committed( ) ) ) {
		return;
	}
	if ( saberMoves.Current( ) != jkx::LS_READY ) {
		const bool				   attack = request != jk2::jediAttack_t::HOLD;
		const jkx::saberQuadrant_t from	  = jkx::saberMoveData[ saberMoves.Current( ) ].endQuad;
		jkx::saberMoveName_t	   intent = jkx::LS_NONE;
		if ( attack && ( CombatPhase( ) == STRIKE || CombatPhase( ) == ATTACK_BOUNCE || CombatPhase( ) == GUARD ||
						 saberMoves.Phase( ) == jkxSaberMoveController::PHASE_RETURN ) ) {
			intent = CombatPhase( ) == GUARD ? SaberAttackFromQuad( from ) : SaberAttackForMovement( );
		}
		const jkx::saberMoveName_t next = saberMoves.Successor( *this, attack, from, saberAnimLevel, intent, true );
		if ( next != jkx::LS_READY && StartMove( next ) ) {
			if ( attack ) {
				counter = false;
			}
			return;
		}
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_RECOVERY_END t=%d actor=%s move=%d end=%d request=%d\n", gameLocal.time, GetName( ),
						  int( saberMoves.Current( ) ), saberMoves.EndTime( ), int( request ) );
	}
	tactic = READY;
	saberMoves.Reset( );
}

bool jkxJedi::ForceTrace( const idActor &target, float range ) const {
	const idVec3 start = GetEyePosition( );
	const idVec3 end   = target.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	if ( ( end - start ).LengthSqr( ) > Square( range ) ) {
		return false;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, start, end, MASK_SHOT_BOUNDINGBOX, this );
	return trace.fraction >= 1.0f || gameLocal.GetTraceEntity( trace ) == &target;
}

#include "../jk3sp/ai/Disarm.inl"
#include "../jk3sp/ai/Force.inl"

bool jkxJedi::ForceBlockedSP( forcePower_t power ) {
	static const jkx::forceActionSP_t action[] = { jkx::forceActionSP_t::Push,		jkx::forceActionSP_t::Pull,
												   jkx::forceActionSP_t::Speed,		jkx::forceActionSP_t::Grip,
												   jkx::forceActionSP_t::Lightning, jkx::forceActionSP_t::Throw };
	static_assert( sizeof( action ) / sizeof( action[ 0 ] ) == FORCE_POWER_COUNT );
	return jkx::ForceStartBlockedSP( *this, action[ power ] );
}

bool jkxJedi::TryForcePower( bool &attackPressed ) {
	idEntity *enemy = GetEnemy( );
	if ( tactic == FORCE_CAST || SaberInFlight( ) || aifl.scripted || enemy == NULL || enemy->health <= 0 ||
		 enemy->IsHidden( ) || !enemy->IsType( idActor::Type ) || enemy->spawnArgs.GetBool( "force_immune" ) ||
		 gameLocal.time < spawnArgs.GetInt( "saber_stagger_until" ) ||
		 jk2::JediTimerActive( spawnArgs.GetInt( "taunting" ), gameLocal.time ) ||
		 spawnArgs.GetInt( "lock_won_enemy" ) == gameLocal.GetSpawnId( enemy ) ||
		 jkxSaberMoveController::IsPaired( enemy ) ) {
		return false;
	}
	idActor	   &target	 = *static_cast<idActor *>( enemy );
	const float reach	 = EnemyDistance( target );
	const bool	dontFire = spawnArgs.GetBool( "no_ranged_fire" );
	if ( jkx::AcademyForce( *this ) && JediForceJK3( target, reach ) ) {
		return true;
	}
	if ( !jk2::JediInPowerRange( reach, dontFire ) ) {
		return false;
	}
	const jk2::jediRank_t rank	 = Rank( );
	const int			  energy = spawnArgs.GetInt( "forcePower", "100" );
	const bool			  academy = AcademyBehavior( );
	const char			 *type	  = spawnArgs.GetString( "npc_type" );
	bool available[ FORCE_POWER_COUNT ];
	for ( int i = 0; i < FORCE_POWER_COUNT; ++i ) {
		const forceMove_t &power = forceMoves[ i ];
		available[ i ] =
			jkx::JediPowerCandidateSP( academy, energy, power.energyRequired, spawnArgs.GetInt( power.rankKey ),
									   academy && ForceBlockedSP( static_cast<forcePower_t>( i ) ) );
	}
	const idAngles direction = ( target.GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( ) ).ToAngles( );
	const bool	   gripFacing =
		!academy || jkx::JediGripFacingJK3( idMath::AngleNormalize180( direction.yaw - move.current_yaw ),
											idMath::AngleNormalize180( direction.pitch - lookAng.pitch ) );
	const bool	 speedActive = spawnArgs.GetInt( "force_speed_until" ) > gameLocal.time;
	const bool	 gripped	 = target.spawnArgs.GetInt( "force_grip_until" ) > gameLocal.time;
	const bool	 weaponBusy	 = WeaponBusy( );
	const bool	 inFlight	 = target.IsType( jkxJedi::Type ) ? static_cast<jkxJedi &>( target ).SaberInFlight( )
															  : target.spawnArgs.GetBool( "saber_inflight" );
	forcePower_t power = FORCE_SABER_THROW;
	const char	*rule;
	bool		 kylePull = false;
	if ( gripped ) {
		if ( !jkx::JediThrowOptionSP( academy, false, rank, available[ FORCE_SABER_THROW ] ) || JediRandomInt( 6 ) ) {
			return false;
		}
		rule = "gripped_enemy";
	} else if ( jk2::JediGripThrower( JediRandomInt, inFlight && target.spawnArgs.GetBool( "saber_active", "1" ),
									  !weaponBusy, energy >= forceMoves[ FORCE_GRIP ].energyRequired,
									  idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ), rank ) &&
				gripFacing ) {
		power = FORCE_GRIP;
		rule  = "enemy_throw";
	} else if ( academy && !inFlight && ForcedKylePull( *this, true ) && !JediRandomInt( 21 ) ) {
		// Kyle can take the saber before ordinary power selection. Unlike
		// an opportunistic Pull, this does not add duck or attack input.
		kylePull = true;
		power	 = FORCE_PULL;
		rule	 = "take_saber";
	} else if ( academy && spawnArgs.GetBool( "scepter" ) && OffhandHilt( ) && !JediRandomInt( 21 ) ) {
		StartSpecialJK3( "BOTH_SCEPTER_START", "sound/jk3/weapons/scepter/beam_warmup.wav", 200 );
		return true;
	} else {
		const int scale =
			academy ? jkx::JediPowerScaleJK3(
						  rank, idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ),
						  jkx::ForceClass( *this, "kyle" ) && ( spawnArgs.GetInt( "spawnflags" ) & 1 ),
						  target.IsType( idPlayer::Type ) && ( BossCharacterJK3( *this ) || IsShadowtrooper( ) ),
						  jkx::ForceClass( *this, "desann" ) || !idStr::Icmp( type, "yoda" ) )
					: spawnArgs.GetInt( "force_attack_chance_scale",
										va( "%d", jkx::JediPowerScale( rank, jkx::ForceClass( *this, "desann" ) ) ) );
		if ( !jk2::JediRangedOpportunity( JediRandomInt, reach, scale, dontFire,
										  jkxWeaponFire::Equipped( target ) == jkx::weapon_t::WP_SABER,
										  academy && !idStr::Icmp( type, "Yoda" ) ) ) {
			return false;
		}
		const bool handChoice = jk2::JediChooseHandPower( JediRandomInt, rank ) ||
								( academy && ( rank == jk2::RANK_ENSIGN || rank > jk2::RANK_LT_JG ) &&
								  jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_SABER );
		if ( handChoice ) {
			const int drain = idMath::ClampInt( 0, 3, spawnArgs.GetInt( "force_drain_level" ) );
			if ( available[ FORCE_PULL ] && JediRandomInt( 3 ) == 0 ) {
				power = FORCE_PULL;
			} else if ( available[ FORCE_LIGHTNING ] &&
						( ( academy && dontFire && idStr::Icmp( type, "cultist_lightning" ) ) ||
						  JediRandomInt( 2 ) != 0 ) ) {
				power = FORCE_LIGHTNING;
			} else if ( academy && health * 4 < spawnArgs.GetInt( "max_health", "100" ) * 3 &&
						JediRandomInt( drain + 1 ) > 1 && energy >= 1 &&
						!jkx::ForceStartBlockedSP( *this, jkx::forceActionSP_t::Drain ) &&
						( ( dontFire && idStr::Icmp( type, "cultist_drain" ) ) || JediRandomInt( 2 ) ) ) {
				const int until = gameLocal.time + 1000 +
								  JediRandomInt( 2001 + 500 * idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) );
				spawnArgs.SetInt( "draining", until );
				spawnArgs.SetInt( "attackDelay", until );
				return true;
			} else if ( available[ FORCE_GRIP ] && gripFacing ) {
				power = FORCE_GRIP;
			}
		}
		if ( power == FORCE_SABER_THROW && !jkx::JediThrowOptionSP( academy, handChoice, rank, available[ power ] ) ) {
			return true;
		}
		rule = "combat_distance";
	}
	if ( power == FORCE_GRIP ) {
		const int	now		= gameLocal.time;
		// Jedi_CombatDistance requests three seconds of grip input even if activation fails.
		spawnArgs.SetInt( "gripping", now + 3000 );
		spawnArgs.SetInt( "attackDelay", now + 3000 );
		const idStr teamKey = va( "jediSpeechDebounceTime%d", team );
		const int	event =
			jk2::JediGripTaunt( JediRandomInt, now, spawnArgs.GetInt( "chatter" ), spawnArgs.GetInt( "voice_next" ),
								gameLocal.world->spawnArgs.GetInt( teamKey.c_str( ) ) );
		if ( event ) {
			const int length = PlayNumberedVoice( "snd_taunt", event );
			spawnArgs.SetInt( "chatter", now + ( academy && spawnArgs.GetBool( "darkRosh" ) ? 6000 : 3000 ) );
			spawnArgs.SetInt( "voice_next", now + 3000 );
			gameLocal.world->spawnArgs.SetInt( teamKey.c_str( ), now + 3000 );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JEDI_GRIP_TAUNT t=%d actor=%s rule=%s event=%d until=%d sound=%d\n", now, GetName( ),
								  rule, event, now + 3000, length );
			}
		}
	}
	const forceMove_t &selected = forceMoves[ power ];
	const float		   distance = ( target.GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( ) ).Length( );
	const bool		   clear	= spawnArgs.GetInt( selected.rankKey ) > 0 && available[ power ] &&
								  !( power == FORCE_SABER_THROW && ( speedActive || heldSaberInWater ) ) &&
								  distance >= selected.minRange && distance <= selected.maxRange &&
								  ForceTrace( target, selected.maxRange );
	const bool started =
		clear && !( power == FORCE_SABER_THROW && dontFire ) && !( power == FORCE_GRIP && weaponBusy ) &&
		StartForcePower( power, target, idMath::ClampInt( 1, 3, spawnArgs.GetInt( selected.rankKey ) ) );
	if ( clear && power == FORCE_SABER_THROW && dontFire && DebugActions( ) ) {
		gameLocal.Printf( "DUEL_THROW_SUPPRESSED t=%d actor=%s\n", gameLocal.time, GetName( ) );
	}
	if ( power == FORCE_PULL && !kylePull ) {
		const int duckUntil = gameLocal.time + 3 * static_cast<int>( reach );
		spawnArgs.SetInt( "saberDuckUntil", duckUntil );
		attackPressed = JediRandomInt( 2 ) != 0;
		if ( !spawnArgs.GetBool( "no_acrobatics" ) && !move.fl.crouching ) {
			SetCombatPointCrouch( true );
			SetAnimState( ANIMCHANNEL_LEGS, "Legs_SaberDuck", 2 );
			PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 2 );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_PULL_INPUT t=%d actor=%s reach=%d duckUntil=%d attack=%d started=%d\n",
							  gameLocal.time, GetName( ), static_cast<int>( reach ), duckUntil, int( attackPressed ),
							  int( started ) );
		}
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_FORCE t=%d actor=%s rule=%s request=%s started=%d reach=%.1f weaponBusy=%d\n",
						  gameLocal.time, GetName( ), rule, selected.rankKey, int( started ), reach,
						  int( weaponBusy ) );
	}
	return !gripped;
}

int jkxJedi::LightningParryDelay( ) const {
	return ReCalcParryTime( jk2::jediDefense_t::PARRY, 0 );
}

bool jkxJedi::ResistLightning( ) {
	if ( health <= 0 || ( jkx::AcademyForce( *this )
							  ? !BossCharacterJK3( *this )
							  : ( !jkx::ForceClass( *this, "luke" ) && !jkx::ForceClass( *this, "desann" ) ) ) ) {
		return false;
	}
	const bool fullBody = ResistPoseUsesBothChannels( *this );
	StartPhase( RECOVER, "BOTH_RESISTPUSH", false, !fullBody );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_RESIST_POSE t=%d actor=%s both=%d\n", gameLocal.time, GetName( ), int( fullBody ) );
	}
	PlayDeflectSound( *this );
	return true;
}

bool jkxJedi::ResistPoseUsesBothChannels( idActor &actor ) {
	return actor.GetPhysics( )->HasGroundContacts( ) &&
		   !jkx::SpinFlipOrRollPose( actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) );
}

static bool RankedGrabDefender( const idActor &actor ) {
	// Legacy Outcast profiles such as rebornfencer carry the archetype in
	// their definition name. An explicit NPC class always takes precedence.
	const bool reborn = !jkx::AcademyForce( actor ) && !actor.spawnArgs.FindKey( "npc_class" ) &&
						!idStr::Icmpn( actor.GetEntityDefName( ), "reborn", 6 );
	return reborn || jkx::ForceClass( actor, "reborn" ) || jkx::ForceClass( actor, "shadowtrooper" ) ||
		   jkx::ForceClass( actor, "jedi" );
}

bool jkxJedi::RepelDrain( idActor &caster, int rank ) {
	// Raven excludes Alora from Drain's rank check, but includes her for Grip.
	if ( !jkx::CounterGrabSP( DeflectGrab( *this ), RankedGrabDefender( *this ), Rank( ) > jk2::RANK_CIVILIAN, rank,
							  true, WeaponBusy( ) ) ) {
		return false;
	}
	PlayDeflectSound( *this );
	PushGripCaster( caster );
	return true;
}

bool jkxJedi::BreakForceJK3( idActor &caster, bool drain, bool grab ) {
	const int push = spawnArgs.GetInt( "force_push_level" );
	if ( aifl.scripted || saberMoves.Paired( ) || ( !grab && !push ) ) {
		return false;
	}
	if ( grab ) {
		if ( CultistDestroyer( ) ||
			 ( !spawnArgs.GetBool( "saber_equipped" ) && !jkx::ForceClass( *this, "reborn" ) ) ) {
			return false;
		}
		bool known = push > 0 || spawnArgs.GetInt( "force_jump_level" ) > 0 || spawnArgs.GetInt( "saber_offense" ) > 0;
		for ( const forceMove_t &moveDef : forceMoves ) {
			known = known || spawnArgs.GetInt( moveDef.rankKey ) > 0;
		}
		for ( const jkx::campaignPowerDef_t &def : jkx::campaignPowers ) {
			known = known || spawnArgs.GetInt( def.level ) > 0;
		}
		if ( !known ) {
			return false;
		}
	}
	const int skill	  = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const int evasion = idMath::ClampInt( 0, 10, spawnArgs.GetInt( "evasion", "3" ) );
	if ( JediRandomInt( jkx::BreakForceBound( evasion, skill, drain, grab ) ) ) {
		return false;
	}
	// WP_ForceForceThrow temporarily grants rank one for a held escape only.
	const int lock = spawnArgs.GetInt( "twinWeaponLockUntil" );
	if ( lock > gameLocal.time ) {
		spawnArgs.Delete( "twinWeaponLockUntil" );
	}
	const bool pushed = push ? PushGripCaster( caster ) : StartForcePower( FORCE_PUSH, caster, 1 );
	if ( lock > gameLocal.time ) {
		spawnArgs.SetInt( "twinWeaponLockUntil", lock );
	}
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "FORCE_ESCAPE actor=%s drain=%d grab=%d push=%d t=%d\n", GetName( ), int( drain ),
						  int( grab ), int( pushed ), gameLocal.time );
	}
	return true;
}

bool jkxJedi::RepelGrip( idActor &caster, int gripRank ) {
	const bool academy = jkx::AcademyForce( *this );
	const bool always  = academy ? DeflectGrab( *this ) : jkx::ForceClass( *this, "desann" );
	const bool ranked  = RankedGrabDefender( *this ) ||
						 ( academy ? jkx::ForceClass( *this, "alora" )
								   : ( jkx::ForceClass( *this, "tavion" ) || jkx::ForceClass( *this, "luke" ) ) );
	if ( !jkx::CounterGrabSP( always, ranked, Rank( ) > jk2::RANK_CIVILIAN, gripRank, false, false ) ) {
		return false;
	}
	PlayDeflectSound( *this );
	const bool pushed = PushGripCaster( caster );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_GRIP_REPEL t=%d actor=%s caster=%s rank=%d pushed=%d\n", gameLocal.time, GetName( ),
						  caster.GetName( ), gripRank, int( pushed ) );
	}
	return true;
}

bool jkxJedi::PushGripCaster( idActor &caster ) {
	const int pushRank = spawnArgs.GetInt( "force_push_level" );
	return pushRank > 0 && !aifl.scripted && !saberMoves.Paired( ) &&
		   spawnArgs.GetInt( "forcePower", "100" ) >= forceMoves[ FORCE_PUSH ].energyRequired &&
		   StartForcePower( FORCE_PUSH, caster, pushRank );
}

bool jkxJedi::BreakGrip( idActor &caster ) {
	if ( jkx::AcademyForce( *this ) ) {
		return BreakForceJK3( caster, false, true );
	}
	if ( !spawnArgs.GetBool( "saber_equipped" ) || spawnArgs.GetInt( "force_push_level" ) <= 0 ) {
		return false;
	}
	const int evasion = idMath::ClampInt( 1, 5, spawnArgs.GetInt( "evasion", "3" ) );
	const int skill	  = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	if ( !jk2::JediBreakGrip( JediRandomInt, evasion, skill ) ) {
		return false;
	}
	const bool pushed = PushGripCaster( caster );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_GRIP_ESCAPE t=%d actor=%s caster=%s evasion=%d skill=%d pushed=%d\n", gameLocal.time,
						  GetName( ), caster.GetName( ), evasion, skill, int( pushed ) );
	}
	spawnArgs.SetBool( "gripEscapedByPush", pushed );
	return true;
}

void jkxJedi::HoldForceThrow( bool pull, bool torsoOnly ) {
	const int now = gameLocal.time;
	if ( !torsoOnly ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_ForceThrow", 0 );
		PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 2 );
		animator.SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, now, 0 );
	}
	const bool	speedActive = now < spawnArgs.GetInt( "force_speed_until" );
	const float timeScale	= cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( );
	phaseEnd				= now + jk2::ForceThrowHold( pull, speedActive, timeScale );
	spawnArgs.SetInt( "forcePushUntil", animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) + 500 );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_THROW_HOLD t=%d actor=%s pull=%d speed=%d scale=%.6f until=%d animEnd=%d\n", now,
						  GetName( ), int( pull ), int( speedActive ), timeScale, phaseEnd,
						  animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) );
	}
}

namespace jkx {
// PM_SaberCanInterruptMove protects a matching move, not an old controller
// identity left over after script or pain took the torso. Single kicks are
// interruptible even though the broader special-attack test includes them.
static bool CanInterruptResistJK3( const idAnimBlend &torso, const jkxSaberMoveController &moves, int style ) {
	const char			 *clip = torso.AnimFullName( );
	const saberMoveName_t move = moves.Current( );
	const bool kick = ( move >= LS_KICK_F && move <= LS_KICK_L ) || ( move >= LS_KICK_F_AIR && move <= LS_KICK_L_AIR );
	if ( !kick && move != LS_JUMPATTACK_ARIAL_LEFT && move != LS_JUMPATTACK_ARIAL_RIGHT &&
		 moves.Phase( ) != jkxSaberMoveController::PHASE_NONE &&
		 moves.Phase( ) != jkxSaberMoveController::PHASE_RETURN &&
		 !idStr::Icmp( clip, jkxSaberMoveController::Clip( move, style ) ) ) {
		return false;
	}
	static const char *const singleKicks[] = { "BOTH_A7_KICK_F",	 "BOTH_A7_KICK_B",	   "BOTH_A7_KICK_L",
											   "BOTH_A7_KICK_R",	 "BOTH_A7_KICK_F_AIR", "BOTH_A7_KICK_B_AIR",
											   "BOTH_A7_KICK_L_AIR", "BOTH_A7_KICK_R_AIR" };
	for ( const char *name : singleKicks ) {
		if ( !idStr::Icmp( clip, name ) ) {
			return true;
		}
	}
	return !SpecialAttackForVariant( clip, gameVariant_t::JK3SP );
}
}


// ForceThrow gives the human defender a counter before testing the ordinary shove.
bool jkxJedi::PlayerResistsThrow( idPlayer &player, bool pull, int rank ) {
	const int		   now	 = gameLocal.time;
	const idAnimBlend &legs	 = *player.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const bool		   saber = player.weapon && player.weapon->IsType( jkxWeaponSaber::Type );
	const bool		   academy = jkx::AcademyForce( player );
	const int		   absorb  = jkx::ActiveRank( player, jkx::campaignPower_t::Absorb );
	const float		   facing =
		jkx::ForceFacingSP( jkx::OutcastActorOrigin( *this ) - player.GetEyePosition( ), player.viewAngles );
	const bool noResist = ForcedKylePull( *this, pull );
	if ( absorb ) {
		jkx::AbsorbConversion( player, rank, jkx::ThrowAbsorbCostJK3( rank ) );
	}
	if ( noResist || player.health <= 0 ) {
		return false;
	}
	if ( jkx::AbsorbCountersThrowJK3( absorb, facing ) ) {
		// At master rank, the incoming power disappears without a reaction.
		if ( absorb == 3 ) {
			return true;
		}
	} else {
		const bool boss = jkx::ForceClass( *this, "desann" ) ||
						  ( AcademyBehavior( ) && !idStr::Icmp( spawnArgs.GetString( "npc_type" ), "yoda" ) );
		if ( ( academy && jkx::BusyResistingThrowJK3( now, player.spawnArgs.GetInt( "force_rage_recovery" ),
													  player.spawnArgs.GetInt( "force_drain_target" ) != 0 ) ) ||
			 player.spawnArgs.GetInt( "force_grip_target" ) != 0 || ( boss && JediRandomInt( 3 ) != 0 ) ||
			 !player.GetPhysics( )->HasGroundContacts( ) || jk2::InKnockdown( legs, now ) ||
			 jkxSaberMoveController::IsPaired( &player ) ||
			 ( !saber && idStr::Icmp( player.spawnArgs.GetString( va( "def_weapon%d", player.GetCurrentWeapon( ) ) ),
									  "weapon_fists" ) != 0 ) ) {
			return false;
		}
		int weaponEnd = player.spawnArgs.GetInt( "force_weapon_until" );
		if ( saber ) {
			weaponEnd = Max( weaponEnd, static_cast<jkxWeaponSaber *>( player.weapon )->HeldMoves( ).EndTime( ) );
		}
		if ( weaponEnd - now >= now ) {
			return false;
		}
		const int defense = player.spawnArgs.GetInt( pull ? "force_pull_level" : "force_push_level" );
		if ( player.spawnArgs.GetInt( "forcePushUntil" ) <= now &&
			 JediRandomInt( Max( 1, ( defense - rank ) * 2 + 2 ) ) == 0 ) {
			return false;
		}
		if ( facing <= 0.3f ) {
			return false;
		}
	}
	return PlayPlayerThrowResistance( *this, player, pull, rank );
}

bool jkxJedi::PlayPlayerThrowResistance( idActor &caster, idPlayer &player, bool pull, int rank ) {
	const int  now	   = gameLocal.time;
	const bool academy = jkx::AcademyForce( player );
	const bool saber   = player.weapon && player.weapon->IsType( jkxWeaponSaber::Type );
	if ( academy && saber ) {
		jkxWeaponSaber &weapon = *static_cast<jkxWeaponSaber *>( player.weapon );
		if ( !jkx::CanInterruptResistJK3( *player.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO ), weapon.HeldMoves( ),
										  weapon.MoveStyle( ) ) ) {
			return true;
		}
	}
	if ( saber ) {
		static_cast<jkxWeaponSaber *>( player.weapon )->StopSwing( );
	}
	const bool running = player.GetPhysics( )->GetLinearVelocity( ).LengthSqr( ) > 10000.0f ||
						 player.spawnArgs.GetInt( "force_push_level" ) >= 3 ||
						 player.spawnArgs.GetInt( "force_pull_level" ) >= 3;
	int		   hold	   = running ? 600 : 1000;
	if ( player.spawnArgs.GetInt( "force_speed_until" ) > now ) {
		hold = int( hold * cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( ) );
	}
	idPhysics_Player &physics = *static_cast<idPhysics_Player *>( player.GetPlayerPhysics( ) );
	const bool		  both	  = !running && !physics.IsCrouching( ) && ResistPoseUsesBothChannels( player );
	if ( !running ) {
		physics.SetLinearVelocity( vec3_zero );
		physics.SetKnockBack( hold );
	}
	player.spawnArgs.SetBool( "force_resist_both", both );
	player.spawnArgs.Set( "force_pose", "BOTH_RESISTPUSH" );
	player.spawnArgs.SetInt( "force_pose_start", now );
	player.spawnArgs.SetInt( "force_weapon_until", now + hold );
	// Only Outcast makes this reaction count as another active hand push.
	if ( !academy ) {
		const int clip = player.GetAnimator( )->GetAnim( "BOTH_RESISTPUSH" );
		player.spawnArgs.SetInt( "forcePushUntil", now + player.GetAnimator( )->AnimLength( clip ) + 500 );
	}
	if ( jkx::CounterGlowSP( running, false ) ) {
		player.spawnArgs.SetInt( "forcePushTime", now + 600 );
	}
	if ( caster.IsType( jkxJedi::Type ) && static_cast<jkxJedi &>( caster ).DebugActions( ) ) {
		gameLocal.Printf( "PLAYER_THROW_RESIST t=%d caster=%s pull=%d rank=%d both=%d until=%d\n", now,
						  caster.GetName( ), int( pull ), rank, int( both ), now + hold );
	}
	return true;
}

// ForceThrow's target-side automatic defense for a living saber NPC.
bool jkxJedi::ResistJediThrow( idActor &caster, bool pull, int rank ) {
	const int now = gameLocal.time;
	const bool academy	= AcademyBehavior( );
	const bool noResist = ForcedKylePull( caster, pull ) || jkx::ForcedThrowJK3( caster, pull );
	const int  absorb	= jkx::ActiveRank( *this, jkx::campaignPower_t::Absorb );
	if ( absorb ) {
		jkx::AbsorbConversion( *this, rank, jkx::ThrowAbsorbCostJK3( rank ) );
		const float facing =
			jkx::ForceFacingSP( jkx::OutcastActorOrigin( caster ) - GetEyePosition( ), viewAxis.ToAngles( ) );
		if ( jkx::AbsorbCountersThrowJK3( absorb, facing, noResist ) ) {
			// A master absorbs the attack without interrupting the current move.
			if ( absorb < 3 ) {
				PlayThrowResistance( caster, pull, false );
			}
			return true;
		}
	}
	if ( spawnArgs.FindKey( "ambushMoveType" ) ) {
		ForceKnockdown( caster, pull, true );
		return true;
	}
	const bool boss =
		jkx::ForceClass( caster, "desann" ) ||
		( jkx::AcademyForce( caster ) && !idStr::Icmp( caster.spawnArgs.GetString( "npc_type" ), "yoda" ) );
	const bool playerRoll = caster.IsType( idPlayer::Type ) && JediRandomInt( 3 ) != 0;
	if ( ( !playerRoll && JediRandomInt( 3 ) == 0 ) || health <= 0 || !spawnArgs.GetBool( "saber_equipped" ) ||
		 ( academy && spawnArgs.GetInt( "force_rage_recovery" ) >= now ) || ( boss && JediRandomInt( 3 ) != 0 ) ||
		 !GetPhysics( )->HasGroundContacts( ) ) {
		return false;
	}
	// Both releases compare remaining weaponTime against absolute level.time here.
	const int remaining = Max( phaseEnd, saberMoves.EndTime( ) ) - now;
	if ( jkx::ForceFacingSP( jkx::OutcastActorOrigin( caster ) - GetPhysics( )->GetOrigin( ), viewAxis.ToAngles( ) ) <=
			 0.3f ||
		 ( remaining >= now && spawnArgs.GetInt( "forcePushUntil" ) <= now ) ) {
		return false;
	}
	// ForceThrow clears the caster's half first. The defender still knows who held the lock.
	if ( saberMoves.Paired( ) ) {
		if ( jkx::LockStopsThrowSP( saberMoves.PairedWith( caster ), pull, rank,
									spawnArgs.GetInt( "force_push_level" ) ) ) {
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JEDI_LOCK_THROW_HELD t=%d actor=%s caster=%s partnerCast=%d pull=%d rank=%d\n", now,
								  GetName( ), caster.GetName( ), int( saberMoves.PairedWith( caster ) ), int( pull ),
								  rank );
			}
			return true;
		}
		int hold = 500;
		if ( caster.spawnArgs.GetInt( "force_speed_until" ) > now ) {
			hold = int( hold * cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( ) );
		}
		caster.SetPainDebounceTime( 0 );
		if ( caster.IsType( jkxJedi::Type ) ) {
			static_cast<jkxJedi &>( caster ).phaseEnd = now + hold;
		} else {
			caster.spawnArgs.SetInt( "force_weapon_until", now + hold );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_LOCK_PUSH_DEFENSE t=%d actor=%s caster=%s hold=%d\n", now, GetName( ),
							  caster.GetName( ), hold );
		}
	}
	int roll = academy || ( !pull && rank > 2 ) ? JediRandomInt( 3 ) : 0;
	if ( jkx::CounterSecondRollSP( academy, g_skill.GetInteger( ) ) ) {
		roll = JediRandomInt( 4 );
	}
	if ( jkx::CounterFallsSP( noResist, pull, absorb != 0, rank, spawnArgs.GetInt( "force_push_level" ), roll ) ) {
		if ( !jk2::InKnockdown( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), now ) ) {
			ForceKnockdown( caster, pull, false );
		}
		return true;
	}
	return PlayThrowResistance( caster, pull, false );
}

void jkxJedi::ForceKnockdown( idActor &caster, bool pull, bool strong, bool breakLock ) {
	const bool academy = AcademyBehavior( );
	if ( health <= 0 ||
		 ( academy &&
		   ( jkx::LockedAnimationJK3( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) ) ||
			 ( spawnArgs.GetBool( "darkRosh" ) && ( spawnArgs.GetBool( "waitingForTwins" ) ||
													jkx::ForceInvincibleSP( spawnArgs, gameLocal.time ) ) ) ) ) ) {
		return;
	}
	if ( saberMoves.Paired( ) ) {
		if ( !breakLock && ( !academy || !saberMoves.PairedWith( caster ) ) ) {
			return;
		}
		saberMoves.UpdateSaberLock( *this, true );
	}
	const idVec3 direction =
		( jkx::OutcastActorOrigin( caster ) - jkx::OutcastActorOrigin( *this ) ) * ( pull ? 1.0f : -1.0f );
	Pain( &caster, &caster, 0, direction, INVALID_JOINT );
	if ( academy && StopKnockdownJK3( direction ) ) {
		return;
	}
	jkx::KnockdownLedgeDive( *this, direction );
	const idAnimBlend &pose = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	if ( jk2::InKnockdown( pose, gameLocal.time ) || jkx::SpinFlipOrRollPose( pose.AnimFullName( ) ) ) {
		return;
	}
	const float yawDelta = viewAxis[ 0 ].ToYaw( ) - caster.viewAxis[ 0 ].ToYaw( );
	strong				 = strong || ( jkx::ForceClass( caster, "desann" ) && !jkx::ForceClass( *this, "luke" ) );
	const int fall		 = jkx::CounterFallPoseSP( jk2::CrouchPose( pose.AnimFullName( ) ), pull,
												   idMath::Cos( DEG2RAD( yawDelta ) ), strong );
	if ( StartPhase( KNOCKDOWN, va( "BOTH_KNOCKDOWN%d", fall ) ) ) {
		spawnArgs.SetInt( "knockdownAnim", fall );
		phaseEnd += JediRandomInt( academy ? 601 : 1301 ) - 300;
		if ( caster.IsType( jkxJedi::Type ) && static_cast<jkxJedi &>( caster ).GetEnemy( ) == this ) {
			static_cast<jkxJedi &>( caster ).PlayNumberedVoice( "snd_gloat", 1 + JediRandomInt( 3 ) );
			caster.spawnArgs.SetInt( "voice_next", gameLocal.time + 3000 );
		}
	}
}

bool jkxJedi::PlayThrowResistance( idActor &caster, bool pull, bool noPenalty ) {
	const int  now = gameLocal.time;
	const bool academy = AcademyBehavior( );
	if ( academy &&
		 !jkx::CanInterruptResistJK3( *animator.CurrentAnim( ANIMCHANNEL_TORSO ), saberMoves, saberAnimLevel ) ) {
		// OpenJK protects major attacks without turning a successful counter into a shove.
		return true;
	}
	const bool running = jkx::RunningCounterSP(
		academy, jkx::ForceClass( *this, "desann" ) || jkx::ForceClass( *this, "luke" ),
		BossCharacterJK3( *this ) || IsShadowtrooper( ), physicsObj.GetLinearVelocity( ).LengthSqr( ),
		spawnArgs.GetInt( "force_push_level" ), spawnArgs.GetInt( "force_pull_level" ) );
	const idAnimBlend &legs = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const bool both = !running && GetPhysics( )->HasGroundContacts( ) && !jk2::CrouchPose( legs.AnimFullName( ) ) &&
					  !jk2::InKnockdown( legs, now ) && ResistPoseUsesBothChannels( *this );
	if ( noPenalty ) {
		const int clip = GetAnim( ANIMCHANNEL_TORSO, "BOTH_RESISTPUSH" );
		if ( !clip ) {
			return false;
		}
		animator.PlayAnim( ANIMCHANNEL_TORSO, clip, now, 0 );
		if ( both ) {
			animator.SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, now, 0 );
		}
	} else if ( !StartPhase( RECOVER, "BOTH_RESISTPUSH", false, !both ) ) {
		return false;
	}
	if ( !academy ) {
		// Only Outcast makes the defensive gesture count as an active throw.
		spawnArgs.SetInt( "forcePushUntil", animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) + 500 );
	}
	int penalty = running ? 600 : 1000;
	if ( spawnArgs.GetInt( "force_speed_until" ) > now ) {
		penalty = int( penalty * cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( ) );
	}
	if ( !noPenalty ) {
		phaseEnd = now + penalty;
	}
	if ( jkx::CounterGlowSP( running, noPenalty ) ) {
		physicsObj.SetLinearVelocity( vec3_zero );
		spawnArgs.SetInt( "forcePushTime", now + 600 );
		spawnArgs.SetInt( "dodgeMoveUntil", phaseEnd );
	}
	int sound = 0;
	if ( jkx::BlockedPushSoundSP( academy, GetEnemy( ) == &caster, ActorSideSP( *this ) == ActorSideSP( caster ),
								  health, spawnArgs.GetInt( "voice_next" ), now ) ) {
		if ( !IsSpeaking( ) ) {
			StartSound( "snd_pushfail", SND_CHANNEL_VOICE, 0, false, &sound );
		}
		spawnArgs.SetInt( "voice_next", now + 3000 );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf(
			"JEDI_THROW_RESIST t=%d actor=%s caster=%s pull=%d both=%d running=%d until=%d sound=%d noPenalty=%d\n",
			now, GetName( ), caster.GetName( ), int( pull ), int( both ), int( running ), phaseEnd, sound,
			int( noPenalty ) );
	}
	return true;
}

// ForceThrow checks SCF_NO_FORCE inside its broad-phase box before testing aim or line of sight.
void jkxJedi::ReactToProtectedThrowTargets( idActor &caster, bool pull, float range ) {
	idEntity	  *targets[ MAX_GENTITIES ];
	const idBounds bounds = idBounds( jkx::OutcastActorOrigin( caster ) ).Expand( range );
	const int	   count  = gameLocal.EntitiesTouchingBounds( &caster, bounds, MASK_ALL, targets, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity *target = targets[ i ];
		if ( target != &caster && target->health > 0 && target->IsType( jkxJedi::Type ) &&
			 target->spawnArgs.GetBool( "force_immune" ) && target->spawnArgs.GetBool( "saber_equipped" ) ) {
			static_cast<jkxJedi *>( target )->PlayThrowResistance( caster, pull, true );
		}
	}
}

bool jkxJedi::ReceiveForceThrow( idActor &caster, bool pull, int rank ) {
	if ( caster.IsType( idPlayer::Type ) && caster.team == team ) {
		idEntity *opponent = PlayerOpponent( static_cast<idPlayer &>( caster ) );
		if ( opponent && opponent != this ) {
			return false;
		}
	}
	if ( AcademyBehavior( ) ) {
		// The player's counter releases the hold before Rosh or Absorb can reject the throw.
		if ( caster.IsType( idPlayer::Type ) ) {
			const int owner = gameLocal.GetSpawnId( &caster );
			if ( spawnArgs.GetInt( "npc_force_channel", "-1" ) == FORCE_GRIP &&
				 spawnArgs.GetInt( "npc_force_target" ) == owner ) {
				EndForceChannel( true );
			}
			if ( spawnArgs.GetInt( "force_drain_target" ) == owner &&
				 jkx::ActiveRank( *this, jkx::campaignPower_t::Drain ) ) {
				jkx::ForcePowerStopJK3( *this, jkx::campaignPower_t::Drain );
			}
		}
		if ( spawnArgs.GetBool( "darkRosh" ) &&
			 ( spawnArgs.GetBool( "waitingForTwins" ) || jkx::ForceInvincibleSP( spawnArgs, gameLocal.time ) ) ) {
			return true;
		}
		// NPCs can break a Drain grab by pushing their own captor. Pull
		// has no such exception outside the earlier player-only branch.
		if ( !pull && caster.spawnArgs.GetInt( "force_drain_grabbed" ) > gameLocal.time &&
			 spawnArgs.GetInt( "force_drain_target" ) == gameLocal.GetSpawnId( &caster ) ) {
			jkx::ForcePowerStopJK3( *this, jkx::campaignPower_t::Drain );
		}
	}
	if ( !ResistJediThrow( caster, pull, rank ) ) {
		ApplyThrowVelocity( caster, *this, pull, rank );
	}
	return true;
}

static bool LightningHandsFree( const idDict &args ) {
	const char *weapon = args.GetString( "npc_weapon", args.GetBool( "saber_equipped", "1" ) ? "wp_saber" : "wp_none" );
	return jkx::ForceLightningCheck2Handed( *weapon && idStr::Icmp( weapon, "wp_none" ),
											!idStr::Icmp( weapon, "wp_melee" ), !idStr::Icmp( weapon, "wp_saber" ),
											args.GetBool( "saber_active" ) );
}

bool jkxJedi::StartForcePower( forcePower_t power, idActor *victim, int rank ) {
	// Forced Lightning shoots along the scripted view even with no AI enemy.
	const bool scriptedLightning =
		power == FORCE_LIGHTNING && AcademyBehavior( ) && spawnArgs.GetBool( "script_force_lightning" );
	if ( !victim && !scriptedLightning ) {
		return false;
	}
	// Direct counters and autonomous requests share WP_ForcePowerUsable's
	// hold check before facing or asking the opponent for a reaction.
	if ( rank <= 0 || ForceBlockedSP( power ) ) {
		return false;
	}
	const forceMove_t &powerDef = forceMoves[ power ];
	const int		   now		= gameLocal.time;
	const bool		   channel	= power == FORCE_GRIP || power == FORCE_LIGHTNING;
	const phase_t	   next		= channel ? FORCE_CAST : ( power == FORCE_SABER_THROW ? SABER_FLIGHT : RECOVER );
	const int		   energy	= spawnArgs.GetInt( "forcePower", "100" );
	if ( ( power == FORCE_PUSH || power == FORCE_PULL ) && spawnArgs.GetInt( "pushDebounce" ) > now ) {
		return false;
	}
	if ( !jk2::JediCanStartChannel( power == FORCE_GRIP, power == FORCE_LIGHTNING, energy, now,
									spawnArgs.GetInt( "lightningDebounce" ) ) ) {
		return false;
	}
	idVec3 saberStart;
	if ( power == FORCE_GRIP &&
		 ( !jkx::CanStartGripSP( *this, *victim ) || victim->spawnArgs.GetInt( "force_grip_until" ) > now ||
		   jkx::GripJumpingSP( victim->IsType( idPlayer::Type ), victim->spawnArgs.GetFloat( "jump_start_height" ),
							   victim->spawnArgs.GetBool( "duelJumping" ),
							   victim->spawnArgs.GetFloat( "jumpStartHeight" ) ) ||
		   ( victim->IsType( jkxJedi::Type ) && static_cast<jkxJedi *>( victim )->RepelGrip( *this, rank ) ) ||
		   jkx::GrabConversionJK3( *this, *victim, rank ) >= 0 ||
		   ( rank == 1 && !victim->GetPhysics( )->HasGroundContacts( ) ) ) ) {
		return false;
	}
	if ( power == FORCE_SABER_THROW ) {
		trace_t blade;
		const idDict *profile = AcademyBehavior( ) ? jkx::SaberDefinition( spawnArgs.GetString( "saber" ) ) : NULL;
		if ( SaberInFlight( ) || jkx::SaberYankedSP( *this ) || energy < powerDef.energyRequired ||
			 hilt.GetEntity( ) == NULL ||
			 ( AcademyBehavior( ) && ( jkx::ForceClass( *this, "saber_droid" ) || saberAnimLevel == 7 ) ) ||
			 ( profile && !jkx::ThrowableProfileJK3SP(
							  profile->GetBool( "throwable", "1" ), profile->GetBool( "singleBladeThrowable" ),
							  profile->GetInt( "numBlades", "1" ), 1, *spawnArgs.GetString( "saber2" ) != '\0' ) ) ||
			 !ReadBlade( saberStart, blade ) ||
			 ( gameLocal.LiquidContentsAtPoint( saberStart, this ) != 0 &&
			   jkx::SaberLiquidBlocksSP( *this, jkx::SaberHiltDefinition( *hilt.GetEntity( ) ) ) ) ||
			 !jkx::SaberThrowHand( *this, saberStart ) || !jkx::ClearSaberLaunch( *this, saberStart ) ) {
			return false;
		}
	}
	if ( power != FORCE_SPEED && !scriptedLightning ) {
		const idVec3 aimPoint = victim->GetPhysics( )->GetAbsBounds( ).GetCenter( );
		FaceChaseGoal( aimPoint );
		const idVec3 forward = idAngles( lookAng.pitch, move.current_yaw, 0.0f ).ToForward( );
		if ( forward * ( aimPoint - GetEyePosition( ) ).ToNormal( ) < 0.95f ) {
			return false;
		}
	}
	const bool spinThrow = power == FORCE_SABER_THROW && AcademyBehavior( ) && jkx::ForceClass( *this, "alora" ) &&
						   jkx::AloraSpinThrowJK3(
							   saberAnimLevel, SaberInFlight( ),
							   ( jkx::OutcastActorOrigin( *victim ) - jkx::OutcastActorOrigin( *this ) ).LengthSqr( ) );
	const char *clip		  = spinThrow ? "BOTH_ALORA_SPIN_THROW" : powerDef.clip;
	bool		lightningLoop = false;
	if ( power == FORCE_LIGHTNING ) {
		clip = jkx::ForceLightningAnim( *animator.CurrentAnim( ANIMCHANNEL_TORSO ), AcademyBehavior( ), rank,
										LightningHandsFree( spawnArgs ), true, lightningLoop );
	}
	const bool	forceThrow = power == FORCE_PUSH || power == FORCE_PULL;
	const bool	moving	   = physicsObj.GetLinearVelocity( ).LengthSqr( ) > 0.0f;
	const bool	down	   = tactic == KNOCKDOWN || tactic == GETTING_UP;
	const bool	torsoOnly  = channel || ( power == FORCE_SABER_THROW && !spinThrow ) ||
							 ( forceThrow && ( moving || move.fl.crouching || down ) );
	if ( clip != NULL && !StartPhase( next, clip, power == FORCE_GRIP, torsoOnly || forceThrow ) ) {
		return false;
	}
	if ( forceThrow ) {
		HoldForceThrow( power == FORCE_PULL, torsoOnly );
	}
	if ( forceThrow && DebugActions( ) ) {
		gameLocal.Printf( "JEDI_THROW_POSE t=%d actor=%s clip=%s torsoOnly=%d moving=%d ducked=%d down=%d\n", now,
						  GetName( ), clip, int( torsoOnly ), int( moving ), int( move.fl.crouching ), int( down ) );
	}
	// Campaign NPCs do not spend Force on activation.
	if ( channel ) {
		// The hold pose already owns FORCE_CAST. If an exposed pilot
		// cannot leave the seat, unwind Grip before returning to combat.
		spawnArgs.SetInt( "npc_force_channel", power );
		if ( power == FORCE_GRIP && jkx::AcademyForce( *this ) && !jkx::EjectGripPilotSP( *victim ) ) {
			EndForceChannel( true );
			return false;
		}
		jkx::StopForceDefenses( *this );
		if ( power == FORCE_GRIP ) {
			move.fl.allowAnimMove	  = false;
			move.fl.allowPrevAnimMove = false;
			phaseEnd				  = now + ( rank == 1 ? 5000 : 1000 );
		} else if ( rank > 1 ) {
			if ( !scriptedLightning ) {
				const int skill		= idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
				const int holdUntil = now + 1000 + JediRandomInt( 2001 + skill * 500 );
				spawnArgs.SetInt( "holdLightning", holdUntil );
				spawnArgs.SetInt( "attackDelay", holdUntil );
			}
			if ( lightningLoop ) {
				animator.CurrentAnim( ANIMCHANNEL_TORSO )->SetCycleCount( -1 );
			}
		}
		spawnArgs.SetInt( "npc_force_target", victim ? gameLocal.GetSpawnId( victim ) : 0 );
		spawnArgs.SetInt( "npc_force_tick", power == FORCE_GRIP ? now + jk2::GripFirstDelay( rank ) : now );
		spawnArgs.SetInt( "npc_force_health", health );
		if ( power == FORCE_GRIP ) {
			spawnArgs.SetInt( "gripEscapeCheck", now );
			jkx::StartGripHold( *this, *victim );
			victim->spawnArgs.SetInt( "force_grip_until", now + 100 );
		}
	} else if ( power == FORCE_PUSH || power == FORCE_PULL ) {
		idActor &target = *victim;
		spawnArgs.SetInt( "pushDebounce", now + 200 );
		const bool	 pull	   = power == FORCE_PULL;
		if ( !gameLocal.isMultiplayer && gameRenderWorld ) {
			const idVec3 source	   = GetPhysics( )->GetAbsBounds( ).GetCenter( );
			idVec3		 direction = target.GetPhysics( )->GetAbsBounds( ).GetCenter( ) - source;
			direction.Normalize( );
			gameRenderWorld->AddWindImpulse(
				{ source, direction, float( jk2::ThrowRadius( rank ) ), 1.1f, now, -1, pull ? WIND_PULL : WIND_PUSH } );
		}
		ReactToProtectedThrowTargets( *this, pull, jk2::ThrowRadius( rank ) );
		if ( !CanThrowActorSP( *this, target, pull, rank ) ) {
			return true;
		}
		// Jedi and player counters need the original attack rank even when
		// Absorb reduces the rear impulse to a fraction of its usual strength.
		if ( !target.IsType( jkxJedi::Type ) && !target.IsType( idPlayer::Type ) ) {
			rank = jkx::AbsorbConversion( target, rank, powerDef.energyRequired );
		}
		if ( !rank ) {
			return true;
		}

		if ( target.IsType( jkxJedi::Type ) ) {
			static_cast<jkxJedi &>( target ).ReceiveForceThrow( *this, pull, rank );
		} else if ( target.IsType( idPlayer::Type ) ) {
			if ( !PlayerResistsThrow( static_cast<idPlayer &>( target ), pull, rank ) ) {
				ApplyThrowVelocity( *this, target, pull, rank );
			}
		} else {
			ApplyThrowVelocity( *this, target, pull, rank );
		}
	} else if ( power == FORCE_SPEED ) {
		spawnArgs.SetInt( "force_speed_until", now + idMath::FtoiFast( 10000 * jkx::ForceSpeedScale( rank ) ) );
	} else if ( power == FORCE_SABER_THROW ) {
		spawnArgs.SetVector( "npc_saber_position", saberStart );
		spawnArgs.SetFloat( "throw_yaw", ThrowViewAngles( ).yaw );
		const float	 command	= rank == 1 ? 256.0f : 400.0f;
		const idVec3 launchGoal = ThrownSaberAim( saberStart, command );
		spawnArgs.SetVector( "npc_saber_aim", launchGoal );
		idVec3 direction = launchGoal - saberStart;
		spawnArgs.SetFloat( "saberLaunchDistance", direction.Normalize( ) );
		spawnArgs.SetVector( "saberFlightDirection", direction );
		spawnArgs.SetBool( "npc_saber_return", false );
		saberThrowStart = now;
		if ( spawnArgs.GetInt( "secondBladeIndex" ) == 1 ) {
			secondBlade.Clear( );
			saberMoves.ResetBladeSample( 1 );
		}
		spawnArgs.SetInt( "saberThrowDrain", now + 100 );
		spawnArgs.SetInt( "saberBounceCount", 300 );
		spawnArgs.Delete( "saberFlightEnemy" );
		spawnArgs.SetFloat( "saberEntityDist", command );
		if ( ActiveOffhandJK3( ) ) {
			saberMoves.ResetBladeSample( 0 );
			if ( !spinThrow ) {
				tactic = READY;
			}
		} else {
			saberMoves.ClearBladeHistory( );
		}
	}
	if ( power == FORCE_LIGHTNING && rank > 1 ) {
		StartSoundShader( declManager->FindSound( GetGameTitle( ) == jkx::GAME_JK3
													  ? "sound/jk3/weapons/force/lightning2.wav"
													  : "sound/jk2/weapons/force/lightning2.wav" ),
						  SND_CHANNEL_POWERUP, SSF_LOOPING, false, NULL );
	}
	if ( powerDef.cue != NULL ) {
		jkx::PlayForceCue( *this, powerDef.cue );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_FORCE_START t=%d actor=%s power=%s energy=%d after=%d\n", now, GetName( ),
						  powerDef.rankKey, energy, spawnArgs.GetInt( "forcePower", "100" ) );
	}
	if ( jkx::LogEnabled( d_ai, 2 ) ) {
		gameLocal.Printf( "JKX_DUELIST_FORCE %s %s rank=%d target=%s\n", GetName( ), powerDef.rankKey, rank,
						  victim ? victim->GetName( ) : "<view>" );
	}
	return true;
}

void jkxJedi::ReleaseGripTarget( ) {
	idEntityPtr<idEntity> reference;
	reference.SetSpawnId( spawnArgs.GetInt( "npc_force_target" ) );
	idEntity  *target = reference.GetEntity( );
	if ( target != NULL && target->spawnArgs.GetInt( "force_grip_owner" ) == gameLocal.GetSpawnId( this ) ) {
		const float speed = target->GetPhysics( )->GetLinearVelocity( ).Length( );
		jkx::ReleaseGripHold( *target, spawnArgs.GetInt( "force_grip_level" ) );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_GRIP_RELEASE t=%d actor=%s target=%s speed=%.2f after=%.2f\n", gameLocal.time,
							  GetName( ), target->GetName( ), speed,
							  target->GetPhysics( )->GetLinearVelocity( ).Length( ) );
		}
	}
	spawnArgs.Delete( "npc_force_target" );
}

void jkxJedi::EndForceChannel( bool playRelease ) {
	jkx::ClearForceArc( forceArcHandle );
	const bool casting = CombatPhase( ) == FORCE_CAST;
	if ( !spawnArgs.FindKey( "npc_force_target" ) && !casting ) {
		return;
	}
	const bool grip = spawnArgs.GetInt( "npc_force_channel" ) == FORCE_GRIP;
	if ( grip ) {
		ReleaseGripTarget( );
	}
	if ( !grip ) {
		StopSound( SND_CHANNEL_POWERUP, false );
		const int delay = jkx::LightningCooldownSP( spawnArgs.GetInt( "force_lightning_level" ) );
		spawnArgs.SetInt( "lightningDebounce", gameLocal.time + delay );
		spawnArgs.Delete( "holdLightning" );
	}
	spawnArgs.Delete( "npc_force_target" );
	spawnArgs.Delete( "npc_force_channel" );
	if ( tactic == FORCE_CAST ) {
		tactic = READY;
	}
	const char *torsoClip = animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	if ( !playRelease || !casting ) {
		return;
	}
	if ( grip ) {
		if ( !idStr::Icmp( torsoClip, "BOTH_FORCEGRIP_HOLD" ) &&
			 !StartPhase( RECOVER, jkx::GripReleaseSP( AcademyBehavior( ) ), false, !AcademyBehavior( ) ) ) {
			ProcessEvent( &AI_ScriptedStop );
		}
	} else {
		const char *release = jkx::LightningReleaseSP( torsoClip );
		if ( release ) {
			StartPhase( RECOVER, release, false, true );
		}
	}
}

void jkxJedi::UpdateForcePower( ) {
	const int now	 = gameLocal.time;
	const int energy = spawnArgs.GetInt( "forcePower", "100" );
	if ( CombatPhase( ) != FORCE_CAST ) {
		const bool guidingSaber = SaberInFlight( ) && !spawnArgs.FindKey( "saberDroppedVelocity" );
		if ( now <= spawnArgs.GetInt( "npc_force_regen" ) || now < spawnArgs.GetInt( "force_speed_until" ) ||
			 guidingSaber ) {
			return;
		}
		if ( AcademyBehavior( ) ) {
			// NPCs cast freely, but Drain can deplete them and delay regeneration.
			if ( now <= spawnArgs.GetInt( "force_regen_at" ) || jkx::UsingCampaignPower( *this ) ||
				 spawnArgs.GetInt( "force_heal_remaining" ) ||
				 jkx::ForceUsingSaberAnimJK3( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) ) ) {
				return;
			}
			const int maximum = jkx::ForceMaximumJK3( spawnArgs.GetInt( "forcePowerMax" ) );
			const int balance = jkx::ForceRegenBalanceJK3( energy, maximum, spawnArgs.GetInt( "forceRegenAmount" ) );
			if ( energy != balance ) {
				spawnArgs.SetInt( "forcePower", balance );
			}
			const bool tired	= spawnArgs.GetInt( "force_rage_recovery" ) >= now;
			const int  interval = jkx::ForceRegenIntervalJK3( spawnArgs.GetInt( "forceRegenRate" ), tired );
			spawnArgs.SetInt( "npc_force_regen", now + interval );
		} else if ( energy < 100 ) {
			spawnArgs.SetInt( "forcePower", energy + 1 );
			spawnArgs.SetInt( "npc_force_regen", now + 100 );
		}
		return;
	}

	idEntityPtr<idActor> reference;
	reference.SetSpawnId( spawnArgs.GetInt( "npc_force_target" ) );
	idActor	  *target = reference.GetEntity( );
	const bool grip	  = spawnArgs.GetInt( "npc_force_channel" ) == FORCE_GRIP;
	const bool forcedGrip	   = grip && AcademyBehavior( ) && spawnArgs.GetBool( "script_force_grip" );
	const bool forcedLightning = !grip && AcademyBehavior( ) && spawnArgs.GetBool( "script_force_lightning" );
	if ( !forcedGrip && !forcedLightning && ( aifl.scripted || CinematicOwnsBehavior( ) ) ) {
		EndForceChannel( false );
		return;
	}
	const bool heldLightning = !grip && ( ( forcedLightning && spawnArgs.GetInt( "force_lightning_level" ) > 1 ) ||
										  jk2::JediTimerActive( spawnArgs.GetInt( "holdLightning" ), now ) );
	if ( heldLightning ) {
		phaseEnd = now + 500;
	}
	const int gripInput = spawnArgs.GetInt( "gripEscapeCheck" );
	if ( grip && spawnArgs.GetInt( "force_grip_level" ) > 1 && now >= gripInput &&
		 ( forcedGrip || jk2::JediTimerActive( spawnArgs.GetInt( "gripping" ), now ) ) ) {
		// ForceGrip refreshes the existing power for 100 ms on each held input.
		phaseEnd = now + 100;
	}
	const bool expired = now > phaseEnd;
	if ( ( !forcedLightning && ( target == NULL || target->health <= 0 || target->IsHidden( ) ) ) || expired ||
		 energy < 1 || ( grip && !jkx::GripVictimSP( *this, *target ) ) ||
		 health < spawnArgs.GetInt( "npc_force_health" ) || now < spawnArgs.GetInt( "force_grip_until" ) ||
		 ( !grip && !forcedLightning && !ForceTrace( *target, 512.0f ) ) ) {
		EndForceChannel( true );
		return;
	}
	if ( !forcedLightning ) {
		FaceChaseGoal( target->GetPhysics( )->GetAbsBounds( ).GetCenter( ) );
	}
	idVec3 lightningDirection;
	int residual = -1;
	if ( grip ) {
		if ( target->spawnArgs.GetInt( "force_grip_owner" ) != gameLocal.GetSpawnId( this ) ||
			 ( spawnArgs.GetInt( "force_grip_level" ) == 1 && !target->GetPhysics( )->HasGroundContacts( ) ) ) {
			EndForceChannel( true );
			return;
		}
		// NPC_Think runs ClientThink (and WP_ForcePowerRun) every FRAMETIME/2.
		const int due = spawnArgs.GetInt( "gripEscapeCheck" );
		if ( now >= due ) {
			spawnArgs.SetInt( "gripEscapeCheck", Max( due + 50, now + 1 ) );
			if ( jkx::JetEscapeJK3( *this, *target, false, spawnArgs.GetInt( "npc_force_tick" ) ) ||
				 ( target->IsType( jkxJedi::Type ) && static_cast<jkxJedi *>( target )->BreakGrip( *this ) ) ) {
				EndForceChannel( true );
				return;
			}
		}
		const int rank	 = spawnArgs.GetInt( "force_grip_level" );
		const int absorb = jkx::ActiveRank( *target, jkx::campaignPower_t::Absorb );
		if ( AcademyBehavior( ) && absorb ) {
			residual = now >= due ? jkx::GrabConversionJK3( *this, *target, rank ) : Max( 0, rank - absorb );
		}
		const idAngles view( lookAng.pitch, move.current_yaw, 0.0f );
		if ( !residual || !jkx::UpdateGripHold( *this, *target, rank, view ) ) {
			EndForceChannel( true );
			return;
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_GRIP_HOLD t=%d actor=%s target=%s rank=%d position=%s speed=%.2f\n", now,
							  GetName( ), target->GetName( ), spawnArgs.GetInt( "force_grip_level" ),
							  target->GetPhysics( )->GetOrigin( ).ToString( ),
							  target->spawnArgs.GetVector( "force_grip_velocity" ).Length( ) );
		}
		target->spawnArgs.SetInt( "force_grip_until", now + 100 );
	} else {
		if ( heldLightning ) {
			const idAnimBlend *torso = animator.CurrentAnim( ANIMCHANNEL_TORSO );
			bool			   loop	 = false;
			const char		  *clip =
				jkx::ForceLightningAnim( *torso, AcademyBehavior( ), spawnArgs.GetInt( "force_lightning_level" ),
										 LightningHandsFree( spawnArgs ), false, loop );
			if ( loop && ( idStr::Icmp( torso->AnimFullName( ), clip ) || torso->GetCycleCount( ) >= 0 ) ) {
				const int animation = GetAnim( ANIMCHANNEL_TORSO, clip );
				if ( animation ) {
					animator.CycleAnim( ANIMCHANNEL_TORSO, animation, now, 0 );
					jkx::SetBodyPlaybackRate( animator, ANIMCHANNEL_TORSO, animation, jkx::GetTimeScaleMod( *this ) );
				}
			}
		}
		const idVec3 wrist	 = jkx::LightningHand( *this );
		lightningDirection	 = idAngles( lookAng.pitch, move.current_yaw, 0.0f ).ToForward( );
		if ( forcedLightning ) {
			idVec3 point;
			if ( spawnArgs.GetVector( "view_aim_point", NULL, point ) && ( point - wrist ).LengthSqr( ) > 0.0f ) {
				lightningDirection = ( point - wrist ).ToNormal( );
			} else if ( spawnArgs.FindKey( "view_pitch" ) ) {
				lightningDirection =
					idAngles( -spawnArgs.GetFloat( "view_pitch" ), move.current_yaw, 0.0f ).ToForward( ) *
					physicsObj.GetGravityAxis( );
			}
		}
		const float	 range	 = spawnArgs.GetInt( "force_lightning_level" ) >= 3 ? 512.0f : 2048.0f;
		trace_t arc;
		gameLocal.TracePoint( this, arc, wrist, wrist + range * lightningDirection, MASK_SHOT_BOUNDINGBOX, this );
		jkx::PresentForceArc( forceArcHandle, *this, wrist, arc.endpos );
	}
	const int due = spawnArgs.GetInt( "npc_force_tick" );
	if ( grip ? now > due : now >= due ) {
		const int	 rank		  = spawnArgs.GetInt( "force_grip_level" );
		const int	 damage		  = jkx::GripDamageSP( jk2::GripDamage( rank ), residual );
		const bool	 playerTarget = grip && target->IsType( idPlayer::Type );
		if ( !grip ) {
			if ( spawnArgs.GetInt( "force_lightning_level" ) < 3 ) {
				jkx::ShootNarrowLightning( *this, lightningDirection );
			} else {
				jkx::ShootWideLightning( *this, lightningDirection, jkx::LightningPoseTwoHandedSP( *this ) );
			}
		} else if ( damage > 0 ) {
			const idVec3 direction = ( target->GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( ) ).ToNormal( );
			target->SetPainDebounceTime( 0 );
			target->Damage( this, this, direction, "damage_force_grip", damage, INVALID_JOINT );
			if ( reference.GetEntity( ) && target->health > 0 ) {
				target->SetPainDebounceTime( now + 2000 );
			}
		}
		// Lightning fires on each NPC ClientThink (FRAMETIME/2).
		const int delay = grip ? jk2::GripTickDelay( gameLocal.random, rank, playerTarget ) : 50;
		spawnArgs.SetInt( "npc_force_tick", grip ? now + delay : Max( due + delay, now + 1 ) );
		if ( grip && AcademyBehavior( ) && reference.GetEntity( ) &&
			 jkx::BossGripTossJK3( jkx::ForceClass( *this, "kyle" ), spawnArgs.GetInt( "spawnflags" ) ) &&
			 !JediRandomInt( 3 ) ) {
			// Boss Kyle releases first so the normal Grip speed limit cannot
			// clip the toss. Raven passes right to G_Knockdown on both sides.
			const idVec3 right = -viewAxis[ 1 ];
			spawnArgs.SetInt( "gripping", -now );
			EndForceChannel( false );
			const bool left	 = JediRandomInt( 2 ) != 0;
			const bool posed = StartPhase( RECOVER, left ? "BOTH_TOSS1" : "BOTH_TOSS2" );
			target->GetPhysics( )->SetLinearVelocity( right * jkx::GripTossSpeedJK3( left ) );
			StaffKnockdown( *target, right, false, 500.0f, this );
			nextAttack = ( posed ? phaseEnd : now ) + 2000;
			spawnArgs.SetInt( "attackDelay", nextAttack );
			SetPainDebounceTime( nextAttack );
			StopMove( MOVE_STATUS_DONE );
			physicsObj.SetLinearVelocity( vec3_zero );
			return;
		}
		if ( grip && DebugActions( ) ) {
			gameLocal.Printf( "DUEL_GRIP_TICK t=%d actor=%s rank=%d player=%d damage=%d delay=%d\n", now, GetName( ),
							  rank, int( playerTarget ), damage, delay );
		}
	}
}

bool jkxJedi::TransferHeldHilt( idAnimatedEntity &hand ) {
	idAnimatedEntity *weapon = hilt.GetEntity( );
	if ( !weapon || weapon->IsHidden( ) || weapon->GetBindMaster( ) != this || SaberInFlight( ) ) {
		return false;
	}
	const char *joint = spawnArgs.GetString( "saber_hand" );
	idVec3		offset = spawnArgs.GetVector( "saber_hand_origin" );
	idMat3		axis;
	spawnArgs.GetMatrix( "saber_hand_axis", NULL, axis );
	if ( AcademyBehavior( ) && ( spawnArgs.GetInt( "wristHilts" ) & 1 ) ) {
		// The limb inherits the mounted weapon, including its cap bolt.
		jointHandle_t anchor;
		if ( !jkx::SaberWristLocalPose( *this, 0, anchor, offset, axis ) ) {
			return false;
		}
		joint = animator.GetJointName( anchor );
	}
	if ( hand.GetAnimator( )->GetJointHandle( joint ) == INVALID_JOINT ) {
		return false;
	}
	jkx::UpdateHeldSaberHum( *this, weapon, false );
	weapon->BindToJoint( &hand, joint, true );
	weapon->GetPhysics( )->SetOrigin( offset );
	weapon->GetPhysics( )->SetAxis( axis );
	hilt = NULL;
	return true;
}

bool jkxJedi::ActiveOffhandJK3( ) const {
	if ( !AcademyBehavior( ) ) {
		return false;
	}
	const idAnimatedEntity *left = OffhandHilt( );
	return jkx::JediHasOffhandJK3( saberAnimLevel, spawnArgs.GetInt( "secondBladeIndex" ),
								   left && left->GetBindMaster( ) == this && !left->IsHidden( ),
								   spawnArgs.GetBool( "saber_active" ) );
}

bool jkxJedi::SaberUnavailable( ) const {
	return SaberInFlight( ) && !ActiveOffhandJK3( );
}

bool jkxJedi::SaberInFlight( ) const {
	return saberThrowStart >= 0;
}

void jkxJedi::RemoveScriptSaber( ) {
	// Q3_RemoveEnt frees the saber immediately, before the hidden client
	// expires. Do not drop a loose weapon or dispatch death behavior.
	ClearThrownSaber( );
	presentation.Clear( );
	if ( hilt.GetEntity( ) ) {
		hilt.GetEntity( )->Hide( );
	}
	if ( OffhandHilt( ) ) {
		OffhandHilt( )->Hide( );
	}
}

void jkxJedi::ClearThrownSaber( ) {
	jkx::StopFlightSound( spawnArgs );
	jkx::UpdateHeldSaberHum( *this, hilt.GetEntity( ), false );
	saberThrowStart = -1;
	spawnArgs.Delete( "saberThrowDrain" );
	spawnArgs.Delete( "saberFlightEnemy" );
	spawnArgs.Delete( "saberBounceCount" );
	spawnArgs.Delete( "saberFlightBase" );
	spawnArgs.Delete( "saberFlightTip" );
	spawnArgs.Delete( "saberDroppedVelocity" );
	spawnArgs.Delete( "saberSettledTime" );
	spawnArgs.Delete( "hiltRouteDest" );
	spawnArgs.Delete( "saberReturningUnlit" );
	if ( spawnArgs.GetInt( "secondBladeIndex" ) == 1 ) {
		secondBlade.Clear( );
		saberMoves.ResetBladeSample( 1 );
	}
	if ( tactic == SABER_FLIGHT ) {
		tactic = READY;
	}
	if ( thrownHiltHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( thrownHiltHandle );
		thrownHiltHandle = -1;
	}
}

// WP_SaberFindEnemy seeds the rating with the current enemy, even behind the wielder
// at close range. Other candidates must be visible from the wielder.

// WP_SaberLaunch assigns the same three-unit hull to flight and ground recovery.
static const idBounds thrownHiltBounds( idVec3( -3, -3, -3 ), idVec3( 3, 3, 3 ) );

static bool SlapsThrownSaber( const idEntity &actor, const idActor *owner ) {
	if ( actor.health <= 0 ) {
		return false;
	}
	if ( actor.IsType( jkxGalakMech::Type ) ) {
		return static_cast<const jkxGalakMech &>( actor ).ShieldActive( );
	}
	if ( owner && owner->GetGameTitle( ) == jkx::GAME_JK3 ) {
		return actor.IsType( jkxNPC::Type ) &&
			   ( actor.spawnArgs.GetBool( "boss_character" ) || jkx::ForceClass( actor, "bobafett" ) );
	}
	const char *kind = actor.spawnArgs.GetString( "npc_class", actor.GetEntityDefName( ) );
	return actor.IsType( jkxJedi::Type ) &&
		   ( !idStr::Icmp( kind, "luke" ) || !idStr::Icmp( kind, "tavion" ) || !idStr::Icmp( kind, "desann" ) );
}

bool jkxJedi::KnocksAwayFlyingBlade( const idEntity *actor, bool academy ) {
	if ( actor != NULL && actor->IsType( jkxGalakMech::Type ) ) {
		return static_cast<const jkxGalakMech *>( actor )->ShieldActive( );
	}
	if ( actor == NULL || !actor->IsType( jkxNPC::Type ) || actor->health <= 0 ) {
		return false;
	}
	if ( academy && ( jkx::ForceClass( *actor, "bobafett" ) ||
					  !idStr::Icmp( actor->spawnArgs.GetString( "npc_type" ), "yoda" ) ) ) {
		return true;
	}
	const char *kind = actor->spawnArgs.GetString( "npc_class", actor->GetEntityDefName( ) );
	return !idStr::Icmp( kind, "desann" ) || !idStr::Icmp( kind, "luke" );
}

void jkxJedi::KnockAwayThrow( const idEntity &defender ) {
	DropThrownHilt( spawnArgs.GetVector( "npc_saber_position" ), spawnArgs.GetVector( "saberFlightVelocity" ) );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_HILT_DROP t=%d actor=%s target=%s\n", gameLocal.time, GetName( ), defender.GetName( ) );
	}
}

bool jkxJedi::DeflectThrownHilt( idEntity *hit, const idVec3 &position, const idActor *owner ) {
	if ( hit == NULL || !SlapsThrownSaber( *hit, owner ) ) {
		return false;
	}
	PresentHiltDeflection( *hit, position );
	return true;
}

// The physical hilt checks boss immunity. A blade swat has already
// passed its own roll and can be performed by an ordinary defender.
void jkxJedi::PresentHiltDeflection( idEntity &deflector, const idVec3 &position ) {
	jkx::BladeClashEffect( position );
	deflector.StartSound( "snd_saber_block", SND_CHANNEL_WEAPON, 0, false, NULL );
	if ( !gameLocal.isMultiplayer && deflector.IsType( jkxNPC::Type ) ) {
		PlayDeflectSound( static_cast<jkxNPC &>( deflector ) );
	}
}

// WP_SaberLose releases the held hilt from the hand without starting an attack throw.
bool jkxJedi::LoseHeldSaber( const idVec3 &velocity, const char *reason, bool dying ) {
	if ( SaberInFlight( ) || hilt.GetEntity( ) == NULL || ( health <= 0 && !dying ) ) {
		return false;
	}
	const bool academyDrop = AcademyBehavior( );
	if ( academyDrop && jkx::ForceClass( *this, "saber_droid" ) ) {
		return false;
	}
	if ( !academyDrop ) {
		spawnArgs.SetInt( "force_saber_throw_level", 1 );
	}
	idVec3 hand;
	if ( ( !academyDrop && spawnArgs.GetInt( "forcePower", "100" ) < 20 ) || !jkx::SaberThrowHand( *this, hand ) ||
		 !jkx::ClearSaberLaunch( *this, hand ) || !jkx::InitDisarmAngles( *this, *hilt.GetEntity( ) ) ) {
		return false;
	}
	saberThrowStart = gameLocal.time;
	saberMoves.ClearBladeHistory( );
	DropThrownHilt( hand, velocity, true );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_HELD_DISARM t=%d actor=%s cause=%s position=%s velocity=%s\n", gameLocal.time,
						  GetName( ), reason, hand.ToString( 2 ), velocity.ToString( 2 ) );
	}
	return true;
}

bool jkxJedi::DropSaberScriptSP( const idVec3 &position ) {
	if ( !AcademyBehavior( ) || !hilt.GetEntity( ) || jkx::ForceClass( *this, "saber_droid" ) ) {
		return false;
	}
	const bool held = !SaberInFlight( );
	if ( held ) {
		jkx::InitDisarmAngles( *this, *hilt.GetEntity( ) );
		saberThrowStart = gameLocal.time;
		saberMoves.ClearBladeHistory( );
	}
	const idVec3 velocity =
		held ? vec3_origin
			 : spawnArgs.GetVector( spawnArgs.FindKey( "saberDroppedVelocity" ) ? "saberDroppedVelocity"
																				: "saberFlightVelocity" );
	DropThrownHilt( position, velocity, held );
	return true;
}

void jkxJedi::DropThrownHilt( const idVec3 &position, const idVec3 &velocity, bool fromHand ) {
	const idDict *profile =
		AcademyBehavior( ) && hilt.GetEntity( ) ? jkx::SaberHiltDefinition( *hilt.GetEntity( ) ) : NULL;
	const char *off = team == TEAM_MARINE				 ? "saber_off"
					  : GetGameTitle( ) == jkx::GAME_JK3 ? "sound/jk3/weapons/saber/enemy_saber_off.wav"
														 : "sound/jk2/weapons/saber/enemy_saber_off.wav";
	jkx::PlayHiltSound( *this, position, profile ? profile->GetString( "soundOff", off ) : off );
	const float	   spin = jkx::HiltSpinSpeed( spawnArgs.GetInt( "force_saber_throw_level" ) );
	const bool	   returning = !fromHand && spawnArgs.GetBool( "npc_saber_return" );
	const idAngles angles =
		!fromHand
			? jkx::FlyingHiltAngles( returning && !jkx::SpinningReturnSP( *this ), ThrowViewAngles( ).ToForward( ),
									 spawnArgs.GetFloat( "throw_yaw" ), spin, gameLocal.time - saberThrowStart )
			: spawnArgs.GetAngles( "saberLastFlightAngles" );
	jkx::SetLooseHiltSpin( spawnArgs, angles, returning && !jkx::SpinningReturnSP( *this ) ? 0.0f : spin );
	spawnArgs.Delete( "saberSettledTime" );
	spawnArgs.SetInt( "saberBounceCount", 0 );
	spawnArgs.Delete( "saberFlightEnemy" );
	spawnArgs.Delete( "saberFlightBase" );
	spawnArgs.Delete( "saberFlightTip" );
	spawnArgs.SetVector( "npc_saber_position", position );
	spawnArgs.SetVector( "saberDroppedVelocity", velocity );
	spawnArgs.SetBool( "npc_saber_return", true );
	if ( spawnArgs.GetInt( "secondBladeIndex" ) == 1 ) {
		secondBlade.Clear( );
		saberMoves.ResetBladeSample( 1 );
	}
	spawnArgs.SetBool( "saberReturningUnlit", true );
	spawnArgs.SetFloat( "saberEntityDist", 0.0f );
	spawnArgs.SetBool( "saber_active", false );
}

bool jkxJedi::RequestsHiltPickup( ) const {
	if ( !SaberInFlight( ) || spawnArgs.GetInt( "saberSettledTime", "-1" ) < 0 || aifl.scripted || cinematic ) {
		return false;
	}
	// The contact resolver consumes the blocked event when it binds the broken-parry move.
	if ( AcademyBehavior( ) ) {
		const bool broken = jkx::SaberInBrokenParry( saberMoves.Current( ) ) &&
							!jkx::TimerDone( spawnArgs, "parryTime", gameLocal.time );
		return jkx::JediCanPullBackSaberJK3(
			leader.GetEntity( ) != NULL, GetEnemy( ) != NULL, broken, gameLocal.time < GetPainDebounceTime( ),
			IsShadowtrooper( ) || jkx::ForceClass( *this, "alora" ) || BossCharacterJK3( *this ) );
	}
	return jk2::JediRequestsGroundedSaber( leader.GetEntity( ) != NULL, GetEnemy( ) != NULL,
										   gameLocal.time < GetPainDebounceTime( ),
										   SlapsThrownSaber( *this, this ) || IsShadowtrooper( ) );
}

void jkxJedi::UpdateDroppedHilt( idVec3 &position, const idVec3 &hand ) {
	const int now	  = gameLocal.time;
	const int settled = spawnArgs.GetInt( "saberSettledTime", "-1" );
	if ( settled < 0 ) {
		idVec3		 velocity = spawnArgs.GetVector( "saberDroppedVelocity" );
		if ( jkx::StepDroppedHilt( *this, spawnArgs, position, velocity, false ) ) {
			spawnArgs.SetInt( "saberSettledTime", now );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "DUEL_HILT_SETTLE t=%d actor=%s pos=%s\n", now, GetName( ), position.ToString( 2 ) );
			}
		}
		spawnArgs.SetVector( "saberDroppedVelocity", velocity );
		spawnArgs.SetVector( "npc_saber_position", position );
	}
	if ( health <= 0 ) {
		return;
	}
	const bool request = settled >= 0 && RequestsHiltPickup( );
	// WP_SaberPull and WP_SaberReturn still reject the actual broken-parry
	// move even after the AI has selected the hilt as its movement goal.
	if ( jkx::SaberInBrokenParry( saberMoves.Current( ) ) || jkx::SaberYankedSP( *this ) ) {
		return;
	}
	if ( jkx::RecoverDroppedSaberSP( now, settled, false ) ) {
		jkx::PlayHiltSound( *this, position, jkx::SaberCatchSample( *this ) );
		ClearThrownSaber( );
		hilt.GetEntity( )->Show( );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_HILT_RECOVER t=%d actor=%s settled=%d\n", now, GetName( ), settled );
		}
		return;
	}
	if ( request ) {
		trace_t			  clearance;
		const idClipModel hull( ( idTraceModel( thrownHiltBounds ) ) );
		gameLocal.Translation( this, clearance, position, hand, &hull, mat3_identity, MASK_SOLID, this );
		if ( clearance.fraction < 1.0f ||
			 gameLocal.Contents( this, position, &hull, mat3_identity, MASK_SOLID, this ) ) {
			return;
		}
	} else if ( !physicsObj.GetAbsBounds( ).ContainsPoint( position ) ) {
		return;
	}
	spawnArgs.Delete( "saberDroppedVelocity" );
	spawnArgs.Delete( "saberSettledTime" );
	spawnArgs.Delete( "hiltRouteDest" );
	jkx::PlayForceCue( *this, "snd_pull" );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_HILT_PULL t=%d actor=%s settled=%d\n", now, GetName( ), settled );
	}
}

idAngles jkxJedi::ThrowViewAngles( ) {
	idVec3 eye;
	idMat3 axes;
	GetViewPos( eye, axes );
	idAngles aim = axes.ToAngles( );
	aim.pitch -= 8.0f;
	return aim;
}

idVec3 jkxJedi::ThrownSaberAim( const idVec3 &hand, float distance ) {
	return jkx::ThrownAimPoint( *this, hand, ThrowViewAngles( ).ToForward( ), distance );
}

void jkxJedi::UpdateThrownSaber( ) {
	idAnimatedEntity *weapon = hilt.GetEntity( );
	idVec3			  hand;
	trace_t			  mountedBlade;
	if ( weapon == NULL || !ReadBlade( hand, mountedBlade ) ) {
		ClearThrownSaber( );
		presentation.Clear( );
		return;
	}
	// Even a wrist hilt flies home to handRPoint. The mounted copy
	// stays bound to its cap while hidden and reappears there on catch.
	idVec3				handPoint = hand;
	idMat3				handAxis;
	const jointHandle_t joint = animator.GetJointHandle( "rhand" );
	if ( joint != INVALID_JOINT ) {
		GetJointWorldTransform( joint, gameLocal.time, handPoint, handAxis );
	}
	idVec3		 position	 = spawnArgs.GetVector( "npc_saber_position" );
	if ( health > 0 && spawnArgs.GetBool( "npc_saber_return" ) && !jkx::SaberYankedSP( *this ) &&
		 ( position - handPoint ).LengthSqr( ) <= Square( 16.0f ) ) {
		trace_t clearance;
		bool	startSolid;
		jkx::TraceSaberCatch( *this, handPoint, clearance, startSolid );
		const jkx::saberMoveName_t moveName = saberMoves.Current( );
		const bool				   broken	= jkx::SaberInBrokenParry( moveName );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_CATCH_CHECK t=%d actor=%s distance=%.2f startSolid=%d fraction=%.4f broken=%d\n",
							  gameLocal.time, GetName( ), ( position - handPoint ).Length( ), int( startSolid ),
							  clearance.fraction, int( broken ) );
		}
		if ( !startSolid && clearance.fraction == 1.0f && !broken && health > 0 ) {
			jkx::PlayHiltSound( *this, position, jkx::SaberCatchSample( *this ) );
			ClearThrownSaber( );
			weapon->Show( );
			IgniteBlade( GetEnemy( ), false );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "DUEL_SABER_CATCH t=%d actor=%s\n", gameLocal.time, GetName( ) );
			}
		}
		return;
	}
	if ( spawnArgs.FindKey( "saberDroppedVelocity" ) ) {
		UpdateDroppedHilt( position, handPoint );
		if ( SaberInFlight( ) ) {
			PresentThrownHilt( *weapon, position, true );
		}
		return;
	}
	const int rank		= spawnArgs.GetInt( "force_saber_throw_level" );
	bool	  returning = spawnArgs.GetBool( "npc_saber_return" );
	const int  elapsed	 = gameLocal.time - saberThrowStart;
	const bool broken	 = jkx::SaberInBrokenParry( saberMoves.Current( ) );
	const bool atRange	 = rank == 1 && ( position - handPoint ).Length( ) >= spawnArgs.GetFloat( "saberEntityDist" );
	// WP_ForcePowerDrain exempts NPCs, but the availability check is
	// still made every 100 ms while guiding a third-level throw.
	bool exhausted = false;
	if ( !returning && rank == 3 && gameLocal.time >= spawnArgs.GetInt( "saberThrowDrain" ) ) {
		exhausted = spawnArgs.GetInt( "forcePower", "100" ) < 1;
		if ( !exhausted ) {
			spawnArgs.SetInt( "saberThrowDrain", gameLocal.time + 100 );
		}
	}
	if ( !returning && !broken && spawnArgs.GetBool( "saber_active" ) &&
		 ( jkx::RecallFlyingSaberSP( rank, elapsed, true, atRange, exhausted ) ||
		   jk2::JediReleaseThrow( elapsed, rank, spawnArgs.GetBool( "no_ranged_fire" ),
								  gameLocal.time < spawnArgs.GetInt( "force_speed_until" ), broken ) ) ) {
		returning = true;
		spawnArgs.SetBool( "npc_saber_return", true );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_THROW_RELEASE t=%d actor=%s launch=%d rank=%d dontFire=%d\n", gameLocal.time,
							  GetName( ), saberThrowStart, rank, int( spawnArgs.GetBool( "no_ranged_fire" ) ) );
		}
	}
	idVec3		 destination = returning ? ThrownSaberAim( handPoint, spawnArgs.GetFloat( "saberEntityDist" ) )
										 : spawnArgs.GetVector( "npc_saber_aim" );
	idActor		*homing		 = NULL;
	if ( !returning && rank >= 2 ) {
		if ( rank == 3 ) {
			homing = jkx::ThrownSaberEnemy( *this, GetEnemy( ), handPoint, position, DebugActions( ) );
		}
		if ( homing != NULL ) {
			const idVec3 origin	 = jkx::OutcastActorOrigin( *homing );
			const float	 command = ( origin - handPoint ).Length( );
			spawnArgs.SetFloat( "saberEntityDist", command );
			destination = origin;
			destination.z += ( homing->GetPhysics( )->GetAbsBounds( )[ 1 ].z - origin.z ) * 0.5f;
			if ( DebugActions( ) ) {
				gameLocal.Printf( "DUEL_THROW_TARGET t=%d actor=%s target=%s command=%.2f hand=%s origin=%s\n",
								  gameLocal.time, GetName( ), homing->GetName( ), command, handPoint.ToString( 2 ),
								  origin.ToString( 2 ) );
			}
		} else {
			destination = ThrownSaberAim( handPoint, spawnArgs.GetFloat( "saberEntityDist" ) );
		}
		spawnArgs.SetVector( "npc_saber_aim", destination );
	}
	if ( !returning && rank == 1 ) {
		destination =
			position + spawnArgs.GetFloat( "saberLaunchDistance" ) * spawnArgs.GetVector( "saberFlightDirection" );
	}
	idVec3		 travel		 = destination - position;
	const float	 distance	 = travel.Normalize( );
	spawnArgs.SetVector( "saberFlightDirection", travel );
	const float	 targetMaxX	 = homing ? homing->GetPhysics( )->GetBounds( )[ 1 ].x : 0.0f;
	// Rank one retains the launch velocity until the return begins.
	const float steeringDistance = rank == 1 && !returning ? spawnArgs.GetFloat( "saberLaunchDistance" ) : distance;
	const float speed  = jk2::SaberFlightSpeed( rank, returning, steeringDistance, homing != NULL, targetMaxX );
	spawnArgs.SetVector( "saberFlightVelocity", travel * speed );
	const float stride = speed * MS2SEC( gameLocal.msec );

	trace_t trace;
	gameLocal.TraceBounds( this, trace, position, position + travel * Min( stride, distance ), thrownHiltBounds,
						   saberMoves.FlyingHiltMask( CurrentBladeLength( ) > 0.0f ), this );
	const idVec3 sweepStart = position;
	position				= trace.endpos;
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_HILT_STEP t=%d actor=%s rank=%d returning=%d target=%d maxX=%.2f distance=%.4f "
						  "steeringDistance=%.4f speed=%.4f dt=%d fraction=%.5f travel=%.4f\n",
						  gameLocal.time, GetName( ), rank, int( returning ), int( homing != NULL ), targetMaxX,
						  distance, steeringDistance, speed, gameLocal.msec, trace.fraction,
						  ( position - sweepStart ).Length( ) );
	}
	idEntity  *hit			= trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
	const bool brush =
		hit != NULL && jkx::HandleHiltImpact( *this, trace, travel, !spawnArgs.GetBool( "saberReturningUnlit" ) );
	const bool wall			= !brush && hit != NULL && !hit->fl.takedamage;
	if ( returning || wall ) {
		float command = spawnArgs.GetFloat( "saberEntityDist" );
		if ( wall ) {
			int remaining = spawnArgs.GetInt( "saberBounceCount", "300" );
			if ( !jkx::BounceReturningHilt( *this, *hit, trace, handPoint, returning, DebugActions( ), position,
											command, remaining ) ) {
				DropThrownHilt( position, travel * speed );
				PresentThrownHilt( *weapon, position, returning );
				return;
			}
			spawnArgs.SetInt( "saberBounceCount", remaining );
		}
		command = jkx::ReturningHiltDistance( command, handPoint, sweepStart );
		spawnArgs.SetFloat( "saberEntityDist", command );
	}
	spawnArgs.SetVector( "npc_saber_position", position );
	if ( !spawnArgs.GetBool( "saberReturningUnlit" ) ) {
		// PresentThrownHilt deploys the entire primary. For Academy compare
		// the second live blade as well, including a held left-hand saber.
		float	  length = MaxBladeLength( );
		const int index	 = spawnArgs.GetInt( "secondBladeIndex" );
		if ( AcademyBehavior( ) && ( index == 1 || ( index == 8 && ActiveOffhandJK3( ) ) ) ) {
			idAnimatedEntity *second = index == 8 ? OffhandHilt( ) : weapon;
			const idDict	 *def	 = second ? jkx::SaberHiltDefinition( *second ) : NULL;
			if ( def && ( index == 8 || !def->GetBool( "singleBladeThrowable" ) ) ) {
				const float extension = index == 8 && length > 0.0f ? CurrentBladeLength( ) / length : 1.0f;
				const float maximum	  = def->GetFloat( index == 8 ? "saberLength1" : "saberLength2",
													   def->GetString( "saberLength", "32" ) );
				length				  = Max( length, extension * maximum );
			}
		}
		jkx::ThrownSaberAlert( *this, position, length );
	}
	if ( !brush && DeflectThrownHilt( hit, position, this ) ) {
		DropThrownHilt( position, travel * speed );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_HILT_DROP t=%d actor=%s target=%s\n", gameLocal.time, GetName( ), hit->GetName( ) );
		}
		PresentThrownHilt( *weapon, position, returning );
		return;
	}
	if ( !brush && !returning && !broken && trace.fraction < 1.0f ) {
		returning = true;
		spawnArgs.SetBool( "npc_saber_return", true );
	}
	PresentThrownHilt( *weapon, position, returning );
}

void jkxJedi::PresentThrownHilt( idAnimatedEntity &weapon, const idVec3 &position, bool returning ) {
	const idDict  *definition = jkx::SaberHiltDefinition( weapon );
	renderEntity_t model;
	idVec3		   bladeBase;
	idMat3		   bladeAxis;
	const float	   spin = jkx::HiltSpinSpeed( spawnArgs.GetInt( "force_saber_throw_level" ) );
	const idAngles angles =
		spawnArgs.FindKey( "saberDroppedVelocity" )
			? jkx::LooseHiltAngles( spawnArgs )
			: jkx::FlyingHiltAngles( returning && !jkx::SpinningReturnSP( *this ), ThrowViewAngles( ).ToForward( ),
									 spawnArgs.GetFloat( "throw_yaw" ), spin, gameLocal.time - saberThrowStart );
	if ( definition == NULL ||
		 !jkx::SaberFlightModel( weapon, *definition, position, angles, model, bladeBase, bladeAxis ) ) {
		ClearThrownSaber( );
		weapon.Show( );
		return;
	}
	spawnArgs.SetAngles( "saberLastFlightAngles", angles );
	weapon.Hide( );
	model.entityNum = entityNumber;
	if ( thrownHiltHandle == -1 ) {
		thrownHiltHandle = gameRenderWorld->AddEntityDef( &model );
	} else {
		gameRenderWorld->UpdateEntityDef( thrownHiltHandle, &model );
	}
	if ( spawnArgs.GetBool( "saberReturningUnlit" ) ) {
		presentation.Clear( );
		return;
	}
	const idVec3 endpoint = bladeBase - bladeAxis[ 0 ] * MaxBladeLength( );
	trace_t		 blade;
	gameLocal.TracePoint( this, blade, bladeBase, endpoint, MASK_SOLID, this );
	PresentBlade( bladeBase, blade );
	const bool previous = spawnArgs.FindKey( "saberFlightBase" ) != NULL;
	if ( saberMoves.SubmitThrow( *this, position, bladeBase, blade.endpos, spawnArgs.GetVector( "saberFlightBase" ),
								 spawnArgs.GetVector( "saberFlightTip" ), previous, returning ) ) {
		spawnArgs.SetVector( "saberFlightBase", bladeBase );
		spawnArgs.SetVector( "saberFlightTip", blade.endpos );
	}
	if ( AcademyBehavior( ) && spawnArgs.GetInt( "secondBladeIndex" ) == 1 ) {
		const float length = definition->GetBool( "singleBladeThrowable" )
								 ? 0.0f
								 : definition->GetFloat( "saberLength2", definition->GetString( "saberLength", "32" ) );
		const idVec3 tint  = spawnArgs.GetVector( "saber_tint2", spawnArgs.GetString( "saber_tint", "1 0.25 0.20" ) );
		jkx::PresentExtraFlightBlade( *this, weapon, *definition, model, saberMoves, secondBlade, 1, length, tint,
									  position, returning );
	}
}

bool jkxJedi::ClearPathToSpot( const idEntity &target, const idVec3 &dest ) {
	return jkx::ClearPathToSpot( *this, &target, dest, DebugActions( ) );
}

bool jkxJedi::FaceChaseGoal( const idEntity &opponent ) {
	const idVec3   spot = opponent.IsType( idActor::Type ) ? static_cast<const idActor &>( opponent ).GetEyePosition( )
														   : opponent.GetPhysics( )->GetOrigin( );
	return FaceChaseGoal( spot );
}

bool jkxJedi::FaceChaseGoal( const idVec3 &spot ) {
	const idAngles desired	  = ( spot - GetEyePosition( ) ).ToAngles( );
	const float	   yaw		  = idMath::AngleNormalize360( desired.yaw );
	const float	   pitch	  = idMath::AngleNormalize360( desired.pitch );
	const float	   speedScale = jkx::ForceMovementRate( *this );
	const float	   step		  = ( 60.0f + move.turnRate * speedScale * 3.0f ) * 0.05f;
	const float	   cmdYaw	  = jk2::JediFacingCommand( yaw, idMath::AngleDelta( move.current_yaw, yaw ), step );
	const float	   cmdPitch	  = jk2::JediFacingCommand( pitch, idMath::AngleDelta( lookAng.pitch, pitch ), step );
	move.current_yaw		  = idMath::AngleNormalize180( cmdYaw );
	move.ideal_yaw			  = move.current_yaw;
	move.turnVel			  = 0.0f;
	lookAng.pitch			  = idMath::AngleNormalize180( cmdPitch );
	viewAxis				  = idAngles( 0.0f, move.current_yaw, 0.0f ).ToMat3( );
	const bool facing		  = jk2::JediFacingEnemy( yaw, cmdYaw, pitch, cmdPitch );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_CHASE_AIM t=%d actor=%s yaw=%.5f pitch=%.5f cmdYaw=%.5f cmdPitch=%.5f facing=%d\n",
						  gameLocal.time, GetName( ), yaw, pitch, cmdYaw, cmdPitch, int( facing ) );
	}
	return facing;
}

// Outcast Jedi_Jumping faces the chase goal until the active jump ends.
bool jkxJedi::Jumping( const idVec3 &goal, int now ) {
	if ( AcademyBehavior( ) ) {
		if ( !spawnArgs.FindKey( "waypointJumpTime" ) ) {
			return false;
		}
		TurnToward( spawnArgs.GetVector( "waypointJumpDest" ) );
		return true;
	}
	if ( !jk2::JediTimerActive( spawnArgs.GetInt( "forceJumpChasing" ), now ) ) {
		return false;
	}
	TurnToward( goal );
	return true;
}

void jkxJedi::FollowLeaderJump( idActor &guide ) {
	const int now = gameLocal.time;
	if ( guide.health <= 0 || cinematic || aifl.scripted ) {
		return;
	}
	const idVec3 start	  = GetPhysics( )->GetOrigin( );
	const bool	 chasingHilt = RequestsHiltPickup( );
	const idVec3 goal = chasingHilt ? spawnArgs.GetVector( "npc_saber_position" ) : guide.GetPhysics( )->GetOrigin( );
	if ( Jumping( goal, now ) ) {
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_FOLLOW_FACING t=%d actor=%s ideal=%.2f goalYaw=%.2f yaw=%.2f\n", now, GetName( ),
							  move.ideal_yaw, ( goal - start ).ToYaw( ), move.current_yaw );
		}
		return;
	}
	// Academy uses STEER's blocked-target recovery instead of the
	// immediate Outcast follower leap. Hilt recovery with a live enemy
	// is handled separately by the combat decision below.
	if ( AcademyBehavior( ) ) {
		return;
	}
	const bool	 priorHiltRoute	  = chasingHilt && move.moveCommand == MOVE_TO_POSITION &&
									spawnArgs.FindKey( "hiltRouteDest" ) &&
									move.moveDest.Compare( spawnArgs.GetVector( "hiltRouteDest" ), CM_CLIP_EPSILON );
	const bool	 previousBlocked  = move.fl.blocked;
	const idVec3 previousWaypoint = move.goalPos;
	if ( chasingHilt ) {
		const bool routed = MoveTo( goal );
		if ( routed && !move.fl.done ) {
			spawnArgs.SetVector( "hiltRouteDest", move.moveDest );
		} else {
			spawnArgs.Delete( "hiltRouteDest" );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_FOLLOW_HILT t=%d actor=%s hilt=%s guide=%s routed=%d\n", now, GetName( ),
							  goal.ToString( 2 ), guide.GetPhysics( )->GetOrigin( ).ToString( 2 ), int( routed ) );
		}
	}
	if ( CombatPhase( ) != READY && !( chasingHilt && CombatPhase( ) == SABER_FLIGHT ) ) {
		return;
	}
	const float	 distance = ( goal - start ).Length( );
	// Outcast initializes blockedDest to the leader and replaces it with the
	// attempted waypoint when navigation finds a route. goalPos is the AAS
	// waypoint before avoidance; an unreachable route can hold a wander goal.
	const idVec3 blockedDest =
		chasingHilt ? previousWaypoint : ( move.fl.goalUnreachable ? move.goalEntityOrigin : move.goalPos );
	const bool retryBlocked = jk2::JediRetryFollowJump(
		previousBlocked,
		chasingHilt ? priorHiltRoute : ( move.moveCommand == MOVE_TO_ENTITY && move.goalEntity.GetEntity( ) == &guide ),
		blockedDest.z - start.z );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_FOLLOW_ROUTE t=%d actor=%s command=%d guideGoal=%d blocked=%d unreachable=%d start=%s "
						  "guide=%s waypoint=%s\n",
						  now, GetName( ), int( move.moveCommand ), int( move.goalEntity.GetEntity( ) == &guide ),
						  int( move.fl.blocked ), int( move.fl.goalUnreachable ), start.ToString( 2 ),
						  goal.ToString( 2 ), blockedDest.ToString( 2 ) );
	}
	const bool close = !chasingHilt && distance < FollowDistance( ) * 0.83f;
	if ( close && !retryBlocked ) {
		return;
	}
	idBounds hull = GetPhysics( )->GetBounds( );
	hull[ 0 ].z += 18.0f;
	trace_t trace;
	gameLocal.TraceBounds( this, trace, start, goal, hull, MASK_MONSTERSOLID & ~CONTENTS_BODY, this );
	bool blockedAhead = trace.fraction < 1.0f;
	if ( blockedAhead && idMath::Fabs( goal.z - start.z ) <= 48.0f ) {
		const float radius	= Max( hull[ 1 ].x, hull[ 1 ].y );
		idEntity   *blocker = gameLocal.GetTraceEntity( trace );
		if ( distance * ( 1.0f - trace.fraction ) <= radius ||
			 ( blocker && blocker->IsType( idDoor::Type ) &&
			   jkx::EntIsUnlockedDoor( *static_cast<idDoor *>( blocker ), blocker->GetGameTitle( ) == jkx::GAME_JK3 ) &&
			   ( trace.endpos - start ).LengthSqr( ) >= Square( 16.0f ) ) ) {
			blockedAhead = false;
		}
	}
	if ( !close && blockedAhead &&
		 ( chasingHilt ? CanSeeFrom( GetEyePosition( ), goal, false ) : CanSee( &guide, false ) ) &&
		 ( chasingHilt ? FaceChaseGoal( goal ) : FaceChaseGoal( guide ) ) &&
		 TryJumpChase( goal, chasingHilt ? NULL : &guide, chasingHilt ) ) {
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_FOLLOW_JUMP t=%d actor=%s leader=%s rise=%.1f\n", now, GetName( ),
							  chasingHilt ? "hilt" : guide.GetName( ), goal.z - start.z );
		}
		return;
	}
	if ( retryBlocked ) {
		spawnArgs.SetInt( "jumpChaseDebounce", -1 );
		const idVec3 routeEnd = move.moveDest;
		const bool	 jumped	  = TryJumpChase( blockedDest, NULL, chasingHilt );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_FOLLOW_BLOCKED t=%d actor=%s dest=%s jumped=%d routeEnd=%s\n", now, GetName( ),
							  blockedDest.ToString( 2 ), int( jumped ), routeEnd.ToString( 2 ) );
		}
	}
}

void jkxJedi::ApplyChaseCommand( ) {
	spawnArgs.SetInt( "duel_forwardmove", 127 );
	if ( jk2::JediTimerActive( spawnArgs.GetInt( "saberDuckUntil" ), gameLocal.time ) ) {
		spawnArgs.SetInt( "saberDuckUntil", -1 );
	}
}

// Check where the native hull can land after the final retail arc strikes a wall.
static bool ChaseWallLanding( jkxJedi &actor, const trace_t &wall, idVec3 velocity, float gravity, int mask ) {
	if ( wall.c.entityNum != ENTITYNUM_WORLD || wall.c.contents & CONTENTS_MONSTERCLIP ||
		 idMath::Fabs( wall.c.normal.z ) > 0.01f ) {
		return false;
	}
	// Match idPhysics_Monster::SlideMove's overbounce at the impact.
	velocity.ProjectOntoPlane( wall.c.normal, 1.001f );
	const idVec3 start	  = wall.endpos;
	const float	 duration = ( velocity.z + idMath::Sqrt( Square( velocity.z ) + 2.0f * gravity * 128.0f ) ) / gravity;
	idVec3		 previous = start;
	for ( int sample = 1; sample <= 24; ++sample ) {
		const float	 time  = duration * sample / 24;
		const idVec3 point = start + velocity * time - idVec3( 0, 0, 0.5f * gravity * time * time );
		trace_t		 contact;
		if ( jk2::TraceMovementHull( actor, contact, previous, point, actor.GetPhysics( )->GetBounds( ), mask ) ) {
			return false;
		}
		if ( contact.fraction < 1.0f ) {
			return contact.c.entityNum == ENTITYNUM_WORLD && contact.c.normal.z > 0.7f &&
				   !( contact.c.contents & CONTENTS_MONSTERCLIP );
		}
		previous = point;
	}
	return false;
}

bool jkxJedi::TryJumpChase( const idVec3 &goal, idEntity *goalEntity, bool chasingHilt, bool allowShortJump ) {
	const phase_t phase		= CombatPhase( );
	const bool		   mobileCut   = ( phase == WINDUP || phase == STRIKE || phase == TRANSITION ||
									   saberMoves.Phase( ) == jkxSaberMoveController::PHASE_RETURN ) &&
									 !saberMoves.FullBody( saberMoves.Current( ), saberAnimLevel );
	const idAnimBlend &legs		   = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const bool wallRunning = spawnArgs.GetInt( "wallRunSide" ) != 0;
	if ( ( phase != READY && !mobileCut && !wallRunning && !( phase == SABER_FLIGHT && chasingHilt ) ) ||
		 aifl.scripted || spawnArgs.GetBool( "no_acrobatics" ) ||
		 jk2::JediTimerActive( spawnArgs.GetInt( "jumpChaseDebounce" ), gameLocal.time ) ||
		 ( !wallRunning && GetPhysics( )->GetGravity( ).z < 0.0f && !GetPhysics( )->HasGroundContacts( ) ) ||
		 ( goalEntity && goalEntity->IsType( idActor::Type ) && !goalEntity->GetPhysics( )->HasGroundContacts( ) ) ) {
		return false;
	}
	if ( jk2::InKnockdown( legs, gameLocal.time ) || InChaseRoll( legs, gameLocal.time ) ) {
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_CHASE_POSE t=%d actor=%s legs=%s remaining=%d\n", gameLocal.time, GetName( ),
							  legs.AnimFullName( ), legs.GetEndTime( ) - gameLocal.time );
		}
		return false;
	}
	idPhysics	*physics = GetPhysics( );
	const idVec3 origin	 = physics->GetOrigin( );
	idVec3		 toward	 = goal - origin;
	const float	 rise	 = toward.z;
	toward.z			 = 0.0f;
	const float distance = toward.Normalize( );
	// Outcast only jump-chases targets within 550 horizontal units. The
	// ordinary native movement path still owns approaches on level ground.
	const jk2::jediChaseStep_t step = jk2::JediChaseStep( health, distance, rise );
	if ( step == jk2::jediChaseStep_t::NONE ) {
		return false;
	}
	TurnToward( goal );
	if ( step == jk2::jediChaseStep_t::ADVANCE ) {
		const int delay = 2000 + JediRandomInt( 3001 );
		spawnArgs.SetInt( "jumpChaseDebounce", gameLocal.time + delay );
		ApplyChaseCommand( );
		// Retail writes forwardmove directly even when the enemy has no AAS route.
		spawnArgs.SetInt( "chaseForwardUntil", spawnArgs.GetInt( "nextDuelThink" ) );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_CHASE_ADVANCE t=%d actor=%s health=%d rise=%.2f retry=%d\n", gameLocal.time,
							  GetName( ), health, rise, gameLocal.time + delay );
		}
		return true;
	}
	if ( step == jk2::jediChaseStep_t::JUMP ) {
		const idAnim *run = animator.GetAnim( GetAnim( ANIMCHANNEL_LEGS, "run" ) );
		const float	  speed =
			run && run->Length( ) > 0 ? run->TotalMovementDelta( ).Length( ) * 1000.0f / run->Length( ) : 0.0f;
		const idVec3 current = physics->GetLinearVelocity( );
		// Jedi_TryJump accepts forward/up before movement checks whether up can execute.
		const int retry = gameLocal.time + 2000 + JediRandomInt( 3001 );
		spawnArgs.SetInt( "jumpChaseDebounce", retry );
		ApplyChaseCommand( );
		const bool launched =
			allowShortJump &&
			JumpWithClearance( 225, toward * speed - idVec3( current.x, current.y, 0 ), true, false, goalEntity );
		if ( !launched ) {
			spawnArgs.SetInt( "chaseForwardUntil", spawnArgs.GetInt( "nextDuelThink" ) );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_SHORT_CHASE t=%d actor=%s launched=%d forward=%d retry=%d\n", gameLocal.time,
							  GetName( ), int( launched ), spawnArgs.GetInt( "duel_forwardmove" ), retry );
		}
		return true;
	}
	// A short chase issues forward/up input. A long chase takes both animation
	// channels, so leave a committed move to its controller.
	if ( mobileCut || wallRunning ) {
		return false;
	}
	const idBounds &bounds = goalEntity ? goalEntity->GetPhysics( )->GetBounds( ) : physics->GetBounds( );
	idVec3			landing;
	const bool		supported = jk2::JediChaseLanding(
		JediRandomInt, goalEntity && goalEntity == GetEnemy( ), bounds[ 0 ].x, bounds[ 1 ].x, bounds[ 0 ].y,
		bounds[ 1 ].y, [ & ]( float x, float y ) {
			landing = goal + idVec3( x, y, 0.0f );
			trace_t floor;
			gameLocal.TraceBounds( this, floor, landing + idVec3( 0, 0, CM_CLIP_EPSILON ),
								   landing - idVec3( 0, 0, 128 ), physics->GetBounds( ), MASK_MONSTERSOLID,
								   goalEntity ? goalEntity : this );
			const bool safe = floor.fraction < 1.0f && floor.c.normal.z > 0.7f &&
							  !gameLocal.Contents( this, landing, physics->GetClipModel( ), physics->GetAxis( ),
												   MASK_MONSTERSOLID, goalEntity ? goalEntity : this );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "DUEL_CHASE_LANDING t=%d actor=%s offset=%.2f %.2f fraction=%.4f supported=%d\n",
								  gameLocal.time, GetName( ), x, y, floor.fraction, int( safe ) );
			}
			return safe;
		} );
	if ( !supported ) {
		return false;
	}
	// Jedi_Jump changes the flight time when an obstruction clips the first arc.
	// Outcast computes shotVel with ps.gravity, but evaluates TR_GRAVITY with g_gravity.
	const float		   actorGravity = -physics->GetGravity( ).z;
	const float		   worldGravity = g_gravity.GetFloat( );
	const int		   count		= sizeof( chaseSpeeds ) / sizeof( chaseSpeeds[ 0 ] );
	const int		   preferred	= PreferredChaseArc( origin, landing, goalEntity, actorGravity, worldGravity );
	// Validate the preferred flight with the native hull. If obstructed, try the other speeds in order.
	for ( int candidate = -1; candidate < count; ++candidate ) {
		if ( candidate == preferred ) {
			continue;
		}
		const int	attempt	 = candidate < 0 ? preferred : candidate;
		const float duration = ( landing - origin ).Length( ) / chaseSpeeds[ attempt ];
		if ( duration <= 0.0f ) {
			continue;
		}
		idVec3 launch = ( landing - origin ) / duration;
		launch.z += 0.5f * actorGravity * duration;
		const int	solidMask	 = physics->GetClipMask( ) & ~CONTENTS_MONSTERCLIP;
		bool		clear		 = false;
		bool		shortLanding = false;
		const char *reason		 = "floor";
		trace_t		segment;
		idVec3		previous = origin;
		const int	steps	 = 24;
		for ( int sample = 1; sample <= steps; ++sample ) {
			const float	 time  = duration * sample / steps;
			const idVec3 point = origin + launch * time - idVec3( 0, 0, 0.5f * worldGravity * time * time );
			const int	 mask  = point.z < previous.z ? solidMask : solidMask | CONTENTS_MONSTERCLIP;
			// Sweep the same clip model as idPhysics_Monster::SlideMove. A
			// stationary bounding box can overlap the supporting floor while
			// the actor's actual hull is free to move away from it.
			gameLocal.Translation( this, segment, previous, point, physics->GetClipModel( ),
								   physics->GetClipModel( )->GetAxis( ), mask, this );
			if ( segment.fraction < 1.0f ) {
				const bool walkable = !( segment.c.contents & CONTENTS_MONSTERCLIP ) && segment.c.normal.z > 0.7f;
				const bool close	= ( segment.endpos - landing ).LengthSqr( ) < 4096.0f;
				const bool last		= attempt + 1 == count;
				// Jedi_Jump launches its final shotVel when every approach is blocked.
				// Accept a short landing when this hull actually intercepts a walkable surface.
				const bool hitGoal = goalEntity && gameLocal.GetTraceEntity( segment ) == goalEntity;
				shortLanding	   = !hitGoal && walkable && last && !close;
				clear			   = hitGoal || ( walkable && close ) || shortLanding;
				reason			   = shortLanding ? "short_landing" : "impact";
				if ( last && !clear && actorGravity > 0.0f ) {
					const float impactTime = duration * ( sample - 1 + segment.fraction ) / steps;
					if ( ChaseWallLanding( *this, segment, launch - idVec3( 0, 0, worldGravity * impactTime ),
										   actorGravity, physics->GetClipMask( ) ) ) {
						clear  = true;
						reason = "wall_landing";
					}
				}
				break;
			}
			if ( sample == steps ) {
				gameLocal.TraceBounds( this, segment, point, point - idVec3( 0, 0, 128 ), physics->GetBounds( ),
									   solidMask, this );
				clear  = segment.fraction < 1.0f;
				reason = "floor";
			}
			previous = point;
		}
		// Jedi_Jump retains the last shotVel after seven blocked chords. Check the
		// physical flight to its first support before committing that fallback.
		if ( !clear && attempt + 1 == count ) {
			const char *flightReason;
			if ( JumpTrajectoryClear( launch, goalEntity, flightReason ) ) {
				clear  = true;
				reason = "fallback_landing";
			}
		}
		if ( DebugActions( ) ) {
			const idEntity *hit = segment.fraction < 1.0f ? gameLocal.GetTraceEntity( segment ) : NULL;
			gameLocal.Printf(
				"JEDI_CHASE_ARC t=%d actor=%s speed=%.0f clear=%d reason=%s hit=%s normalZ=%.3f dist=%.2f\n",
				gameLocal.time, GetName( ), chaseSpeeds[ attempt ], int( clear ), reason,
				hit ? hit->GetName( ) : "none", segment.fraction < 1.0f ? segment.c.normal.z : 0.0f,
				( segment.endpos - landing ).Length( ) );
		}
		const char *clip = jk2::JediTakeoffClip( 127, 0, true, Rank( ) );
		if ( clear ) {
			if ( !StartPhase( JUMP_CHASE, clip, false, true ) ) {
				return false;
			}
			PlayJumpTakeoff( 127, 0, true );
			spawnArgs.SetInt( "forceJumpChasing", gameLocal.time + 2000 + JediRandomInt( 1001 ) );
			spawnArgs.SetInt( "jumpChaseDebounce", gameLocal.time + 2000 + JediRandomInt( 3001 ) );
			TurnToward( goal );
			physics->SetLinearVelocity( launch );
			spawnArgs.SetBool( "duelJumping", true );
			ApplyChaseCommand( );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "DUEL_CHASE_LAUNCH t=%d actor=%s gravity=%.2f worldGravity=%.2f duration=%.5f "
								  "delta=%s velocity=%s\n",
								  gameLocal.time, GetName( ), actorGravity, worldGravity, duration,
								  ( landing - origin ).ToString( 3 ), launch.ToString( 3 ) );
				gameLocal.Printf( "DUEL_JUMP t=%d actor=%s request=pursuit charge=%d safe=1 reason=%s\n",
								  gameLocal.time, GetName( ), int( launch.z ),
								  shortLanding || !idStr::Cmp( reason, "wall_landing" ) ? reason : "clear_arc" );
			}
			jkx::PlayForceCue( *this, "snd_jump" );
			return true;
		}
	}
	return false;
}

static bool ReadHiltSocket( jkxNPC &actor, idAnimatedEntity *weapon, int slot, int blade, idVec3 &base, idMat3 &axis ) {
	const idDict	 *def	 = weapon ? jkx::SaberHiltDefinition( *weapon ) : NULL;
	if ( def == NULL ) {
		return false;
	}
	if ( actor.GetGameTitle( ) == jkx::GAME_JK3 && def->GetBool( "boltToWrist" ) ) {
		idVec3 offset;
		idMat3 socket;
		if ( !jkx::SaberWristPose( actor, slot, base, axis ) ||
			 !jkx::SaberHiltSocket( *weapon, *def, offset, socket, blade ) ) {
			return false;
		}
		base += offset * axis;
		axis = socket * axis;
		return true;
	}
	const bool			configured = def->FindKey( "blade1_joint" ) != NULL;
	const jointHandle_t socket	   = weapon->GetAnimator( )->GetJointHandle(
		def->GetString( configured ? va( "blade%d_joint", blade ) : "saber_flash_joint" ) );
	if ( socket == INVALID_JOINT || !weapon->GetJointWorldTransform( socket, gameLocal.time, base, axis ) ) {
		return false;
	}
	idMat3 flash;
	def->GetMatrix( configured ? va( "blade%d_axis", blade ) : "saber_flash_axis", NULL, flash );
	base += def->GetVector( configured ? va( "blade%d_origin", blade ) : "saber_flash_origin" ) * axis;
	axis = flash * axis;
	return true;
}

bool jkxJedi::ReadBladeSocket( idVec3 &base, idMat3 &axis ) {
	return ReadHiltSocket( *this, hilt.GetEntity( ), 0, 1, base, axis );
}

void jkxJedi::UpdateSecondBlade( float extension, bool damaging ) {
	const int index = spawnArgs.GetInt( "secondBladeIndex" );
	if ( index != 1 && index != 8 ) {
		return;
	}
	if ( !( spawnArgs.GetInt( "scriptBladeMask", "-1" ) & ( 1 << index ) ) ) {
		extension = 0;
	}
	idAnimatedEntity *weapon = index == 8 ? OffhandHilt( ) : hilt.GetEntity( );
	const int		  blade	 = index == 8 ? 1 : 2;
	idVec3			  base;
	idMat3			  axis;
	if ( extension <= 0 || !ReadHiltSocket( *this, weapon, index == 8 ? 1 : 0, blade, base, axis ) ) {
		secondBlade.Clear( );
		saberMoves.ResetBladeSample( index );
		return;
	}
	const idDict *def = jkx::SaberHiltDefinition( *weapon );
	const float	  length =
		extension * def->GetFloat( va( "saberLength%d", blade ), def->GetString( "saberLength", "32" ) );
	const float radius = def->GetFloat( va( "saberRadius%d", blade ), def->GetString( "saberRadius", "3" ) );
	trace_t		solid;
	jkx::TraceHeldBlade( *this, base, -axis[ 0 ], length, solid );
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	secondBlade.PresentScorch( *this, solid, ( solid.endpos - base ).LengthSqr( ) > 0.0001f, index );
	secondBlade.Present(
		*this, base, solid.endpos, spawnArgs.GetVector( "saber_tint2", spawnArgs.GetString( "saber_tint", "0 0 0" ) ),
		extension, 0, viewer ? viewer->GetRenderView( ) : NULL, solid.fraction >= 1.0f,
		damaging || jkx::InCinematicSaberAnim( *this ) ||
			( AcademyBehavior( ) &&
			  jkx::SaberSuperBreakTrailJK3SP( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) ) ),
		true, radius / 3.0f, index );
	if ( spawnArgs.GetBool( "saber_active" ) && length > 1.0f && ( solid.endpos - base ).LengthSqr( ) > 0.0001f ) {
		saberMoves.SubmitBlade( *this, base, solid.endpos, saberAnimLevel, damaging, index,
								solid.fraction < 1.0f && solid.c.entityNum == ENTITYNUM_WORLD );
		if ( DebugActions( ) && gameLocal.isNewFrame ) {
			gameLocal.Printf( "JEDI_BLADE t=%d actor=%s style=%d index=%d base=%s tip=%s\n", gameLocal.time, GetName( ),
							  saberAnimLevel, index, base.ToString( 2 ), solid.endpos.ToString( 2 ) );
		}
	} else {
		saberMoves.ResetBladeSample( index );
	}
}

float jkxJedi::MaxBladeLength( ) const {
	return spawnArgs.GetFloat( "saberLengthMax", "40" );
}

bool jkxJedi::ReadBlade( idVec3 &base, trace_t &trace ) {
	return ReadBlade( base, trace, MaxBladeLength( ) );
}

bool jkxJedi::ReadBlade( idVec3 &base, trace_t &trace, float length ) {
	idMat3 axis;
	if ( !ReadBladeSocket( base, axis ) ) {
		return false;
	}
	jkx::TraceHeldBlade( *this, base, -axis[ 0 ], length, trace );
	return true;
}

void jkxJedi::PresentBlade( const idVec3 &base, const trace_t &solid, float extension ) {
	const idVec3 &tip = solid.endpos;
	presentation.PresentScorch( *this, solid, ( tip - base ).LengthSqr( ) > 0.0001f );
	idPlayer		   *viewer = gameLocal.GetLocalPlayer( );
	const renderView_t *view   = viewer != NULL ? viewer->GetRenderView( ) : NULL;
	const idVec3		tint   = spawnArgs.GetVector( "saber_tint", "1 0.25 0.20" );
	presentation.Present(
		*this, base, tip, tint, extension, 0, view, solid.fraction >= 1.0f,
		CombatPhase( ) == STRIKE || CombatPhase( ) == BUTTERFLY || CombatPhase( ) == FLIP_ATTACK ||
			( SaberInFlight( ) && ( !spawnArgs.GetBool( "npc_saber_return" ) || jkx::SpinningReturnSP( *this ) ) ) ||
			jkx::InCinematicSaberAnim( *this ) ||
			( AcademyBehavior( ) &&
			  jkx::SaberSuperBreakTrailJK3SP( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) ) ) ||
			( GetGameTitle( ) == jkx::GAME_JK2 && spawnArgs.FindKey( "controlledTaunt" ) ),
		true, 1.0f, 0, SaberInFlight( ) );
}

float jkxJedi::CurrentBladeLength( ) const {
	return jkx::SaberBladeLengthAt( spawnArgs.GetFloat( "bladeTravelLength" ), spawnArgs.GetBool( "bladeExtending" ),
									gameLocal.time - spawnArgs.GetInt( "bladeTravelStart" ), 1000, MaxBladeLength( ) );
}

float jkxJedi::UpdateBladeTravel( ) {
	const bool	active	  = spawnArgs.GetBool( "saber_active" );
	const bool	extending = spawnArgs.GetBool( "bladeExtending" );
	const float length	  = CurrentBladeLength( );
	if ( extending != active ) {
		spawnArgs.SetFloat( "bladeTravelLength", length );
		spawnArgs.SetInt( "bladeTravelStart", gameLocal.time );
		spawnArgs.SetBool( "bladeExtending", active );
		const idAnimBlend *torso = animator.CurrentAnim( ANIMCHANNEL_TORSO );
		const bool		   gesture =
			idStr::Icmp( torso->AnimFullName( ), "BOTH_GESTURE1" ) == 0 && torso->GetEndTime( ) > gameLocal.time;
		if ( !aifl.scripted && !gesture && CombatPhase( ) == READY && !saberMoves.Committed( ) &&
			 !( AcademyBehavior( ) && JediDrainGrabJK3( spawnArgs ) ) ) {
			StartMove( active ? jkx::LS_DRAW : jkx::LS_PUTAWAY );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_BLADE_TRAVEL t=%d actor=%s active=%d length=%.2f torso=%s\n", gameLocal.time,
							  GetName( ), int( active ), length,
							  animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
		}
	}
	return length;
}

void jkxJedi::UpdateBlade( ) {
	const idDict *primary =
		AcademyBehavior( ) && hilt.GetEntity( ) ? jkx::SaberHiltDefinition( *hilt.GetEntity( ) ) : NULL;
	jkx::UpdateHeldSaberHum( *this, hilt.GetEntity( ),
							 health > 0 && ( !SaberInFlight( ) || ActiveOffhandJK3( ) ) &&
								 spawnArgs.GetBool( "saber_active" ),
							 primary ? primary->GetString( "soundLoop" ) : NULL );
	if ( SaberInFlight( ) ) {
		const bool	  offhand	= ActiveOffhandJK3( );
		const phase_t heldPhase = CombatPhase( );
		const bool	  cutting	= heldPhase == STRIKE || heldPhase == BUTTERFLY || heldPhase == FLIP_ATTACK;
		if ( spawnArgs.GetInt( "secondBladeIndex" ) == 8 ) {
			UpdateSecondBlade( offhand ? CurrentBladeLength( ) / MaxBladeLength( ) : 0.0f, offhand && cutting );
		}
		if ( offhand && DebugActions( ) && gameLocal.isNewFrame ) {
			gameLocal.Printf( "JEDI_OFFHAND t=%d actor=%s move=%d strike=%d returning=%d\n", gameLocal.time, GetName( ),
							  int( saberMoves.Current( ) ), int( cutting ),
							  int( spawnArgs.GetBool( "npc_saber_return" ) ) );
		}
		UpdateThrownSaber( );
		// PM_TorsoAnimation uses the legs while a loose saber rests on the floor.
		// Leave unfinished reactions and separately owned Force or scripted poses alone.
		const phase_t phase = CombatPhase( );
		if ( SaberUnavailable( ) && health > 0 && !aifl.scripted && !cinematic &&
			 !jkx::SaberInBrokenParry( saberMoves.Current( ) ) &&
			 ( phase == READY || phase == SABER_FLIGHT || phase == RECOVER ) ) {
			const idAnimBlend *torso = animator.CurrentAnim( ANIMCHANNEL_TORSO );
			const idAnimBlend *legs	 = animator.CurrentAnim( ANIMCHANNEL_LEGS );
			if ( spawnArgs.GetInt( "saberSettledTime", "-1" ) < 0 ) {
				const char *clip  = torso->AnimFullName( );
				const bool	dodge = !idStr::Icmpn( clip, "BOTH_DODGE_", 11 );
				const bool force = !idStr::Icmpn( clip, "BOTH_FORCE", 10 ) ||
								   !idStr::Icmpn( clip, "BOTH_MINDTRICK", 14 ) || !idStr::Icmp( clip, "BOTH_CHOKE1" ) ||
								   !idStr::Icmp( clip, "BOTH_GESTURE1" ) || !idStr::Icmp( clip, "BOTH_RESISTPUSH" );
				const int  pull	 = GetAnim( ANIMCHANNEL_TORSO, "BOTH_SABERPULL" );
				if ( pull && torso->AnimNum( ) != pull && !dodge &&
					 ( !force || ( torso->GetEndTime( ) >= 0 && torso->GetEndTime( ) - gameLocal.time < 300 ) ) ) {
					animator.PlayAnim( ANIMCHANNEL_TORSO, pull, gameLocal.time, 100 );
					if ( DebugActions( ) ) {
						gameLocal.Printf( "DUEL_HILT_GUIDE t=%d actor=%s torso=%s\n", gameLocal.time, GetName( ),
										  animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
					}
				}
			} else if ( legs->AnimNum( ) && ( torso->GetEndTime( ) < 0 || torso->IsDone( gameLocal.time ) ) &&
						( torso->AnimNum( ) != legs->AnimNum( ) || torso->GetStartTime( ) != legs->GetStartTime( ) ) ) {
				animator.SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, gameLocal.time, 100 );
			}
		}
		if ( SaberInFlight( ) && !spawnArgs.FindKey( "saberDroppedVelocity" ) &&
			 !spawnArgs.GetBool( "saberReturningUnlit" ) ) {
			jkx::UpdateFlightSound( *this, spawnArgs.GetVector( "npc_saber_position" ),
									spawnArgs.GetInt( "force_saber_throw_level" ),
									spawnArgs.GetBool( "npc_saber_return" ), primary );
		} else {
			jkx::StopFlightSound( spawnArgs );
		}
		return;
	}
	idVec3		base;
	trace_t trace;
	const bool	active = spawnArgs.GetBool( "saber_active" );
	const float length = UpdateBladeTravel( );
	if ( length <= 0.0f || !ReadBlade( base, trace, length ) ) {
		UpdateSecondBlade( 0.0f, false );
		presentation.Clear( );
		saberMoves.ClearBladeHistory( );
		return;
	}
	bool showSecond = true;
	if ( ActiveOffhandJK3( ) && gameLocal.LiquidContentsAtPoint( base, this ) != 0 ) {
		showSecond = !jkx::SaberLiquidBlocksSP( *this, jkx::SaberHiltDefinition( *OffhandHilt( ) ) );
		if ( showSecond && heldSaberInWater ) {
			presentation.Clear( );
			saberMoves.ResetBladeSample( 0 );
			UpdateSecondBlade( length / MaxBladeLength( ), false );
			return;
		}
	}
	const phase_t phase	   = CombatPhase( );
	const bool	  damaging = phase == STRIKE || phase == BUTTERFLY || phase == FLIP_ATTACK;
	if ( !( spawnArgs.GetInt( "scriptBladeMask", "-1" ) & 1 ) ) {
		presentation.Clear( );
		saberMoves.ResetBladeSample( 0 );
		UpdateSecondBlade( showSecond ? length / MaxBladeLength( ) : 0.0f, damaging );
		return;
	}
	const idVec3 &tip = trace.endpos;
	saberMoves.TracePose( *this, base, tip );
	jkx::LitSaberAlert( *this, base, length );
	if ( !spawnArgs.GetBool( "sithSword" ) ) {
		PresentBlade( base, trace, length / MaxBladeLength( ) );
	}
	UpdateSecondBlade( showSecond ? length / MaxBladeLength( ) : 0.0f, damaging );
	if ( !active ) {
		saberMoves.ClearBladeHistory( );
		return;
	}
	saberMoves.SubmitBlade( *this, base, tip, saberAnimLevel, damaging, 0,
							trace.fraction < 1.0f && trace.c.entityNum == ENTITYNUM_WORLD );
}

// Jedi_PlayDeflectSound reserves the actor's speech timer even when the voice channel is occupied.
void jkxJedi::PlayDeflectSound( jkxNPC &actor ) {
	const int event =
		jkx::JediDeflectEventSP( JediRandomInt, actor.health, gameLocal.time, actor.spawnArgs.GetInt( "voice_next" ) );
	if ( !event ) {
		return;
	}
	const int length = actor.PlayNumberedVoice( "snd_deflect", event );
	actor.spawnArgs.SetInt( "voice_next", gameLocal.time + 3000 );
	if ( actor.IsType( jkxJedi::Type ) && static_cast<jkxJedi &>( actor ).DebugActions( ) ) {
		gameLocal.Printf( "JEDI_DEFLECT_VOICE t=%d actor=%s event=%d sound=%d until=%d\n", gameLocal.time,
						  actor.GetName( ), event, length, gameLocal.time + 3000 );
	}
}

int jkxJedi::PlayLockPushedVoice( int variant ) {
	spawnArgs.SetInt( "voice_next", 0 );
	if ( IsSpeaking( ) || health <= 0 ) {
		return 0;
	}
	const int length = PlayNumberedVoice( "snd_pushed", variant );
	spawnArgs.SetInt( "voice_next", gameLocal.time + 500 );
	return length;
}

void jkxJedi::PursuitSpeech( idEntity &opponent, int reach, bool hunting ) {
	const int	now		  = gameLocal.time;
	const idStr teamKey	  = va( "jediSpeechDebounceTime%d", team );
	const int	speaker	  = spawnArgs.GetInt( "voice_next" );
	const int	teamUntil = gameLocal.world->spawnArgs.GetInt( teamKey.c_str( ) );
	const int	event	  = jk2::JediPursuitSpeech(
		JediRandomInt,
		[ this, &opponent ]( ) {
			return opponent.IsType( idActor::Type ) ? TargetVisibleSP( static_cast<idActor &>( opponent ), false )
													: CanSee( &opponent, false );
		},
		reach, hunting, now, speaker, teamUntil );
	if ( !event ) {
		return;
	}
	const int sound = event > 0 ? PlayNumberedVoice( hunting ? "snd_lost" : "snd_chase", event ) : 0;
	spawnArgs.SetInt( "voice_next", now + 3000 );
	gameLocal.world->spawnArgs.SetInt( teamKey.c_str( ), now + 3000 );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_PURSUIT_SPEECH t=%d actor=%s hunt=%d reach=%d event=%d sound=%d until=%d\n", now,
						  GetName( ), int( hunting ), reach, event, sound, now + 3000 );
	}
}

void jkxJedi::BattleTaunt( const idEntity &opponent ) {
	const int	now		= gameLocal.time;
	const idStr teamKey = va( "jediSpeechDebounceTime%d", team );
	const bool	training =
		team == TEAM_MARINE && opponent.IsType( jkxJedi::Type ) &&
		idStr::Icmp( opponent.spawnArgs.GetString( "npc_class", opponent.GetEntityDefName( ) ), "jedi" ) == 0;
	// Raven Jedi_BattleTaunt treats allied Jedi practice as a lesson.
	// Only the trainer gets a line during that exchange.
	const bool trainer = Rank( ) == jk2::RANK_COMMANDER &&
						 idStr::Icmp( spawnArgs.GetString( "npc_class", GetEntityDefName( ) ), "jedi" ) == 0;
	const bool mindless =
		AcademyBehavior( ) && ( jkx::ForceClass( opponent, "rancor" ) || jkx::ForceClass( opponent, "wampa" ) ||
								jkx::ForceClass( opponent, "sand_creature" ) );
	const int event =
		jkx::JediTauntEvent( JediRandomInt, now, spawnArgs.GetInt( "chatter" ), spawnArgs.GetInt( "voice_next" ),
							 gameLocal.world->spawnArgs.GetInt( teamKey.c_str( ) ), training, trainer, mindless );
	if ( !event ) {
		return;
	}
	const int length = PlayNumberedVoice( "snd_taunt", event );
	spawnArgs.SetInt( "voice_next", now + 6000 );
	gameLocal.world->spawnArgs.SetInt( teamKey.c_str( ), now + 6000 );
	const int chatter =
		now + jkx::JediChatterDelay( JediRandomInt, AcademyBehavior( ) && spawnArgs.GetBool( "darkRosh" ) );
	spawnArgs.SetInt( "chatter", chatter );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_TAUNT t=%d actor=%s event=%d teamUntil=%d chatter=%d sound=%d\n", now, GetName( ),
						  event, now + 6000, chatter, length );
	}
}

void jkxJedi::PlayBladeSwitchSound( bool active, s_channelType channel ) {
	const char *cue;
	const idDict *profile =
		AcademyBehavior( ) && hilt.GetEntity( ) ? jkx::SaberHiltDefinition( *hilt.GetEntity( ) ) : NULL;
	if ( profile && profile->FindKey( active ? "soundOn" : "soundOff" ) ) {
		cue = profile->GetString( active ? "soundOn" : "soundOff" );
	} else if ( team == TEAM_MARINE ) {
		cue = active ? spawnArgs.GetString( "snd_saber_on" ) : "saber_off";
	} else if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
		cue = active ? "sound/jk3/weapons/saber/enemy_saber_on.wav" : "sound/jk3/weapons/saber/enemy_saber_off.wav";
	} else {
		cue = active ? "sound/jk2/weapons/saber/enemy_saber_on.wav" : "sound/jk2/weapons/saber/enemy_saber_off.wav";
	}
	int length = 0;
	StartSoundShader( declManager->FindSound( cue ), channel, 0, false, &length );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_BLADE_SOUND t=%d actor=%s active=%d cue=%s duration=%d\n", gameLocal.time, GetName( ),
						  int( active ), cue, length );
	}
}

int jkxJedi::LocomotionStyle( ) const {
	return saberAnimLevel;
}

const char *jkxJedi::SaberGait( const char *current ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET ) {
		return current;
	}
	const char *alias = ForwardGaitAlias( current );
	const bool	backward = !alias && AcademyBehavior( ) && jkx::BackwardSaberGaitJK3SP( current );
	if ( !alias && !backward ) {
		return current;
	}
	const bool walk = backward ? jkx::WalkingAnim( current, jkx::gameVariant_t::JK3SP ) : !idStr::Cmp( alias, "walk" );
	// Both PM_Footsteps paths test the weapon and active blade. A
	// regular throw ignites the saber even while it is out of hand.
	const bool	lit	 = spawnArgs.GetBool( "saber_equipped", "1" ) && spawnArgs.GetBool( "saber_active" );
	const char *clip = jkx::WeaponGait( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ), lit,
										saberAnimLevel, !walk, backward, true );
	if ( !idStr::Cmp( current, clip ) ) {
		return current;
	}
	return animator.GetAnim( animator.GetAnim( clip ) ) ? clip : ( backward ? current : alias );
}

void jkxNPC::PresentScriptBladesJK3( ) {
	// Cinematic doubles carry ordinary NPC attachments. They need the same
	// sockets and blade visuals without a Jedi combat or damage controller.
	const int mask =
		!IsHidden( ) && health > 0 && spawnArgs.GetBool( "saber_active" ) ? spawnArgs.GetInt( "scriptBladeMask" ) : 0;
	for ( int i = 0; i < 2; ++i ) {
		const int					  index = i ? spawnArgs.GetInt( "secondBladeIndex" ) : 0;
		const int					  slot	= index == 8 ? 1 : 0;
		const int					  blade = index == 1 ? 2 : 1;
		idEntityPtr<idAnimatedEntity> weapon;
		weapon.SetSpawnId( spawnArgs.GetInt( slot ? "offhandHilt" : "pickupHilt" ) );
		idVec3 base;
		idMat3 axis;
		if ( ( i && index != 1 && index != 8 ) || !( mask & ( 1 << index ) ) || !weapon.GetEntity( ) ||
			 weapon.GetEntity( )->GetBindMaster( ) != this ||
			 !ReadHiltSocket( *this, weapon.GetEntity( ), slot, blade, base, axis ) ) {
			scriptBlades[ i ].reset( );
			continue;
		}
		const idDict *def	 = jkx::SaberHiltDefinition( *weapon.GetEntity( ) );
		const float	  length = def->GetFloat( va( "saberLength%d", blade ), def->GetString( "saberLength", "32" ) );
		const float	  radius = def->GetFloat( va( "saberRadius%d", blade ), def->GetString( "saberRadius", "3" ) );
		trace_t		  solid;
		jkx::TraceHeldBlade( *this, base, -axis[ 0 ], length, solid );
		idPlayer *viewer = gameLocal.GetLocalPlayer( );
		if ( !scriptBlades[ i ].get( ) ) {
			scriptBlades[ i ].reset( new jkxSaberPresentation );
		}
		const idVec3 tint =
			spawnArgs.GetVector( i ? "saber_tint2" : "saber_tint", spawnArgs.GetString( "saber_tint", "1 0.25 0.20" ) );
		scriptBlades[ i ]->Present( *this, base, solid.endpos, tint, 1, 0, viewer ? viewer->GetRenderView( ) : NULL,
									solid.fraction >= 1.0f, jkx::InCinematicSaberAnim( *this ), true, radius / 3.0f,
									index );
	}
}

bool jkxNPC::SetScriptBladeJK3( int index, bool active ) {
	// SaberBladeActivate addresses one hilt and blade. Two successive
	// commands can leave a dual wielder holding only one lit saber.
	const int second = spawnArgs.GetInt( "secondBladeIndex" );
	if ( second != 0 && second != 1 && second != 8 ) {
		return false;
	}
	if ( index != 0 && index != second ) {
		return !active;
	}
	const int available = 1 | ( 1 << second );
	const int previous =
		spawnArgs.GetBool( "saber_active" ) ? ( spawnArgs.GetInt( "scriptBladeMask", "-1" ) & available ) : 0;
	const int mask = active ? previous | ( 1 << index ) : previous & ~( 1 << index );
	if ( IsType( jkxJedi::Type ) ) {
		if ( !static_cast<jkxJedi *>( this )->SetSaberActive( mask != 0 ) ) {
			return false;
		}
	} else {
		spawnArgs.SetBool( "saber_active", mask != 0 );
	}
	// Leave the previously lit blades visible through the final retraction.
	spawnArgs.SetInt( "scriptBladeMask", mask ? mask : previous );
	return true;
}

bool jkxJedi::SetSaberActive( bool active ) {
	if ( gameLocal.isMultiplayer || health <= 0 || !spawnArgs.GetBool( "saber_equipped", "1" ) || SaberUnavailable( ) ||
		 ( active && heldSaberInWater ) ) {
		return false;
	}
	spawnArgs.SetBool( "scriptSaberControl", true );
	spawnArgs.Delete( "scriptBladeMask" );
	if ( active != spawnArgs.GetBool( "saber_active" ) ) {
		if ( active ) {
			IgniteBlade( NULL, false );
		} else {
			spawnArgs.SetBool( "saber_active", false );
			PlayBladeSwitchSound( false, SND_CHANNEL_WEAPON );
		}
		UpdateBladeTravel( );
	}
	return true;
}

void jkxJedi::IgniteBlade( const idEntity *enemy, bool finishingGesture ) {
	if ( heldSaberInWater || spawnArgs.GetBool( "saber_active" ) ) {
		return;
	}
	spawnArgs.SetBool( "saber_active", true );
	PlayBladeSwitchSound( true, SND_CHANNEL_ANY );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_IGNITE t=%d actor=%s reach=%.1f gesture=%d\n", gameLocal.time, GetName( ),
						  enemy ? EnemyDistance( *enemy ) : 0.0f, int( finishingGesture ) );
	}
}

void jkxJedi::CombatIdle( idEntity &opponent ) {
	const int  now	   = gameLocal.time;
	const bool academy = AcademyBehavior( );
	if ( academy && !jkx::JediCanTauntJK3SP( now, spawnArgs.GetInt( "force_rage_until" ),
											 spawnArgs.GetInt( "force_rage_recovery" ), spawnArgs.GetBool( "scepter" ),
											 spawnArgs.GetBool( "sithSword" ) ) ) {
		return;
	}
	const char *kind = spawnArgs.GetString( "npc_class" );
	const bool	bladeTaunt =
		!academy ||
		( !jkx::FlightSpecialistJK3( kind ) &&
		  ( idStr::Icmp( kind, "reborn" ) || jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER ) );
	const jk2::jediIdle_t choice = jk2::JediCombatIdle(
		JediRandomInt, static_cast<int>( EnemyDistance( opponent ) ), spawnArgs.GetInt( "aggression" ),
		!idStr::Icmp( kind, "shadowtrooper" ), ActorSideSP( *this ) == TEAM_MARINE,
		bladeTaunt && spawnArgs.GetBool( "saber_active" ), !jk2::JediTimerActive( spawnArgs.GetInt( "chatter" ), now ),
		jk2::JediTimerActive( spawnArgs.GetInt( "parryTime" ), now ), SaberInFlight( ) );
	if ( choice == jk2::jediIdle_t::NONE ) {
		return;
	}
	if ( choice != jk2::jediIdle_t::VOICE ) {
		if ( !academy || jkx::JediExtinguishTauntJK3SP( saberAnimLevel ) ) {
			spawnArgs.SetBool( "saber_active", false );
			PlayBladeSwitchSound( false, SND_CHANNEL_ANY );
		}
		spawnArgs.SetInt( "aggression", 3 );
	}
	if ( choice == jk2::jediIdle_t::LOWER_AND_GESTURE ) {
		spawnArgs.SetInt( "taunting", now + 5500 );
		spawnArgs.SetInt( "chatter", now + 5000 + JediRandomInt( 5001 ) );
		const int gesture = GetAnim( ANIMCHANNEL_TORSO, "BOTH_GESTURE1" );
		if ( gesture && !saberMoves.Committed( ) ) {
			animator.PlayAnim( ANIMCHANNEL_TORSO, gesture, now, 0 );
			animator.SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, now, 0 );
		}
	} else {
		BattleTaunt( opponent );
		if ( choice == jk2::jediIdle_t::LOWER_AND_VOICE ) {
			spawnArgs.SetInt( "taunting", now + 5000 + JediRandomInt( 5001 ) );
		}
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_IDLE t=%d actor=%s choice=%d distance=%.1f active=%d\n", now, GetName( ), int( choice ),
						  EnemyDistance( opponent ), int( spawnArgs.GetBool( "saber_active" ) ) );
	}
}

// Jedi_CheckEnemyMovement yields space for a targeted opponent's special attack.
void jkxJedi::CheckEnemyMovement( idEntity &opponent ) {
	const bool academy = AcademyBehavior( );
	const bool boss	   = academy ? BossCharacterJK3( *this )
								 : jkx::ForceClass( *this, "tavion" ) || jkx::ForceClass( *this, "luke" ) ||
									   jkx::ForceClass( *this, "desann" );
	if ( aifl.scripted || boss || !opponent.IsType( idActor::Type ) ) {
		return;
	}
	const bool targeted = opponent.IsType( idPlayer::Type )
							  ? PlayerOpponent( static_cast<const idPlayer &>( opponent ) ) == this
							  : opponent.IsType( idAI::Type ) && static_cast<idAI &>( opponent ).GetEnemy( ) == this;
	idActor	  &actor	= static_cast<idActor &>( opponent );
	const idAnimBlend *legs = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *clip = legs->AnimFullName( );
	if ( academy ) {
		idStr anim = clip;
		anim.ToUpper( );
		const bool kick =
			jkx::GroundKickJK3( anim ) || jkx::HoldAirKickJK3( anim, legs->GetEndTime( ) - gameLocal.time );
		const char *torso  = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
		const bool	strike = !idStr::Icmp( torso, "BOTH_A7_HILT" ) || !idStr::Icmp( torso, "BOTH_A6_FB" ) ||
							 !idStr::Icmp( torso, "BOTH_A6_LR" );
		if ( jkx::JediAdvanceIntoStrikeJK3( physicsObj.OnGround( ), targeted, kick, MultiKickJK3( clip ), strike ) ) {
			// Raven intentionally runs ordinary Jedi into the kick or hilt bash.
			// Replace this tick's strafe, without cancelling its later timer.
			spawnArgs.SetInt( "duel_forwardmove", 0 );
			spawnArgs.SetInt( "duel_rightmove", 0 );
			spawnArgs.Delete( "duel_step_enemy" );
			spawnArgs.Delete( "duel_hold_enemy" );
			if ( !spawnArgs.GetBool( "healRosh" ) ) {
				if ( !SaberInFlight( ) && spawnArgs.GetBool( "saber_equipped", "1" ) ) {
					IgniteBlade( &opponent, false );
				}
				if ( !MoveToEnemy( ) ) {
					StopMove( MOVE_STATUS_DONE );
				}
			}
			return;
		}
	}
	if ( !targeted ) {
		return;
	}
	const jkx::jediOpening_t attack = jkx::JediOpening( clip, academy );
	if ( attack == jkx::jediOpening_t::None ) {
		return;
	}
	const float	 reach		 = EnemyDistance( opponent );
	const idVec3 origin		 = jkx::OutcastActorOrigin( *this );
	const idVec3 enemyOrigin = jkx::OutcastActorOrigin( actor );
	const idVec3 forward	 = actor.viewAxis[ 0 ];
	const float	 front		 = ( origin.x - enemyOrigin.x ) * forward.x + ( origin.y - enemyOrigin.y ) * forward.y;
	if ( !jkx::JediOpeningPossible( attack, reach, actor.GetPhysics( )->HasGroundContacts( ), front ) ||
		 !jkx::JediYieldToAttack( attack, JediRandomInt( Rank( ) + 1 ) ) ) {
		return;
	}
	const int now = gameLocal.time;
	if ( combatJump && combatJump->charge ) {
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_JUMP_CANCEL t=%d actor=%s charge=%d enemyClip=%s\n", now, GetName( ),
							  combatJump->charge, clip );
		}
		combatJump->charge = 0;
	}
	StopMove( MOVE_STATUS_DONE );
	spawnArgs.Delete( "duel_step_enemy" );
	spawnArgs.SetInt( "duel_forwardmove", 0 );
	spawnArgs.SetInt( "duel_rightmove", 0 );
	idVec3		 dest;
	const bool	 step = jkx::JediOpeningGoal( spawnArgs, attack, origin, enemyOrigin, actor, now, g_skill.GetInteger( ),
											  JediRandomInt, dest );
	const idVec3 start	  = GetPhysics( )->GetOrigin( );
	idVec3		 goal	  = start;
	bool		 accepted = false;
	if ( step ) {
		idVec3 direction  = dest - origin;
		direction.z		  = 0.0f;
		goal			  = start + direction;
		direction.Normalize( );
		accepted = MoveTo( goal, 8.0f );
		if ( accepted ) {
			const idMat3 axis = idAngles( 0.0f, move.current_yaw, 0.0f ).ToMat3( );
			spawnArgs.SetInt(
				"duel_forwardmove",
				int( idMath::Floor( idMath::ClampFloat( -1.0f, 1.0f, direction * axis[ 0 ] ) * 127.0f ) ) );
			spawnArgs.SetInt(
				"duel_rightmove",
				int( idMath::Floor( idMath::ClampFloat( -1.0f, 1.0f, -direction * axis[ 1 ] ) * 127.0f ) ) );
			spawnArgs.SetInt( "duel_step_until", spawnArgs.GetInt( "nextDuelThink" ) );
			spawnArgs.SetInt( "duel_step_enemy", gameLocal.GetSpawnId( &opponent ) );
			spawnArgs.SetBool( "duel_step_retreat", false );
		}
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JEDI_ENEMY_MOVEMENT t=%d actor=%s enemy=%s clip=%s step=%d accepted=%d start=%s goal=%s "
						  "until=%d noStrafe=%d\n",
						  now, GetName( ), actor.GetName( ), clip, int( step ), int( accepted ), start.ToString( 2 ),
						  goal.ToString( 2 ), spawnArgs.GetInt( "nextDuelThink" ), spawnArgs.GetInt( "noStrafe" ) );
	}
}

bool jkxJedi::Hunt( idEntity &opponent, bool chaseAllowed ) {
	const idPhysics *other = opponent.GetPhysics( );
	const bool		 recent =
		jk2::JediRecentOpponent( gameLocal.time, spawnArgs.GetInt( "enemyLastSeenTime" ),
								 spawnArgs.GetInt( "seenDuelEnemy" ) == gameLocal.GetSpawnId( &opponent ) );
	const bool actor = opponent.IsType( idActor::Type );
	const bool seen =
		( actor ? TargetVisibleSP( static_cast<idActor &>( opponent ), false ) : CanSee( &opponent, false ) ) || recent;
	// Both games still face the target. Academy leaves the direct jump
	// and the fallback jump to a blocked destination disabled in Jedi_Combat.
	if ( seen && FaceChaseGoal( opponent ) && !AcademyBehavior( ) &&
		 TryJumpChase( other->GetOrigin( ), &opponent, false, chaseAllowed ) ) {
		return true;
	}
	// MoveToEnemy can start a new route before avoidance has examined it.
	// Keep the blocked flag paired with the waypoint and enemy that produced it.
	const bool chasing = move.moveCommand == MOVE_TO_ENEMY && move.goalEntity.GetEntity( ) == &opponent;
	const bool step = move.moveCommand == MOVE_TO_POSITION && gameLocal.time < spawnArgs.GetInt( "duel_step_until" ) &&
					  spawnArgs.GetInt( "duel_step_enemy" ) == gameLocal.GetSpawnId( &opponent );
	const bool blocked		 = move.fl.blocked && ( chasing || step );
	const idVec3 blockedDest = move.fl.goalUnreachable ? ( step ? move.moveDest : other->GetOrigin( ) ) : move.goalPos;
	const bool	 interested	 = spawnArgs.GetInt( "aggression", "3" ) > 1;
	bool		 navigating	   = false;
	bool		 reached	   = false;
	if ( interested && chaseAllowed ) {
		if ( AcademyBehavior( ) ) {
			// A native MOVE_TO_ENEMY range expands both hulls, so do not
			// pass the retail 40-unit origin radius as a Q4 hull margin.
			const idVec3 goal =
				actor ? jkx::OutcastActorOrigin( static_cast<idActor &>( opponent ) ) : other->GetOrigin( );
			reached =
				jkx::JediHuntReachedJK3( goal != vec3_zero, ( goal - jkx::OutcastActorOrigin( *this ) ).LengthSqr( ),
										 physicsObj.GetAbsBounds( ).ContainsPoint( goal ) );
			if ( reached ) {
				StopMove( MOVE_STATUS_DONE );
			}
		}
		navigating = reached || MoveToEnemy( );
	}
	if ( AcademyBehavior( ) ) {
		if ( interested && chaseAllowed && !navigating ) {
			// A refused native route has no running move to mark blocked.
			spawnArgs.SetInt( "navFailedTarget", gameLocal.GetSpawnId( &opponent ) );
			spawnArgs.SetInt( "navFailedUntil", spawnArgs.GetInt( "nextDuelThink" ) + gameLocal.GetMSec( ) );
		} else {
			spawnArgs.Delete( "navFailedTarget" );
			spawnArgs.Delete( "navFailedUntil" );
		}
	}
	const jk2::jediHunt_t hunt =
		jk2::JediHuntResult( navigating, move.fl.done && !reached, blocked, interested && !chaseAllowed );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_HUNT t=%d actor=%s result=%d command=%d status=%d seen=%d recent=%d "
						  "fromArea=%d goalArea=%d\n",
						  gameLocal.time, GetName( ), int( hunt ), int( move.moveCommand ), int( move.moveStatus ),
						  int( seen ), int( recent ), PointReachableAreaNum( GetPhysics( )->GetOrigin( ) ),
						  PointReachableAreaNum( other->GetOrigin( ) ) );
	}
	if ( hunt == jk2::jediHunt_t::FOLLOW_ROUTE || hunt == jk2::jediHunt_t::HOLD_POSITION ) {
		PursuitSpeech( opponent, static_cast<int>( EnemyDistance( opponent ) ), true );
		return true;
	}
	if ( !AcademyBehavior( ) && hunt == jk2::jediHunt_t::TRY_BLOCKED_DEST ) {
		const bool jumped = TryJumpChase( blockedDest, NULL, false, chaseAllowed );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_BLOCKED_DEST t=%d actor=%s seen=%d goal=%s jumped=%d opponent=%s\n", gameLocal.time,
							  GetName( ), int( seen ), blockedDest.ToString( 2 ), int( jumped ),
							  other->GetOrigin( ).ToString( 2 ) );
		}
		if ( jumped ) {
			return true;
		}
	}
	return false;
}

void jkxJedi::CombatTimersUpdate( idEntity &opponent ) {
	if ( jkx::JediRefreshRoam( spawnArgs, gameLocal.time, JediRandomInt ) && opponent.IsType( idActor::Type ) ) {
		const jkx::weapon_t weapon		= jkxWeaponFire::Equipped( opponent );
		const int			reach		= static_cast<int>( EnemyDistance( opponent ) );
		const int			attackUntil = opponent.spawnArgs.GetInt( "attackDebounceTime" );
		const int delta = jkx::JediRoamAggression( weapon, opponent.spawnArgs.GetBool( "saber_active", "1" ), reach,
												   attackUntil, gameLocal.time, AcademyBehavior( ) );
		if ( delta ) {
			Aggression( delta );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf(
				"JEDI_ROAM t=%d actor=%s opponent=%s weapon=%d reach=%d attackUntil=%d delta=%d aggression=%d\n",
				gameLocal.time, GetName( ), opponent.GetName( ), int( weapon ), reach, attackUntil, delta,
				spawnArgs.GetInt( "aggression" ) );
		}
	}
	const int now = gameLocal.time;
	if ( !jk2::JediTimerActive( spawnArgs.GetInt( "noStrafe" ), now ) &&
		 !jk2::JediTimerActive( spawnArgs.GetInt( "strafeLeft" ), now ) &&
		 !jk2::JediTimerActive( spawnArgs.GetInt( "strafeRight" ), now ) ) {
		if ( JediRandomInt( 5 ) == 0 ) {
			RequestStrafe( opponent, 0, true );
		} else {
			spawnArgs.SetInt( "noStrafe", now + 1000 + JediRandomInt( 2001 ) );
		}
	}
	ConsumeSaberEvents( );
}

#include "../jk3sp/ai/JediSpecial.inl"
#include "../jk3sp/ai/Kothos.inl"

void jkxJedi::BeginCloseDrainJK3( idEntity &opponent ) {
	spawnArgs.SetInt( "draining", gameLocal.time + 3000 );
	spawnArgs.SetInt( "attackDelay", gameLocal.time + 3000 );
	TryFootwork( opponent, false, 1 );
}

bool jkxJedi::CombatDistance( idEntity &opponent, bool holdingGrip ) {
	const int now = gameLocal.time;
	if ( AcademyBehavior( ) && !aifl.scripted && EnemyDistance( opponent ) < 128.0f &&
		 OpponentSpinningJK3( opponent ) && jkx::JediStartBackOffJK3( JediRandomInt, Rank( ) ) ) {
		StartBackOffJK3( opponent, 1000, true );
		return false;
	}
	if ( holdingGrip ) {
		return false;
	}
	if ( jk2::JediTimerActive( spawnArgs.GetInt( "gripping" ), now ) ) {
		spawnArgs.SetInt( "gripping", 0 );
		const int until = now + JediRandomInt( 1001 );
		spawnArgs.SetInt( "attackDelay", until );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_GRIP_RECOVERY t=%d actor=%s attackUntil=%d\n", now, GetName( ), until );
		}
	}
	if ( AcademyBehavior( ) ) {
		if ( jkx::ActiveRank( *this, jkx::campaignPower_t::Drain ) > 1 ) {
			return false;
		}
		if ( jk2::JediTimerActive( spawnArgs.GetInt( "draining" ), now ) ) {
			spawnArgs.SetInt( "draining", 0 );
			spawnArgs.SetInt( "attackDelay", now + JediRandomInt( 1001 ) );
		}
	}
	const bool taunting	   = jk2::JediTimerActive( spawnArgs.GetInt( "taunting" ), now ) && !SaberInFlight( );
	bool	   tauntAttack = false;
	if ( taunting ) {
		const idAnimBlend			  *torso	= animator.CurrentAnim( ANIMCHANNEL_TORSO );
		const jk2::jediTauntResponse_t response = jk2::JediTauntResponse(
			static_cast<int>( EnemyDistance( opponent ) ), idStr::Icmp( torso->AnimFullName( ), "BOTH_GESTURE1" ) == 0,
			torso->GetEndTime( ) - now );
		if ( response != jk2::jediTauntResponse_t::WAIT ) {
			tauntAttack = response == jk2::jediTauntResponse_t::ATTACK;
			IgniteBlade( &opponent, !tauntAttack );
			if ( tauntAttack ) {
				if ( DebugActions( ) ) {
					gameLocal.Printf( "DUEL_TAUNT_CLOSE t=%d actor=%s reach=%d\n", now, GetName( ),
									  static_cast<int>( EnemyDistance( opponent ) ) );
				}
				spawnArgs.SetInt( "taunting", 0 );
			}
		}
	}
	bool	   pullAttack = false;
	const bool	academy	   = AcademyBehavior( );
	const float reach	   = EnemyDistance( opponent );
	if ( !taunting && !SaberInFlight( ) && !aifl.scripted && !jkxSaberMoveController::IsPaired( &opponent ) &&
		 opponent.IsType( idActor::Type ) && reach <= 64 && !opponent.fl.notarget &&
		 spawnArgs.GetInt( "lock_won_enemy" ) != gameLocal.GetSpawnId( &opponent ) ) {
		const bool	 dontFire  = spawnArgs.GetBool( "no_ranged_fire" );
		const bool	 defensive = dontFire || ( academy && !idStr::Icmp( spawnArgs.GetString( "npc_type" ), "Yoda" ) &&
											   !JediRandomInt( 11 ) );
		const bool	 drain	= academy && jkx::JediCanDrainCloseJK3( health, spawnArgs.GetInt( "max_health", "100" ),
																	dontFire, spawnArgs.GetInt( "force_drain_level" ),
																	spawnArgs.GetInt( "forcePower", "100" ) );
		const idVec3 toward = opponent.GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( );
		const bool	 facing = toward.ToNormal( ) * viewAxis[ 0 ] > 0.2f;
		if ( defensive ) {
			// A forced retreat can still use Drain, a kick, or a defensive push.
			if ( !JediRandomInt( 6 ) && facing ) {
				if ( drain && !jkx::ForceStartBlockedSP( *this, jkx::forceActionSP_t::Drain ) && !JediRandomInt( 3 ) ) {
					BeginCloseDrainJK3( opponent );
					return false;
				}
				if ( academy && DecideKickJK3( opponent, true ) ) {
					return false;
				}
				RequestEvasionPush( static_cast<idActor &>( opponent ) );
			}
			TryFootwork( opponent, false, -1 );
			return false;
		}
		// The ordinary close attempt checks availability only and precedes
		// Kyle's grab, the scepter slam, a kick and ordinary saber footwork.
		if ( drain && !JediRandomInt( 11 ) && facing ) {
			BeginCloseDrainJK3( opponent );
			return false;
		}
	}
	if ( AcademyBehavior( ) && !taunting && !holdingGrip && TrySpecialJK3( opponent ) ) {
		return false;
	}
	if ( AcademyBehavior( ) && !taunting && !holdingGrip && !SaberInFlight( ) && !aifl.scripted &&
		 !jkxSaberMoveController::IsPaired( &opponent ) && opponent.IsType( idActor::Type ) &&
		 jkx::JediKickDistanceJK3( static_cast<int>( EnemyDistance( opponent ) ),
								   spawnArgs.GetInt( "aggression", "3" ) ) &&
		 DecideKickJK3( opponent, true ) ) {
		return false;
	}
	const bool chosePower = !taunting && TryForcePower( pullAttack );
	if ( spawnArgs.FindKey( "jediSpecial" ) ) {
		return false;
	}
	// Jedi_CombatDistance keeps the legs working during ordinary torso cuts.
	// Scripted full-body moves retain control of the movement goal.
	if ( !taunting && ( SaberInFlight( ) || !counter ) && !aifl.scripted &&
		 gameLocal.time >= spawnArgs.GetInt( "saber_stagger_until" ) &&
		 ( CombatPhase( ) == SABER_FLIGHT || CombatPhase( ) == READY || CombatPhase( ) == WINDUP ||
		   CombatPhase( ) == STRIKE || CombatPhase( ) == TRANSITION || CombatPhase( ) == GUARD ||
		   CombatPhase( ) == RECOVER ) ) {
		TryFootwork( opponent, chosePower );
	}
	// Jedi_CombatDistance has a second Rage opportunity independent of the
	// long-range Heal/Protect/Absorb choice.
	if ( jkx::AcademyForce( *this ) && !aifl.scripted &&
		 jkx::JediRageCandidate( spawnArgs.GetInt( "aggression", "3" ), health,
								 spawnArgs.GetInt( "max_health", spawnArgs.GetString( "health", "100" ) ),
								 JediRandomInt( 11 ) ) &&
		 !JediRandomInt( 3 ) && spawnArgs.GetInt( "force_rage_level" ) > 0 &&
		 !jkx::ActiveRank( *this, jkx::campaignPower_t::Rage ) ) {
		RageJK3( );
	}
	return tauntAttack || pullAttack;
}

void jkxJedi::TimersApply( idEntity &opponent ) {
	const int now = gameLocal.time;
	if ( !aifl.scripted && CanMove( ) && GetPhysics( )->HasGroundContacts( ) ) {
		const float desired = idMath::AngleNormalize360( move.ideal_yaw );
		const float yaw		= idMath::AngleNormalize360( move.current_yaw );
		const int	right =
			jkx::JediStrafeCommand( desired, yaw, jk2::JediTimerActive( spawnArgs.GetInt( "strafeLeft" ), now ),
									jk2::JediTimerActive( spawnArgs.GetInt( "strafeRight" ), now ) );
		ApplyStrafe( opponent, spawnArgs.GetInt( "duel_forwardmove" ), right );
	}
}

jk2::jediAttack_t jkxJedi::Combat( idEntity &opponent ) {
	// Outcast keeps facing the opponent. Academy faces the chosen landing point.
	if ( Jumping( opponent.GetPhysics( )->GetOrigin( ), gameLocal.time ) ) {
		if ( DebugActions( ) ) {
			const idVec3 delta = opponent.GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( );
			gameLocal.Printf( "DUEL_CHASE_FACING t=%d actor=%s actual=%.2f ideal=%.2f enemyYaw=%.2f grounded=%d\n",
							  gameLocal.time, GetName( ), viewAxis[ 0 ].ToYaw( ), move.ideal_yaw, delta.ToYaw( ),
							  int( GetPhysics( )->HasGroundContacts( ) ) );
		}
		return AttackDecide( opponent );
	}
	const idPhysics *other		  = opponent.GetPhysics( );
	const idVec3	 enemyDest	  = PredictedEnemyPosition( *this, opponent );
	const bool		 holdingGrip  = HoldingStrongGrip( );
	const bool		 chaseAllowed = !spawnArgs.GetBool( "no_enemy_chase" );
	const bool		 delayed	  = AcademyBehavior( ) && !jkx::TimerDone( spawnArgs, "allyJediDelay", gameLocal.time );
	if ( !delayed && !holdingGrip && !ClearPathToSpot( opponent, enemyDest ) ) {
		if ( DebugActions( ) && !GetPhysics( )->HasGroundContacts( ) ) {
			gameLocal.Printf( "DUEL_AIR_HUNT t=%d actor=%s wall=%d\n", gameLocal.time, GetName( ),
							  spawnArgs.GetInt( "wallRunSide" ) );
		}
		if ( Hunt( opponent, chaseAllowed ) ) {
			return jk2::jediAttack_t::HOLD;
		}
	}
	// Academy delays the ally's approach and aggression decisions, but
	// still updates facing, evasion and the last-seen position below.
	if ( !delayed ) {
		CombatTimersUpdate( opponent );
	}
	const int  now			  = gameLocal.time;
	const bool distanceAttack = !delayed && CombatDistance( opponent, holdingGrip );
	if ( spawnArgs.FindKey( "jediSpecial" ) ) {
		return jk2::jediAttack_t::HOLD;
	}
	// Jedi_Combat refreshes the opponent timestamp after CombatDistance, including a failed hunt.
	if ( jk2::JediUpdateLastSeenLocation( enemy.fl.lockOrigin, opponent.IsType( idActor::Type ),
										  GetPhysics( )->HasGroundContacts( ), other->HasGroundContacts( ) ) ) {
		enemy.lastKnownPosition = other->GetOrigin( );
	}
	spawnArgs.SetInt( "seenDuelEnemy", gameLocal.GetSpawnId( &opponent ) );
	spawnArgs.SetInt( "enemyLastSeenTime", gameLocal.time );
	// CombatDistance may have started Grip this tick. Its facing and attack
	// restrictions use the current power state, including after an evasion.
	const bool gripping = HoldingStrongGrip( );
	if ( !jk2::JediTimerActive( spawnArgs.GetInt( "noturn" ), now ) ) {
		if ( gripping ) {
			TurnToward( move.current_yaw );
		} else {
			FaceDuelOpponent( opponent );
		}
	}
	if ( !aifl.scripted && ( gripping || CombatPhase( ) != FORCE_CAST ) ) {
		ReadIncomingSwing( true );
		if ( gripping && CombatPhase( ) != FORCE_CAST && spawnArgs.GetInt( "npc_force_target" ) ) {
			ReleaseGripTarget( );
		}
	}
	TimersApply( opponent );
	if ( SaberUnavailable( ) || ( gripping && CombatPhase( ) == FORCE_CAST ) ||
		 ( AcademyBehavior( ) &&
		   ( delayed || !jkx::TimerDone( spawnArgs, "draining", gameLocal.time ) ||
			 spawnArgs.GetInt( "force_weapon_until" ) > gameLocal.time ||
			 spawnArgs.GetInt( "force_stand_until" ) > gameLocal.time ||
			 ( spawnArgs.GetInt( "force_heal_remaining" ) > 0 && spawnArgs.GetInt( "force_heal_level" ) < 3 ) ||
			 CombatPhase( ) == FORCE_CAST ) ) ) {
		CheckEnemyMovement( opponent );
		return jk2::jediAttack_t::HOLD;
	}
	const jk2::jediAttack_t request	 = AttackDecide( opponent );
	const bool				stepping = move.moveCommand == MOVE_TO_POSITION && !move.fl.done &&
									   gameLocal.time < spawnArgs.GetInt( "duel_step_until" ) &&
									   spawnArgs.GetInt( "duel_step_enemy" ) == gameLocal.GetSpawnId( &opponent );
	if ( ( !AcademyBehavior( ) || GetPhysics( )->HasGroundContacts( ) ) &&
		 jk2::JediAttackStrafe( JediRandomInt, request, stepping && spawnArgs.GetInt( "duel_rightmove" ) ) &&
		 GetPhysics( )->HasGroundContacts( ) && !LateralEvasionActive( ) ) {
		const idAngles angles = viewAxis.ToAngles( );
		// Outcast's Jedi_AttackDecide subtracts currentAngles when selecting the strafe side.
		const idVec3 offset = other->GetOrigin( ) - idVec3( angles.pitch, angles.yaw, angles.roll );
		const int	 right	= offset * viewAxis[ 1 ] < 0.0f ? -127 : 127;
		idVec3		 destination;
		const bool	 accepted = MoveDuelStep( opponent, spawnArgs.GetInt( "duel_forwardmove" ), right, destination );
		if ( accepted ) {
			spawnArgs.SetInt( "duel_rightmove", right );
			spawnArgs.SetInt( "duel_step_until", spawnArgs.GetInt( "nextDuelThink" ) );
			spawnArgs.SetInt( "duel_step_enemy", gameLocal.GetSpawnId( &opponent ) );
			spawnArgs.SetBool( "duel_step_retreat", false );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_ATTACK_STRAFE t=%d actor=%s right=%d accepted=%d\n", gameLocal.time, GetName( ),
							  right, accepted );
		}
	}
	if ( request == jk2::jediAttack_t::HOLD ) {
		CombatIdle( opponent );
	} else {
		spawnArgs.SetInt( "taunting", 0 );
	}
	// CombatDistance may already have pressed attack even if AttackDecide declines to add one.
	CheckEnemyMovement( opponent );
	if ( distanceAttack && request == jk2::jediAttack_t::HOLD && !spawnArgs.GetBool( "no_ranged_fire" ) ) {
		return jk2::jediAttack_t::CUT;
	}
	return request;
}

// PM_AdjustAngleForWallRun follows the wall until the last 500 ms.
void jkxJedi::UpdateWallRun( ) {
	const int side = spawnArgs.GetInt( "wallRunSide" );
	if ( !side ) {
		return;
	}
	const char		  *clip = side < 0 ? "BOTH_WALL_RUN_LEFT" : "BOTH_WALL_RUN_RIGHT";
	const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	if ( health <= 0 || GetPhysics( ) != &physicsObj || legs->IsDone( gameLocal.time ) ||
		 idStr::Icmp( legs->AnimFullName( ), clip ) != 0 || aifl.scripted ) {
		spawnArgs.Delete( "wallRunSide" );
		return;
	}
	if ( legs->GetEndTime( ) - gameLocal.time <= 500 ) {
		return;
	}
	idBounds hull		= physicsObj.GetBounds( );
	hull[ 0 ].z			= 0;
	hull[ 1 ].z			= 24;
	const bool	 academy  = AcademyBehavior( );
	const idVec3 origin	  = jkx::OutcastActorOrigin( *this );
	const idMat3 approach = idAngles( 0, viewAxis[ 0 ].ToYaw( ), 0 ).ToMat3( );
	trace_t		 wall;
	gameLocal.TraceBounds( this, wall, origin, origin - approach[ 1 ] * ( 128.0f * side ), hull,
						   physicsObj.GetClipMask( ), this );
	bool supported = wall.fraction < 1.0f && jkx::JediWallSurfaceSP( academy, wall.c.normal.z );
	if ( supported && academy ) {
		const idVec3 tangent = idAngles( 0, wall.c.normal.ToYaw( ) - 90.0f * side, 0 ).ToForward( );
		trace_t		 ahead;
		gameLocal.TraceBounds( this, ahead, origin, origin + tangent * 32.0f, hull, physicsObj.GetClipMask( ), this );
		supported = !jkx::JediWallBlockedJK3( ahead.fraction, ahead.fraction < 1.0f ? ahead.c.normal * tangent : 0.0f );
	}
	if ( !supported ) {
		spawnArgs.Delete( "wallRunSide" );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "DUEL_WALL_LOST t=%d actor=%s side=%d fraction=%.6f normalZ=%.6f end=%d\n",
							  gameLocal.time, GetName( ), side, wall.fraction, wall.c.normal.z, saberMoves.EndTime( ) );
		}
		StartPhase( WALL_EVASION, side < 0 ? "BOTH_WALL_RUN_LEFT_STOP" : "BOTH_WALL_RUN_RIGHT_STOP" );
		return;
	}
	move.current_yaw = wall.c.normal.ToYaw( ) - 90.0f * side;
	move.ideal_yaw	 = move.current_yaw;
	viewAxis		 = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
	float speed		 = 175.0f;
	if ( jk2::JediTimerActive( spawnArgs.GetInt( "moveback" ), gameLocal.time ) ) {
		speed = 100.0f;
	} else if ( move.moveCommand == MOVE_TO_ENEMY ||
				jk2::JediTimerActive( spawnArgs.GetInt( "moveforward" ), gameLocal.time ) ) {
		speed = 250.0f;
	}
	// Academy carries the incoming heading for this step. Outcast first aligns to the wall.
	idVec3 velocity = ( academy ? approach[ 0 ] : viewAxis[ 0 ] ) * speed - wall.c.normal * 128.0f;
	velocity.z		= Min( physicsObj.GetLinearVelocity( ).z, 295.0f );
	physicsObj.SetLinearVelocity( velocity );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "DUEL_WALL_STEP t=%d actor=%s side=%d tangent=%.0f velocity=%s origin=%s\n", gameLocal.time,
						  GetName( ), side, speed, velocity.ToString( 2 ), origin.ToString( 2 ) );
	}
}

#include "../jk3sp/ai/SaberDroid.inl"

void jkxJedi::ThinkNPC( ) {
	const bool saberDroid = AcademyBehavior( ) && jkx::ForceClass( *this, "saber_droid" );
	const bool autonomous = !aifl.scripted && !CinematicOwnsBehavior( );
	if ( !saberDroid && jkx::AcademyForce( *this ) && !CultistDestroyer( ) ) {
		UpdateJediForceJK3( *this, idAngles( lookAng.pitch, move.current_yaw, 0.0f ).ToForward( ), autonomous,
							WeaponBusy( ) );
	}
	// Pain and other reactions can take over the pose before the next power update.
	if ( CombatPhase( ) != FORCE_CAST && spawnArgs.FindKey( "npc_force_target" ) ) {
		EndForceChannel( false );
	}
	const int friendlyHits = spawnArgs.GetInt( "ffireCount" );
	if ( health > 0 && friendlyHits > 0 && spawnArgs.GetInt( "ffireFadeDebounce" ) < gameLocal.time ) {
		spawnArgs.SetInt( "ffireCount", friendlyHits - 1 );
		spawnArgs.SetInt( "ffireFadeDebounce", gameLocal.time + 3000 );
	}
	// READY returns movement ownership to native tactics. A completed combat
	// reaction must not leave this controller parked like a cinematic actor.
	if ( health > 0 && CombatPhase( ) == READY && autonomous && stateThread.IsIdle( ) && GetEnemy( ) != NULL &&
		 !aifl.scriptedEndWithIdle ) {
		aifl.scriptedEndWithIdle = true;
		if ( jkx::LogEnabled( d_ai, 2 ) ) {
			gameLocal.Printf( "JKX_DUELIST_RESUME %s completed=%s\n", GetName( ),
							  animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimName( ) );
		}
	}
	// PMF_SLOW_MO_FALL applies half gravity during pmove and clears on landing.
	UpdateWallRun( );
	float flipYaw;
	applyingFlipYaw = UpdateSpinFlip( flipYaw );
	if ( applyingFlipYaw ) {
		move.current_yaw = idMath::AngleNormalize180( flipYaw );
		move.ideal_yaw	 = move.current_yaw;
		move.turnVel	 = 0.0f;
		viewAxis		 = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
	}
	const bool	 wasGrounded	= physicsObj.OnGround( );
	const int	 gripRecovery	= spawnArgs.GetInt( "gripRecoveryUntil" );
	const bool	 recoveringChoke = DebugActions( ) && gripRecovery > 0 && gameLocal.time >= gripRecovery &&
								   spawnArgs.FindKey( "gripTorsoUntil" ) != NULL;
	const float	 previousZSpeed = physicsObj.GetLinearVelocity( ).z;
	const bool	 slowFall = spawnArgs.GetBool( "slowMoFall" );
	const idVec3 gravity  = physicsObj.GetGravity( );
	if ( slowFall ) {
		physicsObj.SetGravity( gravity * 0.5f );
	}
	if ( DebugActions( ) && cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf(
			"DUEL_MOVE_STATE t=%d actor=%s pos=%s yaw=%.4f ideal=%.4f turnVel=%.4f view=%.4f seek=%s goal=%s cmd=%d\n",
			gameLocal.time, GetName( ), physicsObj.GetOrigin( ).ToString( 4 ), move.current_yaw, move.ideal_yaw,
			move.turnVel, viewAxis[ 0 ].ToYaw( ), move.seekPos.ToString( 4 ), move.goalPos.ToString( 4 ),
			int( move.moveCommand ) );
	}
	// A guard reaction can replace the run cycle with crouch during
	// this same SDK tick. PM_Footsteps tests the incoming legs pose.
	const bool running =
		AcademyBehavior( ) &&
		jkx::RunningAnim( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ), jkx::gameVariant_t::JK3SP );
	idAI::Think( );
	// The half-gravity override belongs only to this movement step. A
	// scripted special can take the rest of the tick after the SDK update.
	if ( slowFall ) {
		physicsObj.SetGravity( gravity );
		if ( DebugActions( ) && gameLocal.isNewFrame ) {
			gameLocal.Printf( "DUEL_SLOW_FALL t=%d actor=%s z=%.2f vz=%.2f ground=%d gravity=%.2f\n", gameLocal.time,
							  GetName( ), physicsObj.GetOrigin( ).z, physicsObj.GetLinearVelocity( ).z,
							  int( physicsObj.OnGround( ) ), gravity.z * 0.5f );
		}
		if ( physicsObj.OnGround( ) || health <= 0 || GetPhysics( ) != &physicsObj ) {
			spawnArgs.Delete( "slowMoFall" );
		}
	}
	if ( applyingFlipYaw && DebugActions( ) ) {
		const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
		gameLocal.Printf( "DUEL_FLIP_YAW t=%d actor=%s clip=%s launch=%.2f elapsed=%d actual=%.2f\n", gameLocal.time,
						  GetName( ), legs->AnimFullName( ), spawnArgs.GetFloat( "flipStartYaw" ),
						  legs->Length( ) - Max( 0, legs->GetEndTime( ) - gameLocal.time ), viewAxis[ 0 ].ToYaw( ) );
	}
	applyingFlipYaw = false;
	if ( AcademyBehavior( ) && gameLocal.isNewFrame ) {
		if ( spawnArgs.GetBool( "sithSword" ) || spawnArgs.FindKey( "swordShieldEnd" ) ) {
			SwordEffectsJK3( *this, hilt.GetEntity( ) );
		}
		if ( spawnArgs.FindKey( "twinShieldEnd" ) ) {
			TwinShieldJK3( *this );
		}
	}
	if ( spawnArgs.FindKey( "jediSpecial" ) && InSpecialMoveJK3( ) ) {
		UpdateBlade( );
		return;
	}
	if ( DebugActions( ) ) {
		idVec3 point;
		if ( RearAttackWatchPoint( point ) ) {
			gameLocal.Printf( "DUEL_REAR_FACING t=%d actor=%s clip=%s actual=%.2f ideal=%.2f away=%.2f\n",
							  gameLocal.time, GetName( ), animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ),
							  viewAxis[ 0 ].ToYaw( ), move.ideal_yaw, ( point - GetEyePosition( ) ).ToYaw( ) );
		}
	}
	if ( DebugActions( ) && gripRecovery > 0 && gameLocal.time >= gripRecovery &&
		 !spawnArgs.FindKey( "gripRecoveryUntil" ) ) {
		gameLocal.Printf( "DUEL_GRIP_RECOVERED t=%d actor=%s due=%d torso=%s legs=%s choked=%d\n", gameLocal.time,
						  GetName( ), gripRecovery, animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
						  animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ), int( recoveringChoke ) );
	}
	if ( !gameLocal.isNewFrame || health <= 0 ) {
		return;
	}
	// Academy samples forced powers even for BS_CINEMATIC. Lightning takes
	// precedence and fires along the scripted view. Grip needs a victim.
	const bool forcedLightning = AcademyBehavior( ) && spawnArgs.GetBool( "script_force_lightning" );
	if ( ( forcedLightning || ( AcademyBehavior( ) && spawnArgs.GetBool( "script_force_grip" ) ) ) && !IsHidden( ) ) {
		const forcePower_t power = forcedLightning ? FORCE_LIGHTNING : FORCE_GRIP;
		if ( CombatPhase( ) == FORCE_CAST && spawnArgs.GetInt( "npc_force_channel" ) != power ) {
			EndForceChannel( false );
		}
		idEntity *target = GetEnemy( );
		const int rank	 = spawnArgs.GetInt( forceMoves[ power ].rankKey );
		if ( CombatPhase( ) != FORCE_CAST && rank > 0 && rank <= 3 ) {
			if ( forcedLightning ) {
				StartForcePower( power, NULL, rank );
			} else if ( target && target->IsType( idActor::Type ) &&
						ForceTrace( *static_cast<idActor *>( target ), forceMoves[ power ].maxRange ) ) {
				StartForcePower( power, *static_cast<idActor *>( target ), rank );
			}
		}
		UpdateForcePower( );
		UpdateBlade( );
		return;
	}
	// Both Raven dispatchers give BS_CINEMATIC precedence over Jedi
	// behavior. Recheck after the SDK tick, which can finish or install
	// a script. Jedi combat itself uses ScriptedAnim for full-body moves.
	if ( CinematicOwnsBehavior( ) ) {
		if ( spawnArgs.GetBool( "waitingForTwins" ) ) {
			FinishTwinHealJK3( false );
		}
		spawnArgs.Delete( "duelAttackUntil" );
		saberMoves.UpdateSaberLock( *this, true );
		if ( aifl.scripted ) {
			UpdatePhase( jk2::jediAttack_t::HOLD );
		}
		UpdateForcePower( );
		UpdateBlade( );
		return;
	}
	const int firstThink = spawnArgs.GetInt( "firstThinkTime" );
	if ( firstThink > 0 ) {
		if ( gameLocal.time < firstThink ) {
			UpdateBlade( );
			return;
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_FIRST_THINK t=%d actor=%s due=%d grounded=%d\n", gameLocal.time, GetName( ),
							  firstThink, int( physicsObj.OnGround( ) ) );
		}
		spawnArgs.Delete( "firstThinkTime" );
	}
	// NPC_Think schedules the next behavior before dispatching patrol, follow or combat.
	const int  previous	   = spawnArgs.GetInt( "nextDuelThink" );
	const bool behaviorDue = gameLocal.time >= previous;
	const int  interval	   = BehaviorInterval( );
	const int  deadline	   = previous > 0 && gameLocal.time - previous < interval ? previous : gameLocal.time;
	if ( behaviorDue ) {
		spawnArgs.SetInt( "nextDuelThink", deadline + interval );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_BEHAVIOR t=%d actor=%s due=%d next=%d leader=%d ambush=%d gloat=%d\n",
							  gameLocal.time, GetName( ), deadline, deadline + interval,
							  int( leader.GetEntity( ) != NULL ), int( spawnArgs.FindKey( "ambushMoveType" ) != NULL ),
							  int( spawnArgs.FindKey( "gloatEnemy" ) != NULL ) );
		}
		if ( !leader ) {
			CheckCloak( );
		}
	}
	if ( saberDroid ) {
		if ( behaviorDue && !aifl.scripted && !CinematicOwnsBehavior( ) && !gameLocal.inCinematic && !IsHidden( ) ) {
			SaberDroidJK3( );
		}
		UpdateBlade( );
		return;
	}
	if ( AcademyBehavior( ) && ( spawnArgs.GetBool( "darkRosh" ) || spawnArgs.GetBool( "healRosh" ) ) &&
		 UpdateTwinsJK3( behaviorDue ) ) {
		UpdateForcePower( );
		UpdateBlade( );
		return;
	}
	idVec3 bladeBase;
	idMat3 bladeAxis;
	heldSaberInWater =
		!SaberInFlight( ) && ReadBladeSocket( bladeBase, bladeAxis ) &&
		gameLocal.LiquidContentsAtPoint( bladeBase, this ) != 0 &&
		jkx::SaberLiquidBlocksSP( *this, hilt.GetEntity( ) ? jkx::SaberHiltDefinition( *hilt.GetEntity( ) ) : NULL );
	const bool rollLanding = !wasGrounded && spawnArgs.FindKey( "lastOnGround" ) &&
							 jkx::RollLanding( move.fl.crouching, gameLocal.time - spawnArgs.GetInt( "lastOnGround" ) );
	if ( TryForwardRollJK3( rollLanding, running ) || AttackRollJK3( spawnArgs.GetBool( "force_fire" ) ) ) {
		UpdateBlade( );
		return;
	}
	if ( spawnArgs.FindKey( "ambushMoveType" ) ) {
		if ( !behaviorDue ) {
			return;
		}
		// Jedi_Patrol holds both channels on every waiting tick. SDK idle or
		// pain states can take a channel independently of the movement type.
		const int cling = GetAnim( ANIMCHANNEL_TORSO, "BOTH_CEILING_CLING" );
		if ( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != cling ) {
			animator.CycleAnim( ANIMCHANNEL_TORSO, cling, gameLocal.time, 0 );
		}
		if ( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) != cling ) {
			animator.SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, gameLocal.time, 0 );
		}
		idPlayer *player = gameLocal.GetLocalPlayer( );
		if ( !GetEnemy( ) ) {
			if ( !combat.fl.aware || !spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
				return;
			}
			idEntity *target = player && CheckAmbushPlayer( *player ) ? player : NULL;
			if ( !target ) {
				const jkx::alertEvent_t *event = jkx::CheckAlertEvents( *this );
				idEntityPtr<idEntity>	 source;
				if ( event && event->level >= jkx::alertLevel_t::DANGER && source.SetSpawnId( event->ownerSpawnId ) ) {
					idEntity *entity = source.GetEntity( );
					if ( entity && entity->IsType( idActor::Type ) &&
						 ActorSideSP( *static_cast<idActor *>( entity ) ) == ActorSideSP( *this ) ) {
						target = entity;
						if ( DebugActions( ) ) {
							gameLocal.Printf( "JEDI_AMBUSH_DANGER t=%d actor=%s owner=%s event=%d age=%d\n",
											  gameLocal.time, GetName( ), entity->GetName( ), event->id,
											  gameLocal.time - event->time );
						}
					}
				}
			}
			if ( !target || !SetEnemy( target ) ) {
				return;
			}
			spawnArgs.SetInt( "enemyLastSeenTime", gameLocal.time );
			spawnArgs.SetInt( "attackDelay", gameLocal.time + 500 + JediRandomInt( 2001 ) );
		}
		AmbushSP( );
	}
	if ( tactic == KNOCKDOWN || tactic == GETTING_UP ) {
		if ( gameLocal.time < phaseEnd ||
			 ( tactic == KNOCKDOWN && AcademyBehavior( ) && gameLocal.time < spawnArgs.GetInt( "noGetUpStraight" ) ) ) {
			UpdateBlade( );
			return;
		}
		if ( tactic == KNOCKDOWN ) {
			const int	fall = spawnArgs.GetInt( "knockdownAnim" );
			const char *clip = jkx::KnockdownRecovery( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ),
													   fall, move.fl.crouching, true, false, false,
													   spawnArgs.GetInt( "force_jump_level", "3" ), JediRandomInt );
			if ( clip && StartPhase( GETTING_UP, clip ) ) {
				UpdateBlade( );
				return;
			}
		}
		tactic = READY;
		spawnArgs.Delete( "knockdownAnim" );
	}
	if ( jkx::JumpLandedSP( physicsObj.OnGround( ), InJumpPadFlight( ) ) ) {
		spawnArgs.SetInt( "lastOnGround", gameLocal.time );
		const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
		if ( !wasGrounded && !aifl.scripted && !move.fl.crouching && spawnArgs.GetBool( "duelJumping" ) &&
			 spawnArgs.FindKey( "jumpLegs" ) &&
			 idStr::Icmp( legs->AnimFullName( ), spawnArgs.GetString( "jumpLegs" ) ) == 0 ) {
			const float startZ		= spawnArgs.GetFloat( "jumpStartHeight" );
			const bool	absorbed	= startZ != 0.0f && spawnArgs.GetInt( "force_jump_level", "3" ) > 0;
			const bool	hardLanding = absorbed ? startZ - physicsObj.GetOrigin( ).z > 96.0f : previousZSpeed < -100.0f;
			const char *clip		= spawnArgs.GetString( "jumpLanding" );
			const int	anim		= GetAnim( ANIMCHANNEL_LEGS, clip );
			if ( anim &&
				 ( hardLanding || spawnArgs.GetBool( "backwardsJump" ) || spawnArgs.GetBool( "chargedTakeoff" ) ) ) {
				if ( DebugActions( ) ) {
					gameLocal.Printf( "DUEL_LAND t=%d actor=%s from=%s clip=%s\n", gameLocal.time, GetName( ),
									  legs->AnimFullName( ), clip );
				}
				animator.PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, 100 );
			}
		}
		spawnArgs.Delete( "jumpLegs" );
		spawnArgs.Delete( "duelJumping" );
		spawnArgs.Delete( "forceJumpChasing" );
		if ( !move.fl.moving && physicsObj.GetLinearVelocity( ) == vec3_zero ) {
			spawnArgs.SetInt( "lastStationary", gameLocal.time );
		}
	}
	const int duckUntil = spawnArgs.GetInt( "saberDuckUntil" );
	if ( duckUntil != 0 ) {
		// NPC_Think replays the last movement command between behavior decisions.
		const bool replay =
			duckUntil > 0 && !behaviorDue && !aifl.scripted && !IsHidden( ) && GetEnemy( ) && GetEnemy( )->health > 0;
		const bool release = !jk2::JediTimerActive( duckUntil, gameLocal.time ) && !replay;
		if ( release ) {
			spawnArgs.Delete( "saberDuckUntil" );
			if ( !spawnArgs.GetBool( "cp_crouched" ) ) {
				SetCombatPointCrouch( false );
			}
		}
		if ( duckUntil > 0 && DebugActions( ) && gameLocal.time + gameLocal.msec >= duckUntil ) {
			gameLocal.Printf(
				"JEDI_DUCK_BOUNDARY t=%d actor=%s until=%d nextThink=%d replay=%d release=%d crouching=%d hull=%.1f\n",
				gameLocal.time, GetName( ), duckUntil, previous, int( replay ), int( release ),
				int( move.fl.crouching ), GetPhysics( )->GetBounds( )[ 1 ].z );
		}
	}
	const bool saberDeactivated = !spawnArgs.GetBool( "saber_active" ) && !spawnArgs.GetBool( "saberReturningUnlit" ) &&
								  ( !SaberInFlight( ) || saberMoves.Paired( ) );
	if ( saberMoves.UpdateSaberLock( *this, IsHidden( ) || aifl.scripted || saberDeactivated ) ) {
		StopMove( MOVE_STATUS_DONE );
		UpdateBlade( );
		return;
	}
	// PM_Weapon returns for both participants before PM_WeaponLightsaber
	// consumes saberMoveNext. Leave the blades off and the queued kick intact.
	if ( AcademyBehavior( ) && JediDrainGrabJK3( spawnArgs ) ) {
		UpdateForcePower( );
		UpdateBlade( );
		return;
	}
	const bool gloating = UpdateGloat( behaviorDue );
	idEntity *enemy = GetEnemy( );
	if ( enemy && enemy->IsType( jkxPortableSentry::Type ) && static_cast<jkxPortableSentry *>( enemy )->Ammo( ) <= 0 &&
		 !aifl.scripted ) {
		idActor *owner = static_cast<jkxPortableSentry *>( enemy )->Owner( );
		ClearEnemy( false );
		if ( owner && owner->health > 0 && !owner->fl.notarget && owner->team != team && IsAllowedTarget( owner ) ) {
			SetEnemy( owner );
		}
		enemy = GetEnemy( );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_SENTRY_EMPTY t=%d actor=%s next=%s\n", gameLocal.time, GetName( ),
							  enemy ? enemy->GetName( ) : "none" );
		}
	}
	if ( DebugActions( ) && !wasGrounded && physicsObj.OnGround( ) && enemy != NULL &&
		 enemy->GetPhysics( )->HasGroundContacts( ) ) {
		gameLocal.Printf( "DUEL_GROUNDED_PAIR t=%d actor=%s z=%.2f opponent=%s otherZ=%.2f\n", gameLocal.time,
						  GetName( ), physicsObj.GetOrigin( ).z, enemy->GetName( ),
						  enemy->GetPhysics( )->GetOrigin( ).z );
	}
	if ( DebugActions( ) && gameLocal.time / 1000 != gameLocal.previousTime / 1000 ) {
		gameLocal.Printf( "DUEL_STATE t=%d actor=%s target=%s phase=%d visible=%d los=%d scripted=%d grounded=%d "
						  "z=%.2f goal=%s support=%s hp=%d\n",
						  gameLocal.time, GetName( ), enemy ? enemy->GetName( ) : "none", int( CombatPhase( ) ),
						  int( IsEnemyVisible( ) ), int( enemy && CanSee( enemy, false ) ), int( aifl.scripted ),
						  int( GetPhysics( )->HasGroundContacts( ) ), GetPhysics( )->GetOrigin( ).z,
						  move.moveDest.ToString( 1 ),
						  physicsObj.GetGroundEntity( ) ? physicsObj.GetGroundEntity( )->GetName( ) : "none", health );
	}
	const bool watching = !gloating && !enemy && !leader && spawnArgs.GetBool( "watchingEnemy" );
	// Jedi_Patrol only reaches aggression erosion while looking for enemies.
	// NPC_BSJedi_FollowLeader reaches it independently when the follower has no enemy.
	const bool idleErosion = !enemy && !gloating && !watching && !aifl.scripted && ( leader || combat.fl.aware );
	if ( behaviorDue && idleErosion && jkx::JediRefreshRoam( spawnArgs, gameLocal.time, JediRandomInt ) ) {
		Aggression( -1 );
	}
	RateNewEnemy( enemy );
	const bool active = enemy != NULL && enemy->health > 0 && !IsHidden( );
	if ( CultistDestroyer( ) ) {
		if ( active && behaviorDue && !aifl.scripted && !cinematic && !gameLocal.inCinematic ) {
			// Jedi_CombatTimersUpdate bypasses roamTime for destroyers.
			Aggression( 5 );
			DestroyerAttackJK3( *enemy );
		}
		return;
	}
	const bool		   taunting = active && jk2::JediTimerActive( spawnArgs.GetInt( "taunting" ), gameLocal.time );
	const idAnimBlend *torso	= animator.CurrentAnim( ANIMCHANNEL_TORSO );
	const bool gripped = gameLocal.time < spawnArgs.GetInt( "force_grip_until" ) ||
						 gameLocal.time < spawnArgs.GetInt( "gripRecoveryUntil" );
	// Jedi_AggressionErosion checks the saber on every erosion decision,
	// even when roamTime has not yet allowed another aggression drop.
	const bool maintain =
		!behaviorDue || !( idleErosion || gloating ) ||
		!jkx::JediDeactivateAfterErosion( spawnArgs.GetInt( "aggression", "3" ), jkx::ForceClass( *this, "desann" ) );
	const bool idleBlade =
		( watching && spawnArgs.GetBool( "watchIgnite" ) ) || ( maintain && spawnArgs.GetBool( "saber_active" ) );
	spawnArgs.Delete( "watchIgnite" );
	const bool meditating = AcademyBehavior( ) && spawnArgs.GetInt( "force_heal_level" ) == 1 &&
							spawnArgs.GetInt( "force_heal_remaining" ) > 0;
	const bool wetOffhand = heldSaberInWater && ActiveOffhandJK3( ) &&
							!jkx::SaberLiquidBlocksSP( *this, jkx::SaberHiltDefinition( *OffhandHilt( ) ) );
	const bool scriptedBlade = aifl.scripted || ( AcademyBehavior( ) && !autonomous );
	const bool bladeActive	 = !meditating && ( !AcademyBehavior( ) || spawnArgs.GetBool( "saber_equipped", "1" ) ) &&
							   !gripped && ( !heldSaberInWater || wetOffhand ) &&
							   !spawnArgs.GetBool( "saberReturningUnlit" ) &&
							   ( scriptedBlade && spawnArgs.GetBool( "scriptSaberControl" )
									 ? spawnArgs.GetBool( "saber_active" )
									 : ( active ? ( !taunting || spawnArgs.GetBool( "saber_active" ) ) : idleBlade ) );
	if ( !scriptedBlade ) {
		spawnArgs.Delete( "scriptSaberControl" );
		spawnArgs.Delete( "scriptBladeMask" );
	}
	if ( bladeActive && !spawnArgs.GetBool( "saber_active" ) ) {
		IgniteBlade( enemy, false );
	}
	if ( !bladeActive && spawnArgs.GetBool( "saber_active" ) ) {
		if ( gloating && !SaberInFlight( ) ) {
			VictorySpeech( );
		}
		PlayBladeSwitchSound( false, SND_CHANNEL_WEAPON );
	}
	spawnArgs.SetBool( "saber_active", bladeActive );
	if ( bladeActive != spawnArgs.GetBool( "bladeExtending" ) ) {
		UpdateBladeTravel( );
	}
	UpdateForcePower( );
	if ( gripped ) {
		if ( DebugActions( ) ) {
			const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
			if ( spawnArgs.FindKey( "gripFacing" ) ) {
				const idAngles desired = spawnArgs.GetAngles( "gripFacing" );
				gameLocal.Printf(
					"DUEL_GRIP_FACING t=%d actor=%s yaw=%.2f pitch=%.2f desiredYaw=%.2f desiredPitch=%.2f\n",
					gameLocal.time, GetName( ), viewAxis[ 0 ].ToYaw( ), lookAng.pitch, desired.yaw, desired.pitch );
			}
			gameLocal.Printf( "DUEL_GRIPPED_POSE t=%d actor=%s torso=%s start=%d frame=%d legs=%s legFrame=%d "
							  "recover=%d blade=%d torsoDue=%d\n",
							  gameLocal.time, GetName( ), torso->AnimFullName( ), torso->GetStartTime( ),
							  torso->GetFrameNumber( gameLocal.time ), legs->AnimFullName( ),
							  legs->GetFrameNumber( gameLocal.time ), spawnArgs.GetInt( "gripRecoveryUntil" ),
							  int( bladeActive ), spawnArgs.GetInt( "gripTorsoUntil" ) );
		}
		UpdateBlade( );
		return;
	}
	if ( AcademyBehavior( ) ) {
		if ( aifl.scripted || cinematic || IsHidden( ) || IsFrozenSolid( ) ) {
			if ( spawnArgs.FindKey( "waypointJumpTime" ) || spawnArgs.FindKey( "waypointJumpBackup" ) ) {
				ClearJumpEdgeJK3( );
			}
		} else {
			const bool jumping = UpdateJumpEdgeJK3( );
			if ( !jumping && CombatPhase( ) == READY && !WeaponBusy( ) ) {
				UpdateBlockedNavigationJK3( );
			}
			if ( spawnArgs.FindKey( "waypointJumpBackup" ) || gameLocal.time < spawnArgs.GetInt( "navWeaponUntil" ) ) {
				UpdateBlade( );
				return;
			}
		}
	}
	if ( behaviorDue && !enemy && leader && !gloating ) {
		FollowLeaderJump( *leader.GetEntity( ) );
		if ( autonomous && AcademyBehavior( ) && health > 0 && !gameLocal.inCinematic && !cinematic &&
			 health < spawnArgs.GetInt( "max_health" ) && spawnArgs.GetInt( "force_heal_level" ) > 0 &&
			 spawnArgs.GetInt( "force_heal_remaining" ) <= 0 &&
			 jkx::TimerDone( spawnArgs, "FollowHealDebouncer", gameLocal.time ) ) {
			// NPC_BSJedi_FollowLeader spends the long cooldown even if ForceHeal fails.
			const bool attempt = JediRandomInt( 4 ) == 0;
			const int  delay   = jkx::JediFollowHealDelayJK3( attempt, JediRandomInt( attempt ? 6001 : 1001 ) );
			spawnArgs.SetInt( "FollowHealDebouncer", gameLocal.time + delay );
			if ( attempt ) {
				JediHealJK3( *this, WeaponBusy( ) );
			}
		}
	}
	jk2::jediAttack_t request  = jk2::jediAttack_t::HOLD;
	const bool		  thinking = active && !aifl.scripted;
	const bool		  decide	 = thinking && behaviorDue;
	const bool		  hurt		 = thinking && !leader && gameLocal.time < GetPainDebounceTime( );
	const bool		  retrieving = decide && !hurt && enemy->health > 0 && RequestsHiltPickup( );
	const bool		  ordinary	 = decide && !hurt && !retrieving;
	bool			  jumpRequested = false;
	if ( decide ) {
		jumpCommand_t command = { vec3_zero, 0, 0, 0 };
		combatJump			  = &command;
		spawnArgs.Delete( "painMoveUntil" );
		if ( hurt ) {
			// NPC_Think starts a new usercmd here. The hilt or enemy route survives, but supplies no movement.
			spawnArgs.SetInt( "painMoveUntil", deadline + interval + gameLocal.msec );
			spawnArgs.SetInt( "duel_forwardmove", 0 );
			spawnArgs.SetInt( "duel_rightmove", 0 );
			const bool face = JediRandomInt( 2 ) != 0;
			if ( face ) {
				FaceDuelOpponent( *enemy );
			}
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JEDI_PAIN_DECISION t=%d actor=%s until=%d face=%d\n", gameLocal.time, GetName( ),
								  GetPainDebounceTime( ), int( face ) );
			}
		} else if ( retrieving ) {
			// Jedi_Attack and FollowLeader give the settled hilt priority over ordinary combat.
			const idVec3 position = spawnArgs.GetVector( "npc_saber_position" );
			const bool	 routed	  = MoveTo( position );
			if ( leader ) {
				if ( !routed ) {
					TurnToward( position );
					if ( AcademyBehavior( ) ) {
						TryJumpEdgeJK3( position - idVec3( 0, 0, 24 ), NULL, true );
					} else {
						TryJumpChase( position, NULL, true );
					}
				}
			} else {
				if ( !routed ) {
					StopMove( MOVE_STATUS_DEST_UNREACHABLE );
				}
				ReadIncomingSwing( true );
			}
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JEDI_HILT_GOAL t=%d actor=%s hilt=%s routed=%d goal=%s follower=%d\n",
								  gameLocal.time, GetName( ), position.ToString( 2 ), int( routed ),
								  move.moveDest.ToString( 2 ), int( leader.GetEntity( ) != NULL ) );
			}
		} else {
			request = Combat( *enemy );
		}
		combatJump			  = NULL;
		// Jedi_Attack clears the attack buttons after Jedi_AttackDecide, including lock wins and parry counters.
		if ( jkx::JediSuppressAttackSP( spawnArgs.GetBool( "no_ranged_fire" ), heldSaberInWater,
										AcademyBehavior( ) && spawnArgs.GetInt( "force_heal_remaining" ) > 0,
										spawnArgs.GetInt( "force_heal_level" ) ) ) {
			if ( request != jk2::jediAttack_t::HOLD && DebugActions( ) ) {
				gameLocal.Printf( "DUEL_ATTACK_SUPPRESSED t=%d actor=%s request=%d water=%d dontFire=%d\n",
								  gameLocal.time, GetName( ), int( request ), int( heldSaberInWater ),
								  int( spawnArgs.GetBool( "no_ranged_fire" ) ) );
			}
			request = jk2::jediAttack_t::HOLD;
		}
		// Jedi_Attack clears forwardmove, rightmove, positive upmove and forceJumpCharge after Jedi_Combat.
		if ( ordinary && !aifl.scripted && ( spawnArgs.GetBool( "no_enemy_chase" ) || meditating ) ) {
			spawnArgs.Delete( "chaseForwardUntil" );
			const bool duelStep = move.moveCommand == MOVE_TO_POSITION &&
								  spawnArgs.GetInt( "duel_step_enemy" ) == gameLocal.GetSpawnId( enemy );
			if ( duelStep || move.moveCommand == MOVE_TO_ENEMY ) {
				StopMove( MOVE_STATUS_DONE );
				spawnArgs.Delete( "duel_step_enemy" );
			}
			spawnArgs.SetInt( "duel_forwardmove", 0 );
			spawnArgs.SetInt( "duel_rightmove", 0 );
			if ( command.charge && DebugActions( ) ) {
				gameLocal.Printf( "JEDI_CHASE_DISABLED t=%d actor=%s cancelledCharge=%d\n", gameLocal.time, GetName( ),
								  command.charge );
			}
		} else if ( command.charge ) {
			jumpRequested = true;
			ApplyJumpCommand( command, false, false );
		}
		// NPC_ExecuteBState clears attack from last_ucmd on the second 50 ms pmove.
		spawnArgs.SetInt( "duelAttackUntil", request != jk2::jediAttack_t::HOLD ? gameLocal.time + 50 : 0 );
		if ( DebugActions( ) ) {
			gameLocal.Printf(
				"DUEL_DECIDE t=%d actor=%s request=%d interval=%d due=%d enemy=%d aggression=%d style=%d\n",
				gameLocal.time, GetName( ), int( request ), interval, deadline, gameLocal.GetSpawnId( enemy ),
				spawnArgs.GetInt( "aggression" ), saberAnimLevel );
		}
	} else if ( thinking ) {
		ReadIncomingSwing( false );
		if ( !hurt &&
			 !jkx::JediSuppressAttackSP( spawnArgs.GetBool( "no_ranged_fire" ), heldSaberInWater,
										 AcademyBehavior( ) && spawnArgs.GetInt( "force_heal_remaining" ) > 0,
										 spawnArgs.GetInt( "force_heal_level" ) ) &&
			 gameLocal.time < spawnArgs.GetInt( "duelAttackUntil" ) ) {
			request = jk2::jediAttack_t::CUT;
		}
	}
	if ( request != jk2::jediAttack_t::HOLD && ProtectedOpponent( enemy ) ) {
		request = jk2::jediAttack_t::HOLD;
		spawnArgs.Delete( "duelAttackUntil" );
	}
	if ( decide && request != jk2::jediAttack_t::HOLD ) {
		CheckAttackScript( );
	}
	if ( ordinary ) {
		CheckDecreaseSaberAnimLevel( request != jk2::jediAttack_t::HOLD );
	}
	if ( !AcademyBehavior( ) ) {
		UpdatePhase( request );
		TryAttack( request );
	}
	if ( decide ) {
		if ( request != jk2::jediAttack_t::HOLD && team == TEAM_STROGG &&
			 jk2::JediAttackVoice( JediRandomInt, saberAnimLevel, health, spawnArgs.GetInt( "max_health" ) ) ) {
			const int event = 1 + JediRandomInt( 3 );
			if ( gameLocal.time >= spawnArgs.GetInt( "voice_next" ) && !IsSpeaking( ) ) {
				const int length = PlayNumberedVoice( "snd_combat", event );
				spawnArgs.SetInt( "voice_next", gameLocal.time + 1000 );
				if ( DebugActions( ) ) {
					gameLocal.Printf( "JEDI_ATTACK_VOICE t=%d actor=%s event=%d health=%d style=%d sound=%d until=%d\n",
									  gameLocal.time, GetName( ), event, health, saberAnimLevel, length,
									  gameLocal.time + 1000 );
				}
			}
		}
	}
	bool kata = false;
	if ( AcademyBehavior( ) ) {
		const bool focus	= cvarSystem->GetCVarBool( "g_saberNewControlScheme" );
		const bool eligible = ordinary && !aifl.scripted && !jkxSaberMoveController::IsPaired( this );
		kata = eligible &&
			   jkx::JediKataRequestJK3( JediRandomInt, Rank( ), idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ),
										request != jk2::jediAttack_t::HOLD, !focus && SaberThrowButton( ),
										GetPhysics( )->HasGroundContacts( ), jumpRequested );
		if ( !( eligible && PlayQueuedKickJK3( ) ) && !( kata && TryKataJK3( focus ) ) ) {
			UpdatePhase( request );
			TryAttack( request );
		}
	}
	if ( !kata && ordinary && !aifl.scripted && enemy->IsType( idActor::Type ) ) {
		const bool playerFast =
			enemy->IsType( idPlayer::Type ) && enemy->spawnArgs.GetInt( "force_speed_until" ) > gameLocal.time;
		const bool	fast = spawnArgs.GetInt( "force_speed_until" ) > gameLocal.time;
		const bool	tavion = AcademyBehavior( ) ? FastParryJK3( ) : jkx::ForceClass( *this, "tavion" );
		if ( jk2::JediMatchSpeed( JediRandomInt, idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ), Rank( ), tavion,
								  jkx::ForceClass( *this, "desann" ), playerFast, fast ) &&
			 spawnArgs.GetInt( "force_speed_level" ) > 0 &&
			 spawnArgs.GetInt( "forcePower", "100" ) >= forceMoves[ FORCE_SPEED ].energyRequired ) {
			StartForcePower( FORCE_SPEED, *static_cast<idActor *>( enemy ), spawnArgs.GetInt( "force_speed_level" ) );
		}
	}
	if ( ordinary && AcademyBehavior( ) && jkx::ForceClass( *this, "alora" ) && enemy->IsType( idActor::Type ) &&
		 !aifl.scripted && !SaberThrowButton( ) && CombatPhase( ) == READY ) {
		const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
		const float		   distanceSquared =
			( jkx::OutcastActorOrigin( *static_cast<idActor *>( enemy ) ) - jkx::OutcastActorOrigin( *this ) )
				.LengthSqr( );
		if ( jkx::AloraApproachJK3( !idStr::Icmp( legs->AnimFullName( ), "BOTH_RUN_DUAL" ),
									saberMoves.Current( ) == jkx::LS_READY, spawnArgs.GetInt( "duel_forwardmove" ),
									spawnArgs.GetInt( "duel_rightmove" ), !move.fl.running,
									request != jk2::jediAttack_t::HOLD, distanceSquared ) &&
			 !JediRandomInt( 7 ) ) {
			// Keep the existing approach velocity. This is a running pose, not a waypoint jump.
			const char *clip = va( "BOTH_ALORA_FLIP_%d", 1 + JediRandomInt( 3 ) );
			if ( StartPhase( RECOVER, clip, false, true ) ) {
				SetAnimState( ANIMCHANNEL_LEGS, "Legs_SaberEvasion", 0 );
				PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 2 );
				animator.SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, gameLocal.time, 0 );
			}
		}
	}
	if ( autonomous && health > 0 && !IsHidden( ) && !IsInVehicle( ) && !gameLocal.inCinematic ) {
		JumpOffGroundActor( );
	}
	if ( decide ) {
		ReconsiderEnemy( *enemy, request );
	}
	// NPC_BSJedi_Default also checks the sword at the end of patrol.
	if ( behaviorDue && autonomous && !leader && AcademyBehavior( ) && !cinematic && !gameLocal.inCinematic &&
		 !IsHidden( ) && health > 0 && health < 100 && spawnArgs.GetBool( "sithSword" ) && hilt.GetEntity( ) &&
		 !spawnArgs.FindKey( "jediSpecial" ) && !JediRandomInt( 21 ) ) {
		RechargeSwordJK3( );
	}
	if ( !heldSaberInWater && !hurt ) {
		SaberStartMissileBlockCheck( );
	}
	UpdateBlade( );
	if ( traceTakeoffTime >= 0 ) {
		gameLocal.Printf( "DUEL_TAKEOFF_POSE t=%d actor=%s torso=%s legs=%s sampled=%d\n", traceTakeoffTime, GetName( ),
						  animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
						  animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ), gameLocal.time );
		traceTakeoffTime = -1;
	}
}

bool jkxJedi::GetWatchPoint( idVec3 &point ) {
	if ( jkxNPC::GetWatchPoint( point ) ) {
		return true;
	}
	idEntity *opponent = GetEnemy( );
	if ( !opponent || opponent->health <= 0 || aifl.dead || aifl.scripted || cinematic ) {
		return false;
	}
	if ( HoldingStrongGrip( ) ||
		 ( AcademyBehavior( ) && HoldKickHeadingJK3( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) ) ) ) {
		point = GetEyePosition( ) + idAngles( lookAng.pitch, move.current_yaw, 0 ).ToForward( ) * 128.0f;
		return true;
	}
	if ( !SaberInFlight( ) ) {
		return RearAttackWatchPoint( point );
	}
	// Both Jedi_FaceEnemy implementations lower the pitch while guiding a saber.
	const idVec3 head	= opponent->IsType( idActor::Type ) ? jk2::ActorHeadSpot( *static_cast<idActor *>( opponent ) )
															: opponent->GetPhysics( )->GetOrigin( );
	idAngles	 facing = ( head - jk2::ActorHeadSpot( *this ) ).ToAngles( );
	facing.pitch += 10.0f;
	point = GetEyePosition( ) + facing.ToForward( ) * 128.0f;
	return true;
}
