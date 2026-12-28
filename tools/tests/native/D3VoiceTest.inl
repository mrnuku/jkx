// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ArenaVoice.h"

namespace {
constexpr int voiceTell = jkx::VoiceIndexMP( jkx::VOICE_TELL, 33, 31, true );
constexpr int voiceCall = jkx::VoiceIndexMP( jkx::VOICE_COMMAND, 28 );
static_assert( jkx::VoiceTargetMP( voiceTell ) == 31 );
static_assert( jkx::VoiceRouteMP( voiceTell ) == jkx::VOICE_TELL );
static_assert( jkx::ValidVoiceMP( jkx::gameVariant_t::JK2MP, voiceTell, 32 ) );
static_assert( !jkx::ValidVoiceMP( jkx::gameVariant_t::JK2MP, voiceTell, 31 ) );
static_assert( !jkx::ValidVoiceMP( jkx::gameVariant_t::JK2MP, voiceTell + 1, 32 ) );
static_assert( !jkx::ValidVoiceMP( jkx::gameVariant_t::JK2MP, voiceCall, 32 ) );
static_assert( !jkx::ValidVoiceMP( jkx::gameVariant_t::JK2SP, voiceTell, 32 ) );
static_assert( !jkx::ValidVoiceMP( jkx::gameVariant_t::JK3SP, voiceCall, 32 ) );
static_assert( !jkx::ValidVoiceMP( jkx::gameVariant_t::JK3MP, voiceTell, 32 ) );
static_assert( jkx::ValidVoiceMP( jkx::gameVariant_t::JK3MP, voiceCall, 32 ) );
static_assert( !jkx::ValidVoiceMP( jkx::gameVariant_t::JK3MP, voiceCall + 1, 32 ) );
static_assert( jkx::ValidVoiceMP( jkx::gameVariant_t::JK2MP, jkx::VoiceIndexMP( jkx::VOICE_TAUNT, 0 ), 32 ) );
static_assert( !jkx::ValidVoiceMP( jkx::gameVariant_t::JK2MP, jkx::VoiceIndexMP( jkx::VOICE_TAUNT, 1 ), 32 ) );

// Team requests degrade to global in FFA, tells echo only to human senders.
static_assert( jkx::VoiceRecipientMP( jkx::VOICE_TEAM, false, false, false, true, false, false, false ) );
static_assert( !jkx::VoiceRecipientMP( jkx::VOICE_TEAM, true, false, false, false, false, false, false ) );
static_assert( !jkx::VoiceRecipientMP( jkx::VOICE_SAY, false, false, true, false, false, true, false ) );
static_assert( jkx::VoiceRecipientMP( jkx::VOICE_TELL, false, false, false, false, true, false, true ) );
static_assert( jkx::VoiceRecipientMP( jkx::VOICE_TELL, false, false, false, false, false, true, false ) );
static_assert( !jkx::VoiceRecipientMP( jkx::VOICE_TELL, false, false, false, false, false, true, true ) );
// Academy opponents hear the world voice, but spectators cannot issue calls.
static_assert( jkx::VoiceRecipientMP( jkx::VOICE_COMMAND, true, false, false, false, false, false, false ) );
static_assert( !jkx::VoiceRecipientMP( jkx::VOICE_COMMAND, true, true, false, true, false, false, false ) );
static_assert( !jkx::VoiceRecipientMP( jkx::VOICE_COMMAND, false, true, false, false, false, false, false ) );
}
