// Copyright (C) 2026 JKX
#pragma once

class idEntity;

namespace jkx {
// CG_EntityEffects runs before the brush draw. EF_NODRAW alone suppresses
// only Academy SP loop sounds. SVF_NOCLIENT removes the whole effect owner.
constexpr bool BrushLoopVisible( bool academySP, bool hidden, bool withdrawn ) {
	return !withdrawn && !( academySP && hidden );
}

constexpr bool BrushLightVisible( bool bound, bool stale, bool withdrawn, int level ) {
	return bound && !stale && !withdrawn && level > 0;
}

bool BrushWithdrawn( const idEntity &owner );
}
