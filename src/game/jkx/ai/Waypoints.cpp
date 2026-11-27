#include "../../Game_local.h"
#include "../OutcastRandom.h"
#include "Waypoints.h"

namespace jk2 {
namespace {
struct waypoint_t {
	idVec3 feet;
	int	   radius;
	int	   first;
	int	   count;
};

idList<waypoint_t> nodes;
idList<int>		   edges;
bool			   checked;

bool ReadGraph( ) {
	idStr path = gameLocal.GetMapName( );
	path.SetFileExtension( ".waypoints" );
	idFileLocal file( fileSystem->OpenFileRead( path ) );
	char		magic[ 4 ];
	int			count = 0;
	if ( static_cast<idFile *>( file ) == NULL || file->Read( magic, 4 ) != 4 || memcmp( magic, "WPG1", 4 ) ||
		 file->ReadInt( count ) != 4 || count < 0 || count > 4096 || file->Length( ) > ( 64 << 20 ) ) {
		return false;
	}
	nodes.SetNum( count );
	for ( int i = 0; i < count; ++i ) {
		waypoint_t &node = nodes[ i ];
		for ( int axis = 0; axis < 3; ++axis ) {
			float value = 0;
			if ( file->ReadFloat( value ) != 4 || !( value >= -FLT_MAX && value <= FLT_MAX ) ) {
				return false;
			}
			node.feet[ axis ] = value;
		}
		// Outcast's humanoid origin is 24 units above its feet.
		node.feet.z -= 24.0f;
		int flags = 0;
		if ( file->ReadInt( flags ) != 4 || file->ReadInt( node.radius ) != 4 || node.radius < 0 ||
			 file->ReadInt( node.count ) != 4 || node.count < 0 ||
			 node.count > ( file->Length( ) - file->Tell( ) ) / 9 ) {
			return false;
		}
		node.first = edges.Num( );
		for ( int j = 0; j < node.count; ++j ) {
			int	 target	   = 0;
			int	 cost	   = 0;
			byte edgeFlags = 0;
			if ( file->ReadInt( target ) != 4 || target < 0 || target >= count || file->ReadInt( cost ) != 4 ||
				 file->Read( &edgeFlags, 1 ) != 1 ) {
				return false;
			}
			edges.Append( target );
		}
	}
	return file->Tell( ) == file->Length( );
}

bool Valid( int node ) {
	if ( !checked ) {
		checked = true;
		if ( !ReadGraph( ) ) {
			nodes.Clear( );
			edges.Clear( );
			gameLocal.Warning( "Could not read Outcast waypoint graph for %s", gameLocal.GetMapName( ) );
		}
	}
	return node >= 0 && node < nodes.Num( );
}

bool ClearPath( idActor &actor, const idVec3 &end, bool bodies ) {
	const idVec3	  start	  = actor.GetPhysics( )->GetOrigin( );
	const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( start );
	const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, end );
	gameLocal.pvs.FreeCurrentPVS( pvs );
	if ( !visible ) {
		return false;
	}
	idBounds bounds = actor.GetPhysics( )->GetBounds( );
	bounds[ 0 ].z	= Min( bounds[ 0 ].z + 18.0f, bounds[ 1 ].z );
	trace_t hit;
	gameLocal.TraceBounds( &actor, hit, start, end, bounds,
						   bodies ? MASK_MONSTERSOLID : MASK_MONSTERSOLID & ~CONTENTS_BODY, &actor );
	return hit.fraction >= 1.0f;
}
}

void ClearWaypoints( ) {
	nodes.Clear( );
	edges.Clear( );
	checked = false;
}

bool WaypointPosition( int index, idVec3 &feet ) {
	if ( !Valid( index ) ) {
		return false;
	}
	feet = nodes[ index ].feet;
	return true;
}

// NPC_BSFlee considers outgoing edges in their authored order. The first
// direction passing its own random threshold wins, even if a later edge is better.
int FleeWaypointEdge( int index, const idVec3 &feet, const idVec3 &danger ) {
	if ( !Valid( index ) ) {
		return -1;
	}
	idVec3 dangerDir = danger - feet;
	dangerDir.Normalize( );
	const waypoint_t &node = nodes[ index ];
	for ( int i = 0; i < node.count; ++i ) {
		const int next	 = edges[ node.first + i ];
		idVec3	  runDir = nodes[ next ].feet - feet;
		runDir.Normalize( );
		const float threshold = RandomInteger( gameLocal.random, 32768 ) * ( 0.5f / 32768.0f );
		if ( runDir * dangerDir <= threshold ) {
			return next;
		}
	}
	return -1;
}

int RandomWaypointEdge( int index ) {
	if ( !Valid( index ) || !nodes[ index ].count ) {
		return -1;
	}
	return edges[ nodes[ index ].first + RandomInteger( gameLocal.random, nodes[ index ].count ) ];
}

int NearestWaypoint( idActor &actor, int previous ) {
	const idVec3 origin = actor.GetPhysics( )->GetOrigin( );
	if ( Valid( previous ) ) {
		const waypoint_t &last	   = nodes[ previous ];
		float			  distance = FLT_MAX;
		int				  best	   = -1;
		for ( int i = -1; i < last.count; ++i ) {
			const int	index = i < 0 ? previous : edges[ last.first + i ];
			const float d	  = ( nodes[ index ].feet - origin ).LengthSqr( );
			if ( d < distance && ClearPath( actor, nodes[ index ].feet, true ) ) {
				best	 = index;
				distance = d;
			}
		}
		if ( best >= 0 ) {
			return best;
		}
	}
	// CNavigator::CollectNearestNodes retains the nearest sixteen in map order on ties.
	int	  indices[ 16 ];
	float distances[ 16 ];
	int	  count = 0;
	for ( int i = 0; i < nodes.Num( ); ++i ) {
		const float d = ( nodes[ i ].feet - origin ).LengthSqr( );
		if ( d > 512.0f * 512.0f ) {
			continue;
		}
		int slot = count;
		while ( slot > 0 && d < distances[ slot - 1 ] ) {
			if ( slot < 16 ) {
				indices[ slot ]	  = indices[ slot - 1 ];
				distances[ slot ] = distances[ slot - 1 ];
			}
			--slot;
		}
		if ( slot < 16 ) {
			indices[ slot ]	  = i;
			distances[ slot ] = d;
			count			  = Min( count + 1, 16 );
		}
	}
	for ( int i = 0; i < count; ++i ) {
		const waypoint_t &node = nodes[ indices[ i ] ];
		if ( ( distances[ i ] < float( node.radius ) * node.radius &&
			   idMath::Fabs( node.feet.z - origin.z ) < 18.0f ) ||
			 ClearPath( actor, node.feet, false ) ) {
			return indices[ i ];
		}
	}
	return -1;
}
}
