// Copyright (C) 2026 JKX
#pragma once

#include "AnimationHold.h"

namespace jkx {
inline animationHold_t ReadAnimationHold( const idDict &args ) {
	const int upper = args.GetInt( "anim_hold_until" );
	const int lower = args.FindKey( "anim_hold_legs_until" ) ? args.GetInt( "anim_hold_legs_until" )
					  : args.GetBool( "anim_hold_upper" )	 ? 0
															 : upper;
	return { upper, lower };
}

inline void WriteAnimationHold( idDict &args, animationHold_t hold ) {
	args.SetInt( "anim_hold_until", hold.upper );
	args.SetInt( "anim_hold_legs_until", hold.lower );
	args.SetBool( "anim_hold_upper", hold.upper && !hold.lower );
}
} // namespace jkx
