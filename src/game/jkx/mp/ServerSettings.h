// Copyright (C) 2026 JKX
#pragma once

class idCVar;

namespace jkx {
extern idCVar g_doWarmup;
extern idCVar g_warmup;
extern idCVar g_allowHighPingDuelist;
extern idCVar g_fraglimitVoteCorrection;

void RestoreArenaPreferencesMP( );

enum class transientRuleMP_t {
	INACTIVITY,
	DISMEMBER,
	FRIENDLY_OBJECTIVES
};

constexpr bool TransientRuleMP( transientRuleMP_t rule, bool outcast ) {
	return outcast || rule == transientRuleMP_t::INACTIVITY;
}

// A transient rule may have an archived owner in another game. Never use
// the stored preference to supersede an explicit +set, even at its default.
constexpr bool RestoreArenaPreferenceMP( bool declared, bool saved, bool archived ) {
	return !declared && saved && archived;
}

constexpr bool ResumeArenaSettingMP( bool haveSession, unsigned int retired, unsigned int current ) {
	return haveSession && retired == current;
}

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
