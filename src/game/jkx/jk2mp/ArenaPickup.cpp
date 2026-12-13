#include "../../Game_local.h"
#include "../mp/Player.h"
#include "ArenaPickup.h"

CLASS_DECLARATION( idItem, jkxArenaPickup )
END_CLASS

void jkxArenaPickup::Spawn( ) {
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
