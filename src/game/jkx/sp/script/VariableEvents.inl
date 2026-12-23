#include "../../entity/TargetActions.h"
#include "../../jk3sp/script/Prisoner.h"
#include "../../script/Expression.h"
#include "../../script/Parameter.h"

static bool ScriptReceiver( const idEntity &owner ) {
	return gameLocal.world && jkx::TargetScriptAuthority( gameLocal.GameVariant( ), gameLocal.isClient ) &&
		   ( !gameLocal.isMultiplayer || owner.GetGameTitle( ) == jkx::GAME_JK3 );
}

#include "ActorFields.inl"

enum scriptVariable_t {
	SCRIPT_UNDECLARED = -1,
	SCRIPT_FLOAT,
	SCRIPT_STRING,
	SCRIPT_VECTOR
};

static scriptVariable_t ScriptVariable( const idEntity &owner, const char *name, idStr &key, int declare = -1 ) {
	if ( !ScriptReceiver( owner ) ) {
		return SCRIPT_UNDECLARED;
	}
	const size_t length = strlen( name );
	if ( length == 0 || length > 64 ) {
		return SCRIPT_UNDECLARED;
	}
	// Source variable names are case-sensitive; the native dictionary keys are not.
	char	   encoded[ 129 ];
	const char hex[] = "0123456789abcdef";
	char	  *out	 = encoded;
	for ( size_t i = 0; i < length; ++i ) {
		const unsigned char ch = name[ i ];
		if ( !( ( ch >= 'A' && ch <= 'Z' ) || ( ch >= 'a' && ch <= 'z' ) || ch == '_' ||
				( i != 0 && ch >= '0' && ch <= '9' ) ) ) {
			return SCRIPT_UNDECLARED;
		}
		*out++ = hex[ ch >> 4 ];
		*out++ = hex[ ch & 15 ];
	}
	*out = '\0';

	// Each arena instance owns its map's declarations. Keep the existing
	// scalar key format in campaign saves. All types share a single namespace.
	const idStr prefix =
		gameLocal.isMultiplayer ? va( "instance_%d_icarus_var_", owner.GetInstance( ) ) : "icarus_var_";
	static const char *const types[]	= { "", "s_", "v_" };
	static const char *const defaults[] = { "0", "NULL", "0.0 0.0 0.0" };
	idDict					&variables	= gameLocal.world->spawnArgs;
	for ( int i = SCRIPT_FLOAT; i <= SCRIPT_VECTOR; ++i ) {
		key = prefix + types[ i ] + encoded;
		if ( variables.FindKey( key ) ) {
			return scriptVariable_t( i );
		}
	}
	if ( declare < SCRIPT_FLOAT || declare > SCRIPT_VECTOR ) {
		return SCRIPT_UNDECLARED;
	}
	// Raven checks the count *before* inserting, so declaration 33 succeeds.
	int count = 0;
	for ( const idKeyValue *entry = variables.MatchPrefix( prefix ); entry != NULL;
		  entry					  = variables.MatchPrefix( prefix, entry ) ) {
		if ( ++count > 32 ) {
			gameLocal.Warning( "JKX_ICARUS_VAR_LIMIT '%s'", name );
			return SCRIPT_UNDECLARED;
		}
	}
	key = prefix + types[ declare ] + encoded;
	variables.Set( key, defaults[ declare ] );
	return scriptVariable_t( declare );
}

static bool WriteScriptFloat( const char *key, float value, bool add ) {
	idDict &variables = gameLocal.world->spawnArgs;
	if ( add ) {
		value += variables.GetFloat( key );
	}
	if ( FLOAT_IS_NAN( value ) || FLOAT_IS_INF( value ) ) {
		return false;
	}
	variables.Set( key, va( "%.9g", double( value ) ) );
	return true;
}

static void PrisonerObjCheck( const char *name, const char *data, const char *floatKey ) {
	if ( gameLocal.CampaignTitle( ) != jkx::GAME_JK3 ) {
		return;
	}
	// Raven reads the updated float for the current count, but publishes the
	// supplied SET operand verbatim for the maximum. FREE leaves both intact.
	idDict &variables = gameLocal.world->spawnArgs;
	if ( floatKey && !idStr::Icmp( name, jkx::prisonerCurrentJK3 ) ) {
		variables.SetInt( jkx::prisonerCurrentJK3, jkx::PrisonerTotalJK3( variables.GetFloat( floatKey ) ) );
	} else if ( !idStr::Icmp( name, jkx::prisonerMaximumJK3 ) ) {
		variables.Set( jkx::prisonerMaximumJK3, data );
	} else {
		return;
	}
	jkx::MirrorPrisonerTotalsJK3( &variables );
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player ) {
		player->RefreshObjectives( );
	}
}

