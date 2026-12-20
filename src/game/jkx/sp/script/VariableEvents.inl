static bool FloatVarKey( const char *name, char ( &key )[ 145 ] ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		return false;
	}
	const char	 prefix[] = "icarus_var_";
	const size_t length	  = strlen( name );
	if ( length == 0 || length > 64 ) {
		return false;
	}
	// Source variable names are case-sensitive; the native dictionary keys are not.
	memcpy( key, prefix, sizeof( prefix ) - 1 );
	const char hex[] = "0123456789abcdef";
	char	  *out	 = key + sizeof( prefix ) - 1;
	for ( size_t i = 0; i < length; ++i ) {
		const unsigned char ch = name[ i ];
		if ( !( ( ch >= 'A' && ch <= 'Z' ) || ( ch >= 'a' && ch <= 'z' ) || ch == '_' ||
				( i != 0 && ch >= '0' && ch <= '9' ) ) ) {
			return false;
		}
		*out++ = hex[ ch >> 4 ];
		*out++ = hex[ ch & 15 ];
	}
	*out = '\0';
	return true;
}

void idEntity::Event_FloatVar( const char *name, int operation, float value ) {
	char key[ 145 ];
	if ( !FloatVarKey( name, key ) || FLOAT_IS_NAN( value ) || operation < 0 || operation > 3 ) {
		idThread::ReturnInt( 0 );
		return;
	}
	idDict	  &variables = gameLocal.world->spawnArgs;
	const bool declared	 = variables.FindKey( key ) != NULL;
	if ( operation == 0 ) {
		if ( !declared ) {
			int count = 0;
			for ( const idKeyValue *entry = variables.MatchPrefix( "icarus_var_" ); entry != NULL;
				  entry					  = variables.MatchPrefix( "icarus_var_", entry ) ) {
				++count;
			}
			if ( count >= 256 ) {
				gameLocal.Warning( "JKX_ICARUS_VAR_LIMIT '%s'", name );
				idThread::ReturnInt( 0 );
				return;
			}
			variables.Set( key, "0" );
		}
	} else if ( operation == 3 ) {
		variables.Delete( key );
	} else if ( !declared ) {
		gameLocal.Warning( "JKX_ICARUS_VAR_UNDECLARED '%s'", name );
		idThread::ReturnInt( 0 );
		return;
	} else {
		if ( operation == 2 ) {
			value += variables.GetFloat( key );
		}
		if ( FLOAT_IS_NAN( value ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		variables.Set( key, va( "%.9g", double( value ) ) );
	}
	idThread::ReturnInt( 1 );
}

static double WaitParmMilliseconds( const idEntity &owner, int slot ) {
	if ( slot < 1 || slot > 16 || gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return -1.0f;
	}
	char key[ 24 ];
	idStr::snPrintf( key, sizeof( key ), "source_parm%d", slot );
	const char	*text = owner.spawnArgs.GetString( key );
	char		*end;
	const double milliseconds = strtod( text, &end );
	if ( end == text || *end != '\0' || !( milliseconds >= 0.0 && milliseconds <= 600000.0 ) ) {
		gameLocal.Warning( "JKX_WAIT_PARM_INVALID on '%s' (slot %d)", owner.GetName( ), slot );
		return -1.0f;
	}
	return milliseconds;
}

// Older staged scripts still call this scalar getter before an ordinary wait.
void idEntity::Event_GetWaitParm( int slot ) {
	const double milliseconds = WaitParmMilliseconds( *this, slot );
	idThread::ReturnFloat( milliseconds < 0 ? -1.0f : float( milliseconds * 0.001 ) );
}

void idEntity::Event_WaitForParm( int slot ) {
	// Raven's Q3_GetFloat fails without a parms table. CTaskManager::Wait
	// leaves the task pending and retries GET, even on a world runner.
	// Once any slot exists, an untouched slot reads as an empty string (zero).
	if ( slot >= 1 && slot <= 16 && gameLocal.world && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET ) {
		char key[ 24 ];
		idStr::snPrintf( key, sizeof( key ), "source_parm%d", slot );
		if ( !*spawnArgs.GetString( key ) ) {
			if ( !spawnArgs.MatchPrefix( "source_parm" ) ) {
				idThread::BeginMultiFrameEvent( this, &EV_WaitForParm );
				return;
			}
			idThread::WaitForParm( this, 0.0f );
			return;
		}
	}
	idThread::WaitForParm( this, float( WaitParmMilliseconds( *this, slot ) ) );
}

void idEntity::Event_GetFloatVar( const char *name ) {
	char key[ 145 ];
	if ( !FloatVarKey( name, key ) || gameLocal.world->spawnArgs.FindKey( key ) == NULL ) {
		gameLocal.Warning( "JKX_ICARUS_VAR_UNDECLARED '%s'", name );
		idThread::ReturnFloat( 0.0f );
		return;
	}
	idThread::ReturnFloat( gameLocal.world->spawnArgs.GetFloat( key ) );
}

void idEntity::Event_TestFloatVar( const char *name, int comparison, float value ) {
	char key[ 145 ];
	if ( !FloatVarKey( name, key ) || gameLocal.world->spawnArgs.FindKey( key ) == NULL ) {
		gameLocal.Warning( "JKX_ICARUS_VAR_UNDECLARED '%s'", name );
		idThread::ReturnInt( -1 );
		return;
	}
	const float actual = gameLocal.world->spawnArgs.GetFloat( key );
	if ( FLOAT_IS_NAN( actual ) || FLOAT_IS_NAN( value ) ) {
		idThread::ReturnInt( -1 );
		return;
	}
	switch ( comparison ) {
		case 15:
			idThread::ReturnInt( actual > value );
			break;
		case 16:
			idThread::ReturnInt( actual < value );
			break;
		case 17:
			idThread::ReturnInt( actual == value );
			break;
		case 18:
			idThread::ReturnInt( actual != value );
			break;
		default:
			idThread::ReturnInt( -1 );
			break;
	}
}
