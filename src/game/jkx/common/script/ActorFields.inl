// Copyright (C) 2026 JKX
#include "../../sp/script/Invincibility.h"
#include "../../ai/NPC.h"
#include "../../sp/script/Orders.h"
#include "../../sp/script/ScriptAnimation.h"
#include "ScriptRunner.h"
#include "../../sp/script/Relay.h"

static bool ScriptHasFullName( const idEntity &owner ) {
	return ScriptReceiver( owner ) &&
		   ( gameLocal.isMultiplayer || gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2SP );
}

void idEntity::Event_SetScriptFullName( const char *value ) {
	if ( !ScriptHasFullName( *this ) ) {
		return;
	}
	if ( !idStr::Icmp( value, "NULL" ) ) {
		spawnArgs.Delete( "fullName" );
	} else {
		spawnArgs.Set( "fullName", value );
	}
}

static int ScriptCount( const idDict &args ) {
	// Read the live balance, not target_counter's initial bounce value.
	return args.GetInt( "counter_remaining", args.GetString( "count", "0" ) );
}

static bool ScriptWaitMilliseconds( const idEntity &owner ) {
	// These spawn functions convert seconds to milliseconds before Q3_SetWait
	// or Q3_GetFloat runs. Native timers retain seconds on the same receivers.
	const char *source = owner.spawnArgs.GetString( "source_classname" );
	return owner.IsType( jkxScriptRunner::Type ) ||
		   ( !gameLocal.isMultiplayer && ( owner.IsType( jkxRelay::Type ) || !idStr::Icmp( source, "target_relay" ) ||
										   !idStr::Icmp( source, "target_speaker" ) ) );
}

static bool BrushFrameReceiver( const idEntity &owner ) {
	// Both SP games let SET_ENDFRAME supply a range after the brush
	// spawned. Do not opt the brush into USE-driven frame changes.
	const idDict &args	   = owner.spawnArgs;
	const bool	  scripted = !gameLocal.isMultiplayer && owner.GetGameTitle( ) != jkx::TITLE_UNSET &&
							 args.GetBool( "bmodel" ) && args.GetInt( "root_frames" ) <= 0;
	return ( args.GetBool( "shader_frames" ) || scripted ) && args.GetInt( "model_frames" ) <= 0 &&
		   !owner.IsType( idBeam::Type ) && !owner.IsType( idActor::Type );
}

// Q3_SetEndFrame and G_Animate keep s.frame even on a single-sample MD3.
// Its static export has no vertex frame to select on the renderer.
static bool StaticModelFrameReceiver( const idEntity &owner ) {
	return owner.IsType( jkxBreakableModel::Type ) && owner.spawnArgs.GetInt( "model_frames" ) <= 0 &&
		   !owner.spawnArgs.GetBool( "shader_frames" );
}

