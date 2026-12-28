// Copyright (C) 2026 JKX
void jkxMultiplayerPlayer::PresentDrainMP( ) {
	if ( !gameLocal.isNewFrame || drainFrame == gameLocal.framenum || !gameLocal.GetLocalPlayer( ) || health <= 0 ||
		 spectating || IsHidden( ) || predicted.drainPass <= 3 || predicted.drainPass > 6 ||
		 predicted.drainUntil < GestureTime( ) || g_perfTest_weaponNoFX.GetBool( ) ) {
		return;
	}
	const idDict *args = gameLocal.FindEntityDefDict( "force_assets", false );
	if ( !args ) {
		return;
	}
	const bool	  wide	 = predicted.drainPass == 6;
	const char	 *name	 = args->GetString( wide ? "fx_drain_wide" : "fx_drain" );
	const idDecl *effect = *name ? declManager->FindType( DECL_EFFECT, name, false ) : NULL;
	idVec3		  origin;
	if ( !effect || !jkx::ForceHandOrigin( *this, origin ) ) {
		return;
	}
	drainFrame		  = gameLocal.framenum;
	const idMat3 axis = idAngles( viewAngles.pitch, viewAngles.yaw, 0.0f ).ToMat3( );
	if ( wide ) {
		// Each electricity particle samples its own local origin2 box.
		gameLocal.PlayEffect( effect, origin, axis );
	} else {
		// org2fromTrace is a renderer trace from the hand, independent
		// of the much shorter gameplay ray from the player's origin.
		trace_t	  trace;
		const int mask = GetGameTitle( ) == jkx::GAME_JK2 ? CONTENTS_SOLID : MASK_SOLID;
		gameLocal.TracePoint( this, trace, origin, origin + axis[ 0 ] * 16384, mask, this );
		gameLocal.PlayEffect( effect, origin, axis, false, trace.endpos );
	}
}
