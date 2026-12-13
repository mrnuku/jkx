#include "../../Game_local.h"
#include "../mp/Player.h"
#include "ArenaPickup.h"

CLASS_DECLARATION( idItem, jkxArenaPickup )
END_CLASS

void jkxArenaPickup::Spawn( ) {
	// FinishSpawningItem leaves suspended map items at their authored origin.
	if ( spawnArgs.GetInt( "spawnflags" ) & 1 ) {
		spawnArgs.SetBool( "nodrop", true );
	}
	const idStr item = spawnArgs.GetString( "arena_item" );
	spin			 = item.Icmpn( "weapon_", 7 ) == 0 || item == "item_force_boon";
	if ( !renderEntity.hModel || !renderEntity.hModel->NumJoints( ) ) {
		return;
	}
	// A loose MD5 mesh needs the same joint hierarchy as its equipped world model.
	const char *model	= spawnArgs.GetString( "model" );
	const char *binding = spawnArgs.GetString( va( "pose_%s", spawnArgs.GetString( "arena_item" ) ), model );
	if ( pose.SetModel( binding ) != renderEntity.hModel ) {
		gameLocal.Error( "Missing arena item pose %s for %s", binding, model );
		return;
	}
	pose.GetJoints( &renderEntity.numJoints, &renderEntity.joints );
	UpdateVisuals( );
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
	if ( weapon || item == "item_force_boon" ) {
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
