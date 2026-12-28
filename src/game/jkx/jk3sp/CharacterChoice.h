// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// A save owns its voice even if the current profile has since changed.
// Live edits only replace the player bank, never a cinematic stand-in.
enum class voiceUpdateJK3SP_t {
	NONE,
	RESTORE,
	CHANGE
};

constexpr voiceUpdateJK3SP_t VoiceUpdateJK3SP( bool restoring, bool modified, bool customPlayer ) {
	if ( !customPlayer ) {
		return voiceUpdateJK3SP_t::NONE;
	}
	if ( restoring ) {
		return voiceUpdateJK3SP_t::RESTORE;
	}
	return modified ? voiceUpdateJK3SP_t::CHANGE : voiceUpdateJK3SP_t::NONE;
}

// Item_Multi_FindCvarByValue falls back to zero before the signed step.
// Indexed feeder selections reject a stale row instead of wrapping it.
constexpr int CharacterChoiceIndexJK3SP( int count, int current, int step, int index ) {
	if ( count <= 0 ) {
		return -1;
	}
	if ( !step ) {
		return index >= 0 && index < count ? index : -1;
	}
	const int start = current < 0 || current >= count ? 0 : current;
	if ( step < 0 ) {
		return start == 0 ? count - 1 : start - 1;
	}
	return start + 1 == count ? 0 : start + 1;
}
}
