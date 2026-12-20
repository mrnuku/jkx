#pragma once

namespace q3converter {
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
