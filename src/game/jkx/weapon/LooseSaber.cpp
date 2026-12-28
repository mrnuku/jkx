// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "SaberBlade.h"
#include "SaberPickup.h"
#include "ForcePresentation.h"
#include "LooseSaber.h"

CLASS_DECLARATION( idAnimatedEntity, jkxLooseSaber )
END_CLASS

static void CopyHiltState( idDict &to, const idDict &from ) {
	const idKeyValue *key = NULL;
	while ( ( key = from.MatchPrefix( "throw_", key ) ) != NULL ) {
		to.Set( key->GetKey( ), key->GetValue( ) );
	}
}

void jkxLooseSaber::Release( idActor &owner, const idDict &flight, const char *model ) {
	idDict args;
	CopyHiltState( args, flight );
	if ( owner.GetGameTitle( ) == jkx::GAME_JK3 ) {
		args.Set( "throw_profile",
				  owner.spawnArgs.GetString( owner.IsType( idPlayer::Type ) ? "sab_primary" : "saber" ) );
	}
	args.Set( "model", model );
	args.Set( "title", jkx::GameTitleName( owner.GetGameTitle( ) ) );
	args.SetVector( "origin", flight.GetVector( "throw_position" ) );
	jkxLooseSaber *hilt = static_cast<jkxLooseSaber *>( gameLocal.SpawnEntityType( GetClassType( ), &args ) );
	if ( !hilt ) {
		gameLocal.Error( "Could not spawn the dropped saber" );
		return;
	}
	hilt->wielder = &owner;
	if ( owner.health <= 0 ) {
		hilt->spawnArgs.SetInt( "ownerDeathTime", gameLocal.time );
	}
	owner.spawnArgs.SetInt( "looseSaberId", gameLocal.GetSpawnId( hilt ) );
	owner.spawnArgs.SetBool( "saber_inflight", true );
	hilt->PositionModel( args.GetVector( "origin" ) );
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "LOOSE_SABER_RELEASE t=%d owner=%s hp=%d position=%s\n", gameLocal.time, owner.GetName( ),
						  owner.health, args.GetString( "origin" ) );
	}
}

bool jkxLooseSaber::Relocate( idPlayer &owner, const idVec3 &position ) {
	idEntityPtr<idEntity> handle;
	handle.SetSpawnId( owner.spawnArgs.GetInt( "looseSaberId" ) );
	idEntity *entity = handle.GetEntity( );
	if ( !entity || !entity->IsType( GetClassType( ) ) ) {
		return false;
	}
	jkxLooseSaber *hilt = static_cast<jkxLooseSaber *>( entity );
	if ( hilt->wielder.GetEntity( ) != &owner ) {
		return false;
	}
	hilt->spawnArgs.Delete( "throw_pulling" );
	hilt->spawnArgs.Delete( "throw_settled" );
	hilt->spawnArgs.SetVector( "throw_position", position );
	// Relocating a flying hilt keeps the trajectory delta.
	hilt->PositionModel( position );
	return true;
}

bool jkxLooseSaber::Take( idPlayer &owner, idDict &flight ) {
	if ( !owner.spawnArgs.FindKey( "looseSaberId" ) ) {
		return false;
	}
	idEntityPtr<idEntity> handle;
	handle.SetSpawnId( owner.spawnArgs.GetInt( "looseSaberId" ) );
	idEntity *entity = handle.GetEntity( );
	if ( entity == NULL || !entity->IsType( GetClassType( ) ) ) {
		return false;
	}
	jkxLooseSaber *hilt = static_cast<jkxLooseSaber *>( entity );
	if ( hilt->wielder.GetEntity( ) != &owner ) {
		return false;
	}
	CopyHiltState( flight, hilt->spawnArgs );
	hilt->Finish( false );
	owner.spawnArgs.SetBool( "saber_inflight", true );
	return true;
}

void jkxLooseSaber::Spawn( ) {
	GetPhysics( )->SetContents( 0 );
	BecomeActive( TH_THINK );
}

static void TraceHiltCheckpoint( const char *event, const idDict &flight, const idActor *owner ) {
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) && owner ) {
		gameLocal.Printf( "LOOSE_SABER_%s owner=%s position=%s velocity=%s death=%d settled=%d\n", event,
						  owner->GetName( ), flight.GetString( "throw_position" ), flight.GetString( "throw_velocity" ),
						  flight.GetInt( "ownerDeathTime", "-1" ), flight.GetInt( "throw_settled", "-1" ) );
	}
}

void jkxLooseSaber::Save( idSaveGame *savefile ) const {
	wielder.Save( savefile );
	TraceHiltCheckpoint( "SAVE", spawnArgs, wielder.GetEntity( ) );
}

void jkxLooseSaber::Restore( idRestoreGame *savefile ) {
	wielder.Restore( savefile );
	TraceHiltCheckpoint( "RESTORE", spawnArgs, wielder.GetEntity( ) );
}

