// Copyright (C) 2026 JKX
#pragma once

#include "../../../anim/Anim_Library.h"

namespace jkx {
inline int NominalAnimLength( const idAnimator &animator, int animNumber ) {
	// Resolve the clip on the current rig. A lazy declaration can exist
	// even when its model-specific animation fails to load.
	const idAnim	*anim = animator.GetAnim( animNumber );
	const idMD5Anim *clip = anim ? anim->MD5Anim( 0 ) : NULL;
	return clip ? NominalLibraryLength( clip->NumFrames( ), clip->FrameRate( ) ) : 0;
}
} // namespace jkx
