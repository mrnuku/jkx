// Copyright (C) 2026 JKX
#include "Q3EncounterGeometry.h"
#include "Q3Map.h"
#include "RavenFlags.h"
#include <math.h>

namespace q3converter {

// Raven surfaceflags.h defines lava identically in both campaigns.
static const uint32_t ENCOUNTER_HAZARDS = 0x2u | raven::CONTENTS_WATER | raven::CONTENTS_SLIME |
										  raven::CONTENTS_NODROP | raven::CONTENTS_BOTCLIP | raven::CONTENTS_LADDER;
static const float	  FLOOR_STEP		= 18.0f;

struct encounterGeometry_t::sweep_t {
	double	   start[ 3 ];
	double	   end[ 3 ];
	double	   half[ 3 ];
	worldRay_t hit;

	double Extent( const bspPlane_t &p ) const {
		return fabs( p.normal[ 0 ] ) * half[ 0 ] + fabs( p.normal[ 1 ] ) * half[ 1 ] +
			   fabs( p.normal[ 2 ] ) * half[ 2 ];
	}

	bool Overlaps( const obstacle_t &obstacle ) const {
		for ( int i = 0; i < 3; ++i ) {
			const double low  = obstacle.model.minimum[ i ] + obstacle.origin[ i ] - half[ i ];
			const double high = obstacle.model.maximum[ i ] + obstacle.origin[ i ] + half[ i ];
			if ( ( start[ i ] < low && end[ i ] < low ) || ( start[ i ] > high && end[ i ] > high ) ) {
				return false;
			}
		}
		return true;
	}
};

static double DistanceToPlane( const bspPlane_t &plane, const double point[ 3 ] ) {
	return plane.normal[ 0 ] * point[ 0 ] + plane.normal[ 1 ] * point[ 1 ] + plane.normal[ 2 ] * point[ 2 ] -
		   plane.distance;
}

bool encounterGeometry_t::Charge( ) const {
	if ( !work || ( limits.cancelled && limits.cancelled( limits.context ) ) ) {
		return false;
	}
	--work;
	return true;
}

static bool DoorDirection( const entityView_t &entities, int index, float direction[ 3 ] ) {
	float				  angles[ 3 ] = { };
	const entityString_t *field		  = entities.LastField( index, "angles", "angle" );
	if ( field ) {
		const bool yawOnly = field == entities.LastField( index, "angle" );
		if ( !entities.FieldNumbers( *field, angles + ( yawOnly ? 1 : 0 ), yawOnly ? 1 : 3 ) ) {
			return false;
		}
	}
	// G_SetMovedir treats only the exact vectors (0,-1,0) and (0,-2,0)
	// as vertical. Other angles use the forward vector in both games.
	if ( !angles[ 0 ] && !angles[ 2 ] && ( angles[ 1 ] == -1 || angles[ 1 ] == -2 ) ) {
		direction[ 0 ] = direction[ 1 ] = 0;
		direction[ 2 ]					= angles[ 1 ] == -1 ? 1 : -1;
	} else {
		constexpr float radians = 3.14159265358979323846f / 180.0f;
		const float		pitch	= angles[ 0 ] * radians;
		const float		yaw		= angles[ 1 ] * radians;
		direction[ 0 ]			= cosf( pitch ) * cosf( yaw );
		direction[ 1 ]			= cosf( pitch ) * sinf( yaw );
		direction[ 2 ]			= -sinf( pitch );
	}
	return true;
}

static bool ReserveTravel( const entityView_t &entities, int index, bool platform, bspModel_t &model ) {
	bool  found;
	float lip = 8;
	if ( !entities.Scalar( index, "lip", lip, found ) ) {
		return false;
	}
	float direction[ 3 ] = { 0, 0, -1 };
	float distance		 = 0;
	float expansion		 = 0;
	// SP_func_plat defines the upper stop at the authored origin. An
	// explicit height, even zero, takes precedence over size minus lip.
	if ( platform && !entities.Scalar( index, "height", distance, found ) ) {
		return false;
	}
	if ( !platform || !found ) {
		if ( !platform && !DoorDirection( entities, index, direction ) ) {
			return false;
		}
		// SP_func_door projects the size onto the movement axis. Reserve
		// both JKX unpadded travel and Raven's CMod_LoadSubmodels bounds,
		// which grow by one unit on each side before computing travel.
		for ( int i = 0; i < 3; ++i ) {
			distance += fabsf( direction[ i ] ) * ( model.maximum[ i ] - model.minimum[ i ] );
			expansion += 2 * fabsf( direction[ i ] );
		}
		distance -= lip;
	}
	// START_OPEN only swaps the endpoints. Both must remain unoccupied.
	for ( int i = 0; i < 3; ++i ) {
		const float first  = direction[ i ] * distance;
		const float second = direction[ i ] * ( distance + expansion );
		model.minimum[ i ] += fminf( 0, fminf( first, second ) );
		model.maximum[ i ] += fmaxf( 0, fmaxf( first, second ) );
		if ( !bspView_t::FloatIsFinite( model.minimum[ i ] ) || !bspView_t::FloatIsFinite( model.maximum[ i ] ) ) {
			return false;
		}
	}
	return true;
}

encounterGeometry_t::encounterGeometry_t( const bspView_t &source, const bspSettings_t &settings,
										  uint64_t &remainingWork, const entityView_t *entities )
	: bsp( source ), limits( settings ), work( remainingWork ) {
	const int count = bsp.RecordCount( LUMP_MODELS );
	if ( !bsp.ReadModel( 0, world ) || !bsp.RecordCount( LUMP_NODES ) ||
		 size_t( count ) * sizeof( obstacle_t ) + 257 * sizeof( int ) > limits.memoryLimit ) {
		return;
	}
	// Inline models have no world leaf references. Reserve the bounds of doors,
	// moving platforms and hazardous triggers, never ordinary encounter triggers.
	obstacles.SetNum( count );
	for ( int i = 1; i < count; ++i ) {
		obstacle_t &obstacle = obstacles[ i ];
		obstacle			 = obstacle_t( );
		if ( !Charge( ) || !bsp.ReadModel( i, obstacle.model ) ) {
			return;
		}
		for ( int j = 0; j < obstacle.model.brushCount; ++j ) {
			bspBrush_t	brush;
			bspShader_t shader;
			if ( !Charge( ) || !bsp.ReadBrush( obstacle.model.firstBrush + j, brush ) ||
				 !bsp.ReadShader( brush.shader, shader ) ) {
				return;
			}
			if ( CollisionPolicy( shader.contents ).blocksActors || ( shader.contents & ENCOUNTER_HAZARDS ) ) {
				obstacle.exclude = true;
				break;
			}
		}
	}
	for ( int i = 1; entities && i < entities->Count( ); ++i ) {
		if ( !Charge( ) ) {
			return;
		}
		const entityString_t *field = entities->LastField( i, "model" );
		char				  model[ 24 ];
		int					  index;
		if ( !field || !entities->CopyString( *field, model, sizeof( model ) ) || model[ 0 ] != '*' ||
			 !ModelIndex( model + 1, count, index ) || !index ) {
			continue;
		}
		obstacle_t &obstacle = obstacles[ index ];
		bool		found;
		if ( !entities->Vector( i, "origin", obstacle.origin, found ) ) {
			return;
		}
		const entityString_t *name	   = entities->LastField( i, "classname" );
		const bool			  platform = name && entities->Equal( *name, "func_plat" );
		if ( platform || ( name && entities->Equal( *name, "func_door" ) ) ) {
			if ( !ReserveTravel( *entities, i, platform, obstacle.model ) ) {
				return;
			}
			obstacle.exclude = true;
		} else if ( name &&
					( entities->Equal( *name, "trigger_hurt" ) || entities->Equal( *name, "trigger_teleport" ) ) ) {
			obstacle.exclude = true;
		}
	}
	int used = 0;
	for ( int i = 1; i < count; ++i ) {
		if ( obstacles[ i ].exclude ) {
			obstacles[ used++ ] = obstacles[ i ];
		}
	}
	obstacles.SetNum( used );
	valid = true;
}

bool encounterGeometry_t::ClipBrush( int index, sweep_t &sweep ) const {
	bspBrush_t	brush;
	bspShader_t shader;
	if ( !bsp.ReadBrush( index, brush ) || !bsp.ReadShader( brush.shader, shader ) ) {
		return false;
	}
	if ( brush.sideCount < 4 ||
		 ( !CollisionPolicy( shader.contents ).blocksActors && !( shader.contents & ENCOUNTER_HAZARDS ) ) ) {
		return true;
	}
	double enter	 = -1;
	double leave	 = 1;
	int	   sideIndex = -1;
	for ( int i = 0; i < brush.sideCount; ++i ) {
		bspBrushSide_t side;
		bspPlane_t	   plane;
		if ( !Charge( ) || !bsp.ReadBrushSide( brush.firstSide + i, side ) || !bsp.ReadPlane( side.plane, plane ) ) {
			return false;
		}
		// Expand each outward plane by the hull's support in that direction.
		const double extent = sweep.Extent( plane );
		const double first	= DistanceToPlane( plane, sweep.start ) - extent;
		const double last	= DistanceToPlane( plane, sweep.end ) - extent;
		if ( first >= 0 && last >= 0 ) {
			return true;
		}
		if ( first >= 0 && last < 0 ) {
			const double fraction = first / ( first - last );
			if ( fraction > enter ) {
				enter	  = fraction;
				sideIndex = brush.firstSide + i;
			}
		} else if ( first < 0 && last >= 0 ) {
			const double fraction = first / ( first - last );
			if ( fraction < leave ) {
				leave = fraction;
			}
		}
		if ( enter >= leave || enter >= sweep.hit.fraction ) {
			return true;
		}
	}
	sweep.hit.brush		 = index;
	sweep.hit.side		 = sideIndex;
	sweep.hit.startSolid = enter < 0;
	sweep.hit.fraction	 = enter < 0 ? 0 : enter;
	return true;
}

bool encounterGeometry_t::Trace( sweep_t &sweep ) const {
	if ( !valid ) {
		return false;
	}
	const int indexed = world.brushCount - bsp.SubmapBrushCount( world );
	for ( int i = indexed; i < world.brushCount; ++i ) {
		if ( !Charge( ) || !ClipBrush( world.firstBrush + i, sweep ) ) {
			return false;
		}
	}
	int stack[ 257 ] = { 0 };
	int pending		 = 1;
	while ( pending && !sweep.hit.startSolid ) {
		if ( !Charge( ) ) {
			return false;
		}
		const int index = stack[ --pending ];
		if ( index < 0 ) {
			bspLeaf_t leaf;
			if ( !bsp.ReadLeaf( -1 - index, leaf ) ) {
				return false;
			}
			for ( int i = 0; i < leaf.brushCount; ++i ) {
				int brush;
				if ( !Charge( ) || !bsp.ReadLeafBrush( leaf.firstBrush + i, brush ) ) {
					return false;
				}
				if ( brush >= world.firstBrush && brush - world.firstBrush < indexed && !ClipBrush( brush, sweep ) ) {
					return false;
				}
			}
			continue;
		}
		bspNode_t  node;
		bspPlane_t plane;
		if ( !bsp.ReadNode( index, node ) || !bsp.ReadPlane( node.plane, plane ) || pending + 2 > 257 ) {
			return false;
		}
		const double first	= DistanceToPlane( plane, sweep.start );
		const double last	= DistanceToPlane( plane, sweep.end );
		const double extent = sweep.Extent( plane );
		if ( first >= -extent || last >= -extent ) {
			stack[ pending++ ] = node.children[ 0 ];
		}
		if ( first <= extent || last <= extent ) {
			stack[ pending++ ] = node.children[ 1 ];
		}
	}
	return true;
}

bool encounterGeometry_t::Support( const float origin[ 3 ], float radius, encounterFloor_t &out ) const {
	sweep_t probe = { };
	for ( int i = 0; i < 3; ++i ) {
		probe.start[ i ] = probe.end[ i ] = origin[ i ];
	}
	// Source positions are Raven origins. A floor on another storey cannot
	// support this formation even when the vertical ray would reach it.
	probe.start[ 2 ] -= 24 - FLOOR_STEP;
	probe.end[ 2 ] -= 24 + FLOOR_STEP + 0.125f;
	if ( !Trace( probe ) ) {
		return false;
	}
	if ( probe.hit.brush < 0 || probe.hit.startSolid ) {
		return true;
	}
	bspBrush_t	   brush;
	bspBrushSide_t side;
	bspPlane_t	   floor;
	bspShader_t	   shader, surface;
	if ( !bsp.ReadBrush( probe.hit.brush, brush ) || !bsp.ReadBrushSide( probe.hit.side, side ) ||
		 !bsp.ReadPlane( side.plane, floor ) || !bsp.ReadShader( brush.shader, shader ) ||
		 !bsp.ReadShader( side.shader, surface ) ) {
		return false;
	}
	if ( !( shader.contents & raven::CONTENTS_SOLID ) || ( shader.contents & ENCOUNTER_HAZARDS ) ||
		 ( ( shader.surfaceFlags | surface.surfaceFlags ) &
		   ( raven::SURF_SKY | raven::SURF_SLICK | raven::SURF_FORCEFIELD ) ) ||
		 floor.normal[ 2 ] < 0.7f ) {
		return true;
	}
	double center[]		= { origin[ 0 ], origin[ 1 ], 0 };
	center[ 2 ]			= -DistanceToPlane( floor, center ) / floor.normal[ 2 ];
	const double slopeX = -double( floor.normal[ 0 ] ) / floor.normal[ 2 ];
	const double slopeY = -double( floor.normal[ 1 ] ) / floor.normal[ 2 ];
	// Project the footprint onto the floor plane. The maximum signed
	// distance over its four corners must be inside every brush side.
	for ( int i = 0; i < brush.sideCount; ++i ) {
		bspPlane_t plane;
		if ( !Charge( ) || !bsp.ReadBrushSide( brush.firstSide + i, side ) || !bsp.ReadPlane( side.plane, plane ) ) {
			return false;
		}
		const double reach = radius * ( fabs( plane.normal[ 0 ] + plane.normal[ 2 ] * slopeX ) +
										fabs( plane.normal[ 1 ] + plane.normal[ 2 ] * slopeY ) );
		if ( DistanceToPlane( plane, center ) + reach > 0.01 ) {
			return true;
		}
	}
	out.feet[ 0 ] = origin[ 0 ];
	out.feet[ 1 ] = origin[ 1 ];
	out.feet[ 2 ] = float( center[ 2 ] + radius * ( fabs( slopeX ) + fabs( slopeY ) ) );
	out.brush	  = probe.hit.brush;
	out.side	  = probe.hit.side;
	return true;
}

// Clip each corner's entire path to the projected convex face. Its supported
// interval begins at the validated endpoint and ends at the first side exit.
bool encounterGeometry_t::FaceReach( const encounterFloor_t &from, const encounterFloor_t &to, float radius,
									 double reach[ 4 ] ) const {
	bspBrush_t	   brush;
	bspBrushSide_t side;
	bspPlane_t	   floor;
	if ( !Charge( ) || !bsp.ReadBrush( from.brush, brush ) || !bsp.ReadBrushSide( from.side, side ) ||
		 !bsp.ReadPlane( side.plane, floor ) || floor.normal[ 2 ] < 0.7f ) {
		return false;
	}
	const double slopeX = -double( floor.normal[ 0 ] ) / floor.normal[ 2 ];
	const double slopeY = -double( floor.normal[ 1 ] ) / floor.normal[ 2 ];
	const double dx		= double( to.feet[ 0 ] ) - from.feet[ 0 ];
	const double dy		= double( to.feet[ 1 ] ) - from.feet[ 1 ];
	const double dz		= slopeX * dx + slopeY * dy;
	// The supporting plane can descend faster than the swept hull. Stop
	// accepting support when even the highest corner is a step below it.
	const double drop = double( to.feet[ 2 ] ) - from.feet[ 2 ] - dz;
	double		 corners[ 4 ][ 3 ];
	for ( int i = 0; i < 4; ++i ) {
		reach[ i ]		  = drop > FLOOR_STEP ? FLOOR_STEP / drop : 1;
		corners[ i ][ 0 ] = double( from.feet[ 0 ] ) + ( i & 1 ? radius : -radius );
		corners[ i ][ 1 ] = double( from.feet[ 1 ] ) + ( i & 2 ? radius : -radius );
		corners[ i ][ 2 ] = 0;
		corners[ i ][ 2 ] = -DistanceToPlane( floor, corners[ i ] ) / floor.normal[ 2 ];
	}
	for ( int i = 0; i < brush.sideCount; ++i ) {
		if ( brush.firstSide + i == from.side ) {
			continue;
		}
		bspPlane_t plane;
		if ( !Charge( ) || !bsp.ReadBrushSide( brush.firstSide + i, side ) || !bsp.ReadPlane( side.plane, plane ) ) {
			return false;
		}
		const double delta = plane.normal[ 0 ] * dx + plane.normal[ 1 ] * dy + plane.normal[ 2 ] * dz;
		for ( int corner = 0; corner < 4; ++corner ) {
			const double distance = DistanceToPlane( plane, corners[ corner ] );
			if ( distance > 1e-8 ) {
				reach[ corner ] = -1;
			} else if ( delta > 0 ) {
				reach[ corner ] = fmin( reach[ corner ], fmax( 0, -distance / delta ) );
			}
		}
	}
	return true;
}

bool encounterGeometry_t::ClearPath( const encounterFloor_t &from, const encounterFloor_t &to, float radius,
									 float height, bool &clear ) const {
	clear = false;
	if ( from.brush < 0 || to.brush < 0 || radius <= 0 || height <= 0 ) {
		return true;
	}
	sweep_t hull = { };
	for ( int i = 0; i < 3; ++i ) {
		hull.start[ i ] = from.feet[ i ];
		hull.end[ i ]	= to.feet[ i ];
		hull.half[ i ]	= i == 2 ? height * 0.5 : radius;
	}
	hull.start[ 2 ] += hull.half[ 2 ] + 0.125;
	hull.end[ 2 ] += hull.half[ 2 ] + 0.125;
	if ( !Trace( hull ) ) {
		return false;
	}
	if ( hull.hit.brush >= 0 ) {
		return true;
	}
	for ( int i = 0; i < obstacles.Num( ); ++i ) {
		if ( !Charge( ) ) {
			return false;
		}
		if ( hull.Overlaps( obstacles[ i ] ) ) {
			return true;
		}
	}
	// One convex face supports the whole sweep. On two adjacent faces, the
	// earliest exit from either is the minimum of affine functions of the
	// footprint offset. If the intervals meet at all four corners, they meet
	// throughout the footprint. A gap of any width disqualifies the seam.
	if ( from.brush != to.brush || from.side != to.side ) {
		double forward[ 4 ], backward[ 4 ];
		if ( !FaceReach( from, to, radius, forward ) || !FaceReach( to, from, radius, backward ) ) {
			return false;
		}
		for ( int i = 0; i < 4; ++i ) {
			if ( forward[ i ] + backward[ i ] < 1.0 - 1e-12 ) {
				return true;
			}
		}
	}
	clear = true;
	return true;
}

bool encounterGeometry_t::Place( const float origin[ 3 ], float radius, float height, encounterFloor_t &out ) const {
	out = encounterFloor_t( );
	encounterFloor_t floor;
	if ( !Support( origin, radius, floor ) ) {
		return false;
	}
	bool clear;
	if ( !ClearPath( floor, floor, radius, height, clear ) ) {
		return false;
	}
	if ( clear ) {
		out = floor;
	}
	return true;
}
} // namespace q3converter
