#pragma once

namespace jkx {
// Landing events and animated foot contacts choose the same samples,
// but the first uses the supporting face and the second traces the rig.
inline const char *BootStepJK2MP( const idDict &args, surfTypes_t surface ) {
	const char *boot = args.GetString( "snd_footstep" );
	return surface == SURFTYPE_METAL ? args.GetString( "snd_footstep_metal", boot ) : boot;
}

inline const char *GroundStepJK3( surfTypes_t surface, bool heavy ) {
	switch ( surface ) {
		case SURFTYPE_METAL:
			return heavy ? "metal_run" : "metal_step";
		case SURFTYPE_WOOD:
			return heavy ? "wood_run" : "wood_walk";
		case SURFTYPE_PLASTIC:
			return heavy ? "rug_run" : "rug_step";
		default:
			return heavy ? "stone_run" : "stone_step";
	}
}
} // namespace jkx
