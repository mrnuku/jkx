#pragma once

namespace jkx {
// ClientThink_real restores run speed after limiting the walk command.
// The R5 is in NPC_GetRunSpeed's droid exception list, unlike the beasts.
constexpr float NPCSpeedJK3MP( bool beast, bool walking, int run, int walk ) {
	const int speed = beast ? int( run * 1.3f ) : run;
	return walking ? speed * ( ( walk > 64 ? 64 : walk ) / 127.0f ) : float( speed );
}

constexpr bool AdvanceCreatureJK3MP( bool rancor, float width, float distanceSq ) {
	const float reach = width + ( rancor ? 128.0f : 48.0f );
	return distanceSq > reach * reach;
}

}
