// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "SightGrid.h"

namespace jk2 {
namespace {
bool		   checked;
int			   dimensions[ 3 ];
idVec3		   origin;
idVec3		   spacing;
idList<idVec3> palette;
idList<byte>   indices;

bool LoadGrid( const char *path ) {
	idFileLocal file( fileSystem->OpenFileRead( path ) );
	if ( static_cast<idFile *>( file ) == NULL ) {
		return false;
	}
	char magic[ 4 ];
	if ( file->Read( magic, 4 ) != 4 || memcmp( magic, "STG1", 4 ) ) {
		return false;
	}
	int cells = 1;
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( file->ReadInt( dimensions[ axis ] ) != 4 || dimensions[ axis ] <= 0 ||
			 dimensions[ axis ] > 16000000 / cells || file->ReadFloat( origin[ axis ] ) != 4 ||
			 !( origin[ axis ] >= -FLT_MAX && origin[ axis ] <= FLT_MAX ) || file->ReadFloat( spacing[ axis ] ) != 4 ||
			 !( spacing[ axis ] <= FLT_MAX && spacing[ axis ] > 0 ) ) {
			return false;
		}
		cells *= dimensions[ axis ];
	}
	int count;
	if ( file->ReadInt( count ) != 4 || count < 1 || count > 65536 || file->Length( ) != 44 + 12 * count + 2 * cells ) {
		return false;
	}
	palette.SetNum( count );
	for ( int i = 0; i < count; ++i ) {
		for ( int channel = 0; channel < 3; ++channel ) {
			if ( file->ReadFloat( palette[ i ][ channel ] ) != 4 ||
				 !( palette[ i ][ channel ] >= -1 && palette[ i ][ channel ] <= 4 ) ) {
				return false;
			}
		}
	}
	indices.SetNum( cells * 2 );
	if ( file->Read( indices.Ptr( ), indices.Num( ) ) != indices.Num( ) ) {
		return false;
	}
	for ( int i = 0; i < indices.Num( ); i += 2 ) {
		if ( ( indices[ i ] | ( indices[ i + 1 ] << 8 ) ) >= count ) {
			return false;
		}
	}
	return true;
}
}

void ClearSightGrid( ) {
	checked = false;
	palette.Clear( );
	indices.Clear( );
}

float DirectedLightLevel( const idVec3 &position ) {
	if ( !checked ) {
		idStr path = gameLocal.GetMapName( );
		path.SetFileExtension( ".sightgrid" );
		checked = true;
		if ( !LoadGrid( path ) ) {
			gameLocal.Warning( "Could not load trooper sight grid %s", path.c_str( ) );
			indices.Clear( );
			palette.Clear( );
		}
	}
	if ( !indices.Num( ) ) {
		// RE_GetLighting returns white directed light when the map has no grid.
		return 1.0f;
	}
	int	   base[ 3 ];
	idVec3 fraction;
	for ( int axis = 0; axis < 3; ++axis ) {
		const float coord =
			idMath::ClampFloat( 0, dimensions[ axis ] - 1, ( position[ axis ] - origin[ axis ] ) / spacing[ axis ] );
		base[ axis ]	 = static_cast<int>( coord );
		fraction[ axis ] = coord - base[ axis ];
	}
	idVec3 colour = vec3_zero;
	float  total  = 0;
	for ( int corner = 0; corner < 8; ++corner ) {
		int	  offset = 0;
		float weight = 1;
		for ( int axis = 2; axis >= 0; --axis ) {
			const bool high = ( corner & ( 1 << axis ) ) != 0;
			offset			= offset * dimensions[ axis ] + base[ axis ] + ( high ? 1 : 0 );
			weight *= high ? fraction[ axis ] : 1 - fraction[ axis ];
		}
		if ( weight <= 0 ) {
			continue;
		}
		const idVec3 &sample = palette[ indices[ 2 * offset ] | ( indices[ 2 * offset + 1 ] << 8 ) ];
		if ( sample.x >= 0 ) {
			colour += sample * weight;
			total += weight;
		}
	}
	if ( total > 0 && total < 0.99f ) {
		colour /= total;
	}
	return Max( colour.x, Max( colour.y, colour.z ) );
}
}
