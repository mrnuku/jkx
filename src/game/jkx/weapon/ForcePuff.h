// Copyright (C) 2026 JKX
#pragma once
#include "ForceGlow.h"

namespace jkx {

struct forceRefraction_t {
	int	   start = -1;
	idVec3 origin;
};

struct forceGlowSource_t {
	forceRefraction_t *refraction  = NULL;
	bool			   pull		   = false;
	int				   protect	   = 0;
	int				   absorb	   = 0;
	bool			   rage		   = false;
	bool			   drain	   = false;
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
	int		   flareLife	 = 0;
	float	   flareGravity	 = 0;
	float	   flareRotation = 0;
	float	   flareSpin	 = 0;
};

} // namespace jkx
