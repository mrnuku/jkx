// Copyright (C) 2026 JKX
#include "../../entity/TargetActions.h"
#include "../../sp/LookEnemy.h"
#include "../../sp/script/TargetName.h"
#include "../../sp/script/BehaviorFields.h"
#include "../../jk3sp/script/Prisoner.h"
#include "../../script/Expression.h"
#include "../../script/Parameter.h"
#include "../../script/Variable.h"

static bool ScriptReceiver( const idEntity &owner ) {
	return gameLocal.world && jkx::TargetScriptAuthority( gameLocal.GameVariant( ), gameLocal.isClient ) &&
		   ( !gameLocal.isMultiplayer || owner.GetGameTitle( ) == jkx::GAME_JK3 );
}

#include "ActorFields.inl"

enum scriptVariable_t {
	SCRIPT_REJECTED	  = -2,
	SCRIPT_UNDECLARED = -1,
	SCRIPT_FLOAT,
	SCRIPT_STRING,
	SCRIPT_VECTOR
};

static scriptVariable_t ScriptVariable( const idEntity &owner, const char *name, idStr &key, int declare = -1 ) {
	if ( !ScriptReceiver( owner ) ) {
		return SCRIPT_REJECTED;
	}
	char encoded[ 129 ];
	if ( !jkx::ScriptVariableKey( name, encoded ) ) {
		return SCRIPT_REJECTED;
	}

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
		if ( !jkx::CanDeclareVariable( ++count ) ) {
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
	if ( operation == 1 ) {
		// CTaskManager::Get passes numeric operands to SET as %f text.
		// A negative GET therefore adjusts an existing float, while string
		// and vector registers retain the six-place spelling.
		if ( FLOAT_IS_NAN( value ) || FLOAT_IS_INF( value ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		char text[ 64 ];
		idStr::snPrintf( text, sizeof( text ), "%f", double( value ) );
		Event_TextVar( name, 3, text );
		return;
	}
	idStr				   key;
	const scriptVariable_t type = ScriptVariable( *this, name, key, operation == 0 ? SCRIPT_FLOAT : SCRIPT_UNDECLARED );
	if ( type == SCRIPT_REJECTED ) {
		idThread::ReturnInt( 0 );
	} else if ( operation == 0 ) {
		// DECLARE completes even when the register table is full.
		idThread::ReturnInt( 1 );
	} else if ( operation == 3 ) {
		if ( type != SCRIPT_UNDECLARED ) {
			gameLocal.world->spawnArgs.Delete( key );
		}
		idThread::ReturnInt( 1 );
	} else if ( operation != 2 ) {
		idThread::ReturnInt( 0 );
	} else if ( type != SCRIPT_FLOAT ) {
		gameLocal.Warning( "JKX_ICARUS_VAR_UNDECLARED '%s'", name );
		idThread::ReturnInt( type == SCRIPT_UNDECLARED );
	} else {
		const bool written = WriteScriptFloat( key, value, true );
		if ( written ) {
			PrisonerObjCheck( name, va( "%.9g", double( value ) ), key );
		}
		idThread::ReturnInt( written );
	}
}

static bool ReadRegisterOperand( idEntity &owner, const char *source, int type, idStr &result );

void idEntity::Event_TextVar( const char *name, int operation, const char *value ) {
	idStr key;
	idStr resolved;
	if ( operation >= 4 && operation <= 6 ) {
		if ( !ScriptReceiver( *this ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		// Copy before writing. A failed GET leaves the old value intact,
		// including when an earlier task freed the source register.
		if ( !ReadRegisterOperand( *this, value, operation - 4, resolved ) ) {
			idThread::ReturnInt( 1 );
			return;
		}
		if ( !idStr::Icmpn( name, "SET_PARM", 8 ) ) {
			Event_SetScriptParm( jkx::ScriptParameterSlot( name + 8 ), resolved );
			return;
		}
		value	  = resolved.c_str( );
		operation = 3;
	}
	if ( operation == SCRIPT_STRING || operation == SCRIPT_VECTOR ) {
		idThread::ReturnInt( ScriptVariable( *this, name, key, operation ) != SCRIPT_REJECTED );
		return;
	}
	const scriptVariable_t type = ScriptVariable( *this, name, key );
	if ( type == SCRIPT_REJECTED || operation != 3 ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( type == SCRIPT_UNDECLARED ) {
		// Q3_SetVar diagnoses an unknown name, then Q3_Set completes the
		// task. This also applies after a FREE in another sequence.
		gameLocal.Warning( "JKX_ICARUS_VAR_UNDECLARED '%s'", name );
		PrisonerObjCheck( name, value, NULL );
		idThread::ReturnInt( 1 );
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
	if ( type == jkx::SCRIPT_TEXT_OPERAND ) {
		const bool valid = ScriptReceiver( *this ) && ReadRegisterOperand( *this, name, SCRIPT_STRING, key );
		idThread::ReturnString( valid ? key.c_str( ) : "" );
		return;
	}
	if ( ( type != SCRIPT_STRING && type != SCRIPT_VECTOR ) || ScriptVariable( *this, name, key ) != type ) {
		gameLocal.Warning( "JKX_ICARUS_VAR_UNDECLARED '%s'", name );
		idThread::ReturnString( "" );
		return;
	}
	idThread::ReturnString( gameLocal.world->spawnArgs.GetString( key ) );
}

// CTaskManager::Get formats floating SET operands with %f, unlike
// EvaluateConditional's three decimal comparison representation.
static float ScriptSetNumber( float value ) {
	char text[ 64 ];
	idStr::snPrintf( text, sizeof( text ), "%.6f", double( value ) );
	return strtof( text, NULL );
}

static bool ScriptVectorOperand( const char *text, idVec3 &vector, bool comparison ) {
	for ( int i = 0; i < 3; ++i ) {
		char	   *end;
		const float component = strtof( text, &end );
		if ( end == text || FLOAT_IS_NAN( component ) || FLOAT_IS_INF( component ) ) {
			return false;
		}
		vector[ i ] = comparison ? jkx::IcarusFloat( component ) : ScriptSetNumber( component );
		text		= end;
	}
	return true;
}

static idEntity *ScriptEnemy( idEntity &owner ) {
	idEntity *enemy = NULL;
	if ( owner.IsType( jkxScriptRunner::Type ) ) {
		// Delayed and repeating runners can outlive their immediate sender.
		// Never follow a recycled entity slot into a different activation.
		idEntityPtr<idEntity> sender;
		if ( sender.SetSpawnId( owner.spawnArgs.GetInt( "script_enemy", "-1" ) ) ) {
			enemy = sender.GetEntity( );
		}
	} else if ( owner.IsType( idAI::Type ) ) {
		enemy = static_cast<idAI &>( owner ).GetEnemy( );
	} else if ( !gameLocal.isMultiplayer && owner.IsType( idPlayer::Type ) ) {
		enemy = jkx::PlayerLookEnemy( static_cast<idPlayer &>( owner ) );
	}
	return enemy && enemy->GetInstance( ) == owner.GetInstance( ) ? enemy : NULL;
}

static const char *ScriptBehaviorNameKey( const char *field ) {
	if ( !idStr::Icmp( field, "SET_USESCRIPT" ) ) {
		return "scriptName_SET_USESCRIPT";
	}
	if ( !idStr::Icmp( field, "SET_DELAYEDSCRIPT" ) ) {
		return "scriptName_SET_DELAYEDSCRIPT";
	}
	const jkx::campaignBehaviorField_t *slot = jkx::CampaignBehaviorField( field );
	return slot && slot->readable ? slot->original : NULL;
}

static const char *ScriptTargetKey( idEntity &owner, const char *field );

static bool ReadScriptTarget( idEntity &owner, const char *name, const char *&actual ) {
	actual = NULL;
	// Q3_GetString on the Academy server exposes only these two target fields.
	if ( gameLocal.isMultiplayer && idStr::Icmp( name, "SET_TARGETNAME" ) && idStr::Icmp( name, "SET_TARGET" ) ) {
		return false;
	}
	if ( !idStr::Icmp( name, "SET_TARGETNAME" ) ) {
		actual = jkx::ScriptTargetName( owner );
	} else if ( !idStr::Icmp( name, "SET_CAMERA_GROUP" ) ) {
		actual = owner.spawnArgs.GetString( "camera_group" );
	} else if ( !idStr::Icmp( name, "SET_REMOVE_TARGET" ) ) {
		// Q3_GetString reads target3 even on non-NPCs. Only its setter requires NPC state.
		actual = owner.spawnArgs.GetString( "source_target3" );
	} else if ( const char *key = ScriptTargetKey( owner, name ) ) {
		actual = owner.spawnArgs.GetString( key );
	} else {
		const bool capture = !idStr::Icmp( name, "SET_CAPTURE" );
		const bool look	   = !idStr::Icmp( name, "SET_LOOK_TARGET" );
		if ( !capture && !look && idStr::Icmp( name, "SET_WATCHTARGET" ) ) {
			return false;
		}
		// Resolve the reference when GET executes. Renames must be visible,
		// while a deleted goal must not resolve to a reused entity slot.
		idEntity *target = NULL;
		if ( look && owner.IsType( jkxNPC::Type ) ) {
			target = static_cast<jkxNPC &>( owner ).lookTarget.GetEntity( );
		} else if ( look ? owner.IsType( idPlayer::Type ) : owner.IsType( jkxNPC::Type ) ) {
			const char			 *slot = look ? "scriptLookSpawnId" : capture ? "captureGoal" : "watch_target_id";
			idEntityPtr<idEntity> ref;
			if ( ref.SetSpawnId( owner.spawnArgs.GetInt( slot, "-1" ) ) ) {
				target = ref.GetEntity( );
			}
		}
		if ( !target || target->GetInstance( ) != owner.GetInstance( ) ) {
			return true;
		}
		actual = jkx::ScriptTargetName( *target );
		if ( capture && !*actual ) {
			actual = target->spawnArgs.GetString( "navgoal_name" );
		}
	}
	return true;
}

// Q3_GetVector and Q3_SetCopyOrigin use current world coordinates. Translate
// native feet back to the authored pivot before evaluating a script operand.
static idVec3 ScriptCurrentOrigin( idEntity &owner ) {
	idVec3 position = owner.GetPhysics( )->GetOrigin( );
	if ( owner.IsType( idActor::Type ) ) {
		position.z += 24.0f;
	} else if ( !gameLocal.isMultiplayer && owner.IsType( jkxCinematicSpawner::Type ) ) {
		idVec3 source;
		if ( owner.spawnArgs.GetVector( "source_origin", NULL, source ) ) {
			position = source;
		}
	}
	return position;
}

static idVec3 ScriptCurrentAngles( idEntity &owner ) {
	// Copy the actor's view, not camera shake, damage kick or a mounted
	// player's rendered seat. NPC hulls stay upright during pitch.
	idMat3 axis = owner.GetPhysics( )->GetAxis( );
	if ( owner.IsType( idActor::Type ) ) {
		idVec3 eye;
		static_cast<idActor &>( owner ).GetViewPos( eye, axis );
	} else if ( owner.IsType( jkxArenaModel::Type ) ) {
		axis = static_cast<jkxArenaModel &>( owner ).ModelAxis( );
	}
	idAngles angles = axis.ToAngles( );
	if ( owner.IsType( idPlayer::Type ) ) {
		angles = static_cast<idPlayer &>( owner ).viewAngles;
	} else if ( owner.IsType( jkxNPC::Type ) ) {
		angles.pitch = -owner.spawnArgs.GetFloat( "view_pitch" );
	}
	return idVec3( angles.pitch, angles.yaw, angles.roll );
}

static bool ReadScriptTextOperand( const idEntity &owner, const char *name, idStr &program );

static bool ReadSpatialOperand( idEntity &owner, const char *name, idVec3 &vector, bool comparison ) {
	if ( !ScriptReceiver( owner ) ) {
		return false;
	}
	const bool origin = !idStr::Icmp( name, "SET_ORIGIN" );
	if ( origin || !idStr::Icmp( name, "SET_ANGLES" ) ) {
		if ( !owner.GetPhysics( ) ) {
			return false;
		}
		vector = origin ? ScriptCurrentOrigin( owner ) : ScriptCurrentAngles( owner );
		for ( int i = 0; i < 3; ++i ) {
			vector[ i ] = comparison ? jkx::IcarusFloat( vector[ i ] ) : ScriptSetNumber( vector[ i ] );
		}
		return true;
	}
	if ( !idStr::Icmpn( name, "SET_PARM", 8 ) ) {
		idStr text;
		if ( !ReadScriptTextOperand( owner, name, text ) ) {
			return false;
		}
		if ( ScriptVectorOperand( text, vector, comparison ) ) {
			return true;
		}
		// OpenJK's server explicitly clears an unparsable parm vector.
		if ( gameLocal.isMultiplayer ) {
			vector.Zero( );
			return true;
		}
		return false;
	}
	idStr key;
	return ScriptVariable( owner, name, key ) == SCRIPT_VECTOR &&
		   ScriptVectorOperand( gameLocal.world->spawnArgs.GetString( key ), vector, comparison );
}

void idEntity::Event_TestTextVar( const char *name, int type, const char *literal ) {
	if ( type == SCRIPT_STRING ) {
		const char *actual = NULL;
		if ( !idStr::Icmpn( name, "SET_", 4 ) && ScriptReceiver( *this ) && ReadScriptTarget( *this, name, actual ) ) {
			// A cleared field compares unequal in OpenJK. A missing referenced
			// entity fails GET before either comparison.
			idThread::ReturnInt( actual ? int( *actual && !idStr::Icmp( actual, literal ) ) : -1 );
			return;
		}
		if ( const char *key = ScriptBehaviorNameKey( name ) ) {
			const idKeyValue *entry = ScriptReceiver( *this ) ? spawnArgs.FindKey( key ) : NULL;
			idThread::ReturnInt(
				entry && !entry->GetValue( ).IsEmpty( ) ? int( !idStr::Icmp( entry->GetValue( ), literal ) ) : -1 );
			return;
		}
	}
	if ( type == SCRIPT_STRING && !idStr::Icmp( name, "SET_ENEMY" ) ) {
		// Q3_GetString reads the current targetname, not the name at use time.
		// The Academy server returns failure even when Q3_Kill can use enemy.
		const idEntity *enemy  = !gameLocal.isMultiplayer && ScriptReceiver( *this ) ? ScriptEnemy( *this ) : NULL;
		const char	   *target = enemy ? jkx::ScriptTargetName( *enemy ) : NULL;
		idThread::ReturnInt( target && *target ? int( !idStr::Icmp( target, literal ) ) : -1 );
		return;
	}
	if ( type == SCRIPT_STRING && !idStr::Icmp( name, "SET_FULLNAME" ) ) {
		const idKeyValue *entry = spawnArgs.FindKey( "fullName" );
		idThread::ReturnInt( ScriptHasFullName( *this ) && entry ? int( !idStr::Icmp( entry->GetValue( ), literal ) )
																 : -1 );
		return;
	}
	idStr key;
	if ( type == SCRIPT_STRING ) {
		idThread::ReturnInt( ScriptVariable( *this, name, key ) == SCRIPT_STRING
								 ? int( !idStr::Icmp( gameLocal.world->spawnArgs.GetString( key ), literal ) )
								 : -1 );
		return;
	}
	idVec3 left;
	idVec3 right;
	if ( type != SCRIPT_VECTOR || !ReadSpatialOperand( *this, name, left, true ) ||
		 !ScriptVectorOperand( literal, right, true ) ) {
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
	idStr key;
	float milliseconds = 0.0f;
	bool  valid;
	if ( !idStr::Icmpn( name, "SET_", 4 ) ) {
		valid = ScriptReceiver( *this ) && ReadActorFloat( *this, name, milliseconds );
	} else {
		valid = ScriptVariable( *this, name, key ) == SCRIPT_FLOAT;
		if ( valid ) {
			milliseconds = gameLocal.world->spawnArgs.GetFloat( key );
		}
	}
	// A failed GET leaves the same stamped task in the queue. A concurrent
	// sequence can supply the missing value while this one waits.
	if ( !valid && ScriptReceiver( *this ) ) {
		idThread::BeginMultiFrameEvent( this, &EV_WaitForVariable );
		return;
	}
	idThread::WaitForIcarusValue( this, EV_WaitForVariable, milliseconds, valid );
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
