// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "CampaignTrigger.h"
#include "TriggerPolicy.h"
#include "../force/Powers.h"
#include "../weapon/SaberBlade.h"

static const idEventDef EV_CheckVisibility( "<jkxCheckVisibility>" );

CLASS_DECLARATION( idTarget, jkxCampaignTrigger )
EVENT( EV_Activate, jkxCampaignTrigger::Event_Activate )
EVENT( EV_CheckVisibility, jkxCampaignTrigger::Event_CheckVisibility )
END_CLASS

void jkxCampaignTrigger::Spawn( ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET ||
		 idStr::Icmp( spawnArgs.GetString( "source_classname" ), "trigger_visible" ) ) {
		return;
	}
	if ( spawnArgs.GetInt( "source_spawnflags" ) & 128 ) {
		SetInactive( true );
	}
	// The native event queue owns the deadline across save and restore.
	PostEventMS( &EV_CheckVisibility, jkx::VISIBLE_CHECK_MSEC );
}

idEntity *jkxCampaignTrigger::FindTarget( const idEntity *from, const char *targetName ) const {
	if ( !targetName[ 0 ] ) {
		return NULL;
	}
	for ( int i = from ? from->entityNumber + 1 : 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( entity && entity->GetInstance( ) == GetInstance( ) &&
			 !idStr::Icmp( targetName, entity->spawnArgs.GetString( "source_targetname" ) ) ) {
			return entity;
		}
	}
	return NULL;
}

static idVec3 TriggerOrigin( const idEntity &entity ) {
	if ( entity.IsType( idActor::Type ) ) {
		return jkx::OutcastActorOrigin( static_cast<const idActor &>( entity ) );
	}
	return entity.GetPhysics( )->GetOrigin( );
}

bool jkxCampaignTrigger::CheckDistance( const idVec3 &origin ) const {
	const int flags	   = spawnArgs.GetInt( "source_spawnflags" );
	const int distance = spawnArgs.GetInt( "distance" );
	idEntity *found	   = NULL;
	if ( flags & 1 ) {
		found = gameLocal.GetLocalPlayer( );
		if ( found && jkx::WithinTriggerDistance( ( origin - TriggerOrigin( *found ) ).Length( ), distance ) ) {
			return true;
		}
	}
	const char *names = spawnArgs.GetString( "NPC_target" );
	if ( !( flags & 2 ) || !names[ 0 ] ) {
		return false;
	}
	// Despite the NPC_target label, Raven searches targetname, not NPC
	// class. Each token continues after the previous hit. A miss restarts it.
	idLexer lexer( names, idStr::Length( names ), "NPC_target", LEXFL_ONLYSTRINGS | LEXFL_NOFATALERRORS );
	idToken token;
	while ( lexer.ReadToken( &token ) ) {
		found = FindTarget( found, token );
		if ( found && jkx::WithinTriggerDistance( ( origin - TriggerOrigin( *found ) ).Length( ), distance ) ) {
			return true;
		}
	}
	return false;
}

void jkxCampaignTrigger::Event_Activate( idEntity *activator ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET || IsUseInactive( ) ||
		 idStr::Icmp( spawnArgs.GetString( "source_classname" ), "trigger_entdist" ) ) {
		return;
	}
	const char *callback = spawnArgs.GetString( "function" );
	if ( callback[ 0 ] ) {
		const function_t *function = FindTargetScript( callback, *this );
		if ( function ) {
			RunTargetScript( function, this, callback, *this );
		}
	}
	const idEntity *owner = FindTarget( NULL, spawnArgs.GetString( "ownername" ) );
	// Disable before dispatch. A linked target_activate can rearm this
	// receiver, even from the negative target's chain.
	SetInactive( true );
	const bool	useTarget = CheckDistance( TriggerOrigin( owner ? *owner : *this ) );
	const char *target	  = spawnArgs.GetString( useTarget ? "source_target" : "source_target2" );
	if ( target[ 0 ] ) {
		ActivateNamedTargets( target, GetName( ), activator );
	}
}

bool jkxCampaignTrigger::PlayerCanSee( idPlayer &player ) const {
	const int flags = spawnArgs.GetInt( "source_spawnflags" );
	if ( jkx::VisibleTriggerRequiresSight( GetGameTitle( ), flags ) &&
		 !jkx::ActiveRank( player, jkx::campaignPower_t::Sight ) ) {
		return false;
	}
	const idVec3 eye	   = player.GetEyePosition( );
	const idVec3 origin	   = GetPhysics( )->GetOrigin( );
	idVec3		 direction = origin - eye;
	const float	 distance  = direction.Normalize( );
	if ( !jkx::InTriggerView( distance, spawnArgs.GetFloat( "radius" ), direction * player.viewAngles.ToForward( ),
							  spawnArgs.GetFloat( "FOV", spawnArgs.GetString( "random", "0" ) ) ) ) {
		return false;
	}
	const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( origin );
	const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, eye );
	gameLocal.pvs.FreeCurrentPVS( pvs );
	// NOTRACE bypasses the opaque hull check only, never the PVS.
	if ( !visible || ( flags & 1 ) ) {
		return visible;
	}
	trace_t trace;
	gameLocal.TraceBounds( &player, trace, eye, origin, idBounds( vec3_origin ).Expand( 1.0f ), MASK_OPAQUE, &player );
	return trace.fraction == 1.0f;
}

void jkxCampaignTrigger::Event_CheckVisibility( ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( IsUseInactive( ) || !player || !PlayerCanSee( *player ) ) {
		PostEventMS( &EV_CheckVisibility, jkx::VISIBLE_CHECK_MSEC );
		return;
	}
	idEntityPtr<idEntity> self( this );
	const char			 *target = spawnArgs.GetString( "source_target" );
	if ( target[ 0 ] ) {
		ActivateNamedTargets( target, GetName( ), player );
	}
	if ( self.GetEntity( ) ) {
		PostEventMS( &EV_Remove, 0 );
	}
}
