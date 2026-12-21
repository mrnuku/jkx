#include "Drain.h"
#include "../force/Lightning.h"

void jkxMultiplayerPlayer::StopDrain( ) {
	if ( predicted.drainUntil ) {
		predicted.drainReady	 = gameLocal.time + jkx::DrainCooldownMP( ForceRank( "force_drain_level" ) );
		predicted.drainUntil	 = 0;
		predicted.drainPass		 = 0;
		predicted.drainHandUntil = 0;
	}
}

void jkxMultiplayerPlayer::ForceDrain( bool held, bool busy, int rank ) {
	const int				   now = gameLocal.time;
	const jkx::drainActionMP_t action =
		jkx::DrainActionMP( rank, held, busy, now, predicted.forcePower, predicted.drainUntil, predicted.drainHandUntil,
							predicted.drainReady );
	switch ( action ) {
		case jkx::drainActionMP_t::Idle:
			return;
		case jkx::drainActionMP_t::Stop:
			StopDrain( );
			return;
		case jkx::drainActionMP_t::Start:
			predicted.drainUntil	 = now + 500;
			predicted.drainHandUntil = now + 20000;
			if ( gameLocal.isServer ) {
				StartSound( "snd_drain", SND_CHANNEL_BODY, 0, true, NULL );
			}
			break;
		case jkx::drainActionMP_t::Sustain:
			if ( rank > 1 ) {
				predicted.drainUntil = now + 500;
			}
			break;
	}
	// The initial 500 ms is a duration override, not an activation cost.
	const bool hit	= ForceShootDrain( rank );
	const int  cost = jkx::DrainCostMP( GetGameTitle( ) == jkx::GAME_JK3, rank, hit );
	if ( cost ) {
		// activeForcePass latches only after a paid shot. Missing the next
		// narrow trace doesn't close the visual channel.
		predicted.drainPass = rank + 3;
		predicted.forcePower -= cost;
		predicted.forceRegenTime = now + 500;
	}
	if ( d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
		gameLocal.Printf( "JKX_DRAIN slot=%d time=%d rank=%d hit=%d cost=%d energy=%d until=%d\n", entityNumber, now,
						  rank, int( hit ), cost, predicted.forcePower, predicted.drainUntil );
	}
}

void jkxMultiplayerPlayer::ForceDrainDamage( jkxMultiplayerPlayer &target, int rank ) {
	BreakSpawnProtection( );
	const int  now	   = gameLocal.time;
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	// Raven's forceDrainTime writes are commented out. Only the original
	// strict comparison with its zero initial value remains.
	if ( !target.fl.takedamage || target.spectating || now <= 0 || target.predicted.forcePower <= 0 ||
		 ( OnSameTeam( *this, target ) &&
		   !jkx::DrainFriendlyMP( academy, false, gameLocal.serverInfo.GetBool( "si_teamDamage" ) ) ) ||
		 !ForcePowerUsableOn( target, jkx::forceLoadout_t::Drain ) ) {
		return;
	}
	// A learned Absorb rank alone cannot reduce Drain. WP_AbsorbConversion
	// returns -1 until the defender has actually activated that power.
	const int amount				= jkx::DrainAmountMP( rank, -1 );
	target.predicted.forcePower		= Max( 0, target.predicted.forcePower - amount );
	health							= jkx::DrainHealMP( health, inventory.maxHealth, amount );
	target.predicted.forceRegenTime = now + 800;
	if ( jkx::DrainSoundMP( academy, now, target.drainSoundTime ) ) {
		target.StartSound( "snd_drained", SND_CHANNEL_ANY, 0, true, NULL );
		if ( academy ) {
			target.drainSoundTime = now + 400;
		}
	}
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_DRAIN_HIT slot=%d target=%d time=%d hp=%d victimEnergy=%d\n", entityNumber,
						  target.entityNumber, now, health, target.predicted.forcePower );
	}
}

bool jkxMultiplayerPlayer::ForceShootDrain( int rank ) {
	const idVec3 origin	 = GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetGravityNormal( ) * 24;
	const idVec3 forward = viewAngles.ToForward( );
	trace_t		 trace;
	if ( rank < 3 ) {
		// Replay needs the same hit/miss decision for payment. Damage and
		// victim feedback always stay on the authoritative side.
		gameLocal.TracePoint( this, trace, origin, origin + forward * 2048, MASK_SHOT_BOUNDINGBOX, this );
		if ( trace.fraction <= 0.0f || trace.fraction >= 1.0f ) {
			return false;
		}
		idEntity *hit = gameLocal.GetTraceEntity( trace );
		if ( !hit || !hit->IsType( jkxMultiplayerPlayer::Type ) || hit == this ||
			 hit->GetInstance( ) != GetInstance( ) ) {
			return false;
		}
		if ( gameLocal.isServer ) {
			ForceDrainDamage( *static_cast<jkxMultiplayerPlayer *>( hit ), rank );
		}
		return true;
	}

	// Arc payment never depends on which targets were in a client snapshot.
	if ( !gameLocal.isServer ) {
		return false;
	}
	const bool friends =
		jkx::DrainFriendlyMP( GetGameTitle( ) == jkx::GAME_JK3, true, gameLocal.serverInfo.GetBool( "si_teamDamage" ) );
	idEntity *targets[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( this, idBounds( origin ).Expand( jkx::drainRadiusMP ), MASK_ALL,
														targets, MAX_GENTITIES );
	const pvsHandle_t pvs = gameLocal.pvs.SetupCurrentPVS( origin );
	bool			  hit = false;
	for ( int i = 0; i < count; ++i ) {
		idEntity *other = targets[ i ];
		if ( other == this || !other->IsType( jkxMultiplayerPlayer::Type ) || other->GetInstance( ) != GetInstance( ) ||
			 !other->fl.takedamage || other->health <= 0 ) {
			continue;
		}
		jkxMultiplayerPlayer &target = *static_cast<jkxMultiplayerPlayer *>( other );
		if ( !target.predicted.forcePower || ( !friends && OnSameTeam( *this, target ) ) ) {
			continue;
		}
		const idBounds &bounds = target.GetPhysics( )->GetAbsBounds( );
		const idVec3	center = bounds.GetCenter( );
		idVec3			dir	   = center - origin;
		dir.Normalize( );
		if ( !jkx::LightningTarget( bounds.ShortestDistance( origin ), dir * forward, jkx::drainRadiusMP ) ||
			 !gameLocal.pvs.InCurrentPVS( pvs, center ) ) {
			continue;
		}
		gameLocal.TracePoint( this, trace, origin, center, MASK_SHOT_BOUNDINGBOX, this );
		if ( trace.fraction < 1.0f && trace.c.entityNum != target.entityNumber ) {
			continue;
		}
		ForceDrainDamage( target, rank );
		hit = true;
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	return hit;
}
