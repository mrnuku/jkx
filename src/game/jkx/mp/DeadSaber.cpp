// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../weapon/WeaponSaber.h"
#include "../jk3/weapon/SaberEquipment.h"
#include "DeadSaber.h"
#include "ArenaSpecial.h"
#include "Player.h"
#include "../jk3mp/MissileShield.inl"

CLASS_DECLARATION( idAnimatedEntity, jkxDeadSaber )
EVENT( EV_Touch, jkxDeadSaber::Event_Touch )
END_CLASS

bool jkx::deadSaberMotion_t::Redirect( idEntity &other, const idVec3 &normal ) {
	// MakeDeadSaber assigns WP_SABER but leaves methodOfDeath unset.
	// It cannot bypass the heavy-only mover check as a MOD_SABER hit.
	if ( !outcast && ( MissileBarrierJK3MP( other ) || MarkShieldJK3MP( other ) ) ) {
		delta = DeflectMissileJK3MP( other, normal ) * delta.Length( );
		return true;
	}
	return other.IsType( jkxMultiplayerPlayer::Type ) &&
		   static_cast<jkxMultiplayerPlayer &>( other ).BlockDeadSaber( origin, delta );
}

void jkxDeadSaber::Event_Touch( idEntity *other, trace_t * ) {
	if ( gameLocal.isServer && other && other->IsType( idActor::Type ) ) {
		motion.Touch( );
	}
}

void jkxDeadSaber::Spawn( ) {
	GetPhysics( )->SetContents( 0 );
	Hide( );
}

jkxDeadSaber *jkxDeadSaber::MakeDeadSaber( idActor &actor, const idVec3 &position, const idVec3 &velocity,
										   const idAngles &angles, bool recoverable ) {
	if ( !gameLocal.isServer || !gameLocal.isMultiplayer || jkx::JediMasterMP( ) ) {
		return NULL;
	}
	const bool	academy = actor.GetGameTitle( ) == jkx::GAME_JK3;
	idPlayer   *player	= actor.IsType( idPlayer::Type ) ? static_cast<idPlayer *>( &actor ) : NULL;
	const char *name	= "saber_hilt_model";
	if ( academy ) {
		const idDict *primary = jkx::SaberDefinition( actor.spawnArgs.GetString( player ? "sab_primary" : "saber" ) );
		if ( !primary ) {
			return NULL;
		}
		name = primary->GetString( "hilt" );
	}
	const idDeclModelDef *definition =
		static_cast<const idDeclModelDef *>( declManager->FindType( DECL_MODELDEF, name, false ) );
	if ( !definition || !definition->ModelHandle( ) || definition->ModelHandle( )->IsDefaultModel( ) ) {
		return NULL;
	}
	idDict args;
	args.SetVector( "origin", position );
	args.Set( "snd_bounce", academy ? "jk3/saber_bounce" : "jk2/saber_bounce" );
	idEntity *entity = gameLocal.SpawnEntityDef( "deadsaber", &args );
	if ( !entity || !entity->IsType( Type ) ) {
		return NULL;
	}
	jkxDeadSaber *part = static_cast<jkxDeadSaber *>( entity );
	part->SetInstance( actor.GetInstance( ) );
	part->model = definition->Index( );
	part->SetModel( name );
	idAnimatedEntity *hilt = player ? player->GetWeaponWorldModel( ) : NULL;
	if ( academy && hilt && hilt->GetAnimator( )->ModelDef( ) == definition && hilt->GetSkin( ) ) {
		part->skin = hilt->GetSkin( )->Index( );
		part->SetSkin( hilt->GetSkin( ) );
	}
	// The trigger stays axis aligned even while the rendered hilt tumbles.
	const float	   height = jkx::DeadSaberHalfHeightMP( academy );
	const idBounds bounds( idVec3( -3, -3, -height ), idVec3( 3, 3, height ) );
	idPhysics	  *physics = part->GetPhysics( );
	physics->SetClipModel( new idClipModel( idTraceModel( bounds ) ), 1.0f );
	physics->SetClipMask( recoverable ? MASK_SOLID : MASK_PLAYERSOLID );
	part->motion.recoverable = recoverable;
	if ( recoverable ) {
		part->recoverer = &actor;
	}
	part->motion.Launch( academy, position, velocity, angles );
	physics->SetOrigin( part->motion.origin );
	part->Show( );
	physics->SetContents( CONTENTS_TRIGGER );
	part->BecomeActive( TH_THINK );
	part->UpdateVisuals( );
	return part;
}

void jkxDeadSaber::Think( ) {
	if ( gameLocal.isServer ) {
		// Recoverable parts normally outlive the missile timeout. A
		// script can remove the holder without going through Killed.
		if ( ( motion.recoverable && !recoverer.GetEntity( ) ) || motion.Run( *this ) ) {
			BecomeInactive( TH_THINK );
			GetPhysics( )->SetContents( 0 );
			Hide( );
			PostEventMS( &EV_Remove, 0 );
			return;
		}
		GetPhysics( )->SetOrigin( motion.origin );
		UpdateVisuals( );
	}
	idAnimatedEntity::Think( );
}

void jkxDeadSaber::ThinkMatchPaused( int deltaMsec ) {
	idAnimatedEntity::ThinkMatchPaused( deltaMsec );
	if ( gameLocal.isServer && deltaMsec > 0 ) {
		motion.ShiftTime( deltaMsec );
	}
}

bool jkxDeadSaber::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	origin.Zero( );
	axis = motion.angles.ToMat3( );
	return true;
}

void jkxDeadSaber::ClientPredictionThink( ) {
	idAnimatedEntity::Think( );
}

void jkxDeadSaber::WriteToSnapshot( idBitMsgDelta &msg ) const {
	msg.WriteLong( model );
	msg.WriteLong( skin );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( motion.origin[ i ] );
		msg.WriteFloat( motion.angles[ i ] );
	}
}

void jkxDeadSaber::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	const int nextModel = msg.ReadLong( );
	const int nextSkin	= msg.ReadLong( );
	for ( int i = 0; i < 3; ++i ) {
		motion.origin[ i ] = msg.ReadFloat( );
		motion.angles[ i ] = msg.ReadFloat( );
	}
	if ( nextModel < 0 || nextModel >= declManager->GetNumDecls( DECL_MODELDEF ) || nextSkin < -1 ||
		 nextSkin >= declManager->GetNumDecls( DECL_SKIN ) ) {
		Hide( );
		return;
	}
	if ( model != nextModel || skin != nextSkin ) {
		model = nextModel;
		skin  = nextSkin;
		SetModel( declManager->DeclByIndex( DECL_MODELDEF, model )->GetName( ) );
		if ( skin >= 0 ) {
			SetSkin( static_cast<const idDeclSkin *>( declManager->DeclByIndex( DECL_SKIN, skin ) ) );
		}
	}
	GetPhysics( )->SetOrigin( motion.origin );
	Show( );
	GetPhysics( )->SetContents( 0 );
	UpdateVisuals( );
}
