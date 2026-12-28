// Copyright (C) 2026 JKX
#include "Disarm.h"

static bool ForcedKylePull( const idActor &caster, bool pull ) {
	return jkx::AcademyForce( caster ) &&
		   jkx::KylePullReadyJK3( pull, jkx::ForceClass( caster, "kyle" ), caster.spawnArgs.GetInt( "spawnflags" ),
								  gameLocal.time, caster.spawnArgs.GetInt( "kyleTakesSaber" ) );
}

bool jkxJedi::TakeSaberJK3( idActor &receiver, int rank ) {
	if ( !jkx::TakeSaberAllowedJK3( rank, ForcedKylePull( *this, true ),
									jkxWeaponFire::Equipped( receiver ) == jkx::weapon_t::WP_SABER ) ) {
		return false;
	}
	const int	 now	  = gameLocal.time;
	const char	*clip	  = "BOTH_LOSE_SABER";
	const idVec3 velocity = ( jkx::OutcastActorOrigin( *this ) - jkx::OutcastActorOrigin( receiver ) ) * 10.0f;
	if ( receiver.IsType( idPlayer::Type ) ) {
		idPlayer &player = static_cast<idPlayer &>( receiver );
		if ( !player.weapon || !player.weapon->IsType( jkxWeaponSaber::Type ) ) {
			return false;
		}
		jkxWeaponSaber &weapon = *static_cast<jkxWeaponSaber *>( player.weapon );
		if ( !weapon.LoseHeldSaber( velocity ) ) {
			return false;
		}
		const int duration = player.GetAnimator( )->AnimLength( player.GetAnimator( )->GetAnim( clip ) ) + 500;
		weapon.PlayThrowReaction( clip );
		player.spawnArgs.SetInt( "force_weapon_until", now + duration );
		static_cast<idPhysics_Player *>( player.GetPlayerPhysics( ) )->SetKnockBack( duration, true );
	} else if ( receiver.IsType( jkxJedi::Type ) ) {
		jkxJedi &defender = static_cast<jkxJedi &>( receiver );
		if ( !defender.LoseHeldSaber( velocity, "pull" ) ) {
			return false;
		}
		defender.StartPhase( RECOVER, clip );
		defender.phaseEnd = now + defender.GetAnimator( )->AnimLength( defender.GetAnimator( )->GetAnim( clip ) ) + 500;
		defender.StopMove( MOVE_STATUS_DONE );
	} else {
		return false;
	}
	receiver.GetPhysics( )->SetLinearVelocity( vec3_zero );
	// Kyle also pauses while the victim recovers. Only a successful loss
	// consumes the long cooldown.
	StopMove( MOVE_STATUS_DONE );
	GetPhysics( )->SetLinearVelocity( vec3_zero );
	phaseEnd = now + 2000;
	SetPainDebounceTime( phaseEnd );
	spawnArgs.SetInt( "kyleTakesSaber", now + 60000 + JediRandomInt( 120001 ) );
	PlayNumberedVoice( "snd_taunt", 1 + JediRandomInt( 3 ) );
	spawnArgs.SetInt( "voice_next", now + 4000 + JediRandomInt( 4001 ) );
	return true;
}
