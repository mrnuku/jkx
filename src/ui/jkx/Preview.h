// Copyright (C) 2026 JKX
#pragma once

#include "../retained/ModelScene.h"

namespace jkx {

// No command comes from the document. The campaign palette has five
// entries and the arena reads both hilts from the player's draft.
inline const char *PreviewCommand( const openq4::ui::ModelScene &scene ) {
	if ( scene.preview == "arena-hilt" && scene.previewIndex == -1 ) {
		return "jkArenaPreview";
	}
	if ( scene.preview == "campaign-hilt" && scene.previewIndex >= 0 && scene.previewIndex <= 4 ) {
		return "jkCreationPreview";
	}
	return NULL;
}

} // namespace jkx
