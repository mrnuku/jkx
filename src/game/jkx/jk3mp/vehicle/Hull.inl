// Copyright (C) 2026 JKX
#include "Hull.h"

namespace jkx {
// Ground profiles never rotate their box with steering or banking. Install
// it once for both simulation and client traces on the shared native clip.
static void ApplyGroundHullJK3MP( const jkxMount &mount, idPhysics_Monster &physics ) {
	const idDict		   &args		 = mount.spawnArgs;
	const char			   *type		 = args.GetString( "veh_type" );
	const bool				airborneType = !idStr::Icmp( type, "VH_FIGHTER" ) || !idStr::Icmp( type, "VH_FLIER" );
	const groundHullJK3MP_t hull = GroundHullJK3MP( airborneType, args.GetFloat( "veh_length" ),
													args.GetFloat( "veh_width" ), args.GetFloat( "veh_height" ) );
	if ( !hull.radius ) {
		return;
	}
	// WriteCampaignVehicles already translates DEFAULT_MINS_2 to the foot plane.
	const idBounds bounds( idVec3( -hull.radius, -hull.radius, 0 ), idVec3( hull.radius, hull.radius, hull.height ) );
	physics.GetClipModel( )->LoadModel( idTraceModel( bounds ), NULL );
	physics.LinkClip( );
}

// NPC_ParseParms centers the fighter using the NPC's height before Pmove
// sizes it from the .veh dimensions. Keep the original world bounds intact
// if the first rotated box is denied. Spawn already added clip clearance.
static void CenterFighterHullJK3MP( idPhysics_Monster &physics ) {
	const idBounds bounds = physics.GetBounds( );
	const float	   shift  = MountOriginOffset( true, bounds[ 0 ].z, bounds[ 1 ].z ) - fighterCenterJK3MP;
	if ( shift != 0.0f ) {
		const idVec3 lift( 0, 0, shift );
		physics.GetClipModel( )->LoadModel( idTraceModel( bounds.Translate( -lift ) ), NULL, true );
		physics.SetOrigin( physics.GetOrigin( ) + lift );
	}
}

void ApplyFighterHullJK3MP( jkxMount &mount, idPhysics_Monster &physics, const idAngles &angles, bool replica ) {
	const idDict &args	 = mount.spawnArgs;
	const char	 *type	 = args.GetString( "veh_type" );
	const float	  length = args.GetFloat( "veh_length" );
	const float	  width	 = args.GetFloat( "veh_width" );
	const float	  height = args.GetFloat( "veh_height" );
	if ( length <= 0.0f || width <= 0.0f || height <= 0.0f ||
		 ( idStr::Icmp( type, "VH_FIGHTER" ) && idStr::Icmp( type, "VH_FLIER" ) ) ) {
		return;
	}
	const idMat3 axis = angles.ToMat3( );
	idVec3		 extent;
	for ( int i = 0; i < 3; ++i ) {
		extent[ i ] = FighterExtentJK3MP( axis[ 0 ][ i ] * length, axis[ 1 ][ i ] * width, axis[ 2 ][ i ] * height );
	}
	const idVec3   center( 0, 0, fighterCenterJK3MP );
	const idBounds bounds( center - extent, center + extent );
	idClipModel	  *clip = physics.GetClipModel( );
	if ( !clip || clip->GetBounds( ) == bounds ) {
		return;
	}
	// Pmove retains the previous hull when the new pose overlaps a solid.
	// CG_ClipMoveToEntities rebuilds remote hulls without this local veto.
	if ( !replica ) {
		const idVec3 origin = physics.GetOrigin( );
		trace_t		 trace;
		if ( gameLocal.TraceBounds( &mount, trace, origin, origin, bounds, physics.GetClipMask( ), &mount ) ) {
			return;
		}
	}
	// Dynamic boxes need a private trace model. LoadModel replaces that
	// cache entry in place when the clip has sole ownership.
	clip->LoadModel( idTraceModel( bounds ), NULL, true );
	physics.LinkClip( );
}
} // namespace jkx
