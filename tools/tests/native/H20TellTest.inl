// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ArenaChat.h"
#include "../../../src/game/jkx/mp/ArenaVoice.h"

namespace {
// A direct tell may reach the listen host. tcmd retains Raven's slot-zero guard.
static_assert( jkx::CrosshairRecipientMP( 0, 4, 100, 1100, false ) );
static_assert( !jkx::CrosshairRecipientMP( 0, 4, 100, 1100, true ) );
static_assert( jkx::CrosshairRecipientMP( 3, 4, 100, 1100, true ) );
static_assert( !jkx::CrosshairRecipientMP( 3, 4, 100, 1101, false ) );
static_assert( !jkx::CrosshairRecipientMP( 3, 4, 100, 99, false ) );
static_assert( !jkx::CrosshairRecipientMP( -1, 4, 100, 100, false ) );
static_assert( !jkx::CrosshairRecipientMP( 4, 4, 100, 100, true ) );

// Neither a stale tell nor a numbered order may become a last-attacker request.
static_assert( jkx::AttackerRequestMP( 255, -1, jkx::ARENA_TELL_TEXT ) );
static_assert( !jkx::AttackerRequestMP( 255, 0, jkx::ARENA_TELL_TEXT ) );
static_assert( !jkx::AttackerRequestMP( 1, -1, jkx::ARENA_TELL_TEXT ) );
static_assert( !jkx::AttackerRequestMP( 255, -1, 6 ) );
constexpr int voiceAttacker = jkx::VoiceIndexMP( jkx::VOICE_ATTACKER, 33 );
static_assert( jkx::ValidVoiceMP( jkx::gameVariant_t::JK2MP, voiceAttacker, 32 ) );
static_assert( !jkx::ValidVoiceMP( jkx::gameVariant_t::JK2MP, voiceAttacker + 1, 32 ) );
static_assert( !jkx::ValidVoiceMP( jkx::gameVariant_t::JK2MP, voiceAttacker | 512, 32 ) );
static_assert( !jkx::ValidVoiceMP( jkx::gameVariant_t::JK2MP, voiceAttacker | 1024, 32 ) );
static_assert( !jkx::ValidVoiceMP( jkx::gameVariant_t::JK3MP, voiceAttacker, 32 ) );
static_assert( !jkx::ValidVoiceMP( jkx::gameVariant_t::JK2SP, voiceAttacker, 32 ) );
static_assert( !jkx::ValidVoiceMP( jkx::gameVariant_t::JK3SP, voiceAttacker, 32 ) );
}
