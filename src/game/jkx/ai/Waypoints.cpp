#include "../../Game_local.h"
#include "../OutcastRandom.h"
#include "Waypoints.h"
#include "../jk2sp/ai/WaypointRanks.h"
#include "../movement/HullClearance.inl"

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
bool			   rawPending;

bool ReadGraph( ) {
	idStr path = gameLocal.GetMapName( );
	path.SetFileExtension( ".waypoints" );
	idFileLocal file( fileSystem->OpenFileRead( path ) );
	char		magic[ 4 ];
	int			count = 0;
	if ( static_cast<idFile *>( file ) == NULL || file->Read( magic, 4 ) != 4 || memcmp( magic, "WPG2", 4 ) ||
		 file->ReadInt( count ) != 4 || count <= 0 || count > 4096 || file->Length( ) > ( 64 << 20 ) ) {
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

bool HasWaypointGraph( ) {
	if ( !checked ) {
		checked = true;
		rawPending = !ReadGraph( );
		if ( rawPending ) {
			nodes.Clear( );
			edges.Clear( );
			costs.Clear( );
			ranks.Clear( );
		}
	}
	return !rawPending && nodes.Num( ) > 0;
}

static void CalculatePaths( ) {
	// Rebuild from the accepted, saved markers after all entities spawn.
	// Preserve spawn order for NAV_GetStoredWaypoint's first name match.
	idStaticList<idEntity *, jkx::MAX_STORED_WAYPOINTS> markers;
	for ( idEntity *marker = gameLocal.spawnedEntities.Next( ); marker; marker = marker->spawnNode.Next( ) ) {
		const idDict &args = marker->spawnArgs;
		if ( marker->GetGameTitle( ) != jkx::GAME_JK2 || !args.FindKey( "waypoint_radius" ) ) {
			continue;
		}
		const char *type = args.GetString( "source_class" );
		if ( idStr::Icmp( type, "waypoint" ) && idStr::Icmp( type, "waypoint_small" ) ) {
			continue;
		}
		if ( markers.Num( ) == jkx::MAX_STORED_WAYPOINTS ) {
			gameLocal.Error( "Too many Outcast waypoints (limit %d)", jkx::MAX_STORED_WAYPOINTS );
			return;
		}
		markers.Append( marker );
	}
	if ( markers.Num( ) == 0 ) {
		return;
	}
	idList<idList<int>> links;
	links.SetNum( markers.Num( ) );
	nodes.SetNum( markers.Num( ) );
	const char *const keys[] = { "source_target", "source_target2", "source_target3", "source_target4" };
	for ( int i = 0; i < markers.Num( ); ++i ) {
		const idDict &args = markers[ i ]->spawnArgs;
		nodes[ i ].feet	   = markers[ i ]->GetPhysics( )->GetOrigin( );
		nodes[ i ].feet.z -= 24.0f;
		nodes[ i ].radius = args.GetInt( "waypoint_radius" );
		for ( const char *key : keys ) {
			const char *target = args.GetString( key );
			if ( !target[ 0 ] ) {
				continue;
			}
			for ( int j = 0; j < markers.Num( ); ++j ) {
				if ( !idStr::Icmp( target, markers[ j ]->spawnArgs.GetString( "waypoint_name" ) ) ) {
					// HardConnect keeps blocked edges too. Q4 handles live
					// doors and removable obstacles during actual movement.
					links[ i ].AddUnique( j );
					links[ j ].AddUnique( i );
					break;
				}
			}
		}
	}
	for ( int i = 0; i < nodes.Num( ); ++i ) {
		waypoint_t &node = nodes[ i ];
		node.first		 = edges.Num( );
		node.count		 = links[ i ].Num( );
		for ( int j = 0; j < node.count; ++j ) {
			const int	target = links[ i ][ j ];
			const float distance =
				( markers[ i ]->GetPhysics( )->GetOrigin( ) - markers[ target ]->GetPhysics( )->GetOrigin( ) )
					.Length( );
			const int maxDistance = idMath::INT_MAX / jkx::MAX_STORED_WAYPOINTS;
			if ( !( distance <= float( maxDistance ) ) ) {
				gameLocal.Error( "Invalid Outcast waypoint distance from %d to %d", i, target );
				return;
			}
			edges.Append( target );
			costs.Append( int( distance ) );
		}
	}
	ranks.SetNum( nodes.Num( ) * nodes.Num( ) );
	for ( int i = 0; i < nodes.Num( ); ++i ) {
		jkx::CalculatePathJK2( i, nodes.Num( ), nodes.Ptr( ), edges.Ptr( ), costs.Ptr( ),
							   ranks.Ptr( ) + i * nodes.Num( ) );
	}
}

bool Valid( int node ) {
	if ( !HasWaypointGraph( ) && rawPending && !gameLocal.isMultiplayer &&
		 gameLocal.GameState( ) == GAMESTATE_ACTIVE ) {
		rawPending = false;
		CalculatePaths( );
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
	rawPending = false;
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

namespace jkx {
static float WaypointGetRadius( idEntity &marker, gameVariant_t variant, const idVec3 &origin ) {
	const float half = WaypointHalfWidth( variant, false );
	// waypoint_testDirection steps over low ledges but stops at BOTCLIP.
	// The importer maps BOTCLIP to AAS_SOLID independently of MONSTERCLIP.
	constexpr int mask = CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_AAS_SOLID;
	static_assert( ( mask & CONTENTS_AAS_SOLID ) && !( mask & CONTENTS_BODY ) );
	const idBounds hull( idVec3( -half, -half, -24 + 18 ), idVec3( half, half, 40 ) );
	float		   minimum = 1024.0f + 1.0f;
	for ( int i = 0; i < 16; ++i ) {
		const idVec3 end = origin + idAngles( 0, ( 360.0f / 16 ) * i, 0 ).ToForward( ) * minimum;
		trace_t		 trace;
		gameLocal.TraceBounds( &marker, trace, origin, end, hull, mask, &marker );
		minimum = WaypointDistance( variant, minimum, trace.fraction );
	}
	return minimum;
}

void SpawnWaypoint( idEntity &marker, gameVariant_t variant, bool smallPoint ) {
	// NAV_StoreWaypoint retains the graph name, not a live target for Use.
	idDict	   &args = marker.spawnArgs;
	const idStr name = args.GetString( "source_targetname" );
	args.Delete( "source_targetname" );
	if ( variant == gameVariant_t::JK2SP && jk2::HasWaypointGraph( ) ) {
		// Outcast skips raw points when the authored graph was loaded.
		marker.PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int flags	 = args.GetInt( "spawnflags" );
	idVec3	  origin = marker.GetPhysics( )->GetOrigin( );
	origin.z		 = WaypointStartHeight( variant, smallPoint, flags, origin.z );
	if ( !( flags & 1 ) ) {
		const float half = WaypointHalfWidth( variant, smallPoint );
		idBounds	hull( idVec3( -half, -half, 0 ), idVec3( half, half, 64 ) );
		idVec3		feet = origin;
		feet.z -= 24.0f;
		if ( CheckInSolid( marker, feet, 24.0f, hull, MASK_DEADSOLID, true ) ) {
			hull[ 1 ].z = 40.0f;
			if ( CheckInSolid( marker, feet, 24.0f, hull, MASK_DEADSOLID, true ) ) {
				gameLocal.Warning( "Waypoint %s at %s in solid", marker.GetName( ), origin.ToString( ) );
				marker.PostEventMS( &EV_Remove, 0 );
				return;
			}
		}
		origin = feet;
		origin.z += 24.0f;
	}
	const float distance = smallPoint ? 0.0f : WaypointGetRadius( marker, variant, origin );
	if ( variant == gameVariant_t::JK3SP ) {
		// NAV::SpawnedPoint checks a medium hull irrespective of point size.
		const idBounds medium( idVec3( -20, -20, 0 ), idVec3( 20, 20, 60 ) );
		trace_t		   hit;
		if ( gameLocal.TraceBounds( &marker, hit, origin, origin + idVec3( 0, 0, 5 ), medium, MASK_MONSTERSOLID,
									&marker ) ) {
			gameLocal.Warning( "Nav point %s at %s in solid", marker.GetName( ), origin.ToString( ) );
			marker.PostEventMS( &EV_Remove, 0 );
			return;
		}
		const bool	 drop  = ( flags & 2 ) != 0;
		const idVec3 floor = origin - idVec3( 0, 0, drop ? 150.0f : 90.0f );
		gameLocal.TracePoint( &marker, hit, origin, floor, MASK_MONSTERSOLID & ~CONTENTS_BODY, &marker );
		if ( drop ) {
			origin = hit.endpos;
			origin.z += 5.0f;
		} else if ( hit.fraction == 1.0f ) {
			args.SetBool( "waypoint_floating", true );
		}
	}
	// Keep raw node data on the non-solid map marker. AAS reachabilities
	// and MP bot routes are independent of these authored NPC nodes.
	args.Set( "waypoint_name", name );
	args.SetFloat( "waypoint_radius", WaypointRadius( variant, smallPoint, distance ) );
	marker.SetOrigin( origin );
}
} // namespace jkx
