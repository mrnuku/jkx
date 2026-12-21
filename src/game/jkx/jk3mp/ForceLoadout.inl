bool jkxMultiplayerPlayer::HasForcePowersJK3MP( ) const {
	for ( const char *key : forceKeysMP ) {
		if ( spawnArgs.GetInt( key ) > 0 ) {
			return true;
		}
	}
	return false;
}

static void WriteForceLoadoutJK3( const idDict &args, idBitMsgDelta &msg ) {
	msg.WriteBits( args.GetInt( "force_side" ) == 2, 1 );
	for ( const char *key : forceKeysMP ) {
		msg.WriteBits( args.GetInt( key ), 2 );
	}
}

static void ReadForceLoadoutJK3( jkxMultiplayerPlayer &player, const idBitMsgDelta &msg ) {
	idDict	 &args		= player.spawnArgs;
	const int alignment = msg.ReadBits( 1 ) + 1;
	const int side		= jkx::HasClassPowersJK3MP( player ) ? 0 : alignment;
	if ( args.GetInt( "force_side" ) != side ) {
		args.SetInt( "force_side", side );
	}
	for ( const char *key : forceKeysMP ) {
		const int level = msg.ReadBits( 2 );
		if ( args.GetInt( key, "-1" ) != level ) {
			args.SetInt( key, level );
		}
	}
}
