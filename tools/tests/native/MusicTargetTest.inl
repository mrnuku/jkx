#include "src/game/jkx/entity/MusicTarget.h"

static_assert( jkx::ChangeTargetMusic( jkx::gameVariant_t::JK2SP, false ) );
static_assert( jkx::ChangeTargetMusic( jkx::gameVariant_t::JK3SP, false ) );
static_assert( jkx::ChangeTargetMusic( jkx::gameVariant_t::JK3MP, false ) );
static_assert( !jkx::ChangeTargetMusic( jkx::gameVariant_t::JK2MP, false ) );
static_assert( !jkx::ChangeTargetMusic( jkx::gameVariant_t::NONE, false ) );
static_assert( !jkx::ChangeTargetMusic( jkx::gameVariant_t::JK3MP, true ) );
static_assert( !jkx::ChangeTargetMusic( jkx::gameVariant_t::JK3SP, true ) );

static_assert( jkx::ArenaLevelMusic( jkx::gameVariant_t::JK2MP, false ) );
static_assert( jkx::ArenaLevelMusic( jkx::gameVariant_t::JK3MP, false ) );
static_assert( !jkx::ArenaLevelMusic( jkx::gameVariant_t::JK3MP, true ) );
static_assert( !jkx::ArenaLevelMusic( jkx::gameVariant_t::JK2SP, false ) );
static_assert( !jkx::ArenaLevelMusic( jkx::gameVariant_t::JK3SP, false ) );
