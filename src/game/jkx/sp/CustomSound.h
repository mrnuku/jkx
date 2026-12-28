// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
enum class voiceSampleSP_t {
	MISSING,
	NUMBERED,
	FEMALE,
	FIRST,
	FIRST_FEMALE
};

// CG_RegisterCustomSounds resolves a particular line before retrying variant
// one. Academy addresses the player, so the listener's sex chooses the suffix.
constexpr voiceSampleSP_t CustomVoiceSP( bool academy, bool female, bool numbered, bool addressed, bool first,
										 bool firstAddressed ) {
	if ( academy && female && addressed ) {
		return voiceSampleSP_t::FEMALE;
	}
	if ( numbered ) {
		return voiceSampleSP_t::NUMBERED;
	}
	if ( academy && female && firstAddressed ) {
		return voiceSampleSP_t::FIRST_FEMALE;
	}
	return first ? voiceSampleSP_t::FIRST : voiceSampleSP_t::MISSING;
}
}
