// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

class idEntity;

namespace jkx {
enum class historyResetSP_t {
	None,
	Pose,
	PoseAndView
};

// EF_TELEPORT_BIT invalidates an actor's interpolation even for a short
// displacement. The playerstate also invalidates the first-person view.
constexpr historyResetSP_t ActorHistoryResetSP( gameVariant_t variant, bool actor, bool player ) {
	if ( !actor || ( variant != gameVariant_t::JK2SP && variant != gameVariant_t::JK3SP ) ) {
		return historyResetSP_t::None;
	}
	return player ? historyResetSP_t::PoseAndView : historyResetSP_t::Pose;
}

void ResetActorHistorySP( idEntity &entity );
} // namespace jkx
