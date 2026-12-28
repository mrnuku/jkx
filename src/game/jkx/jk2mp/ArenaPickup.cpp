// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../mp/Player.h"
#include "../mp/Pickup.h"
#include "ArenaPickup.h"
#include "../mp/Enlightenment.h"

CLASS_DECLARATION( idItem, jkxArenaPickup )
END_CLASS

void jkxArenaPickup::Spawn( ) {
	// FinishSpawningItem leaves suspended map items at their authored origin.
	if ( spawnArgs.GetInt( "spawnflags" ) & 1 ) {
		spawnArgs.SetBool( "nodrop", true );
	}
	const idStr item = spawnArgs.GetString( "arena_item" );
	const jkx::arenaItemDef_t *definition = jkx::FindItemMP( item, GetGameTitle( ) == jkx::GAME_JK3 );
	if ( definition && !idStr::Icmp( spawnArgs.GetString( "snd_acquire" ), "e11_player_pickup" ) ) {
		const bool	academy = GetGameTitle( ) == jkx::GAME_JK3;
		const char *cue		= jkx::ArenaPickupCue( *definition, academy );
		if ( cue ) {
			const idStr shader = va( "%smp/pickup/%s", academy ? "jk3" : "jk2", cue );
			if ( declManager->FindSound( shader, false ) ) {
				spawnArgs.Set( "snd_acquire", shader );
			}
		}
	}
	spin = item.Icmpn( "weapon_", 7 ) == 0 || ( definition && definition->type == jkx::arenaItemType_t::POWERUP );
	RestoreItemPose( );
	UpdateVisuals( );
}

void jkxArenaPickup::RestoreItemPose( ) {
	const char *model	= spawnArgs.GetString( "model" );
	const char *binding = spawnArgs.GetString( va( "pose_%s", spawnArgs.GetString( "arena_item" ) ), model );
	BindPickupPose( pose, binding );
}

bool jkxArenaPickup::GiveToPlayer( idPlayer *player, bool updateHud ) {
	return player && player->IsType( jkxMultiplayerPlayer::Type ) &&
		   static_cast<jkxMultiplayerPlayer *>( player )->PickupArenaItem( spawnArgs );
}

bool jkxArenaPickup::GreyItem( ) const {
	const char *item = spawnArgs.GetString( "arena_item" );
	const bool	dark = !idStr::Icmp( item, "item_force_enlighten_dark" );
	if ( !dark && idStr::Icmp( item, "item_force_enlighten_light" ) ) {
		return false;
	}
	const idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( viewer && viewer->spectating && viewer->spectator >= 0 && viewer->spectator < MAX_CLIENTS ) {
		viewer = gameLocal.GetClientByNum( viewer->spectator );
	}
	return viewer && jkx::GreyEnlightenmentMP( dark, viewer->spawnArgs.GetInt( "force_side" ) );
}

void jkxArenaPickup::ClearProjector( ) {
	if ( projector >= 0 ) {
		gameRenderWorld->FreeEntityDef( projector );
		projector = -1;
	}
}

jkxArenaPickup::~jkxArenaPickup( ) {
	ClearProjector( );
}

bool jkxArenaPickup::ClientStale( ) {
	ClearProjector( );
	return idItem::ClientStale( );
}

void jkxArenaPickup::InstanceLeave( ) {
	ClearProjector( );
	idItem::InstanceLeave( );
}

bool jkxArenaPickup::Pickup( idPlayer *player ) {
	const bool taken = idItem::Pickup( player );
	// Touch_Item keeps a weapon or powerup placeholder until respawn.
	// The listen server has no ClientPredictionThink to draw it for us.
	if ( taken && gameLocal.isListenServer && spin && !simpleItem && !spawnArgs.GetBool( "dropped" ) ) {
		BecomeActive( TH_THINK );
	}
	return taken;
}

void jkxArenaPickup::Present( ) {
	idItem::Present( );
	if ( !gameLocal.isMultiplayer || !gameLocal.isNewFrame || projectorFrame == gameLocal.framenum ) {
		return;
	}
	projectorFrame		   = gameLocal.framenum;
	const idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( !viewer || viewer->GetInstance( ) != GetInstance( ) || fl.networkStale || !spin ) {
		ClearProjector( );
		return;
	}
	const jkx::itemProjector_t mode =
		jkx::ItemProjectorMP( spin, spawnArgs.GetBool( "dropped" ), simpleItem, GreyItem( ) );
	if ( mode == jkx::itemProjector_t::NONE ) {
		ClearProjector( );
		return;
	}
	// The visible weapon bobs. Its projector stays on the trigger floor
	// and uses the item's original orientation, with a world-up light.
	const bool			  academy  = GetGameTitle( ) == jkx::GAME_JK3;
	const idVec3		 &position = GetPhysics( )->GetOrigin( );
	const renderEntity_t *previous = projector < 0 ? NULL : gameRenderWorld->GetRenderEntity( projector );
	const float			  tint	   = mode == jkx::itemProjector_t::GREY ? 150.0f / 255.0f : 1.0f;
	if ( !previous || previous->origin != position || previous->axis != GetPhysics( )->GetAxis( ) ||
		 previous->shaderParms[ SHADERPARM_RED ] != tint ) {
		renderEntity_t base = { };
		base.hModel			= renderModelManager->CheckModel( academy ? "models/jk3/map_objects/mp/holo.lwo"
																	  : "models/map_objects/mp/holo.lwo" );
		if ( !base.hModel ) {
			ClearProjector( );
			return;
		}
		base.entityNum						 = entityNumber;
		base.origin							 = position;
		base.axis							 = GetPhysics( )->GetAxis( );
		base.bounds							 = base.hModel->Bounds( &base );
		base.shaderParms[ SHADERPARM_RED ]	 = tint;
		base.shaderParms[ SHADERPARM_GREEN ] = base.shaderParms[ SHADERPARM_BLUE ] = base.shaderParms[ SHADERPARM_RED ];
		base.shaderParms[ SHADERPARM_ALPHA ]									   = 1.0f;
		if ( projector < 0 ) {
			projector = gameRenderWorld->AddEntityDef( &base );
		} else {
			gameRenderWorld->UpdateEntityDef( projector, &base );
		}
	}
	if ( mode == jkx::itemProjector_t::LIT ) {
		const char *path = academy ? "effects/jk3/mp/itemcone" : "effects/jk2/mp/itemcone";
		if ( const idDecl *graph = declManager->FindType( DECL_EFFECT, path, false ) ) {
			gameLocal.PlayEffect( graph, position, idVec3( 0, 0, 1 ).ToMat3( ) );
		}
	}
}

