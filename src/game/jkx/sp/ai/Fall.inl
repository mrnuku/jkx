// Copyright (C) 2026 JKX
#include "Fall.h"

// PM_GroundTraceMissed predicts the next 400 units of travel with a
// gravity-adjusted midpoint velocity. The real motion remains native.
bool jkxNPC::HeadsIntoFatalFall( ) {
	if ( health <= 0 || physicsObj.OnGround( ) || physicsObj.HasGroundContacts( ) || FlyingCreature( ) ||
		 g_gravity.GetFloat( ) <= 0.0f || GetBindMaster( ) || IsInVehicle( ) ||
		 spawnArgs.GetBool( "no_fall_to_death" ) || spawnArgs.GetBool( "script_undying" ) ||
		 spawnArgs.GetBool( "actor_invincible" ) || gameLocal.time < spawnArgs.GetInt( "force_grip_until" ) ) {
		return false;
	}
	const char *kind	= spawnArgs.GetString( "npc_class", GetEntityDefName( ) );
	const bool	academy = AcademyBehavior( );
	const bool	jumping = spawnArgs.GetBool( "duelJumping" );
	if ( !idStr::Icmp( kind, "desann" ) ||
		 !jkx::PredictFatalFall( gameLocal.time - spawnArgs.GetInt( "respawnTime" ), InJumpPadFlight( ), academy,
								 aifl.jump || ( jumping && spawnArgs.GetInt( "forceJumpChasing" ) > gameLocal.time ),
								 !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_jump" ),
								 gameLocal.time < spawnArgs.GetInt( "force_drain_grabbed" ) ) ) {
		return false;
	}
	const idVec3 &origin	= physicsObj.GetOrigin( );
	const float	  jumpStart = jumping ? spawnArgs.GetFloat( "jumpStartHeight" ) : 0.0f;
	if ( jumpStart != 0.0f && jumpStart <= origin.z ) {
		return false;
	}
	const idVec3 velocity  = physicsObj.GetLinearVelocity( );
	const float	 speed	   = velocity.Length( );
	float		 time	   = 400.0f / ( speed ? speed : 1.0f );
	idVec3		 predicted = velocity;
	predicted.z += 0.5f * time * physicsObj.GetGravity( ).z;
	const float adjusted = predicted.Length( );
	time				 = 400.0f / ( adjusted ? adjusted : 1.0f );
	const idVec3 point	 = origin + predicted * time;
	trace_t		 trace;
	gameLocal.Translation( this, trace, origin, point, physicsObj.GetClipModel( ), physicsObj.GetAxis( ),
						   physicsObj.GetClipMask( ), this );
	const bool jet = academy && IsType( jkxStormtrooper::Type ) &&
					 ( !idStr::Icmp( kind, "bobafett" ) || !idStr::Icmp( kind, "rockettrooper" ) );
	if ( jet && trace.fraction < 1.0f && ( trace.c.contents & CONTENTS_LAVA ) ) {
		static_cast<jkxStormtrooper *>( this )->RocketeersAvoidDangerousFalls( );
		return false;
	}
	const float drop = origin.z - trace.endpos.z;
	if ( trace.fraction == 1.0f ) {
		if ( !jkx::BottomlessFall( velocity.z, drop ) ) {
			return false;
		}
		if ( jet ) {
			static_cast<jkxStormtrooper *>( this )->RocketeersAvoidDangerousFalls( );
			return false;
		}
		return true;
	}
	// A saber user can fall into a pit but never anticipates a fatal
	// architectural impact. Academy also protects disarmed Reborn and jets.
	if ( drop < 128.0f || speed == 0.0f || jet || ( academy && !idStr::Icmp( kind, "reborn" ) ) ||
		 jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER ) {
		return false;
	}
	if ( trace.c.entityNum != ENTITYNUM_WORLD ) {
		const idEntity	  *hit	= gameLocal.GetTraceEntity( trace );
		const idClipModel *clip = hit ? hit->GetPhysics( )->GetClipModel( ) : NULL;
		if ( !clip || clip->IsTraceModel( ) || clip->IsRenderModel( ) ) {
			return false;
		}
	}
	time				= ( trace.endpos - origin ).Length( ) / speed;
	const float impactZ = velocity.z + 0.5f * time * physicsObj.GetGravity( ).z;
	return jkx::FatalImpactNPC( drop, trace.c.normal.z, speed, impactZ, liquidLevel, health );
}

void jkxNPC::FallToDeath( ) {
	if ( !spawnArgs.GetBool( "falling_to_death" ) ) {
		spawnArgs.SetBool( "falling_to_death", true );
		int pose = animator.GetAnim( "BOTH_FALLDEATH1" );
		if ( !pose ) {
			pose = animator.GetAnim( "BOTH_DEATH1" );
		}
		if ( pose ) {
			animator.PlayAnim( ANIMCHANNEL_LEGS, pose, gameLocal.time, 100 );
		}
		PlayNumberedVoice( "snd_falling", 1, true );
	}
	physicsObj.UseVelocityMove( true );
	physicsObj.ForceDeltaMove( false );
	RunPhysics( );
	TouchTriggers( idTrigger_Hurt::Type );
	if ( health > 0 && !aifl.dead && physicsObj.HasGroundContacts( ) ) {
		// NPCAI_DIE_ON_IMPACT bypasses armor and Force protection. Keep
		// native health, death callbacks and the player's kill attribution.
		spawnArgs.Delete( "falling_to_death" );
		ApplyDamage( gameLocal.world, gameLocal.GetLocalPlayer( ), vec3_origin, 1000, INVALID_JOINT );
	}
}
