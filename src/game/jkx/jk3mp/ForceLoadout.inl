// Copyright (C) 2026 JKX
bool jkxMultiplayerPlayer::HasForcePowersJK3MP( ) const {
	for ( const char *key : forceKeysMP ) {
		if ( spawnArgs.GetInt( key ) > 0 ) {
			return true;
		}
	}
	return false;
}

static void WriteForceLoadoutJK3( const idDict &args, idBitMsgDelta &msg, bool alignmentBit ) {
	msg.WriteBits( alignmentBit, 1 );
	for ( const char *key : forceKeysMP ) {
		msg.WriteBits( args.GetInt( key ), 2 );
	}
}

static int ReadForceLoadoutJK3( jkxMultiplayerPlayer &player, const idBitMsgDelta &msg ) {
	idDict	 &args		= player.spawnArgs;
	const int alignment = msg.ReadBits( 1 ) + 1;
	// Siege restores neutral alignment with the admitted class below the
	// command timestamps. The pending userinfo team cannot decide it.
	if ( !jkx::SiegeJK3MP( ) && args.GetInt( "force_side" ) != alignment ) {
		args.SetInt( "force_side", alignment );
	}
	for ( const char *key : forceKeysMP ) {
		const int level = msg.ReadBits( 2 );
		if ( args.GetInt( key, "-1" ) != level ) {
			args.SetInt( key, level );
		}
	}
	return alignment;
}
