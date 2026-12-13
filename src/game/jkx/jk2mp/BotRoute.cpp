// Jedi Outcast MP ai_main.c and ai_wpnav.c (Raven Software).
#include "../../../idlib/precompiled.h" // IWYU pragma: keep
#pragma hdrstop
#include "../../Game_local.h"
#include "../../bots/Bot.h"
#include "BotRoute.h"

namespace {
constexpr int WPFLAG_ONEWAY_FWD	 = 0x4000;
constexpr int WPFLAG_ONEWAY_BACK = 0x8000;
constexpr int WPFLAG_GOALPOINT	 = 0x10000;

struct waypoint_t {
	idVec3 origin;
	int	   flags;
	float  weight;
	float  distToNext;
};

struct navigation_t {
	int	 spawnId;
	int	 randomNavTime;
	bool randomNav;
};

idList<waypoint_t> trail;
navigation_t	   navigation[ MAX_CLIENTS ];

int GetNearestVisibleWP( idPlayer *self ) {
	const idVec3   origin = self->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	const idBounds bounds( idVec3( -15, -15, -1 ), idVec3( 15, 15, 1 ) );
	float		   bestDist	 = 800.0f;
	int			   bestIndex = -1;
	for ( int i = 0; i < trail.Num( ); i++ ) {
		const float distance = ( trail[ i ].origin - origin ).Length( );
		if ( distance < bestDist ) {
			trace_t trace;
			gameLocal.TraceBounds( self, trace, origin, trail[ i ].origin, bounds, MASK_SOLID, self );
			if ( trace.fraction == 1.0f ) {
				bestDist  = distance;
				bestIndex = i;
			}
		}
	}
	return bestIndex;
}

float TotalTrailDistance( int start, int end ) {
	float	  total		= 0.0f;
	const int forbidden = end > start ? WPFLAG_ONEWAY_BACK : WPFLAG_ONEWAY_FWD;
	for ( int i = Min( start, end ); i < Max( start, end ); i++ ) {
		if ( trail[ i ].flags & forbidden ) {
			return -1.0f;
		}
		total += trail[ i ].distToNext;
	}
	return total;
}

int GetBestIdleGoal( idPlayer *self, int current, int &highestWeight ) {
	navigation_t &state	  = navigation[ self->entityNumber ];
	const int	  spawnId = gameLocal.GetSpawnId( self );
	if ( state.spawnId != spawnId || state.randomNavTime < gameLocal.time ) {
		state.spawnId		= spawnId;
		state.randomNav		= gameLocal.random.RandomInt( 10 ) < 4;
		state.randomNavTime = gameLocal.time + 5000 + gameLocal.random.RandomInt( 10001 );
	}
	if ( state.randomNav ) {
		return -1;
	}
	highestWeight	 = 0;
	int desiredIndex = -1;
	for ( int i = 0; i < trail.Num( ); i++ ) {
		const waypoint_t &wp = trail[ i ];
		if ( !( wp.flags & WPFLAG_GOALPOINT ) || wp.weight <= highestWeight ) {
			continue;
		}
		const int distance = static_cast<int>( TotalTrailDistance( current, i ) );
		if ( distance < 0 ) {
			continue;
		}
		// Retail discounts one whole point per 10,000 units of trail.
		const int penalty = distance / 10000;
		const int score	  = static_cast<int>( wp.weight - penalty );
		if ( score > highestWeight ) {
			highestWeight = score;
			desiredIndex  = i;
		}
	}
	return desiredIndex;
}
}

void jkxBotRoute::Clear( ) {
	trail.Clear( );
}

void jkxBotRoute::LoadPathData( const idMapFile &map ) {
	Clear( );
	idDict				   names;
	idList<const idDict *> points;
	for ( int i = 1; i < map.GetNumEntities( ); i++ ) {
		const idDict &args = map.GetEntity( i )->epairs;
		if ( idStr::Icmp( args.GetString( "classname" ), "bot_waypoint" ) != 0 ) {
			continue;
		}
		const char *name = args.GetString( "name" );
		if ( !*name || names.FindKey( name ) || !args.FindKey( "origin" ) ) {
			gameLocal.Warning( "Invalid bot waypoint '%s'", name );
			return;
		}
		names.SetInt( name, points.Append( &args ) );
	}
	if ( !points.Num( ) ) {
		return;
	}
	idList<int> next;
	idList<int> incoming;
	next.SetNum( points.Num( ) );
	incoming.SetNum( points.Num( ) );
	for ( int i = 0; i < points.Num( ); i++ ) {
		incoming[ i ] = 0;
	}
	for ( int i = 0; i < points.Num( ); i++ ) {
		const char *target = points[ i ]->GetString( "target" );
		next[ i ]		   = *target ? names.GetInt( target, "-1" ) : -1;
		if ( *target && ( next[ i ] < 0 || ++incoming[ next[ i ] ] > 1 ) ) {
			gameLocal.Warning( "Missing or multiply linked bot trail target '%s'", target );
			return;
		}
	}
	int index = 0;
	while ( index < points.Num( ) && incoming[ index ] ) {
		index++;
	}
	while ( index >= 0 && index < points.Num( ) ) {
		const idDict &args = *points[ index ];
		waypoint_t	  wp;
		wp.origin	  = args.GetVector( "origin" );
		wp.flags	  = args.GetInt( "flags" );
		wp.weight	  = args.GetFloat( "weight" );
		index		  = next[ index ];
		wp.distToNext = index < 0 ? 0.0f : ( points[ index ]->GetVector( "origin" ) - wp.origin ).Length( );
		trail.Append( wp );
	}
	if ( trail.Num( ) != points.Num( ) ) {
		gameLocal.Warning( "Bot trail must be one open chain of target links" );
		Clear( );
		return;
	}
	for ( int i = 0; i < MAX_CLIENTS; i++ ) {
		navigation[ i ].spawnId = -1;
	}
	gameLocal.Printf( "JK2MP bot trail: %d waypoints\n", trail.Num( ) );
}

bool jkxBotRoute::PickRoamGoal( idPlayer *self, const rvNavMesh &mesh, float maxImpactDelta, idVec3 &goal,
								rvNavPath &path ) {
	if ( !trail.Num( ) ) {
		return false;
	}
	const int current = GetNearestVisibleWP( self );
	if ( current < 0 ) {
		return false;
	}
	int		  highestWeight = 0;
	const int desiredIndex	= GetBestIdleGoal( self, current, highestWeight );
	if ( desiredIndex < 0 || desiredIndex == current ) {
		return false;
	}
	// Raven waypoints are at player origin. Q4 routes from the feet.
	const idVec3 destination = trail[ desiredIndex ].origin - idVec3( 0, 0, 24 );
	const idVec3 start		 = self->GetPhysics( )->GetOrigin( );
	if ( !mesh.FindPath( start, destination, path, false, maxImpactDelta ) ) {
		return false;
	}
	goal = destination;
	if ( bot_debug.GetInteger( ) ) {
		gameLocal.Printf( "JK2MP bot %d trail %d -> %d weight %d\n", self->entityNumber, current, desiredIndex,
						  highestWeight );
	}
	return true;
}
