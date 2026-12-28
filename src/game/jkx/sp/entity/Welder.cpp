// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "Welder.h"
#include "../../entity/WelderPolicy.h"

static const idEventDef EV_Weld( "<jkxWeld>" );

CLASS_DECLARATION( idMover, jkxWelder )
EVENT( EV_Activate, jkxWelder::Event_Activate )
EVENT( EV_Weld, jkxWelder::Event_Weld )
END_CLASS

void jkxWelder::Spawn( ) {
	if ( !jkx::WelderAvailable( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) ) ||
		 TargetExcludedOnSkill( spawnArgs ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	// SetMiscModelDefaults marks the welder usable, but the spawn function
	// immediately clears its contents and damage eligibility.
	fl.usable	  = true;
	fl.takedamage = false;
	GetPhysics( )->SetContents( 0 );
	GetPhysics( )->SetClipMask( 0 );
	if ( spawnArgs.FindKey( "source_angles" ) ) {
		SetAxis( spawnArgs.GetAngles( "source_angles" ).ToMat3( ) );
	}
	const char	 *worldBinding = gameLocal.world ? gameLocal.world->spawnArgs.GetString( "def_welder" ) : "";
	const char	 *bindingName  = spawnArgs.GetString( "def_welder", worldBinding );
	const idDict *binding	   = *bindingName ? gameLocal.FindEntityDefDict( bindingName, false ) : NULL;
	if ( !binding || !*binding->GetString( "model" ) ) {
		gameLocal.Warning( "Missing welder model binding for '%s'", GetName( ) );
		return;
	}
	// Keep ICARUS motion on the native mover and the flash joint on its
	// orientated child. The origin of the map entity is the arm's pivot.
	idDict args;
	args.Set( "model", binding->GetString( "model" ) );
	idEntity *child = gameLocal.SpawnEntityDef( "welder_arm", &args );
	if ( !child || !child->IsType( idAnimatedEntity::Type ) ) {
		if ( child ) {
			child->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "Cannot spawn the welder arm for '%s'", GetName( ) );
		return;
	}
	arm = static_cast<idAnimatedEntity *>( child );
	child->InheritGameTitle( this );
	child->GetPhysics( )->SetContents( 0 );
	child->SetOrigin( GetPhysics( )->GetOrigin( ) );
	child->SetAxis( GetPhysics( )->GetAxis( ) );
	child->Bind( this, true );
	static const char *const keys[] = { "flash_bone", "flash_offset", "fx_weld", "snd_weld" };
	for ( const char *key : keys ) {
		const idKeyValue *entry = binding->FindKey( key );
		if ( entry ) {
			spawnArgs.Set( key, entry->GetValue( ) );
		}
	}
	Schedule( spawnArgs.GetInt( "spawnflags" ), true );
}

void jkxWelder::Save( idSaveGame *savefile ) const {
	arm.Save( savefile );
}

void jkxWelder::Restore( idRestoreGame *savefile ) {
	// The mover restores its transform and the event queue resumes the
	// next weld. Starting another timer here would repeat the last pulse.
	arm.Restore( savefile );
}

void jkxWelder::Schedule( int flags, bool spawning ) {
	CancelEvents( &EV_Weld );
	const int delay = jkx::WelderDelay( flags, spawning );
	if ( delay >= 0 ) {
		PostEventMS( &EV_Weld, delay );
	}
}

void jkxWelder::Event_Activate( idEntity *activator ) {
	if ( !arm.GetEntity( ) || IsUseInactive( ) ) {
		return;
	}
	const int flags = spawnArgs.GetInt( "spawnflags" ) ^ 1;
	spawnArgs.SetInt( "spawnflags", flags );
	Schedule( flags, false );
}

bool jkxWelder::FlashPoint( idVec3 &point ) const {
	idAnimatedEntity *body = arm.GetEntity( );
	if ( !body ) {
		return false;
	}
	// The welding head sits roughly 352 units from the pivot. Re-evaluate
	// *flash each pulse as the arm rotates, including its local tag offset.
	const char *bone = spawnArgs.GetString( "flash_bone" );
	idVec3		offset;
	const bool	hasOffset = spawnArgs.GetVector( "flash_offset", "0 0 0", offset );
	if ( !*bone ) {
		point = GetPhysics( )->GetOrigin( ) + offset * GetPhysics( )->GetAxis( );
		return hasOffset;
	}
	const jointHandle_t flash = body->GetAnimator( )->GetJointHandle( bone );
	idMat3				axis;
	if ( flash == INVALID_JOINT || !body->GetJointWorldTransform( flash, gameLocal.time, point, axis ) ) {
		return false;
	}
	point += offset * axis;
	return true;
}

void jkxWelder::Event_Weld( ) {
	// SVF_INACTIVE suppresses emission while the regular clock keeps ticking.
	PostEventMS( &EV_Weld, jkx::WELDER_INTERVAL );
	idVec3 point;
	if ( IsUseInactive( ) || !FlashPoint( point ) ) {
		return;
	}
	StartSound( "snd_weld", SND_CHANNEL_ANY, 0, false, NULL );
	idVec3 inward = GetPhysics( )->GetOrigin( ) - point;
	if ( inward.Normalize( ) > 0.0f && *spawnArgs.GetString( "fx_weld" ) ) {
		rvClientEffect *sparks = gameLocal.PlayEffect( spawnArgs, "fx_weld", point, inward.ToMat3( ) );
		if ( sparks ) {
			// The effect supplies absolute gravity in world units.
			sparks->SetGravity( idVec3( 0, 0, -1 ) );
		}
	}
	gameLocal.ExplosionDamage( *this, this, this, "damage_welder", point );
}
