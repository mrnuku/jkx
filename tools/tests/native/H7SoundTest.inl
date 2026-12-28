// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/CustomSound.h"
#include "../../../src/game/jkx/sp/Landing.h"

// Medium falls choose one layer after damage. A far impact plays both
// even on a corpse, and marks the voice debounce without changing damage.
static_assert( jkx::LandingAudioSP( jkx::landingCue_t::SHORT_FALL, true ).floor );
static_assert( !jkx::LandingAudioSP( jkx::landingCue_t::SHORT_FALL, true ).voice );
static_assert( jkx::LandingAudioSP( jkx::landingCue_t::MEDIUM_FALL, true ).voice );
static_assert( !jkx::LandingAudioSP( jkx::landingCue_t::MEDIUM_FALL, true ).floor );
static_assert( !jkx::LandingAudioSP( jkx::landingCue_t::MEDIUM_FALL, false ).voice );
static_assert( jkx::LandingAudioSP( jkx::landingCue_t::MEDIUM_FALL, false ).floor );
static_assert( !jkx::LandingAudioSP( jkx::landingCue_t::MEDIUM_FALL, false ).suppressPain );
static_assert( jkx::LandingAudioSP( jkx::landingCue_t::FAR_FALL, false ).voice );
static_assert( jkx::LandingAudioSP( jkx::landingCue_t::FAR_FALL, false ).floor );
static_assert( jkx::LandingAudioSP( jkx::landingCue_t::FAR_FALL, true ).suppressPain );
static_assert( jkx::CustomVoiceSP( true, true, true, true, true, true ) == jkx::voiceSampleSP_t::FEMALE );
static_assert( jkx::CustomVoiceSP( true, false, true, true, true, true ) == jkx::voiceSampleSP_t::NUMBERED );
static_assert( jkx::CustomVoiceSP( true, true, true, false, true, true ) == jkx::voiceSampleSP_t::NUMBERED );
static_assert( jkx::CustomVoiceSP( true, true, false, false, true, true ) == jkx::voiceSampleSP_t::FIRST_FEMALE );
static_assert( jkx::CustomVoiceSP( false, true, false, true, true, true ) == jkx::voiceSampleSP_t::FIRST );
static_assert( jkx::CustomVoiceSP( false, false, false, false, false, false ) == jkx::voiceSampleSP_t::MISSING );