void idEntity::Event_FloatVar( const char *name, int operation, float value ) {
	idStr				   key;
	const scriptVariable_t type = ScriptVariable( *this, name, key, operation == 0 ? SCRIPT_FLOAT : SCRIPT_UNDECLARED );
	if ( operation == 0 ) {
		idThread::ReturnInt( type != SCRIPT_UNDECLARED );
	} else if ( operation == 3 ) {
		if ( type != SCRIPT_UNDECLARED ) {
			gameLocal.world->spawnArgs.Delete( key );
		}
		idThread::ReturnInt( ScriptReceiver( *this ) );
	} else if ( type != SCRIPT_FLOAT || ( operation != 1 && operation != 2 ) ) {
		gameLocal.Warning( "JKX_ICARUS_VAR_UNDECLARED '%s'", name );
		idThread::ReturnInt( 0 );
	} else {
		const bool written = WriteScriptFloat( key, value, operation == 2 );
		if ( written ) {
			PrisonerObjCheck( name, va( "%.9g", double( value ) ), key );
		}
		idThread::ReturnInt( written );
	}
}

void idEntity::Event_TextVar( const char *name, int operation, const char *value ) {
	idStr key;
	if ( operation == SCRIPT_STRING || operation == SCRIPT_VECTOR ) {
		idThread::ReturnInt( ScriptVariable( *this, name, key, operation ) != SCRIPT_UNDECLARED );
		return;
	}
	const scriptVariable_t type = ScriptVariable( *this, name, key );
	if ( type == SCRIPT_UNDECLARED || operation != 3 ) {
		gameLocal.Warning( "JKX_ICARUS_VAR_UNDECLARED '%s'", name );
		idThread::ReturnInt( 0 );
		return;
	}
	if ( type == SCRIPT_FLOAT ) {
		const float delta = jkx::ScriptIncrement( value );
		const bool	written = WriteScriptFloat( key, delta ? delta : float( atof( value ) ), delta != 0 );
		if ( written ) {
			PrisonerObjCheck( name, value, key );
		}
		idThread::ReturnInt( written );
		return;
	}
	// Vectors are stored as text until a typed GET requests the components.
	gameLocal.world->spawnArgs.Set( key, value );
	PrisonerObjCheck( name, value, NULL );
	idThread::ReturnInt( 1 );
}

void idEntity::Event_GetTextVar( const char *name, int type ) {
	idStr key;
	if ( ( type != SCRIPT_STRING && type != SCRIPT_VECTOR ) || ScriptVariable( *this, name, key ) != type ) {
		gameLocal.Warning( "JKX_ICARUS_VAR_UNDECLARED '%s'", name );
		idThread::ReturnString( "" );
		return;
	}
	idThread::ReturnString( gameLocal.world->spawnArgs.GetString( key ) );
}

static bool ScriptComparisonVector( const char *text, idVec3 &vector ) {
	for ( int i = 0; i < 3; ++i ) {
		char	   *end;
		const float component = strtof( text, &end );
		if ( end == text || FLOAT_IS_NAN( component ) || FLOAT_IS_INF( component ) ) {
			return false;
		}
		vector[ i ] = jkx::IcarusFloat( component );
		text		= end;
	}
	return true;
}

void idEntity::Event_TestTextVar( const char *name, int type, const char *literal ) {
	if ( type == SCRIPT_STRING && !idStr::Icmp( name, "SET_FULLNAME" ) ) {
		const idKeyValue *entry = spawnArgs.FindKey( "fullName" );
		idThread::ReturnInt( ScriptHasFullName( *this ) && entry ? int( !idStr::Icmp( entry->GetValue( ), literal ) )
																 : -1 );
		return;
	}
	idStr key;
	if ( ( type != SCRIPT_STRING && type != SCRIPT_VECTOR ) || ScriptVariable( *this, name, key ) != type ) {
		idThread::ReturnInt( -1 );
		return;
	}
	const char *actual = gameLocal.world->spawnArgs.GetString( key );
	if ( type == SCRIPT_STRING ) {
		idThread::ReturnInt( idStr::Icmp( actual, literal ) == 0 );
		return;
	}
	idVec3 left;
	idVec3 right;
	if ( !ScriptComparisonVector( actual, left ) || !ScriptComparisonVector( literal, right ) ) {
		idThread::ReturnInt( -1 );
		return;
	}
	idThread::ReturnInt( left == right );
}

void idEntity::Event_SetScriptParm( int slot, const char *value ) {
	if ( !ScriptReceiver( *this ) || slot < 1 || slot > 16 ) {
		idThread::ReturnInt( 0 );
		return;
	}
	char key[ 24 ];
	idStr::snPrintf( key, sizeof( key ), "source_parm%d", slot );
	idThread::ReturnInt( jkx::SetParm( spawnArgs, key, value, false ) );
}

