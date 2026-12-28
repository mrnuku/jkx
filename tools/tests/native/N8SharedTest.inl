// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/PainVoice.h"

namespace {
using painVariant_t = jkx::gameVariant_t;
static_assert( jkx::NPCPainVoice( painVariant_t::JK2SP, 49, 200, false, 500, 500, 500 ) == 100 );
static_assert( jkx::NPCPainVoice( painVariant_t::JK3SP, 50, 200, false, 0, 500, 500 ) == 75 );
static_assert( jkx::NPCPainVoice( painVariant_t::JK2SP, 100, 200, false, 0, 500, 500 ) == 50 );
static_assert( jkx::NPCPainVoice( painVariant_t::JK3SP, 150, 200, false, 0, 500, 500 ) == 25 );
static_assert( jkx::NPCPainVoice( painVariant_t::JK3MP, 49, 200, false, 0, 500, 500 ) == 25 );
static_assert( jkx::NPCPainVoice( painVariant_t::JK3MP, 75, 100, false, 0, 500, 500 ) == 100 );
static_assert( jkx::NPCPainVoice( painVariant_t::JK2MP, 75, 100, false, 0, 500, 500 ) == 0 );
static_assert( jkx::NPCPainVoice( painVariant_t::JK3MP, 75, 100, true, 0, 500, 500 ) == 0 );
static_assert( jkx::NPCPainVoice( painVariant_t::JK3SP, 75, 100, false, 501, 500, 500 ) == 0 );
static_assert( jkx::NPCPainVoice( painVariant_t::JK2SP, 75, 100, false, 0, 501, 500 ) == 0 );
static_assert( jkx::NPCPainVoice( painVariant_t::JK2SP, 75, 0, false, 0, 500, 500 ) == 0 );
static_assert( jkx::NPCPainAlias( 100, true ) == 0 && jkx::NPCPainAlias( 25, true ) == 3 );
static_assert( jkx::NPCPainAlias( 100, false ) == 3 && jkx::NPCPainAlias( 25, false ) == 0 );
}