static bool ReadActorFloat( idEntity &owner, const char *name, float &value ) {
	const idDict &args	 = owner.spawnArgs;
	const bool	  npc	 = owner.IsType( jkxNPC::Type );
	const bool	  player = owner.IsType( idPlayer::Type );
	if ( !idStr::Icmp( name, "SET_COUNT" ) ) {
		value = float( ScriptCount( args ) );
	} else if ( !idStr::Icmp( name, "SET_WAIT" ) ) {
		value = args.GetFloat( "wait" ) * ( ScriptWaitMilliseconds( owner ) ? 1000.0f : 1.0f );
	} else if ( !idStr::Icmpn( name, "SET_PARM", 8 ) ) {
		const int slot = jkx::ScriptParameterSlot( name + 8 );
		if ( !slot || !args.MatchPrefix( "source_parm" ) ) {
			return false;
		}
		// Once the parameter table exists, untouched slots read as zero.
		value = float( atof( args.GetString( va( "source_parm%d", slot ) ) ) );
	} else if ( !idStr::Icmp( name, "SET_SABERACTIVE" ) && ( player || npc ) &&
				gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3SP ) {
		value = args.GetBool( "saber_active" ) ? 1.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_HEALTH" ) ) {
		value = float( owner.health );
	} else if ( !idStr::Icmp( name, "SET_ARMOR" ) && ( player || npc ) ) {
		value = player ? float( static_cast<idPlayer &>( owner ).inventory.armor ) : args.GetFloat( "npc_shield" );
	} else if ( !idStr::Icmp( name, "SET_GRAVITY" ) ) {
		// Academy's server getter always reports world gravity, even after a per-client SET.
		value = !gameLocal.isMultiplayer && ( npc || player ) && args.FindKey( "target_gravity" )
					? args.GetFloat( "target_gravity" )
					: -gameLocal.GetGravity( )[ 2 ];
	} else if ( ( player || npc ) && ( !idStr::Icmp( name, "SET_ANIM_HOLDTIME_LOWER" ) ||
									   !idStr::Icmp( name, "SET_ANIM_HOLDTIME_UPPER" ) ) ) {
		const bool				   lower = !idStr::Icmp( name, "SET_ANIM_HOLDTIME_LOWER" );
		const jkx::animationHold_t hold	 = jkx::ReadAnimationHold( args );
		value = float( jkx::AnimationTimeLeft( gameLocal.time, lower ? hold.lower : hold.upper ) );
	} else if ( !idStr::Icmp( name, "SET_WIDTH" ) && ( npc || gameLocal.isMultiplayer ) && owner.GetPhysics( ) ) {
		// All three releases return mins[0], not diameter or positive half-width.
		value = owner.GetPhysics( )->GetBounds( )[ 0 ][ 0 ];
	} else if ( ( player || npc ) && ( !idStr::Icmp( name, "SET_XVELOCITY" ) || !idStr::Icmp( name, "SET_YVELOCITY" ) ||
									   !idStr::Icmp( name, "SET_ZVELOCITY" ) ) ) {
		const int axis = !idStr::Icmp( name, "SET_XVELOCITY" ) ? 0 : !idStr::Icmp( name, "SET_YVELOCITY" ) ? 1 : 2;
		value		   = owner.GetPhysics( )->GetLinearVelocity( )[ axis ];
	} else if ( !idStr::Icmp( name, "SET_NO_KNOCKBACK" ) ) {
		value = owner.fl.noknockback ? 2048.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_NOTARGET" ) ) {
		value = owner.fl.notarget ? 32.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_INVINCIBLE" ) ) {
		const bool god = player && static_cast<idPlayer &>( owner ).godmode;
		value		   = god || args.GetBool( player ? "script_invincible" : "actor_invincible" ) ? 16.0f : 0.0f;
	} else if ( gameLocal.isMultiplayer ) {
		return false;
	} else if ( !idStr::Icmp( name, "SET_PLAYER_USABLE" ) ) {
		value = owner.fl.usable ? float( 0x10 ) : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_MISSIONSTATUSTIME" ) ) {
		const idPlayer *local = gameLocal.GetLocalPlayer( );
		if ( !local ) {
			return false;
		}
		value = float( int64_t( local->spawnArgs.GetInt( "missionStatusDeadTime" ) ) - gameLocal.time );
	} else if ( !idStr::Icmp( name, "SET_DELAYSCRIPTTIME" ) ) {
		// Expired and cleared deadlines deliberately yield a signed interval.
		value = float( int64_t( args.GetInt( "delayScriptTime" ) ) - gameLocal.time );
	} else if ( !idStr::Icmp( name, "SET_DONTSHOOT" ) ) {
		// FL_DONT_SHOOT belongs to the target, even on a non-NPC receiver.
		value = args.GetBool( "no_npc_shots" ) ? 8192.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_STARTFRAME" ) ) {
		value = args.GetFloat( "anim_start" );
	} else if ( !idStr::Icmp( name, "SET_ENDFRAME" ) ) {
		value = args.GetFloat( "anim_end" );
	} else if ( !idStr::Icmp( name, "SET_ANIMFRAME" ) ) {
		// Q3_GetFloat reads s.frame, even when EF_ANIM_ALLFAST displays
		// an independent clock or EF_SHADER_ANIM selects a brush frame.
		if ( args.GetBool( "autoanimate" ) || args.GetInt( "root_frames" ) > 0 || StaticModelFrameReceiver( owner ) ) {
			value = args.GetFloat( "anim_script_frame" );
		} else if ( args.GetInt( "model_frames" ) > 0 ) {
			value = owner.GetRenderEntity( )->shaderParms[ SHADERPARM_MD3_FRAME ];
		} else {
			value = BrushFrameReceiver( owner ) ? owner.GetRenderEntity( )->shaderParms[ 9 ] : 0.0f;
		}
	} else if ( !idStr::Icmp( name, "SET_LOOP_ANIM" ) ) {
		value = args.GetBool( "loopAnim" ) ? 1.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_SHADER_ANIM" ) ) {
		// Both Q3_GetFloat implementations expose eFlags masks. Parm 8 is
		// the active flag on converted brushes but the frame itself on MD3.
		const bool enabled = BrushFrameReceiver( owner ) ? owner.GetRenderEntity( )->shaderParms[ 8 ] != 0
														 : args.GetBool( "script_shader_anim" );
		value			   = enabled ? float( 0x00000008 ) : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_DISABLE_SHADER_ANIM" ) ) {
		value = args.GetBool( "script_disable_shader_anim" ) ? float( 0x10000000 ) : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_INVISIBLE" ) ) {
		// Both campaign getters expose the raw EF_NODRAW mask.
		value = owner.IsHidden( ) ? 128.0f : 0.0f;
	} else if ( npc && !idStr::Icmp( name, "SET_GREET_ALLIES" ) ) {
		value = args.GetBool( "greet_allies" ) ? float( 0x8000 ) : 0.0f;
	} else if ( npc && !idStr::Icmp( name, "SET_NO_RESPONSE" ) ) {
		value = args.GetBool( "no_response" ) ? float( 0x80 ) : 0.0f;
	} else if ( npc && !idStr::Icmp( name, "SET_NO_COMBAT_TALK" ) ) {
		value = args.GetBool( "no_combat_talk" ) ? float( 0x200 ) : 0.0f;
	} else if ( npc && !idStr::Icmp( name, "SET_NO_ALERT_TALK" ) ) {
		value = args.GetBool( "no_alert_talk" ) ? float( 0x02000000 ) : 0.0f;
	} else if ( npc && !idStr::Icmp( name, "SET_USE_SUBTITLES" ) ) {
		value = args.GetBool( "use_subtitles" ) ? float( jkx::USE_SUBTITLES ) : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_NO_IMPACT_DAMAGE" ) ) {
		value = args.GetBool( "no_impact_damage" ) ? 524288.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_UNDYING" ) ) {
		value = args.GetBool( "script_undying" ) ? 16384.0f : 0.0f;
	} else if ( ( player || npc ) && !idStr::Icmp( name, "SET_VAMPIRE" ) ) {
		value = args.GetBool( "script_vampire" ) ? 1.0f : 0.0f;
	} else if ( ( player || npc ) && !idStr::Icmp( name, "SET_FORCE_INVINCIBLE" ) ) {
		value = jkx::ForceInvincibleSP( args, gameLocal.time ) ? 1.0f : 0.0f;
	} else if ( ( player || npc ) && !idStr::Icmp( name, "SET_DISMEMBERABLE" ) ) {
		value = args.GetBool( "dismembered" ) ? 0.0f : 1.0f;
	} else if ( !idStr::Icmp( name, "SET_FRICTION" ) && ( npc || player ) ) {
		value = args.GetFloat( "target_friction", "6" );
	} else if ( ( player || npc ) && !idStr::Icmp( name, "SET_FORWARDMOVE" ) ) {
		value = args.GetFloat( "forced_forwardmove" );
	} else if ( ( player || npc ) && !idStr::Icmp( name, "SET_RIGHTMOVE" ) ) {
		value = args.GetFloat( "forced_rightmove" );
	} else if ( !gameLocal.isMultiplayer && !idStr::Icmp( name, "SET_TIMESCALE" ) ) {
		value = cvarSystem->GetCVarFloat( "timescale" );
	} else if ( !gameLocal.isMultiplayer && !idStr::Icmp( name, "SET_PLAYER_LOCKED" ) ) {
		const idPlayer *local = gameLocal.GetLocalPlayer( );
		value				  = local && local->spawnArgs.GetBool( "script_player_locked" ) ? 1.0f : 0.0f;
	} else if ( !gameLocal.isMultiplayer && !idStr::Icmp( name, "SET_LOCK_PLAYER_WEAPONS" ) ) {
		// Q3_GetFloat reads the receiver's raw FL_LOCK_PLAYER_WEAPONS bit.
		value = args.GetBool( "lock_player_weapons" ) ? 65536.0f : 0.0f;
	} else if ( !npc ) {
		return false;
	} else if ( !idStr::Icmp( name, "SET_FOLLOWDIST" ) ) {
		value = args.GetFloat( "follow_distance" );
	} else if ( !idStr::Icmp( name, "SET_DONTFIRE" ) ) {
		value = args.GetBool( "no_ranged_fire" ) ? 16384.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_ALT_FIRE" ) ) {
		value = args.GetBool( "alt_fire" ) ? 64.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_USE_CP_NEAREST" ) ) {
		value = args.GetBool( "cover_nearest" ) ? 1048576.0f : 0.0f;
	} else if ( !gameLocal.isMultiplayer && !idStr::Icmp( name, "SET_MORELIGHT" ) ) {
		value = args.GetBool( "script_more_light" ) ? 4.0f : 0.0f;
	} else if ( !gameLocal.isMultiplayer && !idStr::Icmp( name, "SET_NO_FORCE" ) ) {
		// Q3_GetFloat exposes the SCF bits themselves, not normalized booleans.
		value = args.GetBool( "force_immune" ) ? 2097152.0f : 0.0f;
	} else if ( !gameLocal.isMultiplayer && !idStr::Icmp( name, "SET_NO_ACROBATICS" ) ) {
		value = args.GetBool( "no_acrobatics" ) ? 8388608.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_IGNOREENEMIES" ) ) {
		value = static_cast<jkxNPC &>( owner ).ScriptIgnoresEnemies( ) ? 524288.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_LOCKED_ENEMY" ) ) {
		value = args.GetBool( "locked_enemy" ) ? 262144.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_IGNOREALERTS" ) ) {
		value = args.GetBool( "ignore_alerts" ) ? 8192.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_LOOK_FOR_ENEMIES" ) ) {
		value = args.GetBool( "look_for_enemies", "1" ) ? 2048.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_FORCED_MARCH" ) ) {
		const int gait = static_cast<jkxNPC &>( owner ).ScriptGaitFlags( );
		value		   = float( jkx::ScriptMarchReadSP( owner.GetGameTitle( ) == jkx::GAME_JK3, ( gait & 1 ) != 0,
														args.GetBool( "no_response" ), args.GetInt( "script_lean" ) ) );
	} else if ( !idStr::Icmp( name, "SET_IGNOREPAIN" ) ) {
		value = args.GetBool( "ignore_pain" ) ? 1.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_SHIELDS" ) ) {
		// Academy's getter falls through to SET_SABERACTIVE.
		if ( owner.GetGameTitle( ) == jkx::GAME_JK3 ) {
			value = args.GetBool( "saber_active" ) ? 1.0f : 0.0f;
		} else {
			value = args.GetBool( "npc_shields" ) ? 16384.0f : 0.0f;
		}
	} else if ( !idStr::Icmp( name, "SET_SHOT_SPACING" ) ) {
		value = float( static_cast<jkxNPC &>( owner ).ShotSpacingSP( ) );
	} else if ( !idStr::Icmp( name, "SET_NOAVOID" ) ) {
		value = static_cast<jkxNPC &>( owner ).ScriptIgnoresObstacles( ) ? 32.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_CHASE_ENEMIES" ) ) {
		value = args.GetBool( "no_enemy_chase" ) ? 0.0f : 1024.0f;
	} else if ( !idStr::Icmp( name, "SET_NO_FALLTODEATH" ) ) {
		value = args.GetBool( "no_fall_to_death" ) ? 4194304.0f : 0.0f;
	} else if ( !idStr::Icmp( name, "SET_CROUCHED" ) || !idStr::Icmp( name, "SET_RUNNING" ) ||
				!idStr::Icmp( name, "SET_WALKING" ) ) {
		// Q3_GetFloat exposes the SCF bit, including 32 for running.
		const int mask = !idStr::Icmp( name, "SET_CROUCHED" ) ? 1 : !idStr::Icmp( name, "SET_WALKING" ) ? 2 : 32;
		value		   = float( static_cast<jkxNPC &>( owner ).ScriptGaitFlags( ) & mask );
	} else if ( !idStr::Icmp( name, "SET_DPITCH" ) || !idStr::Icmp( name, "SET_DYAW" ) ) {
		// Both SP Q3_GetFloat switches read desiredPitch even for DYAW.
		value = -args.GetFloat( "view_pitch" );
	} else if ( !idStr::Icmp( name, "SET_FACE_MOVE_DIR" ) ) {
		value = args.GetBool( "face_move_direction" ) ? 4096.0f : 0.0f;
	} else {
		static const char *const fields[][ 3 ] = { { "SET_VISRANGE", "vis_range", "visRange" },
												   { "SET_EARSHOT", "earshot", "earRange" },
												   { "SET_WALKSPEED", "script_walk_speed", "walk_speed" },
												   { "SET_RUNSPEED", "script_run_speed", "run_speed" },
												   { "SET_YAWSPEED", "yawSpeed", "turn_rate" },
												   { "SET_SHOOTDIST", "shootDistance", NULL },
												   { "SET_AIM", "aim", NULL },
												   { "SET_AGGRESSION", "aggression", NULL },
												   { "SET_VIGILANCE", "vigilance", NULL },
												   { "SET_HFOV", "hfov", "fov" },
												   { "SET_VFOV", "vfov", NULL } };
		for ( const char *const( &field )[ 3 ] : fields ) {
			if ( !idStr::Icmp( name, field[ 0 ] ) ) {
				value = args.GetFloat( field[ 1 ], field[ 2 ] ? args.GetString( field[ 2 ], "0" ) : "0" );
				return true;
			}
		}
		return false;
	}
	return true;
}
