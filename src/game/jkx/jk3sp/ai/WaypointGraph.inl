// Copyright (C) 2026 JKX
#include "WaypointPolicy.h"
#include "../../ai/RoutePolicy.h"

namespace jkx {
static_assert( ENTITYNUM_MAX_NORMAL == WAYPOINT_ENTITY_LIMIT_JK3 );

struct wayEdgeJK3_t {
	int	 to;
	bool jump;
	bool designed;
	bool large;
	bool first;
};

struct wayNodeJK3_t {
	int					 handle;
	int					 spawnId;
	int					 region;
	idVec3				 point;
	idVec3				 feet;
	float				 radius;
	bool				 waypoint;
	bool				 floating;
	idList<wayEdgeJK3_t> edges;
};

static idList<wayNodeJK3_t> wayNodes;
static bool					wayNodesReady;
static bool					wayEdgesReady;

struct dangerEdgeJK3_t {
	int	  a;
	int	  b;
	float level;

	bool Matches( int from, int to ) const {
		return ( a == from && b == to ) || ( a == to && b == from );
	}
};

struct routeAlertsJK3_t {
	int				spawnId;
	dangerEdgeJK3_t edges[ 10 ];
};

static idList<routeAlertsJK3_t> routeAlerts;
static int						lastDecay;

void ClearWaypointsJK3( ) {
	wayNodes.Clear( );
	wayEdgesReady = false;
	routeAlerts.Clear( );
	lastDecay	  = 0;
	wayNodesReady = false;
}

static int EdgeAcrossJK3( int from, int to ) {
	if ( from >= 0 ) {
		const idList<wayEdgeJK3_t> &edges = wayNodes[ from ].edges;
		for ( int i = 0; i < edges.Num( ); ++i ) {
			if ( edges[ i ].to == to ) {
				return i;
			}
		}
	}
	return -1;
}

static void ConnectNodesJK3( int from, int to, bool jump, bool designed ) {
	// Raven's graph connects both ways. A later targetJump upgrades an
	// existing link, even when it was first inserted by the other node.
	if ( from == to ) {
		return;
	}
	for ( int direction = 0; direction < 2; ++direction ) {
		const int a	   = direction ? to : from;
		const int b	   = direction ? from : to;
		const int edge = EdgeAcrossJK3( a, b );
		if ( edge < 0 ) {
			const wayEdgeJK3_t link = { b, jump, designed, false, direction == 0 };
			wayNodes[ a ].edges.Append( link );
		} else {
			wayNodes[ a ].edges[ edge ].jump |= jump;
			wayNodes[ a ].edges[ edge ].designed |= designed;
		}
	}
}

static void AutoConnectNodeJK3( int from ) {
	const wayNodeJK3_t &node			 = wayNodes[ from ];
	const pvsHandle_t	pvs				 = gameLocal.pvs.SetupCurrentPVS( node.point );
	int					closest[ 4 ]	 = { -1, -1, -1, -1 };
	float				costs[ 4 ]		 = { };
	int					worst			 = 0;
	int					nonWaypointCount = 0;
	for ( int i = 0; i < wayNodes.Num( ); ++i ) {
		if ( i == from || EdgeAcrossJK3( from, i ) >= 0 ) {
			continue;
		}
		const wayNodeJK3_t &other = wayNodes[ i ];
		const idVec3		delta = other.point - node.point;
		const float			cost  = delta.Length( );
		if ( !AutoConnectJK3( delta.z, cost, !other.waypoint, nonWaypointCount ) ||
			 ( closest[ worst ] >= 0 && costs[ worst ] < cost ) || !gameLocal.pvs.InCurrentPVS( pvs, other.point ) ) {
			continue;
		}
		closest[ worst ] = i;
		costs[ worst ]	 = cost;
		for ( int j = 0; j < 4; ++j ) {
			if ( closest[ j ] < 0 ) {
				worst = j;
				break;
			}
			if ( costs[ j ] > costs[ worst ] ) {
				worst = j;
			}
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	for ( int i = 0; i < 4 && closest[ i ] >= 0; ++i ) {
		ConnectNodesJK3( from, closest[ i ], false, false );
	}
}

static bool RouteHullFitsJK3( const idEntity &marker, const wayNodeJK3_t &a, const wayNodeJK3_t &b, bool large ) {
	const float radius = large ? 60.0f : 20.0f;
	if ( ( a.waypoint && a.radius < radius ) || ( b.waypoint && b.radius < radius ) ) {
		return false;
	}
	const idBounds bounds( idVec3( -radius, -radius, 0 ), idVec3( radius, radius, large ? 120.0f : 60.0f ) );
	trace_t		   hit;
	gameLocal.TraceBounds( &marker, hit, a.point, b.point, bounds,
						   CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_AAS_SOLID, &marker );
	// A door or breakable can change after bootstrap. Recheck against the
	// actor's actual bounds when it enters that link, not the initial state.
	return hit.fraction == 1.0f || ( hit.c.entityNum >= 0 && hit.c.entityNum < ENTITYNUM_WORLD );
}

static void BuildRegionsJK3( ) {
	// InSameRegion asks about connectivity without an actor. A jump or
	// flying link can join regions even if the eventual walker can't use it.
	// Reserve zero for islands. Dynamic clearance is checked at traversal.
	idList<int> open;
	int			region = 0;
	for ( int i = 0; i < wayNodes.Num( ); ++i ) {
		if ( wayNodes[ i ].region || !wayNodes[ i ].edges.Num( ) ) {
			continue;
		}
		wayNodes[ i ].region = ++region;
		open.SetNum( 0, false );
		open.Append( i );
		for ( int j = 0; j < open.Num( ); ++j ) {
			const wayNodeJK3_t &current = wayNodes[ open[ j ] ];
			for ( int k = 0; k < current.edges.Num( ); ++k ) {
				const int target = current.edges[ k ].to;
				if ( !wayNodes[ target ].region ) {
					wayNodes[ target ].region = region;
					open.Append( target );
				}
			}
		}
	}
	wayEdgesReady = region > 0;
}

static void BuildWaypointsJK3( ) {
	if ( wayNodesReady || gameLocal.isMultiplayer || gameLocal.GameState( ) != GAMESTATE_ACTIVE ) {
		return;
	}
	wayNodesReady = true;
	idList<idEntity *> markers;
	for ( idEntity *marker = gameLocal.spawnedEntities.Next( ); marker; marker = marker->spawnNode.Next( ) ) {
		const idDict &args = marker->spawnArgs;
		if ( marker->GetGameTitle( ) != GAME_JK3 || idStr::Icmp( marker->GetEntityDefName( ), "info_map_marker" ) ||
			 args.GetBool( "waypoint_blocked" ) ||
			 !( args.FindKey( "waypoint_radius" ) || args.GetInt( "navgoal_half_width" ) == 16 ||
				args.GetBool( "combat_point" ) ) ) {
			continue;
		}
		// The importer emits ordinary points separately from script runners.
		// Restore source order before linking duplicate names or drawing a branch.
		const int source = args.GetInt( "q3_source_entity" );
		int		  slot	 = markers.Num( );
		while ( slot > 0 && source < markers[ slot - 1 ]->spawnArgs.GetInt( "q3_source_entity" ) ) {
			--slot;
		}
		markers.Insert( marker, slot );
	}
	wayNodes.SetNum( markers.Num( ) );
	for ( int i = 0; i < markers.Num( ); ++i ) {
		idEntity	 &marker = *markers[ i ];
		const idDict &args	 = marker.spawnArgs;
		wayNodeJK3_t &node	 = wayNodes[ i ];
		node.handle			 = WaypointHandleJK3( marker.entityNumber );
		node.spawnId		 = gameLocal.GetSpawnId( &marker );
		node.region			 = 0;
		node.point			 = marker.GetPhysics( )->GetOrigin( );
		node.waypoint		 = args.FindKey( "waypoint_radius" ) != NULL;
		if ( !node.waypoint && !args.GetBool( "combat_point" ) ) {
			// A navgoal's script tag is raised independently of its graph point.
			node.point = args.GetVector( "origin" );
		}
		node.radius			 = args.GetFloat( node.waypoint ? "waypoint_radius" : "navgoal_radius" );
		trace_t floor;
		gameLocal.TracePoint( &marker, floor, node.point, node.point - idVec3( 0, 0, 90 ),
							  CONTENTS_SOLID | CONTENTS_MONSTERCLIP, &marker );
		node.floating = args.GetBool( "waypoint_floating" ) ||
						( !node.waypoint && !args.GetBool( "combat_point" ) && floor.fraction >= 1.0f );
		node.feet	  = floor.fraction < 1.0f ? floor.endpos : node.point;
	}
	const char *const keys[] = { "source_target", "source_target2", "source_target3", "source_target4",
								 "source_targetJump" };
	for ( int i = 0; i < markers.Num( ); ++i ) {
		const idDict &args = markers[ i ]->spawnArgs;
		for ( int slot = 0; slot < 5; ++slot ) {
			const char *target = args.GetString( keys[ slot ] );
			if ( !target[ 0 ] ) {
				continue;
			}
			for ( int j = 0; j < markers.Num( ); ++j ) {
				if ( !idStr::Icmp( markers[ j ]->spawnArgs.GetString( "waypoint_name" ), target ) ) {
					ConnectNodesJK3( i, j, slot == 4, true );
				}
			}
		}
		if ( !wayNodes[ i ].waypoint && !( args.GetInt( "spawnflags" ) & 4 ) ) {
			AutoConnectNodeJK3( i );
		}
	}
	// Raven's third pass tests large, then medium. A designer jump is
	// tested by the jump controller instead of a straight-line sweep.
	for ( int i = 0; i < wayNodes.Num( ); ++i ) {
		wayNodeJK3_t &node = wayNodes[ i ];
		for ( int j = node.edges.Num( ) - 1; j >= 0; --j ) {
			wayEdgeJK3_t &edge = node.edges[ j ];
			if ( edge.to < i ) {
				continue;
			}
			wayNodeJK3_t &other	  = wayNodes[ edge.to ];
			const int	  reverse = EdgeAcrossJK3( edge.to, i );
			edge.large			  = edge.jump || RouteHullFitsJK3( *markers[ i ], node, other, true );
			if ( !edge.large && !RouteHullFitsJK3( *markers[ i ], node, other, false ) ) {
				other.edges.RemoveIndex( reverse );
				node.edges.RemoveIndex( j );
			} else {
				other.edges[ reverse ].large = edge.large;
			}
		}
	}
	BuildRegionsJK3( );
}

static int NodeIndexJK3( int handle ) {
	const int slot = WaypointEntityJK3( handle );
	if ( slot < 0 || !gameLocal.entities[ slot ] ) {
		return -1;
	}
	BuildWaypointsJK3( );
	const int spawnId = gameLocal.GetSpawnId( gameLocal.entities[ slot ] );
	for ( int i = 0; i < wayNodes.Num( ); ++i ) {
		if ( wayNodes[ i ].spawnId == spawnId ) {
			return i;
		}
	}
	return -1;
}

static bool LiveNodeJK3( const wayNodeJK3_t &node ) {
	const int slot = WaypointEntityJK3( node.handle );
	return slot >= 0 && gameLocal.entities[ slot ] &&
		   gameLocal.GetSpawnId( gameLocal.entities[ slot ] ) == node.spawnId;
}

static int NearestEdgeJK3( const idAI &actor, const idVec3 &source, bool flying, int *otherEnd ) {
	int	  nearest = -1;
	float best	  = FLT_MAX;
	for ( int i = 0; i < wayNodes.Num( ); ++i ) {
		const wayNodeJK3_t &a = wayNodes[ i ];
		if ( !LiveNodeJK3( a ) ) {
			continue;
		}
		for ( int j = 0; j < a.edges.Num( ); ++j ) {
			const wayEdgeJK3_t &edge = a.edges[ j ];
			const wayNodeJK3_t &b	 = wayNodes[ edge.to ];
			if ( !edge.first || !LiveNodeJK3( b ) ) {
				continue;
			}
			// Phase II ranks the midpoint, then tests visibility at the
			// perpendicular projection strictly inside the segment.
			const idVec3 delta = ( a.point + b.point ) * 0.5f - source;
			const float	 cost  = NodeDistanceJK3( delta.LengthSqr( ), flying ? 0 : delta.z, false, false );
			if ( cost < 0 || cost >= best ) {
				continue;
			}
			const idVec3 line	= b.point - a.point;
			const float	 length = line.LengthSqr( );
			const float	 along	= length > 0 ? ( ( source - a.point ) * line ) / length : 0;
			trace_t		 hit;
			if ( !InsideEdgeJK3( along ) ||
				 gameLocal.TracePoint( &actor, hit, source, a.point + along * line,
									   CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_AAS_SOLID, &actor ) ) {
				continue;
			}
			// GetNodePosition and InSameRegion use endpoint A for an edge.
			// Keep the other endpoint only for FindPath's random choice.
			nearest = a.handle;
			if ( otherEnd ) {
				*otherEnd = edge.to;
			}
			best = cost;
		}
	}
	return nearest;
}

static int NearestWaypointJK3( const idAI &actor, int previous, const idVec3 &feet, bool flying, int goal = -1,
							   int *otherEnd = NULL ) {
	BuildWaypointsJK3( );
	if ( !wayEdgesReady ) {
		return -1;
	}
	const int	 last	 = NodeIndexJK3( previous );
	const int	 lastRegion = last >= 0 ? wayNodes[ last ].region : -1;
	const int	 goalRegion = goal >= 0 ? wayNodes[ goal ].region : -1;
	const idVec3 source	 = feet + idVec3( 0, 0, 24 );
	int			 nearest = -1;
	float		 best	 = FLT_MAX;
	for ( int i = 0; i < wayNodes.Num( ); ++i ) {
		const wayNodeJK3_t &node = wayNodes[ i ];
		if ( node.floating && !flying ) {
			continue;
		}
		const idVec3 delta	  = node.point - source;
		const float	 distance = delta.LengthSqr( );
		const float	 cost	  = NodeDistanceJK3( distance, flying ? 0 : delta.z, !node.region,
												 last >= 0 && last != i && EdgeAcrossJK3( last, i ) < 0 );
		const float	 ranked	  = cost + RegionBiasJK3( node.region, lastRegion, goalRegion );
		if ( cost < 0 || ranked >= best || !LiveNodeJK3( node ) ) {
			continue;
		}
		trace_t hit;
		if ( distance >= Square( node.radius ) &&
			 gameLocal.TracePoint( &actor, hit, source, node.point,
								   CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_AAS_SOLID, &actor ) ) {
			continue;
		}
		nearest = node.handle;
		best	= ranked;
	}
	return nearest >= 0 ? nearest : NearestEdgeJK3( actor, source, flying, otherEnd );
}

bool InSameRegionJK3( const idAI &actor, const idVec3 &target ) {
	BuildWaypointsJK3( );
	// NAV::InSameRegion only requires valid endpoints when regions exist.
	if ( !wayEdgesReady ) {
		return true;
	}
	const int start = NodeIndexJK3( NearestWaypointJK3( actor, -1, actor.GetPhysics( )->GetOrigin( ), false ) );
	const int goal	= NodeIndexJK3( NearestWaypointJK3( actor, -1, target, false ) );
	return start >= 0 && goal >= 0 &&
		   ( start == goal || ( wayNodes[ start ].region && wayNodes[ start ].region == wayNodes[ goal ].region ) );
}

void UpdateCampaignRoutes( ) {
	if ( gameLocal.GameState( ) != GAMESTATE_ACTIVE ) {
		return;
	}
	if ( gameLocal.gameTitle == GAME_JK2 ) {
		jk2::InitWaypoints( );
	} else if ( gameLocal.gameTitle == GAME_JK3 ) {
		BuildWaypointsJK3( );
	}
	const int elapsed = gameLocal.time - lastDecay;
	if ( elapsed < 50 ) {
		return;
	}
	lastDecay += elapsed / 50 * 50;
	for ( int i = routeAlerts.Num( ) - 1; i >= 0; --i ) {
		bool active = false;
		for ( dangerEdgeJK3_t &edge : routeAlerts[ i ].edges ) {
			edge.level = DecayDangerJK3( edge.level, elapsed );
			active |= edge.level > 0;
		}
		if ( !active ) {
			routeAlerts.RemoveIndex( i );
		}
	}
}

static routeAlertsJK3_t *ActorRouteAlertsJK3( const idActor &actor ) {
	const int spawnId = gameLocal.GetSpawnId( &actor );
	for ( int i = 0; i < routeAlerts.Num( ); ++i ) {
		if ( routeAlerts[ i ].spawnId == spawnId ) {
			return &routeAlerts[ i ];
		}
	}
	return NULL;
}

bool HasRouteDangerJK3( const idAI &actor ) {
	return !gameLocal.isMultiplayer && actor.GetGameTitle( ) == GAME_JK3 && ActorRouteAlertsJK3( actor ) != NULL;
}

void RegisterDangerSenseJK3( const idActor &actor, const alertEvent_t &event ) {
	if ( event.level < alertLevel_t::DANGER || event.radius <= 0 || !actor.IsType( jkxNPC::Type ) ) {
		return;
	}
	idEntityPtr<idEntity> owner;
	owner.SetSpawnId( event.ownerSpawnId );
	if ( owner.GetEntity( ) && owner->IsType( idActor::Type ) &&
		 static_cast<idActor *>( owner.GetEntity( ) )->team == actor.team ) {
		return;
	}
	BuildWaypointsJK3( );
	routeAlertsJK3_t *alerts = ActorRouteAlertsJK3( actor );
	for ( int i = 0; i < wayNodes.Num( ); ++i ) {
		const wayNodeJK3_t &node = wayNodes[ i ];
		for ( int j = 0; j < node.edges.Num( ); ++j ) {
			const int to = node.edges[ j ].to;
			if ( to < i ) {
				continue;
			}
			const idVec3 segment = wayNodes[ to ].point - node.point;
			const idVec3 delta	 = event.position - node.point;
			const float	 length	 = segment.LengthSqr( );
			const float	 along	 = length > 0 ? idMath::ClampFloat( 0, 1, ( delta * segment ) / length ) : 0;
			const float	 level	 = EdgeDangerJK3( ( delta - along * segment ).Length( ), event.radius );
			if ( level <= 0 ) {
				continue;
			}
			if ( !alerts ) {
				alerts			= &routeAlerts.Alloc( );
				*alerts			= routeAlertsJK3_t{ };
				alerts->spawnId = gameLocal.GetSpawnId( &actor );
			}
			// Raven replaces a match or the first free slot, otherwise
			// the least dangerous of the ten remembered undirected links.
			dangerEdgeJK3_t *replace = &alerts->edges[ 0 ];
			for ( dangerEdgeJK3_t &edge : alerts->edges ) {
				if ( edge.level <= 0 || edge.Matches( i, to ) ) {
					replace = &edge;
					break;
				}
				if ( edge.level < replace->level ) {
					replace = &edge;
				}
			}
			*replace = { i, to, level };
		}
	}
}

static float EdgeCostJK3( int from, int to, const routeAlertsJK3_t *alerts ) {
	float danger = 0;
	if ( alerts ) {
		for ( const dangerEdgeJK3_t &edge : alerts->edges ) {
			if ( edge.Matches( from, to ) ) {
				danger += edge.level;
			}
		}
	}
	const wayNodeJK3_t &target = wayNodes[ to ];
	return RouteCostJK3( ( target.point - wayNodes[ from ].point ).Length( ), target.waypoint, danger );
}

struct routeNodeJK3_t {
	float cost	   = FLT_MAX;
	float estimate = FLT_MAX;
	int	  first	   = -1;
	bool  closed   = false;
};

bool WaypointRouteJK3SP( const idAI &actor, const idVec3 &origin, const idVec3 &goal, idVec3 &next, int *currentNode,
						 int *nextNode, int *cost ) {
	if ( !actor.IsType( jkxNPC::Type ) ) {
		return false;
	}
	const jkxNPC &npc		 = static_cast<const jkxNPC &>( actor );
	const bool	  flying	 = npc.FlyingCreature( );
	int			  goalOther	 = -1;
	int			  startOther = -1;
	int			  target	 = NodeIndexJK3( NearestWaypointJK3( actor, -1, goal, flying, -1, &goalOther ) );
	const int	  previous	 = actor.spawnArgs.GetInt( "navWaypoint", "-1" );
	int			  start = NodeIndexJK3( NearestWaypointJK3( actor, previous, origin, flying, target, &startOther ) );
	if ( start < 0 || target < 0 ) {
		return false;
	}
	if ( startOther >= 0 && jk2::RandomInteger( gameLocal.random, 2 ) ) {
		start = startOther;
	}
	if ( goalOther >= 0 && jk2::RandomInteger( gameLocal.random, 2 ) ) {
		target = goalOther;
	}
	const idBounds		   &hull   = actor.GetPhysics( )->GetBounds( );
	const float				radius = Max( -Min( hull[ 0 ].x, hull[ 0 ].y ), Max( hull[ 1 ].x, hull[ 1 ].y ) );
	const bool				large  = LargeRouteHullJK3( radius, hull[ 1 ].z - 24.0f );
	const routeAlertsJK3_t *alerts = ActorRouteAlertsJK3( actor );
	// AAS owns ordinary walking. Search only authored links when AAS
	// cannot reach the goal or this actor has remembered a dangerous edge.
	idList<routeNodeJK3_t> route;
	route.SetNum( wayNodes.Num( ) );
	idList<int> open;
	open.Append( start );
	route[ start ].cost	 = 0;
	route[ start ].first = start;
	while ( open.Num( ) ) {
		int best = 0;
		for ( int i = 1; i < open.Num( ); ++i ) {
			if ( route[ open[ i ] ].estimate < route[ open[ best ] ].estimate ) {
				best = i;
			}
		}
		const int from = open[ best ];
		if ( from == target ) {
			break;
		}
		open.RemoveIndex( best );
		route[ from ].closed	 = true;
		const wayNodeJK3_t &node = wayNodes[ from ];
		for ( int i = 0; i < node.edges.Num( ); ++i ) {
			const wayEdgeJK3_t &edge = node.edges[ i ];
			const wayNodeJK3_t &dest = wayNodes[ edge.to ];
			routeNodeJK3_t	   &link = route[ edge.to ];
			// A walk target cannot trigger a jump or start a jetpack.
			// MoveToBranchJK3 owns those explicit movement transitions.
			if ( link.closed || ( large && !edge.large ) || !LiveNodeJK3( dest ) ||
				 !WaypointEdgeAllowedJK3( node.floating, dest.floating, edge.jump, flying, false ) ) {
				continue;
			}
			const float distance = route[ from ].cost + EdgeCostJK3( from, edge.to, alerts );
			if ( distance >= link.cost ) {
				continue;
			}
			if ( link.first < 0 ) {
				open.Append( edge.to );
			}
			link.first	  = from == start ? edge.to : route[ from ].first;
			link.cost	  = distance;
			link.estimate = distance + ( dest.point - wayNodes[ target ].point ).Length( );
		}
	}
	int first = route[ target ].first;
	if ( first < 0 ) {
		return false;
	}
	idVec3 step = start == target ? goal : ( flying ? wayNodes[ first ].point : wayNodes[ first ].feet );
	if ( !ClearRouteStep( actor, origin, step, false ) ) {
		first = start;
		step  = flying ? wayNodes[ start ].point : wayNodes[ start ].feet;
		if ( ( step - origin ).LengthSqr( ) < 1.0f || !ClearRouteStep( actor, origin, step, false ) ) {
			return false;
		}
	}
	next = step;
	if ( currentNode ) {
		*currentNode = wayNodes[ start ].handle;
	}
	if ( nextNode ) {
		*nextNode = wayNodes[ first ].handle;
	}
	if ( cost ) {
		*cost = int( Min( route[ target ].cost, float( jk2::InfiniteWaypointCost ) ) );
	}
	return true;
}

static bool JumpLinkJK3( int from, int to ) {
	const int index = NodeIndexJK3( from );
	const int edge	= EdgeAcrossJK3( index, NodeIndexJK3( to ) );
	return edge >= 0 && wayNodes[ index ].edges[ edge ].jump;
}

// NAV::TeleportTo uses the graph insertion number (slot zero is reserved),
// not the marker entity number or the runtime handle used for route repair.
idEntity *TeleportNodeJK3( const char *name, int index, idVec3 &point ) {
	BuildWaypointsJK3( );
	int selected = -1;
	if ( name ) {
		for ( int i = 0; i < wayNodes.Num( ); ++i ) {
			idEntityPtr<idEntity> marker;
			if ( !marker.SetSpawnId( wayNodes[ i ].spawnId ) || !marker.GetEntity( ) ||
				 idStr::Icmp( name, marker->spawnArgs.GetString( "waypoint_name" ) ) ) {
				continue;
			}
			if ( selected >= 0 ) {
				gameLocal.Warning( "More than one point named (%s). Going to first one.", name );
				break;
			}
			selected = i;
		}
	} else if ( index > 0 && index <= wayNodes.Num( ) ) {
		selected = index - 1;
	}
	idEntityPtr<idEntity> destination;
	if ( selected < 0 || !destination.SetSpawnId( wayNodes[ selected ].spawnId ) ) {
		return NULL;
	}
	point = wayNodes[ selected ].point;
	return destination.GetEntity( );
}
} // namespace jkx
