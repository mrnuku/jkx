// Copyright (C) 2026 JKX
// Retail JNV5 layout from Outcast CNavigator::Save and CNode::Save.
#ifndef Q3_CONVERTER_WAYPOINTS_H
#define Q3_CONVERTER_WAYPOINTS_H

#include "../../framework/File.h"
#include <float.h>

namespace q3converter {

// Preserve node IDs and edge order. Search and wander choose an edge by ordinal.
// ST_Commander also uses the destination node's route ranks when choosing a search home.
inline bool WriteWaypoints( const byte *bytes, int length, unsigned checksum, idFile &output ) {
	if ( !bytes || length < 524 || memcmp( bytes, "5VNJ", 4 ) ) {
		return false;
	}
	idFile_Memory input( "JNV5", reinterpret_cast<const char *>( bytes ), length );
	input.Seek( 4, FS_SEEK_SET );
	unsigned sourceChecksum = 0;
	int		 count			= 0;
	if ( input.ReadUnsignedInt( sourceChecksum ) != 4 || sourceChecksum != checksum || input.ReadInt( count ) != 4 ||
		 count < 0 || count > 4096 ) {
		return false;
	}
	if ( output.Write( "WPG2", 4 ) != 4 || output.WriteInt( count ) != 4 ) {
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		char tag[ 4 ];
		if ( input.Read( tag, 4 ) != 4 || memcmp( tag, "EDON", 4 ) ) {
			return false;
		}
		for ( int axis = 0; axis < 3; ++axis ) {
			float position = 0;
			if ( input.ReadFloat( position ) != 4 || !( position >= -FLT_MAX && position <= FLT_MAX ) ||
				 output.WriteFloat( position ) != 4 ) {
				return false;
			}
		}
		int flags  = 0;
		int id	   = 0;
		int radius = 0;
		int edges  = 0;
		if ( input.ReadInt( flags ) != 4 || input.ReadInt( id ) != 4 || id != i || input.ReadInt( radius ) != 4 ||
			 radius < 0 || input.ReadInt( edges ) != 4 || edges < 0 || edges > ( length - input.Tell( ) ) / 12 ||
			 output.WriteInt( flags ) != 4 || output.WriteInt( radius ) != 4 || output.WriteInt( edges ) != 4 ) {
			return false;
		}
		for ( int edge = 0; edge < edges; ++edge ) {
			int	 destination = 0;
			int	 cost		 = 0;
			byte attributes[ 4 ];
			if ( input.ReadInt( destination ) != 4 || destination < 0 || destination >= count ||
				 input.ReadInt( cost ) != 4 || input.Read( attributes, 4 ) != 4 ||
				 output.WriteInt( destination ) != 4 || output.WriteInt( cost ) != 4 ||
				 output.Write( attributes, 1 ) != 1 ) {
				return false;
			}
		}
		int ranks = 0;
		if ( input.ReadInt( ranks ) != 4 || ranks != count || ranks > ( length - input.Tell( ) ) / 4 ||
			 output.Write( bytes + input.Tell( ), ranks * 4 ) != ranks * 4 ||
			 input.Seek( ranks * 4, FS_SEEK_CUR ) != 0 ) {
			return false;
		}
	}
	return length - input.Tell( ) == 32 * 16;
}

}
#endif
