// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/CharacterChoice.h"

static_assert( jkx::VoiceUpdateJK3SP( false, false, true ) == jkx::voiceUpdateJK3SP_t::NONE );
static_assert( jkx::VoiceUpdateJK3SP( false, true, true ) == jkx::voiceUpdateJK3SP_t::CHANGE );
static_assert( jkx::VoiceUpdateJK3SP( false, true, false ) == jkx::voiceUpdateJK3SP_t::NONE );
static_assert( jkx::VoiceUpdateJK3SP( true, true, true ) == jkx::voiceUpdateJK3SP_t::RESTORE );
static_assert( jkx::VoiceUpdateJK3SP( true, false, true ) == jkx::voiceUpdateJK3SP_t::RESTORE );
static_assert( jkx::VoiceUpdateJK3SP( true, true, false ) == jkx::voiceUpdateJK3SP_t::NONE );
