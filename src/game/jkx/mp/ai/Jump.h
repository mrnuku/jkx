// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// StandardBotAI converts the remaining charge time to held up input
// before it issues any Force command. A marked neighbor overrides height.
constexpr int BotJumpHoldMP( bool high, bool marked, bool preparing ) {
	return preparing ? 0 : marked ? 100 : high ? 500 : 0;
}
}
