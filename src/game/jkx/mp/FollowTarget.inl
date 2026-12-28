// Copyright (C) 2026 JKX
// A retained slot may already have lost its old entity during map change.
// Keep the spawn ID latched by the spectator, never sample a replacement.
int idPlayer::RetainedFollowTargetMP( ) const {
	return spectator != entityNumber && spectatorFollowSlot == spectator ? spectatorFollowSpawnId : -1;
}

void idPlayer::RestoreFollowTargetMP( int slot ) {
	if ( !spectating || !gameLocal.mpGame.CanSpectatorFollow( entityNumber, slot ) ) {
		return;
	}
	idPlayer *target = gameLocal.GetClientByNum( slot );
	if ( !target ) {
		return;
	}
	SetSpectatorAutoFollow( MP_AUTOTRACK_OFF );
	spectator			   = slot;
	spectatorFollowSlot	   = slot;
	spectatorFollowSpawnId = gameLocal.GetSpawnId( target );
	target->UpdateHudWeapon( target->currentWeapon );
}
