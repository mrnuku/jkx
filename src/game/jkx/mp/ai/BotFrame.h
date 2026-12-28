// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {
constexpr bool BotCommandFrameMP( gameVariant_t variant, bool arenaMode ) {
	return arenaMode && ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP );
}

// StandardBotAI truncates the millisecond delay after dividing by skill.
constexpr int BotReactionMP( int reflex, float skill ) {
	const float delay = reflex / skill;
	return delay <= 0 ? 0 : delay >= 2000 ? 2000 : int( delay );
}

// StandardBotAI draws first even while composing a reply. Academy disabled
// the chat delay on its death path in the release, unlike later OpenJK.
constexpr bool BotRespawnAttackMP( gameVariant_t variant, int roll, int now, int chatTime ) {
	return roll < 5 && ( variant == gameVariant_t::JK3MP ||
						 ( variant == gameVariant_t::JK2MP && ( !chatTime || chatTime < now ) ) );
}
} // namespace jkx
