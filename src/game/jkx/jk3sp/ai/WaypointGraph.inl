#include "WaypointPolicy.h"

namespace jkx {
static_assert( ENTITYNUM_MAX_NORMAL == WAYPOINT_ENTITY_LIMIT_JK3 );

struct wayEdgeJK3_t {
	int	 to;
	bool jump;
	bool designed;
};

struct wayNodeJK3_t {
	int					 handle;
	int					 spawnId;
	idVec3				 point;
	idVec3				 feet;
	float				 radius;
	bool				 waypoint;
	bool				 floating;
	idList<wayEdgeJK3_t> edges;
};

static idList<wayNodeJK3_t> wayNodes;
static bool					wayNodesReady;

void ClearWaypointsJK3( ) {
	wayNodes.Clear( );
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
			const wayEdgeJK3_t link = { b, jump, designed };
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

static int NearestWaypointJK3( jkxNPC &actor, int previous, const idVec3 &feet, bool flying ) {
	BuildWaypointsJK3( );
	const int	 last	 = NodeIndexJK3( previous );
	const idVec3 source	 = feet + idVec3( 0, 0, 24 );
	int			 nearest = -1;
	float		 best	 = FLT_MAX;
	for ( int i = 0; i < wayNodes.Num( ); ++i ) {
		const wayNodeJK3_t &node = wayNodes[ i ];
		if ( !node.edges.Num( ) || ( node.floating && !flying ) ) {
			continue;
		}
		const idVec3 delta	  = node.point - source;
		const float	 distance = delta.LengthSqr( );
		const float	 cost	  = NodeDistanceJK3( distance, flying ? 0 : delta.z, false,
												 last >= 0 && last != i && EdgeAcrossJK3( last, i ) < 0 );
		if ( cost < 0 || cost >= best || NodeIndexJK3( node.handle ) < 0 ) {
			continue;
		}
		trace_t hit;
		if ( distance >= Square( node.radius ) &&
			 gameLocal.TracePoint( &actor, hit, source, node.point,
								   CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_AAS_SOLID, &actor ) ) {
			continue;
		}
		nearest = node.handle;
		best	= cost;
	}
	return nearest;
}

static bool JumpLinkJK3( int from, int to ) {
	const int index = NodeIndexJK3( from );
	const int edge	= EdgeAcrossJK3( index, NodeIndexJK3( to ) );
	return edge >= 0 && wayNodes[ index ].edges[ edge ].jump;
}
} // namespace jkx
