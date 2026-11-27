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
idList<int>		   costs;
idList<int>		   ranks;
bool			   checked;

bool ReadGraph( ) {
	idStr path = gameLocal.GetMapName( );
	path.SetFileExtension( ".waypoints" );
	idFileLocal file( fileSystem->OpenFileRead( path ) );
	char		magic[ 4 ];
	int			count = 0;
	if ( static_cast<idFile *>( file ) == NULL || file->Read( magic, 4 ) != 4 || memcmp( magic, "WPG2", 4 ) ||
		 file->ReadInt( count ) != 4 || count < 0 || count > 4096 || file->Length( ) > ( 64 << 20 ) ) {
		return false;
	}
	if ( count * count > ( file->Length( ) - file->Tell( ) ) / 4 ) {
		return false;
	}
	nodes.SetNum( count );
	ranks.SetNum( count * count );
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
			costs.Append( cost );
		}
		int		 *rankRow  = ranks.Ptr( ) + i * count;
		const int rowBytes = count * sizeof( int );
		if ( file->Read( rankRow, rowBytes ) != rowBytes ) {
			return false;
		}
		LittleRevBytes( rankRow, sizeof( int ), count );
	}
	return file->Tell( ) == file->Length( );
}

bool Valid( int node ) {
	if ( !checked ) {
		checked = true;
		if ( !ReadGraph( ) ) {
			nodes.Clear( );
			edges.Clear( );
			costs.Clear( );
			ranks.Clear( );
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
	costs.Clear( );
	ranks.Clear( );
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

// Outcast CNavigator::GetPathCost examines edges in authored order, including
// returning immediately when an edge has no rank in the destination's row.
int WaypointPathCost( int start, int end ) {
	if ( !Valid( start ) || !Valid( end ) || !nodes[ start ].count ) {
		return InfiniteWaypointCost;
	}
	int cost = 0;

	for ( int step = 0; step < nodes.Num( ); ++step ) {
		if ( start == end ) {
			return cost;
		}
		const waypoint_t &node	   = nodes[ start ];
		int				  best	   = -1;
		int				  bestRank = idMath::INT_MAX;
		for ( int i = node.first; i < node.first + node.count; ++i ) {
			const int target = edges[ i ];
			if ( target == end ) {
				best = i;
				break;
			}
			const int rank = ranks[ end * nodes.Num( ) + target ];
			if ( rank < 0 ) {
				return InfiniteWaypointCost;
			}
			if ( rank < bestRank ) {
				bestRank = rank;
				best	 = i;
			}
		}
		if ( best < 0 || costs[ best ] < 0 || costs[ best ] >= InfiniteWaypointCost - cost ) {
			return InfiniteWaypointCost;
		}
		cost += costs[ best ];
		start = edges[ best ];
	}
	return InfiniteWaypointCost;
}

int RandomWaypointEdge( int index ) {
	if ( !Valid( index ) || !nodes[ index ].count ) {
		return -1;
	}
	return edges[ nodes[ index ].first + RandomInteger( gameLocal.random, nodes[ index ].count ) ];
}

int NearestWaypoint( idActor &actor, int previous, int target ) {
	const idVec3 origin = actor.GetPhysics( )->GetOrigin( );
	if ( Valid( previous ) && target < 0 ) {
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
	int best	 = -1;
	int bestCost = InfiniteWaypointCost;
	for ( int i = 0; i < count; ++i ) {
		const waypoint_t &node = nodes[ indices[ i ] ];
		if ( distances[ i ] < float( node.radius ) * node.radius && idMath::Fabs( node.feet.z - origin.z ) < 18.0f ) {
			return indices[ i ];
		}
		if ( ClearPath( actor, node.feet, false ) ) {
			if ( target < 0 ) {
				return indices[ i ];
			}
			const int cost = WaypointPathCost( indices[ i ], target );
			if ( cost < bestCost ) {
				bestCost = cost;
				best	 = indices[ i ];
			}
		}
	}
	return best;
}
}
