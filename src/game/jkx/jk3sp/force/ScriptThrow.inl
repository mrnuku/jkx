// Copyright (C) 2026 JKX
#include "../../sp/force/Eligibility.h"

// Raven's fake push still makes a living target brace. Hazard troopers
// take their own response before the fake check. Absorb is never charged.
void jkxNPC::ResistFakePush( idActor &caster, idActor &receiver, int rank ) {
	if ( receiver.IsType( jkxStormtrooper::Type ) && jkx::ForceClass( receiver, "hazard_trooper" ) ) {
		static_cast<jkxStormtrooper &>( receiver ).ReceiveForceThrow( caster, false, rank );
	} else if ( receiver.IsType( jkxJedi::Type ) ) {
		static_cast<jkxJedi &>( receiver ).PlayThrowResistance( caster, false, false );
	} else if ( receiver.IsType( idPlayer::Type ) ) {
		jkxJedi::PlayPlayerThrowResistance( caster, static_cast<idPlayer &>( receiver ), false, rank );
	} else if ( receiver.IsType( jkxNPC::Type ) ) {
		jkxNPC &npc = static_cast<jkxNPC &>( receiver );
		npc.PlayAnimation( "BOTH_RESISTPUSH", !npc.GetPhysics( )->HasGroundContacts( ) || npc.move.fl.crouching );
		npc.GetPhysics( )->SetLinearVelocity( vec3_zero );
		npc.spawnArgs.SetInt( "forcePushTime", gameLocal.time + 600 );
		npc.spawnArgs.SetInt( "dodgeMoveUntil", gameLocal.time + 1000 );
	}
}

void jkxNPC::ScriptThrowJK3( bool pull, bool fake ) {
	const int rank = spawnArgs.GetInt( pull ? "force_pull_level" : "force_push_level" );
	const int now  = gameLocal.time;
	if ( health <= 0 || rank <= 0 || rank > 3 || spawnArgs.GetInt( "force_throw_ready" ) > now ||
		 spawnArgs.GetInt( "pushDebounce" ) > now || spawnArgs.GetInt( "leanofs" ) ||
		 !jkx::AllowThrowPoseSP( *this, pull, rank ) ||
		 jkx::ForceStartBlockedSP( *this, pull ? jkx::forceActionSP_t::Pull : jkx::forceActionSP_t::Push ) ||
		 spawnArgs.GetInt( "forcePower", "100" ) < jkx::THROW_BASE_COST_SP ) {
		return;
	}
	const char *clip	  = pull ? "BOTH_FORCEPULL" : "BOTH_FORCEPUSH";
	const bool	upperOnly = physicsObj.GetLinearVelocity( ).LengthSqr( ) > 0.0f || move.fl.crouching ||
							jk2::InKnockdown( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), now );
	if ( !PlayAnimation( clip, upperOnly ) ) {
		return;
	}
	jkx::InterruptForceSaberSP( *this );
	const int duration = animator.AnimLength( GetAnim( ANIMCHANNEL_TORSO, clip ) );
	spawnArgs.SetInt( "forcePushUntil", now + duration + 500 );
	// WP_ForcePowerAvailable still checks NPC reserves, but WP_ForcePowerDrain
	// exempts them. The next ordinary combat throw shares this debounce.
	const int ready = now + jkx::ThrowDebounceSP( true, duration );
	spawnArgs.SetInt( "force_throw_ready", ready );
	spawnArgs.SetInt( "pushDebounce", ready );
	jkx::PlayForceCue( *this, pull ? "snd_pull" : "snd_push" );

	const idVec3 eye	 = GetEyePosition( );
	const idVec3 forward = viewAxis[ 0 ];
	const float	 radius	 = jk2::ThrowRadius( rank );
	idEntity	*aimed	 = jkx::AimThrowSP( *this, eye, forward, radius );
	if ( jkx::LogEnabled( d_force, 2 ) || DebugActions( ) ) {
		gameLocal.Printf( "NPC_SCRIPT_THROW actor=%s pull=%d fake=%d rank=%d hit=%s\n", GetName( ), int( pull ),
						  int( fake ), rank, aimed ? aimed->GetName( ) : "none" );
	}

	idList<idEntityPtr<idEntity>> receivers;
	jkx::GatherThrowSP( *this, pull, rank, fake, aimed, forward, receivers );
	for ( int i = 0; i < receivers.Num( ); ++i ) {
		idEntity *receiver = receivers[ i ].GetEntity( );
		if ( !receiver ) {
			continue;
		}
		if ( !receiver->IsType( idActor::Type ) || receiver->health <= 0 ) {
			if ( !fake ) {
				jkx::ApplyThrowObjectSP( *this, *receiver, pull, rank, forward );
			}
			continue;
		}
		idActor *target = static_cast<idActor *>( receiver );
		if ( jkx::LogEnabled( d_force, 2 ) ) {
			gameLocal.Printf( "SCRIPT_THROW_HIT caster=%s receiver=%s pull=%d fake=%d\n", GetName( ),
							  target->GetName( ), int( pull ), int( fake ) );
		}
		if ( fake ) {
			ResistFakePush( *this, *target, rank );
		} else if ( target->IsType( jkxStormtrooper::Type ) &&
					static_cast<jkxStormtrooper *>( target )->ForceThrowReceiver( ) ) {
			static_cast<jkxStormtrooper *>( target )->ReceiveForceThrow( *this, pull, rank );
		} else if ( target->IsType( jkxJedi::Type ) ) {
			static_cast<jkxJedi *>( target )->ReceiveForceThrow( *this, pull, rank );
		} else {
			if ( jkx::ActiveRank( *target, jkx::campaignPower_t::Absorb ) ) {
				jkx::AbsorbConversion( *target, rank, jkx::ThrowAbsorbCostJK3( rank ) );
			}
			ApplyThrowVelocity( *this, *target, pull, rank );
		}
	}
}
