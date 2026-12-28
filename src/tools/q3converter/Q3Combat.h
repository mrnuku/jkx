// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {
// Append after existing aliases so refreshing a rig preserves saved animation indices.
template<int N>
inline bool BindJediPoses( idStr &output, int modelStart, const idDict &library, const char *const ( &clips )[ N ] ) {
	for ( const char *name : clips ) {
		if ( output.Find( va( "\nanim %s ", name ), false, modelStart ) >= 0 ) {
			continue;
		}
		const char *path = library.GetString( name );
		if ( !*path ) {
			continue;
		}
		if ( fileSystem->ReadFile( path, NULL ) <= 0 ) {
			common->Warning( "jkxQ3Convert: missing %s animation %s", name, path );
			return false;
		}
		output += va( "anim %s \"%s\"\n", name, path );
	}
	return true;
}

inline bool BindJediReactions( idStr &output, int modelStart, const idDict &library, bool duelist ) {
	const char *const support[] = { "BOTH_KNOCKDOWN1", "BOTH_KNOCKDOWN3", "BOTH_KNOCKDOWN4",
									"BOTH_GETUP1",	   "BOTH_GETUP3",	  "BOTH_GETUP4" };
	const char *const evasion[] = { "BOTH_DODGE_FL",
									"BOTH_DODGE_FR",
									"BOTH_DODGE_BL",
									"BOTH_DODGE_BR",
									"BOTH_DODGE_L",
									"BOTH_DODGE_R",
									"BOTH_CEILING_CLING",
									"BOTH_CEILING_DROP",
									"BOTH_WALL_RUN_LEFT",
									"BOTH_WALL_RUN_RIGHT",
									"BOTH_WALL_FLIP_LEFT",
									"BOTH_WALL_FLIP_RIGHT",
									"BOTH_WALL_RUN_LEFT_STOP",
									"BOTH_WALL_RUN_RIGHT_STOP",
									"BOTH_WALL_RUN_LEFT_FLIP",
									"BOTH_WALL_RUN_RIGHT_FLIP",
									"BOTH_ARIAL_LEFT",
									"BOTH_ARIAL_RIGHT",
									"BOTH_CARTWHEEL_LEFT",
									"BOTH_CARTWHEEL_RIGHT",
									"BOTH_BUTTERFLY_LEFT",
									"BOTH_BUTTERFLY_RIGHT" };
	return BindJediPoses( output, modelStart, library, support ) &&
		   ( !duelist || BindJediPoses( output, modelStart, library, evasion ) );
}

// Append only clips present in this model's own bank. Keep the existing
// command-bearing aliases and their indices intact on a declaration refresh.
inline bool BindCombatPoses( idStr &output, int modelStart, const idDict &library ) {
	for ( int i = 0; i < library.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = library.GetKeyVal( i );
		const idStr		 &name	= entry->GetKey( );
		if ( name.Icmpn( "BOTH_PAIN", 9 ) && name.Icmpn( "BOTH_DEATH", 10 ) && name.Icmpn( "BOTH_FALLDEATH", 14 ) &&
			 name.Icmp( "BOTH_STUMBLEDEATH1" ) && name.Icmp( "BOTH_LYINGDEATH1" ) ) {
			continue;
		}
		if ( output.Find( va( "\nanim %s ", name.c_str( ) ), false, modelStart ) >= 0 ) {
			continue;
		}
		const idStr &path = entry->GetValue( );
		if ( fileSystem->ReadFile( path, NULL ) <= 0 ) {
			common->Warning( "jkxQ3Convert: missing %s animation %s", name.c_str( ), path.c_str( ) );
			return false;
		}
		output += va( "anim %s \"%s\"\n", name.c_str( ), path.c_str( ) );
	}
	return true;
}
}
