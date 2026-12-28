// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../OutcastRandom.h"
#include "Waypoints.h"
#include "../jk3mp/ai/FollowRoute.h"
#include "WaypointRanks.h"
#include "RoutePolicy.h"
#include "../movement/HullClearance.inl"

namespace jkx {
namespace {
struct waypoint_t {
	idVec3 feet;
	int	   radius;
	int	   first;
	int	   count;
};

struct waypointGraph_t {
	idList<waypoint_t> nodes;
	idList<int>		   edges;
	idList<int>		   costs;
	idList<int>		   ranks;

	void Clear( ) {
		nodes.Clear( );
		edges.Clear( );
		costs.Clear( );
		ranks.Clear( );
	}

	bool ReadGraph( bool allowEmpty );
};

struct storedWaypoint_t {
	idVec3 origin;
	int	   radius;
	idStr  name;
	idStr  targets[ 4 ];

	void Store( const idEntity &marker ) {
		const idDict &args		 = marker.spawnArgs;
		origin					 = marker.GetPhysics( )->GetOrigin( );
		radius					 = args.GetInt( "waypoint_radius" );
		name					 = args.GetString( "waypoint_name" );
		const char *const keys[] = { "source_target", "source_target2", "source_target3", "source_target4" };
		for ( int i = 0; i < 4; ++i ) {
			targets[ i ] = args.GetString( keys[ i ] );
		}
	}
};

bool waypointGraph_t::ReadGraph( bool allowEmpty ) {
	idStr path = gameLocal.GetMapName( );
	path.SetFileExtension( ".waypoints" );
	idFileLocal file( fileSystem->OpenFileRead( path ) );
	char		magic[ 4 ];
	int			count = 0;
	if ( static_cast<idFile *>( file ) == NULL || file->Read( magic, 4 ) != 4 || memcmp( magic, "WPG2", 4 ) ||
		 file->ReadInt( count ) != 4 || count < 0 || ( !allowEmpty && count == 0 ) || count > 4096 ||
		 file->Length( ) > ( 64 << 20 ) ) {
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
				 cost < 0 || file->Read( &edgeFlags, 1 ) != 1 ) {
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

static int CollectNearestNodes( const waypointGraph_t &graph, const idVec3 &origin, int *indices, float *distances ) {
	// CNavigator::CollectNearestNodes retains the nearest sixteen in map order on ties.
	int count = 0;
	for ( int i = 0; i < graph.nodes.Num( ); ++i ) {
		const float d = ( graph.nodes[ i ].feet - origin ).LengthSqr( );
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
	return count;
}

static void CalculatePaths( waypointGraph_t &graph, const idList<storedWaypoint_t> &markers ) {
	if ( markers.Num( ) == 0 ) {
		return;
	}
	idList<idList<int>> links;
	links.SetNum( markers.Num( ) );
	graph.nodes.SetNum( markers.Num( ) );
	for ( int i = 0; i < markers.Num( ); ++i ) {
		const storedWaypoint_t &point = markers[ i ];
		graph.nodes[ i ].feet		  = point.origin;
		graph.nodes[ i ].feet.z -= 24.0f;
		graph.nodes[ i ].radius = point.radius;
		for ( const idStr &target : point.targets ) {
			if ( target.IsEmpty( ) ) {
				continue;
			}
			for ( int j = 0; j < markers.Num( ); ++j ) {
				if ( !idStr::Icmp( target, markers[ j ].name ) ) {
					// HardConnect keeps blocked edges too. Q4 handles live
					// doors and removable obstacles during actual movement.
					links[ i ].AddUnique( j );
					links[ j ].AddUnique( i );
					break;
				}
			}
		}
	}
	for ( int i = 0; i < graph.nodes.Num( ); ++i ) {
		waypoint_t &node = graph.nodes[ i ];
		node.first		 = graph.edges.Num( );
		node.count		 = links[ i ].Num( );
		for ( int j = 0; j < node.count; ++j ) {
			const int	target = links[ i ][ j ];
			const float distance	= ( markers[ i ].origin - markers[ target ].origin ).Length( );
			const int maxDistance = idMath::INT_MAX / jkx::MAX_STORED_WAYPOINTS;
			if ( !( distance <= float( maxDistance ) ) ) {
				gameLocal.Error( "Invalid waypoint distance from %d to %d", i, target );
				return;
			}
			graph.edges.Append( target );
			graph.costs.Append( int( distance ) );
		}
	}
	graph.ranks.SetNum( graph.nodes.Num( ) * graph.nodes.Num( ) );
	for ( int i = 0; i < graph.nodes.Num( ); ++i ) {
		jkx::CalculatePathRanks( i, graph.nodes.Num( ), graph.nodes.Ptr( ), graph.edges.Ptr( ), graph.costs.Ptr( ),
								 graph.ranks.Ptr( ) + i * graph.nodes.Num( ) );
	}
}

}

static bool ClearRouteHull( const idEntity &actor, const idVec3 &start, const idVec3 &end, bool testBest ) {
	idBounds bounds = actor.GetPhysics( )->GetBounds( );
	bounds[ 0 ].z	= Min( bounds[ 0 ].z + 18.0f, bounds[ 1 ].z );
	int		mask	= ( MASK_MONSTERSOLID & ~CONTENTS_BODY ) | CONTENTS_AAS_SOLID;
	trace_t hit;
	// NAV_TestBestNode: a hull already in BOTCLIP may walk back out of it.
	// A moving Q4 trace does not test the starting contents.
	if ( gameLocal.TraceBounds( &actor, hit, start, start, bounds, mask, &actor ) ) {
		mask &= ~CONTENTS_AAS_SOLID;
		if ( !( hit.c.contents & CONTENTS_AAS_SOLID ) ||
			 gameLocal.TraceBounds( &actor, hit, start, start, bounds, mask, &actor ) ) {
			return false;
		}
	}
	gameLocal.TraceBounds( &actor, hit, start, end, bounds, mask, &actor );
	if ( hit.fraction >= 1.0f || !testBest ) {
		return hit.fraction >= 1.0f;
	}
	// Academy MP exempts saber users from the height gate. The original
	// Outcast SP release checks it for everyone (later OpenJK exempts them).
	const bool	saber  = gameLocal.isMultiplayer && actor.spawnArgs.GetBool( "saber_equipped" );
	const float height = end.z - start.z;
	if ( RouteNearEnd( hit.fraction, ( end - start ).Length( ), Max( bounds[ 1 ].x, bounds[ 1 ].y ), height, saber ) ) {
		return true;
	}
	// Keep approaching an unlocked door, but avoid pushing against the lip.
	idEntity *blocker = gameLocal.GetTraceEntity( hit );
	return blocker && blocker->IsType( idDoor::Type ) && !static_cast<idDoor *>( blocker )->IsLocked( ) &&
		   ( saber || idMath::Fabs( height ) <= 48.0f ) && ( hit.endpos - start ).LengthSqr( ) >= Square( 16.0f );
}

bool ClearRouteStep( const idAI &actor, const idVec3 &start, const idVec3 &end, bool testBest ) {
	return ClearRouteHull( actor, start, end, testBest );
}
}

namespace jk2 {
namespace {
jkx::waypointGraph_t graph;
bool				 checked;
bool				 rawPending;
bool				 combatPointsReady;

bool HasWaypointGraph( ) {
	if ( !checked ) {
		checked	   = true;
		rawPending = !graph.ReadGraph( false );
		if ( rawPending ) {
			graph.Clear( );
		}
	}
	return !rawPending && graph.nodes.Num( ) > 0;
}

static void CalculatePathsJK2( ) {
	// Rebuild from the accepted, saved markers after all entities spawn.
	// Preserve spawn order for NAV_GetStoredWaypoint's first name match.
	idList<jkx::storedWaypoint_t> markers;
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
		markers.Alloc( ).Store( *marker );
	}
	jkx::CalculatePaths( graph, markers );
}

void EnsureWaypoints( ) {
	if ( !HasWaypointGraph( ) && rawPending && !gameLocal.isMultiplayer &&
		 gameLocal.GameState( ) == GAMESTATE_ACTIVE ) {
		rawPending = false;
		CalculatePathsJK2( );
	}
}

bool Valid( int node ) {
	EnsureWaypoints( );
	return node >= 0 && node < graph.nodes.Num( );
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
	graph.Clear( );
	checked = false;
	rawPending = false;
	combatPointsReady = false;
}

bool WaypointPosition( int index, idVec3 &feet ) {
	if ( !Valid( index ) ) {
		return false;
	}
	feet = graph.nodes[ index ].feet;
	return true;
}

// NPC_BSFlee considers outgoing edges in their authored order. The first
// direction passing its own random threshold wins, even if a later edge is better.
static int FleeEdge( const jkx::waypointGraph_t &network, int index, const idVec3 &feet, const idVec3 &danger ) {
	if ( index < 0 || index >= network.nodes.Num( ) ) {
		return -1;
	}
	idVec3 dangerDir = danger - feet;
	dangerDir.Normalize( );
	const jkx::waypoint_t &node = network.nodes[ index ];
	for ( int i = 0; i < node.count; ++i ) {
		const int next	 = network.edges[ node.first + i ];
		idVec3	  runDir = network.nodes[ next ].feet - feet;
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
int FleeWaypointEdge( int index, const idVec3 &feet, const idVec3 &danger ) {
	return FleeEdge( graph, index, feet, danger );
}

static int RankedPathCost( const jkx::waypointGraph_t &graph, int start, int end ) {
	if ( !graph.nodes[ start ].count ) {
		return InfiniteWaypointCost;
	}
	int cost = 0;

	for ( int step = 0; step < graph.nodes.Num( ); ++step ) {
		if ( start == end ) {
			return cost;
		}
		const jkx::waypoint_t &node		= graph.nodes[ start ];
		int				  best	   = -1;
		int				  bestRank = idMath::INT_MAX;
		for ( int i = node.first; i < node.first + node.count; ++i ) {
			const int target = graph.edges[ i ];
			if ( target == end ) {
				best = i;
				break;
			}
			const int rank = graph.ranks[ end * graph.nodes.Num( ) + target ];
			if ( rank < 0 ) {
				return InfiniteWaypointCost;
			}
			if ( rank < bestRank ) {
				bestRank = rank;
				best	 = i;
			}
		}
		if ( best < 0 || graph.costs[ best ] < 0 || graph.costs[ best ] >= InfiniteWaypointCost - cost ) {
			return InfiniteWaypointCost;
		}
		cost += graph.costs[ best ];
		start = graph.edges[ best ];
	}
	return InfiniteWaypointCost;
}

int WaypointPathCost( int start, int end ) {
	return Valid( start ) && Valid( end ) ? RankedPathCost( graph, start, end ) : InfiniteWaypointCost;
}

int RandomWaypointEdge( int index ) {
	if ( !Valid( index ) || !graph.nodes[ index ].count ) {
		return -1;
	}
	return graph.edges[ graph.nodes[ index ].first + RandomInteger( gameLocal.random, graph.nodes[ index ].count ) ];
}

int NearestWaypoint( idActor &actor, int previous, int target ) {
	const idVec3 origin = actor.GetPhysics( )->GetOrigin( );
	if ( Valid( previous ) && target < 0 ) {
		const jkx::waypoint_t &last		= graph.nodes[ previous ];
		float			  distance = FLT_MAX;
		int				  best	   = -1;
		for ( int i = -1; i < last.count; ++i ) {
			const int	index = i < 0 ? previous : graph.edges[ last.first + i ];
			const float d	  = ( graph.nodes[ index ].feet - origin ).LengthSqr( );
			if ( d < distance && ClearPath( actor, graph.nodes[ index ].feet, true ) ) {
				best	 = index;
				distance = d;
			}
		}
		if ( best >= 0 ) {
			return best;
		}
	}
	int		  indices[ 16 ];
	float distances[ 16 ];
	const int count	   = jkx::CollectNearestNodes( graph, origin, indices, distances );
	int best	 = -1;
	int bestCost = InfiniteWaypointCost;
	for ( int i = 0; i < count; ++i ) {
		const jkx::waypoint_t &node = graph.nodes[ indices[ i ] ];
		if ( jkx::WithinNodeRadius( distances[ i ], node.feet.z - origin.z, node.radius ) ) {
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
namespace {
struct arenaNavigation_t {
	waypointGraph_t			 graph;
	idList<storedWaypoint_t> markers;
	bool					 loaded	   = false;
	bool					 pending   = false;
	int						 startTime = 0;

	failedEdge_t			failed[ 32 ];
	idEntityPtr<idEntity>	observer[ 32 ];
	idList<byte>			dirty;
	idList<rankEdge_t>		queue;
	idList<routeEndpoint_t> endpoints;

	void Clear( ) {
		for ( int i = 0; i < 32; ++i ) {
			failed[ i ]	  = failedEdge_t( );
			observer[ i ] = NULL;
		}
		dirty.Clear( );
		queue.Clear( );
		endpoints.Clear( );
		graph.Clear( );
		markers.Clear( );
		loaded	  = false;
		pending	  = false;
		startTime = 0;
	}
};

arenaNavigation_t navigation[ MAX_INSTANCES ];
idCVar g_allowNPC( "g_allowNPC", "1", CVAR_GAME | CVAR_BOOL | CVAR_SERVERINFO | CVAR_SERVERCHEAT | CVAR_CHEAT,
				   "Allow Academy multiplayer NPC navigation updates" );

static int FindClosestWaypointForPoint( idEntity &point, const waypointGraph_t &graph ) {
	const idVec3 origin = point.GetPhysics( )->GetOrigin( );
	int			 indices[ 16 ];
	float		 distances[ 16 ];
	const idVec3 offset( 0, 0, 24 );
	const int	 count = CollectNearestNodes( graph, origin - offset, indices, distances );
	// NAV_FindClosestWaypointForPoint (Point2 in MP) uses a non-client marker.
	// Its lower bound already includes step height. Never raise it again.
	const idBounds hull( idVec3( -16, -16, -6 ), idVec3( 16, 16, 32 ) );
	for ( int i = 0; i < count; ++i ) {
		const waypoint_t &node = graph.nodes[ indices[ i ] ];
		const idVec3	  end  = node.feet + offset;
		if ( WithinNodeRadius( distances[ i ], end.z - origin.z, node.radius ) ) {
			return indices[ i ];
		}
		const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( origin );
		const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, end );
		gameLocal.pvs.FreeCurrentPVS( pvs );
		if ( !visible ) {
			continue;
		}
		int		mask = CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_AAS_SOLID;
		trace_t trace;
		gameLocal.TraceBounds( &point, trace, origin, end, hull, mask, &point );
		if ( trace.fraction == 0 &&
			 gameLocal.Contents( &point, origin, NULL, mat3_identity, CONTENTS_AAS_SOLID, &point ) ) {
			mask &= ~CONTENTS_AAS_SOLID;
			gameLocal.TraceBounds( &point, trace, origin, end, hull, mask, &point );
		}
		if ( trace.fraction == 1 ) {
			return indices[ i ];
		}
	}
	return -1;
}
}

static int RouteEndpoint( const waypointGraph_t &graph, const idAI &actor, const idVec3 &feet ) {
	int				  indices[ 16 ];
	float			  distances[ 16 ];
	const int		  count = CollectNearestNodes( graph, feet, indices, distances );
	const idVec3	  offset( 0, 0, 24 );
	const pvsHandle_t pvs  = gameLocal.pvs.SetupCurrentPVS( feet + offset );
	int				  best = -1;
	for ( int i = 0; i < count; ++i ) {
		const waypoint_t &node = graph.nodes[ indices[ i ] ];
		if ( WithinNodeRadius( distances[ i ], node.feet.z - feet.z, node.radius ) ||
			 ( gameLocal.pvs.InCurrentPVS( pvs, node.feet + offset ) &&
			   ClearRouteStep( actor, feet, node.feet, false ) ) ) {
			best = indices[ i ];
			break;
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	return best;
}

static const waypointGraph_t *ArenaGraph( const idAI &actor ) {
	const int instance = actor.GetInstance( );
	if ( !gameLocal.isServer || instance < 0 || instance >= MAX_INSTANCES || navigation[ instance ].pending ) {
		return NULL;
	}
	return &navigation[ instance ].graph;
}

int SearchTargetNodeJK3MP( const idAI &actor, const idVec3 &feet ) {
	const waypointGraph_t *graph = ArenaGraph( actor );
	return graph && graph->nodes.Num( ) ? RouteEndpoint( *graph, actor, feet ) : -1;
}

int SearchNodeJK3MP( const idAI &actor ) {
	return SearchTargetNodeJK3MP( actor, actor.GetPhysics( )->GetOrigin( ) );
}

bool SearchPositionJK3MP( const idAI &actor, int index, idVec3 &feet ) {
	const waypointGraph_t *graph = ArenaGraph( actor );
	if ( !graph || index < 0 || index >= graph->nodes.Num( ) ) {
		return false;
	}
	feet = graph->nodes[ index ].feet;
	return true;
}

int FleeNeighborJK3MP( const idAI &actor, const idVec3 &danger ) {
	const waypointGraph_t *network = ArenaGraph( actor );
	return network ? jk2::FleeEdge( *network, SearchNodeJK3MP( actor ), actor.GetPhysics( )->GetOrigin( ), danger )
				   : -1;
}

int CombatRouteCostJK3MP( const idAI &actor, int start, int end ) {
	const waypointGraph_t *network = ArenaGraph( actor );
	if ( !network || start < 0 || end < 0 || start >= network->nodes.Num( ) || end >= network->nodes.Num( ) ) {
		return jk2::InfiniteWaypointCost;
	}
	return start == end ? 0 : jk2::RankedPathCost( *network, start, end );
}

int SearchNeighborJK3MP( const idAI &actor, int index ) {
	const waypointGraph_t *graph = ArenaGraph( actor );
	if ( !graph || index < 0 || index >= graph->nodes.Num( ) || !graph->nodes[ index ].count ) {
		return -1;
	}
	const waypoint_t &node = graph->nodes[ index ];
	return graph->edges[ node.first + jk2::RandomInteger( gameLocal.random, node.count ) ];
}

static void EdgeCostJK3MP( arenaNavigation_t &arena, int from, int to, int cost ) {
	waypointGraph_t	 &graph = arena.graph;
	const waypoint_t &start = graph.nodes[ from ];
	for ( int i = start.first; i < start.first + start.count; ++i ) {
		if ( graph.edges[ i ] == to ) {
			graph.costs[ i ] = cost;
			break;
		}
	}
	arena.dirty.SetNum( graph.nodes.Num( ) );
	memset( arena.dirty.Ptr( ), 1, arena.dirty.Num( ) );
}

static void RefreshRanksJK3MP( arenaNavigation_t &arena, int end ) {
	if ( !arena.dirty.Num( ) || !arena.dirty[ end ] ) {
		return;
	}
	// Recalculate only the requested destination row. Authored graphs can
	// exceed the marker limit and may even contain repeated root edges.
	waypointGraph_t &graph = arena.graph;
	const int		 count = graph.nodes.Num( );
	arena.queue.SetNum( count + graph.nodes[ end ].count );
	CalculatePathRanks( end, count, graph.nodes.Ptr( ), graph.edges.Ptr( ), graph.costs.Ptr( ),
						graph.ranks.Ptr( ) + end * count, arena.queue.Ptr( ) );
	arena.dirty[ end ] = 0;
}

void FailRouteEdgeJK3MP( idAI &actor, const idEntity *goal, int from, int to ) {
	const waypointGraph_t *graph = ArenaGraph( actor );
	if ( !graph || from < 0 || from == to || to < 0 || from >= graph->nodes.Num( ) || to >= graph->nodes.Num( ) ) {
		return;
	}
	// Off the centerline a failed dodge need not mean the edge is blocked.
	const idVec3 &start = graph->nodes[ from ].feet;
	const idVec3 &end	= graph->nodes[ to ].feet;
	idBounds	  hull	= actor.GetPhysics( )->GetBounds( );
	hull[ 0 ].z			= Min( hull[ 0 ].z + 18.0f, hull[ 1 ].z );
	trace_t trace;
	if ( !gameLocal.TraceBounds( &actor, trace, start, start, hull, CONTENTS_BODY, &actor ) &&
		 !gameLocal.TraceBounds( &actor, trace, start, end, hull, CONTENTS_BODY, &actor ) ) {
		return;
	}
	if ( goal && gameLocal.GetTraceEntity( trace ) == goal ) {
		return;
	}
	arenaNavigation_t &arena = navigation[ actor.GetInstance( ) ];
	int				   empty = -1;
	for ( int i = 0; i < 32; ++i ) {
		if ( arena.failed[ i ].Matches( from, to ) ) {
			// A second chaser takes over the hull, not the retry timer.
			arena.observer[ i ] = &actor;
			return;
		}
		if ( empty < 0 && arena.failed[ i ].from < 0 ) {
			empty = i;
		}
	}
	if ( empty >= 0 ) {
		failedEdge_t &edge = arena.failed[ empty ];
		edge.from		   = from;
		edge.to			   = to;
		edge.Delay( gameLocal.time, jk2::RandomInteger( gameLocal.random, 1001 ) );
		arena.observer[ empty ] = &actor;
		EdgeCostJK3MP( arena, from, to, jk2::InfiniteWaypointCost );
		EdgeCostJK3MP( arena, to, from, jk2::InfiniteWaypointCost );
	}
}

static void CheckFailedEdgesJK3MP( arenaNavigation_t &arena, int instance ) {
	if ( instance >= gameLocal.clip.Num( ) || !gameLocal.clip[ instance ] ) {
		return;
	}
	for ( int i = 0; i < 32; ++i ) {
		failedEdge_t &edge = arena.failed[ i ];
		if ( !edge.Due( gameLocal.time ) ) {
			continue;
		}
		idEntity		 *actor = arena.observer[ i ].GetEntity( );
		const idVec3	 &start = arena.graph.nodes[ edge.from ].feet;
		const idVec3	 &end	= arena.graph.nodes[ edge.to ].feet;
		const idVec3	  offset( 0, 0, 24 );
		const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( start + offset );
		const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, end + offset );
		gameLocal.pvs.FreeCurrentPVS( pvs );
		if ( !visible ) {
			continue;
		}
		// CheckFailedEdge uses MASK_SOLID for a living observer, and a
		// standard NPC hull including bodies after that observer dies.
		int		 mask = MASK_MONSTERSOLID | CONTENTS_AAS_SOLID;
		idBounds hull( idVec3( -15, -15, 18 ), idVec3( 15, 15, 64 ) );
		if ( actor && actor->health > 0 && actor->GetInstance( ) == instance ) {
			mask &= ~CONTENTS_BODY;
			hull		= actor->GetPhysics( )->GetBounds( );
			hull[ 0 ].z = Min( hull[ 0 ].z + 18.0f, hull[ 1 ].z );
		} else {
			actor = NULL;
		}
		trace_t trace;
		if ( gameLocal.clip[ instance ]->TraceBounds( trace, start, start, hull, mask, actor ) ) {
			continue;
		}
		if ( gameLocal.clip[ instance ]->TraceBounds( trace, start, end, hull, mask, actor ) ) {
			idEntity *hit = gameLocal.GetTraceEntity( trace );
			if ( !UnlockedDoorJK3MP( hit ) ) {
				edge.Delay( gameLocal.time, jk2::RandomInteger( gameLocal.random, 1001 ) );
				continue;
			}
		}
		const int cost = int( Min( ( end - start ).Length( ), float( jk2::InfiniteWaypointCost ) ) );
		EdgeCostJK3MP( arena, edge.from, edge.to, cost );
		EdgeCostJK3MP( arena, edge.to, edge.from, cost );
		edge				= failedEdge_t( );
		arena.observer[ i ] = NULL;
	}
}

void RememberRouteJK3MP( const idAI &actor, const arenaRoute_t &route ) {
	navigation[ actor.GetInstance( ) ].endpoints[ actor.entityNumber ] = { gameLocal.GetSpawnId( &actor ), route.from,
																		   route.fromUntil };
}

// CNavigator::RouteBlocked refuses a detour that can only return to
// our first node. The rank must decrease strictly on every later hop.
static bool RouteBlockedJK3MP( const waypointGraph_t &graph, int start, int next, int end, int limit ) {
	int previous = start;
	while ( next != end ) {
		const waypoint_t &node = graph.nodes[ next ];
		int				  best = -1;
		for ( int i = node.first; i < node.first + node.count; ++i ) {
			const int edge = graph.edges[ i ];
			if ( edge == start || edge == previous || graph.costs[ i ] >= jk2::InfiniteWaypointCost ) {
				continue;
			}
			if ( edge == end ) {
				return false;
			}
			const int rank = graph.ranks[ end * graph.nodes.Num( ) + edge ];
			if ( rank >= 0 && rank < limit ) {
				limit = rank;
				best  = edge;
			}
		}
		if ( best < 0 ) {
			return true;
		}
		previous = next;
		next	 = best;
	}
	return false;
}

// The destination rank describes travel beyond the first hop. Add the
// outgoing edge back only after picking that hop, in authored order.
static int RouteHop( const waypointGraph_t &graph, const idAI &actor, int from, int to, bool alternatives, int &total,
					 int reject = -1 ) {
	if ( alternatives && gameLocal.isMultiplayer ) {
		RefreshRanksJK3MP( navigation[ actor.GetInstance( ) ], to );
	}
	total = 0;
	if ( from == to ) {
		return from;
	}
	const waypoint_t &start = graph.nodes[ from ];
	int				  limit = jk2::InfiniteWaypointCost;
	if ( reject >= 0 ) {
		for ( int i = start.first; i < start.first + start.count; ++i ) {
			if ( graph.edges[ i ] == reject ) {
				limit = jk2::RankedPathCost( graph, from, to );
				break;
			}
		}
	}
	int best	 = -1;
	int shortest = jk2::InfiniteWaypointCost;
	for ( int i = start.first; i < start.first + start.count; ++i ) {
		const int target	= graph.edges[ i ];
		const int remaining = target == to ? 0 : jk2::RankedPathCost( graph, target, to );
		if ( target == from || remaining >= limit || ( target != to && remaining >= shortest ) ||
			 graph.costs[ i ] >= jk2::InfiniteWaypointCost - remaining ||
			 ( alternatives && ( gameLocal.isMultiplayer
									 ? RouteBlockedJK3MP( graph, from, target, to, limit )
									 : !ClearRouteStep( actor, start.feet, graph.nodes[ target ].feet, true ) ) ) ) {
			continue;
		}
		best	 = target;
		shortest = remaining;
		total	 = remaining + graph.costs[ i ];
		if ( target == to ) {
			break;
		}
	}
	return best;
}

struct routeEnds_t {
	int	  nodes[ 16 ];
	float lengths[ 16 ];
	int	  count = 0;

	void Collect( const waypointGraph_t &graph, const idEntity &actor, const idVec3 &feet, const arenaRoute_t *route ) {
		int				  indices[ 16 ];
		float			  distances[ 16 ];
		const int		  candidates = CollectNearestNodes( graph, feet, indices, distances );
		const pvsHandle_t pvs		 = gameLocal.pvs.SetupCurrentPVS( feet + idVec3( 0, 0, 24 ) );
		for ( int i = 0; i < candidates; ++i ) {
			if ( route && route->Failed( indices[ i ] ) ) {
				continue;
			}
			const waypoint_t &node = graph.nodes[ indices[ i ] ];
			if ( WithinNodeRadius( distances[ i ], node.feet.z - feet.z, node.radius ) ||
				 ( gameLocal.pvs.InCurrentPVS( pvs, node.feet + idVec3( 0, 0, 24 ) ) &&
				   ClearRouteHull( actor, feet, node.feet, false ) ) ) {
				nodes[ count ]	 = indices[ i ];
				lengths[ count ] = idMath::Sqrt( distances[ i ] );
				++count;
			}
		}
		gameLocal.pvs.FreeCurrentPVS( pvs );
	}
};

// NAV_MoveToGoal uses independent nearest nodes and one ranked hop. A
// blind flyer must not populate NAVNEW's shared chase or failed-edge cache.
bool FlightHopJK3MP( const idAI &actor, const idEntity &target, idVec3 &start, idVec3 &hop ) {
	const waypointGraph_t *graph = ArenaGraph( actor );
	if ( !graph || !graph->nodes.Num( ) || actor.GetInstance( ) != target.GetInstance( ) ) {
		return false;
	}
	const idEntity *ends[]	   = { &actor, &target };
	int				nodes[ 2 ] = { -1, -1 };
	for ( int i = 0; i < 2; ++i ) {
		const idEntity &body   = *ends[ i ];
		const idVec3	origin = body.GetPhysics( )->GetOrigin( );
		// Nodes are stored at the foot plane. Flyers retain their original
		// negative minimum Z, while player physics is based at the feet.
		const idVec3	  offset( 0, 0, -body.GetPhysics( )->GetBounds( )[ 0 ].z );
		const idVec3	  feet = origin - offset;
		int				  indices[ 16 ];
		float			  distances[ 16 ];
		const int		  count = CollectNearestNodes( *graph, feet, indices, distances );
		const pvsHandle_t pvs	= gameLocal.pvs.SetupCurrentPVS( feet + idVec3( 0, 0, 24 ) );
		for ( int j = 0; j < count; ++j ) {
			const waypoint_t &node = graph->nodes[ indices[ j ] ];
			if ( WithinNodeRadius( distances[ j ], node.feet.z - feet.z, node.radius ) ||
				 ( gameLocal.pvs.InCurrentPVS( pvs, node.feet + idVec3( 0, 0, 24 ) ) &&
				   ClearRouteHull( body, origin, node.feet + offset, false ) ) ) {
				nodes[ i ] = indices[ j ];
				break;
			}
		}
		gameLocal.pvs.FreeCurrentPVS( pvs );
		if ( nodes[ i ] < 0 ) {
			return false;
		}
	}
	int		  cost = 0;
	const int best = RouteHop( *graph, actor, nodes[ 0 ], nodes[ 1 ], false, cost );
	if ( best < 0 ) {
		return false;
	}
	const idVec3 offset( 0, 0, -actor.GetPhysics( )->GetBounds( )[ 0 ].z );
	start			 = graph->nodes[ nodes[ 0 ] ].feet + offset;
	const idVec3 end = graph->nodes[ nodes[ 1 ] ].feet + offset;
	hop = ClearRouteStep( actor, actor.GetPhysics( )->GetOrigin( ), end, true ) ? end
																				: graph->nodes[ best ].feet + offset;
	return true;
}

// GetBestPathBetweenEnts compares endpoint pairs. The closest two nodes
// may be on disconnected sides of a door, even when a longer leg works.
static int BestPathJK3MP( const waypointGraph_t &graph, const idAI &actor, const idVec3 &origin, const idVec3 &goal,
						  arenaRoute_t &route, int &total, bool alternatives, const idEntity *target ) {
	routeEnds_t starts;
	routeEnds_t ends;
	starts.Collect( graph, actor, origin, &route );
	// Temporary navigation markers use their parent's hull. A pursued
	// player or NPC tests the other endpoint with its own dimensions.
	if ( target && target->IsType( idActor::Type ) ) {
		ends.Collect( graph, *target, goal, NULL );
	} else {
		ends.Collect( graph, actor, goal, NULL );
	}
	int shortest = jk2::InfiniteWaypointCost;
	route.from	 = -1;
	route.to	 = -1;
	route.next	 = -1;
	for ( int i = 0; i < starts.count; ++i ) {
		for ( int j = 0; j < ends.count; ++j ) {
			const int from = starts.nodes[ i ];
			const int to   = ends.nodes[ j ];
			const int legs = RouteCostJK3MP( starts.lengths[ i ], ends.lengths[ j ], 0 );
			if ( legs >= shortest ) {
				break;
			}
			int path = 0;
			int hop	 = -1;
			if ( alternatives ) {
				hop = RouteHop( graph, actor, from, to, true, path, route.next );
				if ( hop < 0 ) {
					continue;
				}
			} else {
				path = jk2::RankedPathCost( graph, from, to );
			}
			if ( path < shortest - legs ) {
				shortest   = legs + path;
				route.from = from;
				route.to   = to;
				route.next = hop;
				total	   = path;
			}
		}
	}
	if ( !alternatives && route.from >= 0 ) {
		route.next = RouteHop( graph, actor, route.from, route.to, false, total );
	}
	return route.next;
}

static int HoldEndpointJK3MP( ) {
	return gameLocal.time + 500 + jk2::RandomInteger( gameLocal.random, 1001 );
}

routeResult_t FollowRouteJK3MP( const idAI &actor, const idVec3 &goal, const idEntity *target, arenaRoute_t &route,
								idVec3 &next ) {
	const waypointGraph_t *graph = ArenaGraph( actor );
	if ( !graph || !graph->nodes.Num( ) ) {
		return routeResult_t::NoGraph;
	}
	arenaNavigation_t &arena = navigation[ actor.GetInstance( ) ];
	if ( !arena.endpoints.Num( ) ) {
		arena.endpoints.SetNum( MAX_GENTITIES );
	}
	arena.endpoints[ actor.entityNumber ].Read( gameLocal.GetSpawnId( &actor ), route.from, route.fromUntil );
	routeEndpoint_t *shared = target ? &arena.endpoints[ target->entityNumber ] : NULL;
	if ( shared ) {
		shared->Read( route.target, route.to, route.toUntil );
	}
	const idVec3 origin	   = actor.GetPhysics( )->GetOrigin( );
	const bool	 alternate = cvarSystem->GetCVarBool( "d_altRoutes" );
	int			 total	   = 0;
	switch ( RouteLookupJK3MP( gameLocal.time, route.from, route.fromUntil, route.to, route.toUntil ) ) {
		case routeLookup_t::Wait:
			return routeResult_t::Blocked;
		case routeLookup_t::Cached:
			if ( route.from >= graph->nodes.Num( ) || route.to >= graph->nodes.Num( ) ) {
				return routeResult_t::Blocked;
			}
			route.next = RouteHop( *graph, actor, route.from, route.to, alternate, total );
			break;
		case routeLookup_t::Search:
			if ( BestPathJK3MP( *graph, actor, origin, goal, route, total, alternate, target ) < 0 ) {
				if ( route.from < 0 ) {
					route.fromUntil = HoldEndpointJK3MP( );
				}
				if ( route.to < 0 ) {
					route.toUntil = HoldEndpointJK3MP( );
				}
				RememberRouteJK3MP( actor, route );
				if ( shared ) {
					*shared = { route.target, route.to, route.toUntil };
				}
				return routeResult_t::Blocked;
			}
			if ( route.toUntil < gameLocal.time ) {
				route.toUntil = HoldEndpointJK3MP( );
			}
			if ( shared ) {
				*shared = { route.target, route.to, route.toUntil };
			}
			RememberRouteJK3MP( actor, route );
			break;
	}
	if ( route.next < 0 ) {
		return routeResult_t::Blocked;
	}
	next = graph->nodes[ route.next ].feet;
	if ( route.next != route.from && !ClearRouteStep( actor, origin, next, true ) ) {
		route.next = route.from;
		next	   = graph->nodes[ route.from ].feet;
	}
	return routeResult_t::Step;
}

bool WaypointRoute( const idAI &actor, const idVec3 &origin, const idVec3 &goal, idVec3 &next, int *currentNode,
					int *nextNode, int *cost ) {
	if ( currentNode ) {
		*currentNode = -1;
	}
	if ( nextNode ) {
		*nextNode = -1;
	}
	if ( cost ) {
		*cost = -1;
	}
	const waypointGraph_t *graph = NULL;
	switch ( GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) ) {
		case gameVariant_t::JK2SP:
			if ( !jk2::Valid( 0 ) ) {
				return false;
			}
			graph = &jk2::graph;
			break;
		case gameVariant_t::JK3MP:
			graph = ArenaGraph( actor );
			if ( !graph ) {
				return false;
			}
			break;
		case gameVariant_t::JK3SP:
			return WaypointRouteJK3SP( actor, origin, goal, next, currentNode, nextNode, cost );
		default:
			return false;
	}
	if ( !graph->nodes.Num( ) ) {
		return false;
	}
	int		   from;
	int		   to;
	int		   best;
	int total = 0;
	const bool alternatives = cvarSystem->GetCVarBool( "d_altRoutes" );
	if ( gameLocal.isMultiplayer ) {
		// Native AAS probes must never renew or poison a live chase.
		arenaRoute_t probe;
		best = BestPathJK3MP( *graph, actor, origin, goal, probe, total, alternatives, NULL );
		from = probe.from;
		to	 = probe.to;
	} else {
		from = RouteEndpoint( *graph, actor, origin );
		to	 = RouteEndpoint( *graph, actor, goal );
		if ( from < 0 || to < 0 ) {
			return false;
		}
		best = RouteHop( *graph, actor, from, to, alternatives, total );
	}
	if ( best < 0 ) {
		return false;
	}
	// NAV_TestBestNode falls back to our own waypoint at a blind corner.
	idVec3 step = from == to && !gameLocal.isMultiplayer ? goal : graph->nodes[ best ].feet;
	if ( !ClearRouteStep( actor, origin, step, true ) ) {
		best = from;
		step = graph->nodes[ from ].feet;
		if ( ( step - origin ).LengthSqr( ) < 1.0f || !ClearRouteStep( actor, origin, step, false ) ) {
			return false;
		}
	}
	next = step;
	if ( currentNode ) {
		*currentNode = from;
	}
	if ( nextNode ) {
		*nextNode = best;
	}
	if ( cost ) {
		*cost = total;
	}
	return true;
}

void ClearArenaWaypoints( ) {
	for ( arenaNavigation_t &arena : navigation ) {
		arena.Clear( );
	}
}

void InitArenaWaypoints( int instance ) {
	if ( instance < 0 || instance >= MAX_INSTANCES ) {
		return;
	}
	arenaNavigation_t &arena = navigation[ instance ];
	arena.Clear( );
	// G_InitGame treats a successful load with zero nodes as a complete
	// graph. A stale checksum instead schedules a rebuild after map linking.
	arena.loaded = arena.graph.ReadGraph( true );
	if ( !arena.loaded ) {
		arena.graph.Clear( );
		arena.pending	= true;
		arena.startTime = gameLocal.time;
	}
}

void FindCombatPointWaypoints( int instance ) {
	if ( instance < 0 || instance >= MAX_INSTANCES || !navigation[ instance ].loaded ) {
		return;
	}
	for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
		if ( point->GetInstance( ) == instance && point->spawnArgs.GetBool( "combat_point" ) ) {
			point->spawnArgs.SetInt( "combat_waypoint",
									 FindClosestWaypointForPoint( *point, navigation[ instance ].graph ) );
		}
	}
}

void CheckArenaPaths( ) {
	if ( !g_allowNPC.GetBool( ) ) {
		return;
	}
	for ( arenaNavigation_t &arena : navigation ) {
		if ( !arena.pending && cvarSystem->GetCVarBool( "d_altRoutes" ) ) {
			CheckFailedEdgesJK3MP( arena, int( &arena - navigation ) );
		}
		if ( !ArenaPathsDue( arena.pending, arena.startTime, gameLocal.time ) ) {
			continue;
		}
		CalculatePaths( arena.graph, arena.markers );
		arena.markers.Clear( );
		arena.pending = false;
		if ( jkx::LogEnabled( d_ai, 2 ) ) {
			gameLocal.Printf( "Academy MP instance %d built %d NPC waypoints with %d directed links\n",
							  int( &arena - navigation ), arena.graph.nodes.Num( ), arena.graph.edges.Num( ) );
		}
	}
}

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
	arenaNavigation_t *arena = NULL;
	if ( variant == gameVariant_t::JK3MP ) {
		const int instance = marker.GetInstance( );
		if ( !gameLocal.isServer || instance < 0 || instance >= MAX_INSTANCES || !navigation[ instance ].pending ) {
			marker.PostEventMS( &EV_Remove, 0 );
			return;
		}
		arena = &navigation[ instance ];
	}
	if ( variant == gameVariant_t::JK2SP && jk2::HasWaypointGraph( ) ) {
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
		if ( !NavigationNodeClearJK3( marker, origin ) ) {
			marker.PostEventMS( &EV_Remove, 0 );
			return;
		}
		trace_t		 hit;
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
	if ( arena ) {
		// Raven quietly drops excess name bindings. OpenJK expands the
		// original 64 slots to the same 512 supported by Outcast SP.
		if ( arena->markers.Num( ) < MAX_STORED_WAYPOINTS ) {
			arena->markers.Alloc( ).Store( marker );
		} else {
			gameLocal.Warning( "Too many Academy MP waypoint bindings in instance %d", marker.GetInstance( ) );
		}
		marker.PostEventMS( &EV_Remove, 0 );
	}
}
} // namespace jkx

void jk2::InitWaypoints( ) {
	if ( combatPointsReady || gameLocal.GameState( ) != GAMESTATE_ACTIVE ) {
		return;
	}
	EnsureWaypoints( );
	combatPointsReady = true;
	// CP_FindCombatPointWaypoints runs only after every marker has been
	// linked. The same binding applies to imported and rebuilt graphs.
	for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
		if ( point->spawnArgs.GetBool( "combat_point" ) ) {
			point->spawnArgs.SetInt( "combat_waypoint", jkx::FindClosestWaypointForPoint( *point, graph ) );
		}
	}
}
