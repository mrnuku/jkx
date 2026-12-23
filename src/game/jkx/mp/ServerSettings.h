#pragma once

class idCVar;

namespace jkx {
extern idCVar g_doWarmup;
extern idCVar g_warmup;
extern idCVar g_allowHighPingDuelist;
extern idCVar g_fraglimitVoteCorrection;

// G_UpdateCvars coalesces every edit since the last frame into one notice,
// even if the final value matches the previous sample. Map-latched settings
// instead follow the value the server actually published for this map.
struct settingChangesMP_t {
	unsigned int count = 0;

	constexpr bool Sample( unsigned int current, bool mapLatched, bool publishedChanged ) {
		const bool changed = mapLatched ? publishedChanged : count != current;
		count			   = current;
		return changed;
	}
};
}
