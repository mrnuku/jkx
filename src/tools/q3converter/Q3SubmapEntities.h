#pragma once

#include "Q3Entities.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace q3converter {
namespace submap {
constexpr int MAX_BYTES = 4 * 1024 * 1024 - 1; // RBSP entity lump includes the terminator.

template<class output_t> inline bool Text( output_t &out, const char *data, int length ) {
	if ( length < 0 || out.Length( ) > MAX_BYTES - length ) {
		return false;
	}
	out.Append( data, length );
	return true;
}

template<class output_t>
inline bool Pair( output_t &out, const char *key, int keyBytes, const char *value, int valueBytes ) {
	// Entity-lump tokens are spans, not C strings. Preserve literal backslashes
	// and whitespace and never turn a bare quote into a second spawn field.
	return !memchr( key, '"', keyBytes ) && !memchr( value, '"', valueBytes ) && Text( out, "\"", 1 ) &&
		   Text( out, key, keyBytes ) && Text( out, "\" \"", 3 ) && Text( out, value, valueBytes ) &&
		   Text( out, "\"\n", 2 );
}

template<class output_t> inline bool Field( output_t &out, const char *key, const char *value ) {
	return Pair( out, key, int( strlen( key ) ), value, int( strlen( value ) ) );
}

inline bool Alias( const entityView_t &child, const entityString_t &key ) {
	// HandleEntityAdjustment does not prefix secondary targets, team or script names.
	return child.Equal( key, "targetname" ) || child.Equal( key, "target" ) || child.Equal( key, "killtarget" ) ||
		   child.Equal( key, "brushparent" ) || child.Equal( key, "brushchild" ) || child.Equal( key, "enemy" ) ||
		   child.Equal( key, "ICARUSname" );
}

inline int InlineModel( const char *value, int length, int firstModel, int childModels ) {
	int model = 0;
	for ( int i = 1; i < length; ++i ) {
		const int digit = value[ i ] - '0';
		if ( digit < 0 || digit > 9 || model > ( INT32_MAX - digit ) / 10 ) {
			return -1;
		}
		model = model * 10 + digit;
	}
	if ( !model || ( childModels && model >= childModels ) || model - 1 > INT32_MAX - firstModel ) {
		return -1;
	}
	return firstModel + ( model - 1 );
}

template<class output_t>
inline bool Transform( const entityView_t &child, int index, const float offset[ 3 ], float yaw, bool arena,
					   output_t &out ) {
	float pos[ 3 ]	   = { };
	float angles[ 3 ]  = { };
	bool  found		   = false;
	bool  vectorAngles = false;
	if ( !child.Vector( index, "origin", pos, found ) || !child.Vector( index, "angles", angles, vectorAngles ) ||
		 ( !vectorAngles && !child.Scalar( index, "angle", angles[ 1 ], found ) ) ) {
		return false;
	}
	// Campaign G_SpawnSubBSPGEntityFromSpawnVars adds both offsets directly.
	// OpenJK MP rotates the child first and rounds the resulting spawn fields
	// to whole units for the VM's string parser.
	if ( arena ) {
		const float	 rotation = yaw * 0.017453292519943295769236907684886f;
		const double c		  = cos( double( rotation ) );
		const double s		  = sin( double( rotation ) );
		const float	 x		  = pos[ 0 ];
		pos[ 0 ]			  = float( x * c - pos[ 1 ] * s );
		pos[ 1 ]			  = float( x * s + pos[ 1 ] * c );
	}
	for ( int i = 0; i < 3; ++i ) {
		pos[ i ] += offset[ i ];
		if ( !bspView_t::FloatIsFinite( pos[ i ] ) ) {
			return false;
		}
	}
	angles[ 1 ] += yaw;
	if ( !bspView_t::FloatIsFinite( angles[ 1 ] ) ) {
		return false;
	}
	if ( arena ) {
		angles[ 1 ] = float( fmod( angles[ 1 ], 360.0 ) );
	}
	char		text[ 160 ];
	const char *format = arena ? "%.0f %.0f %.0f" : "%.9g %.9g %.9g";
	idStr::snPrintf( text, sizeof( text ), format, pos[ 0 ], pos[ 1 ], pos[ 2 ] );
	if ( !Field( out, "origin", text ) ) {
		return false;
	}
	if ( vectorAngles ) {
		idStr::snPrintf( text, sizeof( text ), format, angles[ 0 ], angles[ 1 ], angles[ 2 ] );
	} else {
		idStr::snPrintf( text, sizeof( text ), arena ? "%.0f" : "%.9g", angles[ 1 ] );
	}
	if ( !Field( out, vectorAngles ? "angles" : "angle", text ) ) {
		return false;
	}
	if ( arena ) {
		float direction[ 3 ] = { };
		if ( !child.Vector( index, "direction", direction, found ) ||
			 !bspView_t::FloatIsFinite( direction[ 1 ] + yaw ) ) {
			return false;
		}
		direction[ 1 ] = float( fmod( direction[ 1 ] + yaw, 360.0 ) );
		idStr::snPrintf( text, sizeof( text ), format, direction[ 0 ], direction[ 1 ], direction[ 2 ] );
		return Field( out, "direction", text );
	}
	return true;
}
}