// Raven JK2MP CG_Item. The trigger remains on the floor while the visible
// weapon rotates about its center instead of its equipment attachment.
bool jkxArenaPickup::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	const char *identity = spawnArgs.GetString( "arena_item" );
	const bool	dark	 = !idStr::Icmp( identity, "item_force_enlighten_dark" );
	if ( dark || !idStr::Icmp( identity, "item_force_enlighten_light" ) ) {
		const bool	grey   = GreyItem( );
		const char *prefix = GetGameTitle( ) == jkx::GAME_JK3 ? "jk3" : "jk2";
		renderEntity.customShader =
			grey ? declManager->FindMaterial( va( "%s/classic/mp_%s_enlight_disable", prefix, dark ? "dark" : "light" ),
											  false )
			: simpleItem ? declManager->FindMaterial( spawnArgs.GetString( "mtr_simple_icon" ) )
						 : NULL;
		renderEntity.shaderParms[ SHADERPARM_RED ]	 = grey ? 150.f / 255.f : 1.f;
		renderEntity.shaderParms[ SHADERPARM_GREEN ] = renderEntity.shaderParms[ SHADERPARM_RED ];
		renderEntity.shaderParms[ SHADERPARM_BLUE ]	 = renderEntity.shaderParms[ SHADERPARM_RED ];
		renderEntity.shaderParms[ SHADERPARM_ALPHA ] = grey ? 200.f / 255.f : 1.f;
	}
	if ( simpleItem ) {
		return idItem::GetPhysicsToVisualTransform( origin, axis );
	}
	const idStr item   = spawnArgs.GetString( "arena_item" );
	const bool	weapon = item.Icmpn( "weapon_", 7 ) == 0;
	origin.Zero( );
	axis.Identity( );
	if ( weapon || spin ) {
		const int	number = spawnArgs.GetInt( "q3_source_entity" );
		const float scale  = 0.005f + number * 0.00001f;
		const float yaw	   = ( gameLocal.time & 2047 ) * 360.0f / 2048.0f;
		axis			   = idAngles( 0, yaw, 0 ).ToMat3( ) * GetPhysics( )->GetAxis( ).Transpose( );
		if ( weapon && renderEntity.hModel ) {
			origin = -renderEntity.hModel->Bounds( &renderEntity ).GetCenter( );
			origin.z += 8;
		}
		origin.z += 20 + idMath::Cos( ( gameLocal.time + 1000 ) * scale ) * 4;
	} else if ( item == "item_seeker" ) {
		origin.z = 5;
	} else if ( item == "item_shield" || item == "item_medpak_instant" ) {
		origin.z = 2;
	} else if ( item == "item_shield_lrg_instant" ) {
		origin.z = 7;
	}
	return true;
}

// Sample the rendered pose after item physics has settled. The server only
// knows the trigger location, so it cannot validate this presentation.
void jkxArenaPickup::ClientPredictionThink( ) {
	idItem::ClientPredictionThink( );
	if ( !gameLocal.isNewFrame || samples >= 2 || IsHidden( ) || !renderEntity.hModel || !gameLocal.GetLocalPlayer( ) ||
		 gameLocal.time < sampleTime ) {
		return;
	}
	if ( !sampleTime ) {
		if ( !cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			samples = 2;
			return;
		}
		sampleTime = gameLocal.time + 2000;
		return;
	}
	const idVec3   org	  = GetPhysics( )->GetOrigin( );
	const idVec3   visual = renderEntity.origin;
	const idBounds bounds = renderEntity.hModel->Bounds( &renderEntity );
	trace_t		   floor;
	gameLocal.TracePoint( this, floor, org + idVec3( 0, 0, 4 ), org - idVec3( 0, 0, 128 ), MASK_SOLID, this );
	gameLocal.Printf(
		"JKX_ITEM_POSE id=%d item=%s tick=%d base=%.2f offset=%.2f bottom=%.2f yaw=%.1f floor=%.2f support=%d\n",
		spawnArgs.GetInt( "q3_source_entity" ), spawnArgs.GetString( "arena_item" ), gameLocal.time, org.z,
		visual.z - org.z, visual.z + bounds[ 0 ].z, renderEntity.axis[ 0 ].ToYaw( ), floor.endpos.z,
		floor.fraction < 1 );
	samples++;
	sampleTime = gameLocal.time + 480;
}
