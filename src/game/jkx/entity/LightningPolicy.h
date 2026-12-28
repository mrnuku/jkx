// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Multiplayer FxScheduler uses a shorter trace than the campaign's WORLD_SIZE.
constexpr float LightningTraceEndJK3( float originZ, bool multiplayer ) {
	return originZ - ( multiplayer ? 16384.0f : 131072.0f );
}

constexpr int LightningBoltCountJK3( float draw ) {
	return draw >= 0.5f ? 2 : 1;
}

}
