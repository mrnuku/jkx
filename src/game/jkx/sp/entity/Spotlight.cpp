// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../weapon/SaberBlade.h"
#include "Spotlight.h"
#include "../../entity/SpotlightPolicy.h"
#include "../../entity/TargetPolicy.h"

static const idEventDef EV_SpotlightLink( "<jkxSpotlightLink>" );
static const idEventDef EV_SpotlightTrack( "<jkxSpotlightTrack>" );

CLASS_DECLARATION( idEntity, jkxSpotlight )
EVENT( EV_SpotlightLink, jkxSpotlight::Event_Link )
EVENT( EV_SpotlightTrack, jkxSpotlight::Event_Track )
EVENT( EV_Activate, jkxSpotlight::Event_Activate )
END_CLASS

jkxSpotlight::~jkxSpotlight( ) {
	ClearSignal( );
}

void jkxSpotlight::Spawn( ) {
	if ( jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ||
		 TargetExcludedOnSkill( spawnArgs ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( !*spawnArgs.GetString( "source_target" ) ) {
		gameLocal.Warning( "misc_spotlight '%s' must have a target", GetName( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const char	 *binding = spawnArgs.GetString( "def_signal" );
	const idDict *signal  = binding[ 0 ] ? gameLocal.FindEntityDefDict( binding, false ) : NULL;
	if ( signal ) {
		spawnArgs.SetDefaults( signal );
		SetModel( spawnArgs.GetString( "model" ) );
	} else {
		gameLocal.Warning( "misc_spotlight '%s': missing model and cone binding '%s'", GetName( ), binding );
	}
	aim = spawnArgs.GetAngles( "source_angles" );
	SetAxis( aim.ToMat3( ) );
	// The larger editor box is not a damage hull. Both SP spawns set
	// CONTENTS_BODY on a point and never enable takedamage.
	GetPhysics( )->SetContents( CONTENTS_BODY );
	health		  = spawnArgs.GetInt( "health", "300" );
	fl.takedamage = false;
	enabled		  = !( spawnArgs.GetInt( "spawnflags" ) & 1 );
	PostEventMS( &EV_SpotlightLink, jkx::TARGET_FRAME_TIME );
}

void jkxSpotlight::Save( idSaveGame *savefile ) const {
	enemy.Save( savefile );
	savefile->WriteBool( linked );
	savefile->WriteBool( enabled );
	savefile->WriteBool( visibleBeam );
	savefile->WriteFloat( radius );
	savefile->WriteAngles( previous );
	savefile->WriteAngles( aim );
	savefile->WriteInt( aimTime );
}

void jkxSpotlight::Restore( idRestoreGame *savefile ) {
	enemy.Restore( savefile );
	savefile->ReadBool( linked );
	savefile->ReadBool( enabled );
	savefile->ReadBool( visibleBeam );
	savefile->ReadFloat( radius );
	savefile->ReadAngles( previous );
	savefile->ReadAngles( aim );
	savefile->ReadInt( aimTime );
	// Restore visuals on the next frame. The event queue resumes detection
	// independently, without using target2 again during restoration.
	if ( visibleBeam ) {
		BecomeActive( TH_THINK );
	}
}

void jkxSpotlight::Event_Link( ) {
	const char *name = spawnArgs.GetString( "source_target" );
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *other = gameLocal.entities[ i ];
		if ( other && other->GetInstance( ) == GetInstance( ) &&
			 !idStr::Icmp( name, other->spawnArgs.GetString( "source_targetname" ) ) ) {
			enemy = other;
			break;
		}
	}
	if ( !enemy.GetEntity( ) && !spawnArgs.FindKey( "spot_aim" ) ) {
		gameLocal.Warning( "spotlight_link '%s': bad target '%s'", GetName( ), name );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	linked = true;
	if ( enabled ) {
		PostEventMS( &EV_SpotlightTrack, jkx::TARGET_FRAME_TIME );
	}
}

void jkxSpotlight::Event_Activate( idEntity *activator ) {
	if ( IsUseInactive( ) || gameLocal.isMultiplayer ) {
		return;
	}
	// The pending link itself counts as a non-null think in spotlight_use.
	enabled = linked && !enabled;
	if ( enabled ) {
		PostEventMS( &EV_SpotlightTrack, jkx::TARGET_FRAME_TIME );
	} else {
		CancelEvents( &EV_SpotlightTrack );
		visibleBeam = false;
		ClearSignal( );
		BecomeInactive( TH_THINK );
	}
}

void jkxSpotlight::Event_Track( ) {
	idEntity *target = enemy.GetEntity( );
	idVec3	  point;
	if ( target && target->GetInstance( ) == GetInstance( ) ) {
		point = target->IsType( idActor::Type ) ? jkx::OutcastActorOrigin( static_cast<const idActor &>( *target ) )
												: target->GetPhysics( )->GetOrigin( );
	} else if ( !spawnArgs.GetVector( "spot_aim", "0 0 0", point ) ) {
		ClearSignal( );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const idVec3 origin	   = GetPhysics( )->GetOrigin( );
	idVec3		 direction = point - origin;
	direction.Normalize( );
	previous = aim;
	aim		 = direction.ToAngles( );
	aimTime	 = gameLocal.time;
	trace_t trace;
	gameLocal.TracePoint( this, trace, origin, origin + direction * jkx::SPOTLIGHT_RANGE, CONTENTS_SOLID, this );
	radius		= trace.fraction * jkx::SPOTLIGHT_RANGE;
	visibleBeam = true;
	BecomeActive( TH_THINK );
	PostEventMS( &EV_SpotlightTrack, jkx::SPOTLIGHT_INTERVAL );

	// G_UseTargets2 receives the player on every qualifying trace. The
	// receiver may disable or remove this spotlight during the call.
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player && player->GetInstance( ) == GetInstance( ) &&
		 jkx::SpotlightDetects( trace.fraction, ( trace.endpos - jkx::OutcastActorOrigin( *player ) ).LengthSqr( ) ) ) {
		ActivateNamedTargets( spawnArgs.GetString( "source_target2" ), GetName( ), player );
	}
}

void jkxSpotlight::Think( ) {
	RunPhysics( );
	if ( visibleBeam ) {
		// TR_INTERPOLATE affects the cone and model, never the server trace.
		idAngles delta = aim - previous;
		delta.Normalize180( );
		const idMat3 axis = ( previous + delta * jkx::SpotlightBlend( gameLocal.time - aimTime ) ).ToMat3( );
		if ( GetPhysics( )->GetAxis( ) != axis ) {
			SetAxis( axis );
		}
		if ( IsHidden( ) ) {
			ClearSignal( );
		} else {
			DrawSignal( axis );
		}
	}
	Present( );
}

void jkxSpotlight::ClearSignal( ) {
	if ( light != -1 ) {
		gameRenderWorld->FreeLightDef( light );
		light = -1;
	}
}

void jkxSpotlight::DrawSignal( const idMat3 &axis ) {
	const idVec3  origin = GetPhysics( )->GetOrigin( );
	renderLight_t impact = { };
	impact.origin		 = origin + axis[ 0 ] * jkx::SpotlightLightDistance( radius );
	impact.axis			 = mat3_identity;
	impact.pointLight	 = true;
	impact.noShadows	 = true;
	impact.detailLevel	 = DEFAULT_LIGHT_DETAIL_LEVEL;
	impact.shader		 = declManager->FindMaterial( "lights/defaultPointLight" );
	impact.lightRadius.Set( 225, 225, 225 );
	impact.shaderParms[ SHADERPARM_RED ]	   = 1.0f;
	impact.shaderParms[ SHADERPARM_GREEN ]	   = 1.0f;
	impact.shaderParms[ SHADERPARM_BLUE ]	   = 1.0f;
	impact.shaderParms[ SHADERPARM_TIMESCALE ] = 1.0f;
	if ( light == -1 ) {
		light = gameRenderWorld->AddLightDef( &impact );
	} else {
		gameRenderWorld->UpdateLightDef( light, &impact );
	}

	if ( !spawnArgs.FindKey( "flash_offset" ) || !spawnArgs.FindKey( "flash_forward" ) ) {
		return;
	}
	const idVec3 flash	 = origin + spawnArgs.GetVector( "flash_offset" ) * axis;
	const idVec3 forward = spawnArgs.GetVector( "flash_forward" ) * axis;
	// CG_General submits the transient cylinder and all five flares at
	// tag_flash. The gameplay trace above moves only the impact light.
	if ( gameLocal.isNewFrame ) {
		gameLocal.PlayEffect( spawnArgs, "fx_cone", flash, forward.ToMat3( ) );
	}
}
