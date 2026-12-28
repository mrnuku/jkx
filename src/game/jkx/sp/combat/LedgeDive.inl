// Copyright (C) 2026 JKX
#include "../../combat/LedgeDive.h"
#include "../../combat/Ledge.h"

namespace jkx {
static int CheckForLedge( idActor &actor, const idVec3 &direction, float distance, bool death ) {
	const idPhysics &body  = *actor.GetPhysics( );
	const idVec3	 start = body.GetOrigin( );
	idBounds		 hull  = body.GetBounds( );
	int				 mask  = body.GetClipMask( );
	if ( death ) {
		// player_die removes monster clip from the probe. Only the player
		// gets maxs.z = -8 relative to a player-state origin 24 above feet.
		mask &= ~CONTENTS_MONSTERCLIP;
		if ( actor.IsType( idPlayer::Type ) ) {
			hull[ 1 ].z = 16.0f;
		}
	}
	trace_t trace;
	// Native moving traces do not perform Raven's startsolid test.
	gameLocal.TraceBounds( &actor, trace, start, start, hull, mask, &actor );
	if ( trace.fraction < 1.0f ) {
		return 0;
	}
	gameLocal.TraceBounds( &actor, trace, start, start + direction * distance, hull, mask, &actor );
	// A wall shortens the search but need not disqualify the ledge.
	const idVec3 end = trace.endpos;
	gameLocal.TraceBounds( &actor, trace, end, end, hull, mask, &actor );
	if ( trace.fraction < 1.0f ) {
		return 0;
	}
	gameLocal.TraceBounds( &actor, trace, end, end - idVec3( 0, 0, 256 ), hull, mask, &actor );
	return LedgeFallLevel( trace.fraction, end.z - trace.endpos.z );
}

static ledgeDive_t CheckLedgeDive( idActor &actor, const idVec3 &checkVel, bool death ) {
	// In both releases checkVel selects the yaw source. Even a pushDir
	// argument uses the actor's resulting velocity, not pushDir's yaw.
	const idVec3 &velocity = actor.GetPhysics( )->GetLinearVelocity( );
	const float	  yaw	   = checkVel != vec3_origin ? velocity.ToYaw( ) : actor.viewAxis[ 0 ].ToYaw( );
	idVec3		  forward  = idAngles( 0, yaw, 0 ).ToForward( );
	forward.Normalize( );
	ledgeDive_t dive;
	dive.level = CheckForLedge( actor, forward, death ? 128.0f : 72.0f, death );
	if ( !dive.level && death ) {
		// Only player_die tries the opposite side. No released caller
		// enables the optional sideways probes.
		forward	   = -forward;
		dive.level = CheckForLedge( actor, forward, 128.0f, true );
	}
	if ( dive.level ) {
		// A reachable drop replaces the old impulse, even when it points
		// away from the original knockback. G_Throw uses physicsBounce as mass.
		dive.velocity = forward * LedgeThrowSpeed( g_knockback.GetFloat( ), actor.spawnArgs.GetFloat( "physicsBounce" ),
												   g_gravity.GetFloat( ) > 0.0f );
		dive.velocity.z = 100.0f;
	}
	return dive;
}

static bool CanDive( idActor &actor ) {
	if ( gameLocal.isMultiplayer || actor.GetGameTitle( ) == TITLE_UNSET || actor.IsBound( ) || actor.IsInVehicle( ) ||
		 ( !actor.IsType( idPlayer::Type ) && !actor.IsType( jkxNPC::Type ) ) ) {
		return false;
	}
	const char *kind = actor.spawnArgs.GetString( "npc_class" );
	return actor.GetGameTitle( ) != GAME_JK3 ||
		   ( idStr::Icmp( kind, "atst" ) && idStr::Icmp( kind, "rancor" ) && idStr::Icmp( kind, "sand_creature" ) );
}

ledgeDive_t DeathLedgeDive( idActor &actor, bool firstDeath, const char *damageDefName ) {
	if ( !firstDeath || !CanDive( actor ) ) {
		return { };
	}
	const char *kind	= actor.spawnArgs.GetString( "npc_class" );
	const bool	academy = actor.GetGameTitle( ) == GAME_JK3;
	// Only the ordinary player_die branch can choose a cliff. Preserve
	// special deaths and leave the key visible on an officer's arm.
	if ( !idStr::Icmp( kind, "mark1" ) || !idStr::Icmp( kind, "interrogator" ) || !idStr::Icmp( kind, "galakmech" ) ||
		 !idStr::Icmp( kind, "atst" ) || ( actor.IsType( jkxNPC::Type ) && *actor.spawnArgs.GetString( "message" ) ) ||
		 actor.spawnArgs.GetBool( "saber_hand_finisher" ) || actor.spawnArgs.GetBool( "falling_to_death" ) ||
		 !idStr::Icmp( damageDefName, "damage_noair" ) || !idStr::Icmp( damageDefName, "damage_openq4_drown" ) ||
		 !idStr::Icmp( damageDefName, "damage_fall" ) || !idStr::Icmp( damageDefName, "damage_fall_unprotected" ) ||
		 !idStr::Icmp( damageDefName, "disruptor_alt_damage" ) || !idStr::Icmp( damageDefName, "damage_target_fall" ) ||
		 !idStr::Icmp( damageDefName, "damage_target_electrocute" ) ||
		 ( !idStr::Icmp( damageDefName, "damage_painTrigger" ) &&
		   actor.spawnArgs.GetInt( "shockedUntil" ) > gameLocal.time ) ||
		 ( academy && ( !idStr::Icmp( damageDefName, "concussion_alt_damage" ) ||
						!idStr::Icmp( damageDefName, "damage_force_drain" ) ||
						!idStr::Icmp( damageDefName, "noghri_gas_damage" ) ) ) ) {
		return { };
	}
	const idAnimBlend &legs = *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *pose = legs.AnimFullName( );
	if ( SpinFlipOrRollPose( pose ) || jk2::InKnockdown( legs, gameLocal.time ) ||
		 ( !academy &&
		   ( !idStr::Icmp( pose, "BOTH_RESTRAINED1" ) || !idStr::Icmp( pose, "BOTH_RESTRAINED1POINT" ) ) ) ) {
		return { };
	}
	return CheckLedgeDive( actor, actor.GetPhysics( )->GetLinearVelocity( ), true );
}

void ApplyLedgeDive( idActor &actor, const ledgeDive_t &dive ) {
	if ( !dive.level || actor.IsHidden( ) ) {
		return;
	}
	// Killed can replace the original physics object. Send the launch
	// to every ragdoll body rather than pulling on the root alone.
	idPhysics *body	  = actor.GetPhysics( );
	const int  bodies = body->IsType( idPhysics_AF::Type ) ? body->GetNumClipModels( ) : 1;
	for ( int i = 0; i < bodies; ++i ) {
		body->SetLinearVelocity( dive.velocity, i );
	}
	if ( body->IsType( idPhysics_Player::Type ) ) {
		static_cast<idPhysics_Player *>( body )->SetKnockBack( 170 );
	} else if ( actor.health > 0 && actor.spawnArgs.GetInt( "dodgeMoveUntil" ) <= gameLocal.time ) {
		actor.spawnArgs.SetInt( "dodgeMoveUntil", gameLocal.time + 170 );
	}
	if ( actor.health <= 0 && dive.level == 2 && g_gravity.GetFloat( ) > 0.0f && !actor.spawnArgs.GetBool( "fly" ) ) {
		if ( actor.IsType( jkxNPC::Type ) ) {
			static_cast<jkxNPC &>( actor ).PlayNumberedVoice( "snd_falling", 1, true );
		} else {
			actor.StartSound( "snd_falling", SND_CHANNEL_VOICE, SSF_IS_VO, false, NULL );
		}
	}
}

void KnockdownLedgeDive( idActor &actor, const idVec3 &pushDir ) {
	if ( actor.health > 0 && CanDive( actor ) ) {
		ApplyLedgeDive( actor, CheckLedgeDive( actor, pushDir, false ) );
	}
}
}