void jkxLooseSaber::Finish( bool select ) {
	idActor *owner = wielder.GetEntity( );
	if ( owner ) {
		owner->spawnArgs.Delete( "looseSaberId" );
		owner->spawnArgs.SetBool( "saber_inflight", false );
		if ( select && owner->IsType( idPlayer::Type ) ) {
			owner->spawnArgs.SetBool( "saber_active", true );
			static_cast<idPlayer *>( owner )->SelectWeapon( "weapon_saber" );
		}
	}
	wielder = NULL;
	BecomeInactive( TH_THINK );
	Hide( );
	PostEventMS( &EV_Remove, 0 );
}

void jkxLooseSaber::PositionModel( const idVec3 &position ) {
	renderEntity_t model;
	idVec3		   base;
	idMat3		   axis;
	const idDict  *definition = jkx::SaberHiltDefinition( *this );
	const idAngles angles	  = jkx::LooseHiltAngles( spawnArgs );
	if ( definition && jkx::SaberFlightModel( *this, *definition, position, angles, model, base, axis ) ) {
		SetAxis( model.axis );
		SetOrigin( model.origin );
		idActor *owner = wielder.GetEntity( );
		if ( owner != NULL ) {
			owner->spawnArgs.SetAngles( "saberLastFlightAngles", angles );
		}
	}
}

void jkxLooseSaber::Think( ) {
	idActor *owner = wielder.GetEntity( );
	if ( !owner ) {
		Finish( false );
		return;
	}
	idVec3	   position = spawnArgs.GetVector( "throw_position" );
	if ( owner->health <= 0 &&
		 jkx::DropSaberItemJK3( *owner, 1, position, spawnArgs.GetVector( "throw_velocity" ), NULL ) ) {
		Finish( false );
		return;
	}
	int		   settled = spawnArgs.GetInt( "throw_settled", "-1" );
	idVec3	   hand;
	const bool liveHand = owner->health > 0 && jkx::SaberThrowHand( *owner, hand );
	const bool pulling	= spawnArgs.GetBool( "throw_pulling" );
	if ( liveHand && ( hand - position ).LengthSqr( ) <= Square( 16.0f ) ) {
		trace_t clearance;
		bool	startSolid;
		jkx::TraceSaberCatch( *owner, hand, clearance, startSolid );
		if ( !startSolid && clearance.fraction == 1.0f ) {
			jkx::PlayHiltSound( *owner, position, jkx::SaberCatchSample( *owner ) );
			Finish( true );
		}
		return;
	}
	if ( pulling && liveHand ) {
		idVec3		 direction = hand - position;
		const float	 distance  = direction.Normalize( );
		const idVec3 velocity  = direction * 500.0f;
		trace_t		 solid;
		gameLocal.TraceBounds( owner, solid, position,
							   position + direction * Min( distance, 500.0f * MS2SEC( gameLocal.msec ) ),
							   idBounds( vec3_origin ).Expand( 3.0f ), MASK_SOLID, owner );
		if ( solid.fraction < 1.0f ) {
			jkx::HandleHiltImpact( *owner, solid, direction, false );
		}
		position = solid.endpos;
		spawnArgs.SetVector( "throw_velocity", velocity );
		spawnArgs.SetVector( "throw_position", position );
		PositionModel( position );
	} else if ( settled < 0 ) {
		idVec3 velocity = spawnArgs.GetVector( "throw_velocity" );
		if ( jkx::StepDroppedHilt( *owner, spawnArgs, position, velocity, false ) ) {
			settled = gameLocal.time;
			spawnArgs.SetInt( "throw_settled", settled );
		}
		spawnArgs.SetVector( "throw_position", position );
		spawnArgs.SetVector( "throw_velocity", velocity );
		PositionModel( position );
	}
	if ( owner->health <= 0 ) {
		if ( !spawnArgs.FindKey( "ownerDeathTime" ) ) {
			spawnArgs.SetInt( "ownerDeathTime", gameLocal.time );
		}
		if ( settled >= 0 && gameLocal.time - spawnArgs.GetInt( "ownerDeathTime" ) > 5000 ) {
			if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
				gameLocal.Printf( "LOOSE_SABER_EXPIRE t=%d death=%d settled=%d\n", gameLocal.time,
								  spawnArgs.GetInt( "ownerDeathTime" ), settled );
			}
			Finish( false );
			return;
		}
	} else {
		const bool touching = owner->GetPhysics( )->GetAbsBounds( ).ContainsPoint( position );

		if ( settled >= 0 && gameLocal.time - settled > 15000 ) {
			jkx::PlayHiltSound( *owner, position, jkx::SaberCatchSample( *owner ) );
			Finish( false );
			return;
		}
		if ( pulling ) {
			// WP_SaberThrow drops a controlled hilt again while a different weapon is equipped.
			spawnArgs.Delete( "throw_pulling" );
			jkx::SetLooseHiltSpin( spawnArgs, jkx::LooseHiltAngles( spawnArgs ),
								   spawnArgs.GetAngles( "throw_spin" ).yaw );
			jkx::PlayHiltSound( *owner, position, "saber_off" );
		} else if ( touching && liveHand ) {
			spawnArgs.SetBool( "throw_pulling", true );
			spawnArgs.Delete( "throw_settled" );
			jkx::PlayForceCue( *owner, "snd_pull" );
		}
	}
	idAnimatedEntity::Think( );
}
