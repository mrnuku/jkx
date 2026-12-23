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
} // namespace jkx
