#pragma once
#include "ForceGlow.h"

namespace jkx {

struct forceGlowSource_t {
	castGlow_t hand		   = castGlow_t::None;
	castGlow_t head		   = castGlow_t::None;
	bool	   body		   = false;
	bool	   academyBody = false;
	int		   sight	   = 0;
};

// A mirrored LE_PUFF pair retains the view-relative launch velocity even
// when the caster or the view has moved before the next presentation.
struct forcePuff_t {
	idVec3	   origin;
	idVec3	   left;
	int		   start;
	castGlow_t glow;
	int		   viewID;
	float	   scale;
	int		   sides;
};

} // namespace jkx
