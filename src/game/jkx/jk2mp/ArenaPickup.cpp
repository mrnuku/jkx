#include "../../Game_local.h"
#include "../mp/Player.h"
#include "../mp/Pickup.h"
#include "ArenaPickup.h"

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

// Raven JK2MP CG_Item. The trigger remains on the floor while the visible
// weapon rotates about its center instead of its equipment attachment.
bool jkxArenaPickup::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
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
