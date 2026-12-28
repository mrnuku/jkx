// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/entity/ActorContact.h"
#include "../../../src/game/jkx/gamesys/Face.h"

namespace {
using jkx::gameVariant_t;
static_assert( jkx::ContactShadow( gameVariant_t::JK2SP, 1, false ) );
static_assert( !jkx::ContactShadow( gameVariant_t::JK2SP, 2, true ) );
static_assert( !jkx::ContactShadow( gameVariant_t::JK3SP, 2, false ) );
static_assert( jkx::ContactShadow( gameVariant_t::JK3SP, 2, true ) );
static_assert( !jkx::ContactShadow( gameVariant_t::JK3SP, 3, true ) );
static_assert( !jkx::ContactShadow( gameVariant_t::JK2MP, 2, true ) );
static_assert( !jkx::ContactShadow( gameVariant_t::JK3MP, 2, true ) );
// Clipping a mark at its centre preserves half the texture at the ledge.
static_assert( jkx::ShadowTexCoord( -24, 24 ) == 0.0f );
static_assert( jkx::ShadowTexCoord( 0, 24 ) == 0.5f );
static_assert( jkx::ShadowTexCoord( 14, 28 ) == 0.75f );
static_assert( jkx::ShadowTexCoord( 64, 64 ) == 1.0f );
static_assert( jkx::ExpireBlink( true, true ) && !jkx::ExpireBlink( true, false ) );
static_assert( !jkx::ExpireBlink( false, true ) );
}
