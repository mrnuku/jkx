#pragma once

#include "../../ai/MarkPolicy.h"
#include "../../ai/NPCLoadout.h"

namespace jkx {
// OpenJK's two enabled Mark behavior sets delegate different orders
// to NPC_BehaviorSet_Default, including a hunt entered after search.
constexpr bool MarkOrderJK3MP( bool second, const char *behavior ) {
	if ( !*behavior || NPCNameMatch( behavior, "bs_default" ) || NPCNameMatch( behavior, "bs_patrol" ) ) {
		return true;
	}
	return second ? NPCNameMatch( behavior, "bs_stand_and_shoot" ) || NPCNameMatch( behavior, "bs_hunt_and_kill" )
				  : NPCNameMatch( behavior, "bs_stand_guard" );
}

// Mark I has a left and right weapon followed by six tubes. Mark II
// indexes only its three canisters. The replicated mask is cumulative.
constexpr int MarkMaskJK3MP( bool second, int mask ) {
	return mask & ( second ? 7 : 255 );
}

constexpr bool MarkBrokenJK3MP( bool second, int mask, bool bolted = true ) {
	return MarkTerminalHit( second, bolted && MarkMaskJK3MP( true, mask ) != 0, mask & 1, mask & 2 );
}

constexpr bool MarkCorpseShotJK3MP( bool rocket, int mask, int roll ) {
	return !( mask & ( rocket ? 2 : 1 ) ) && roll == 1;
}

constexpr bool MarkAdvanceJK3MP( int distanceSq, bool ready ) {
	return !ready && distanceSq > 128 * 128;
}
}
