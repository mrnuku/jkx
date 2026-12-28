// Copyright (C) 2026 JKX
#include "src/game/jkx/script/Variable.h"

static constexpr bool X5VariableKeys( ) {
	char encoded[ 129 ] = { };
	return jkx::ScriptVariableKey( "A", encoded ) && encoded[ 0 ] == '4' && encoded[ 1 ] == '1' &&
		   jkx::ScriptVariableKey( "a", encoded ) && encoded[ 0 ] == '6' && encoded[ 1 ] == '1' && !encoded[ 2 ] &&
		   jkx::ScriptVariableKey( "_1", encoded ) && !jkx::ScriptVariableKey( "1_", encoded ) &&
		   !jkx::ScriptVariableKey( "", encoded ) && !jkx::ScriptVariableKey( "A/B", encoded ) &&
		   jkx::ScriptVariableKey( "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789__", encoded ) &&
		   encoded[ 127 ] == 'f' && !encoded[ 128 ] &&
		   !jkx::ScriptVariableKey( "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789___", encoded );
}

static_assert( X5VariableKeys( ) );
static_assert( jkx::CanDeclareVariable( 32 ) && !jkx::CanDeclareVariable( 33 ) );
static_assert( jkx::ScriptParameterSlot( "1" ) == 1 && jkx::ScriptParameterSlot( "16" ) == 16 );
static_assert( jkx::ScriptParameterSlot( "0" ) == 0 && jkx::ScriptParameterSlot( "17" ) == 0 );
static_assert( !jkx::ScriptParameterSlot( "1x" ) && !jkx::ScriptParameterSlot( "01" ) );
static_assert( !jkx::ScriptParameterSlot( "" ) && !jkx::ScriptParameterSlot( "100" ) );
