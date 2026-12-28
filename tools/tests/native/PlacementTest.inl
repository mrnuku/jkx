// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/Placement.h"

static_assert( jkx::ScriptPlacement( jkx::gameVariant_t::JK2SP, false ) );
static_assert( jkx::ScriptPlacement( jkx::gameVariant_t::JK3SP, false ) );
static_assert( jkx::ScriptPlacement( jkx::gameVariant_t::JK3MP, false ) );
static_assert( !jkx::ScriptPlacement( jkx::gameVariant_t::JK3MP, true ) );
static_assert( !jkx::ScriptPlacement( jkx::gameVariant_t::JK2MP, false ) );
static_assert( !jkx::ScriptPlacement( jkx::gameVariant_t::NONE, false ) );
static_assert( jkx::ScriptOwnerPlacement( jkx::gameVariant_t::JK2SP, jkx::GAME_JK3, false ) );
static_assert( jkx::ScriptOwnerPlacement( jkx::gameVariant_t::JK3SP, jkx::GAME_JK2, false ) );
static_assert( !jkx::ScriptOwnerPlacement( jkx::gameVariant_t::JK2MP, jkx::GAME_JK3, false ) );
static_assert( !jkx::ScriptOwnerPlacement( jkx::gameVariant_t::JK3MP, jkx::GAME_JK2, false ) );
static_assert( jkx::ScriptOwnerPlacement( jkx::gameVariant_t::JK3MP, jkx::GAME_JK3, false ) );
static_assert( !jkx::ScriptOwnerPlacement( jkx::gameVariant_t::JK3MP, jkx::GAME_JK3, true ) );
static_assert( !jkx::ScriptOwnerPlacement( jkx::gameVariant_t::NONE, jkx::GAME_JK3, false ) );
static_assert( !jkx::ScriptOwnerPlacement( jkx::gameVariant_t::JK3SP, jkx::TITLE_UNSET, false ) );
static_assert( !jkx::BlocksPlacement( true, 2, 2 ) );
static_assert( !jkx::BlocksPlacement( false, 0, 7 ) );
static_assert( !jkx::BlocksPlacement( false, 2, 5 ) );
static_assert( jkx::BlocksPlacement( false, 2, 6 ) );
static_assert( jkx::BlocksPlacement( false, 5, 6 ) );