template<class output_t>
inline bool AppendSubmapEntities( const entityView_t &child, const float origin[ 3 ], float yaw, bool arena,
								  int instance, const char *teamFilter, int firstModel, output_t &output,
								  int childModels = 0 ) {
	const entityString_t *world = child.Find( 0, "classname" );
	if ( !world || !child.Equal( *world, "worldspawn" ) || !origin || !bspView_t::FloatIsFinite( yaw ) ||
		 ( arena && instance <= 0 ) || firstModel < 1 || childModels < 0 || output.Length( ) > submap::MAX_BYTES ) {
		return false;
	}
	char prefix[ 16 ];
	idStr::snPrintf( prefix, sizeof( prefix ), "%d-", instance );
	for ( int i = 1; i < child.Count( ); ++i ) {
		// G_SpawnSubBSPGEntityFromSpawnVars rejects notsingle before applying
		// offsets. Difficulty exclusions remain on the child for runtime skill selection.
		const entityString_t *notSingle = arena ? NULL : child.Find( i, "notsingle" );
		if ( notSingle ) {
			char token[ 1024 ];
			if ( !child.CopyString( *notSingle, token, sizeof( token ) ) ) {
				return false;
			}
			if ( atoi( token ) != 0 ) {
				continue;
			}
		}
		const entityRecord_t &record = *child.Entity( i );
		if ( !submap::Text( output, "{\n", 2 ) ) {
			return false;
		}
		for ( int j = 0; j < record.pairCount; ++j ) {
			const entityPair_t	 &pair = *child.Pair( i, j );
			const entityString_t &key  = pair.key;
			if ( child.Equal( key, "classname" ) &&
				 ( child.Equal( pair.value, "misc_bsp" ) || child.Equal( pair.value, "worldspawn" ) ) ) {
				return false;
			}
			if ( child.Equal( key, "origin" ) || child.Equal( key, "angle" ) || child.Equal( key, "angles" ) ||
				 child.Equal( key, "jkx_submap_team" ) ||
				 ( arena && ( child.Equal( key, "direction" ) || child.Equal( key, "BSPInstanceID" ) ) ) ) {
				continue;
			}
			const char *value  = child.StringData( pair.value );
			int			length = pair.value.length;
			char		adjusted[ 64 ]; // Raven MAX_QPATH includes the instance prefix and terminator.
			if ( child.Equal( key, "model" ) && length && value[ 0 ] == '*' ) {
				const int model = submap::InlineModel( value, length, firstModel, childModels );
				if ( model < 0 ) {
					return false;
				}
				length = idStr::snPrintf( adjusted, sizeof( adjusted ), "*%d", model );
				value  = adjusted;
			} else if ( arena && submap::Alias( child, key ) && !child.Equal( pair.value, "novalue" ) ) {
				const int prefixBytes = int( strlen( prefix ) );
				const int remaining	  = int( sizeof( adjusted ) ) - 1 - prefixBytes;
				if ( length > remaining ) {
					length = remaining;
				}
				memcpy( adjusted, prefix, prefixBytes );
				memcpy( adjusted + prefixBytes, value, length );
				length += prefixBytes;
				value = adjusted;
			}
			if ( !submap::Pair( output, child.StringData( key ), key.length, value, length ) ) {
				return false;
			}
		}
		if ( !submap::Transform( child, i, origin, yaw, arena, output ) ||
			 ( arena && ( !submap::Field( output, "BSPInstanceID", prefix ) ||
						  !submap::Field( output, "jkx_submap_team", teamFilter ? teamFilter : "" ) ) ) ||
			 !submap::Text( output, "}\n", 2 ) ) {
			return false;
		}
	}
	return true;
}
}