static bool WaitParmMilliseconds( const idEntity &owner, int slot, float &milliseconds ) {
	if ( slot < 1 || slot > 16 || !ScriptReceiver( owner ) ) {
		return false;
	}
	char key[ 24 ];
	idStr::snPrintf( key, sizeof( key ), "source_parm%d", slot );
	// Q3_GetFloat uses atof, accepting numeric prefixes and treating text as zero.
	milliseconds = float( atof( owner.spawnArgs.GetString( key ) ) );
	if ( FLOAT_IS_NAN( milliseconds ) || FLOAT_IS_INF( milliseconds ) ) {
		gameLocal.Warning( "JKX_WAIT_PARM_INVALID on '%s' (slot %d)", owner.GetName( ), slot );
		return false;
	}
	return true;
}

// Older staged scripts still call this scalar getter before an ordinary wait.
void idEntity::Event_GetWaitParm( int slot ) {
	float milliseconds;
	idThread::ReturnFloat( WaitParmMilliseconds( *this, slot, milliseconds ) ? Max( 0.0f, milliseconds ) * 0.001f
																			 : -1.0f );
}

void idEntity::Event_WaitForParm( int slot ) {
	// Raven's Q3_GetFloat fails without a parms table. CTaskManager::Wait
	// leaves the task pending and retries GET, even on a world runner.
	// Once any slot exists, an untouched slot reads as an empty string (zero).
	float	   milliseconds = 0.0f;
	const bool valid		= WaitParmMilliseconds( *this, slot, milliseconds );
	if ( valid && !spawnArgs.MatchPrefix( "source_parm" ) ) {
		idThread::BeginMultiFrameEvent( this, &EV_WaitForParm );
		return;
	}
	idThread::WaitForIcarusValue( this, EV_WaitForParm, milliseconds, valid );
}

void idEntity::Event_WaitForVariable( const char *name ) {
	idStr				   key;
	const scriptVariable_t type = ScriptVariable( *this, name, key );
	// A failed GET leaves the same stamped task in the queue. A concurrent
	// sequence can declare or replace the variable while this one waits.
	if ( type != SCRIPT_FLOAT && ScriptReceiver( *this ) ) {
		idThread::BeginMultiFrameEvent( this, &EV_WaitForVariable );
		return;
	}
	const float milliseconds = type == SCRIPT_FLOAT ? gameLocal.world->spawnArgs.GetFloat( key ) : 0.0f;
	idThread::WaitForIcarusValue( this, EV_WaitForVariable, milliseconds, type == SCRIPT_FLOAT );
}

void idEntity::Event_GetFloatVar( const char *name ) {
	idStr key;
	if ( ScriptVariable( *this, name, key ) != SCRIPT_FLOAT ) {
		gameLocal.Warning( "JKX_ICARUS_VAR_UNDECLARED '%s'", name );
		idThread::ReturnFloat( 0.0f );
		return;
	}
	idThread::ReturnFloat( gameLocal.world->spawnArgs.GetFloat( key ) );
}

static bool ScriptComparisonValue( idEntity &owner, const char *name, float &value ) {
	if ( !idStr::Icmpn( name, "SET_", 4 ) ) {
		return ScriptReceiver( owner ) && ReadActorFloat( owner, name, value );
	}
	idStr key;
	if ( ScriptVariable( owner, name, key ) != SCRIPT_FLOAT ) {
		gameLocal.Warning( "JKX_ICARUS_VAR_UNDECLARED '%s'", name );
		return false;
	}
	value = gameLocal.world->spawnArgs.GetFloat( key );
	return true;
}

static void CompareScriptFloats( float actual, int comparison, float value ) {
	actual			   = jkx::IcarusFloat( actual );
	value			   = jkx::IcarusFloat( value );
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

void idEntity::Event_TestFloatVar( const char *name, int comparison, float value ) {
	float actual;
	if ( !ScriptComparisonValue( *this, name, actual ) ) {
		idThread::ReturnInt( -1 );
		return;
	}
	CompareScriptFloats( actual, comparison, value );
}

void idEntity::Event_CompareActorValues( const char *left, int comparison, const char *right ) {
	float first;
	float second;
	// Raven evaluates both operands before comparing. A missing GET never satisfies !=.
	if ( !ScriptComparisonValue( *this, left, first ) || !ScriptComparisonValue( *this, right, second ) ) {
		idThread::ReturnInt( -1 );
		return;
	}
	CompareScriptFloats( first, comparison, second );
}
