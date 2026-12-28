// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/entity/UsablePolicy.h"

namespace {
using jkx::gameVariant_t;
static_assert( jkx::UsableByPlayer( gameVariant_t::JK2MP, true, 0, false ) );
static_assert( !jkx::UsableByPlayer( gameVariant_t::JK2MP, false, 64, false ) );
static_assert( !jkx::UsableByPlayer( gameVariant_t::JK2SP, true, 32 | 64, false ) );
static_assert( !jkx::UsableByPlayer( gameVariant_t::JK3SP, true, 32, true ) );
static_assert( jkx::UsableByPlayer( gameVariant_t::JK3MP, true, 32 | 64, false ) );
static_assert( jkx::UsableByPlayer( gameVariant_t::JK3SP, true, 8, true ) );
static_assert( !jkx::UsableByPlayer( gameVariant_t::JK3SP, true, 8, false ) );
static_assert( jkx::RemovableUsable( gameVariant_t::JK2SP, 1, 0, true ) );
static_assert( jkx::RemovableUsable( gameVariant_t::JK3SP, 16, 0, true ) );
static_assert( jkx::RemovableUsable( gameVariant_t::JK3MP, 0, 0, true ) );
static_assert( !jkx::RemovableUsable( gameVariant_t::JK3MP, 8, 0, true ) );
static_assert( !jkx::RemovableUsable( gameVariant_t::JK2MP, 0, 0, true ) );
static_assert( !jkx::RemovableUsable( gameVariant_t::JK3SP, 1, 2, true ) );
static_assert( !jkx::RemovableUsable( gameVariant_t::JK2SP, 0, 0, false ) );
static_assert( !jkx::UsableShader( gameVariant_t::JK2MP, 5 ) );
static_assert( jkx::UsableShader( gameVariant_t::JK3MP, 5 ) );
static_assert( jkx::NextUsableFrame( 0, 1 ) == 1 && jkx::NextUsableFrame( 1, 1 ) == 0 );
static_assert( jkx::ToggleStaticShader( gameVariant_t::JK2SP, 4 ) );
static_assert( !jkx::ToggleStaticShader( gameVariant_t::JK3SP, 4 ) );
static_assert( jkx::ToggleStaticShader( gameVariant_t::JK3SP, 8 ) );
static_assert( jkx::ToggleStaticShader( gameVariant_t::JK3MP, 4 ) );
static_assert( !jkx::ToggleStaticShader( gameVariant_t::JK2MP, 4 ) );
static_assert( jkx::StaticMoveTimeJK2MP( jkx::staticMove_t::pos1, 100, 0 ) == 51 );
static_assert( jkx::StaticMoveTimeJK2MP( jkx::staticMove_t::opening, 125, 150 ) == 0 );
static_assert( jkx::StaticMoveTimeJK2MP( jkx::staticMove_t::closing, 151, 150 ) == 1 );
}
