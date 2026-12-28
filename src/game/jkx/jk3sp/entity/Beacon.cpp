// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../Target.h"
#include "Beacon.h"
#include "BeaconPolicy.h"

static const idEventDef EV_BeaconAnimate( "<beaconAnimate>", "d" );

CLASS_DECLARATION( idEntity, jkxBeacon )
EVENT( EV_Activate, jkxBeacon::Event_Activate )
EVENT( EV_BeaconAnimate, jkxBeacon::Event_Animate )
END_CLASS

void jkxBeacon::Spawn( ) {
	if ( jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::GAME_JK3 ||
		 TargetExcludedOnSkill( spawnArgs ) ) {
		spawnArgs.Delete( "source_targetname" );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const char	 *name	  = spawnArgs.GetString( "def_signal" );
	const idDict *binding = *name ? gameLocal.FindEntityDefDict( name, false ) : NULL;
	if ( !binding || !*binding->GetString( "model" ) || !*binding->GetString( "snd_signal" ) ) {
		gameLocal.Warning( "JKX_BEACON_UNBOUND %s: missing '%s' or its model and signal", GetName( ), name );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	spawnArgs.SetDefaults( binding );
	SetModel( spawnArgs.GetString( "model" ) );
	GetPhysics( )->SetAxis( mat3_identity );
	GetPhysics( )->SetClipBox( idBounds( idVec3( -16, -16, 0 ), idVec3( 16, 16, 24 ) ), 1.0f );
	fl.usable	  = true;
	fl.takedamage = false;
	if ( !jkx::BeaconSpawnCount( spawnArgs.GetString( "source_targetname" ) ) ) {
		Hide( );
		GetPhysics( )->SetContents( 0 );
		spawnArgs.SetInt( "count", 0 );
	} else {
		Deploy( );
	}
}

bool jkxBeacon::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	origin.Zero( );
	axis = idAngles( spawnArgs.GetVector( "source_angles" ) ).ToMat3( );
	return true;
}

void jkxBeacon::SetFrame( int frame ) {
	// CG_General displays the current frame without interpolation.
	renderEntity.shaderParms[ SHADERPARM_MD3_FRAME ]	 = frame;
	renderEntity.shaderParms[ SHADERPARM_MD3_LASTFRAME ] = frame;
	renderEntity.shaderParms[ SHADERPARM_MD3_BACKLERP ]	 = 0.0f;
	UpdateVisuals( );
}

void jkxBeacon::Deploy( ) {
	Show( );
	GetPhysics( )->SetContents( CONTENTS_SOLID );
	spawnArgs.SetInt( "count", 1 );
	SetFrame( 0 );
	if ( spawnArgs.GetBool( "beacon_signal" ) ) {
		StartSignal( );
	}
	CancelEvents( &EV_BeaconAnimate );
	const int deadline = jkx::BeaconNextTick( gameLocal.time );
	PostEventMS( &EV_BeaconAnimate, deadline - gameLocal.time, deadline );
}

void jkxBeacon::StartSignal( ) {
	StartSound( "snd_signal", SND_CHANNEL_AMBIENT, SSF_LOOPING, false, NULL );
}

void jkxBeacon::Event_Animate( int deadline ) {
	// Q4 saves both MD3 shader parameters and this event's absolute
	// deadline. Advance from that deadline to avoid frame-rate drift.
	const int frame = jkx::BeaconNextFrame( int( renderEntity.shaderParms[ SHADERPARM_MD3_FRAME ] ) );
	SetFrame( frame );
	if ( jkx::BeaconStartSignal( frame ) ) {
		spawnArgs.SetBool( "beacon_signal", true );
		if ( !IsHidden( ) ) {
			StartSignal( );
		}
	}
	const int next = jkx::BeaconNextTick( deadline );
	PostEventMS( &EV_BeaconAnimate, Max( 0, next - gameLocal.time ), next );
}

void jkxBeacon::Event_Activate( idEntity *activator ) {
	if ( IsUseInactive( ) ) {
		return;
	}
	// Both branches of beacon_use replace svFlags, dropping the initial
	// player-use bit. Scripted activation remains available.
	fl.usable = false;
	if ( !spawnArgs.GetInt( "count" ) ) {
		Deploy( );
		return;
	}
	Hide( );
	GetPhysics( )->SetContents( 0 );
	spawnArgs.SetInt( "count", 0 );
	// Assigning EF_NODRAW also clears EF_FORCE_VISIBLE. Turning off during
	// deployment leaves its think pending, but CG_EntityEffects silences it
	// while hidden.
	spawnArgs.SetBool( "forcevisible", false );
	spawnArgs.SetBool( "beacon_signal", false );
	StopSound( SND_CHANNEL_AMBIENT, false );
}
