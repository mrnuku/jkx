// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ai/BotFrame.h"

static_assert( jkx::BotCommandFrameMP( jkx::gameVariant_t::JK2MP, true ) );
static_assert( jkx::BotCommandFrameMP( jkx::gameVariant_t::JK3MP, true ) );
static_assert( !jkx::BotCommandFrameMP( jkx::gameVariant_t::JK2SP, true ) );
static_assert( !jkx::BotCommandFrameMP( jkx::gameVariant_t::JK3SP, true ) );
static_assert( !jkx::BotCommandFrameMP( jkx::gameVariant_t::NONE, true ) );
static_assert( !jkx::BotCommandFrameMP( jkx::gameVariant_t::JK2MP, false ) );
static_assert( !jkx::BotCommandFrameMP( jkx::gameVariant_t::JK3MP, false ) );

static_assert( jkx::BotRespawnAttackMP( jkx::gameVariant_t::JK2MP, 4, 0, 0 ) );
static_assert( !jkx::BotRespawnAttackMP( jkx::gameVariant_t::JK2MP, 5, 101, 100 ) );
static_assert( !jkx::BotRespawnAttackMP( jkx::gameVariant_t::JK2MP, 4, 100, 100 ) );
static_assert( jkx::BotRespawnAttackMP( jkx::gameVariant_t::JK2MP, 4, 101, 100 ) );
static_assert( jkx::BotRespawnAttackMP( jkx::gameVariant_t::JK3MP, 4, 99, 100 ) );
static_assert( !jkx::BotRespawnAttackMP( jkx::gameVariant_t::JK3MP, 5, 101, 100 ) );
static_assert( !jkx::BotRespawnAttackMP( jkx::gameVariant_t::JK2SP, 0, 0, 0 ) );
static_assert( !jkx::BotRespawnAttackMP( jkx::gameVariant_t::JK3SP, 0, 0, 0 ) );
