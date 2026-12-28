// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/entity/ActorContact.h"

namespace {
using jkx::gameVariant_t;
static_assert( !jkx::ActorShadow( gameVariant_t::JK2SP, 0, false, false, false, false ) );
static_assert( jkx::ActorShadow( gameVariant_t::JK2SP, 1, false, true, false, false ) );
static_assert( !jkx::ActorShadow( gameVariant_t::JK3SP, 1, false, false, false, true ) );
static_assert( !jkx::ActorShadow( gameVariant_t::JK2MP, 1, false, true, false, false ) );
static_assert( !jkx::ActorShadow( gameVariant_t::JK3MP, 2, true, false, false, false ) );
static_assert( !jkx::ActorShadow( gameVariant_t::JK2MP, 1, false, false, true, false ) );
static_assert( jkx::ActorShadowRadius( gameVariant_t::JK2SP, false, false, false, false ) == 16 );
static_assert( jkx::ActorShadowRadius( gameVariant_t::JK3SP, false, false, true, false ) == 64 );
static_assert( jkx::ActorShadowRadius( gameVariant_t::JK2MP, false, false, false, false ) == 24 );
static_assert( jkx::ActorShadowRadius( gameVariant_t::JK3MP, true, false, false, false ) == 0 );
static_assert( jkx::ActorShadowRadius( gameVariant_t::JK3MP, false, false, false, true ) == 8 );
static_assert( jkx::WakeHeight( true, 10 ) == 32 && jkx::WakeHeight( false, 10 ) == 15 );
static_assert( jkx::WakeHeight( false, 96 ) == 32 );
static_assert( jkx::WakeDelay( 0 ) == 125 && jkx::WakeDelay( 0.999f ) == 174 );
static_assert( jkx::WakeAlpha( 0 ) == 0.2f && jkx::WakeAlpha( 4096 ) == 0.5f );
static_assert( jkx::WakeAlpha( 8192 ) == 0.8f && jkx::WakeAlpha( 9999 ) == 0.8f );
} // namespace
