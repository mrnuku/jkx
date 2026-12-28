// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/UsablePolicy.h"

static_assert( jkx::WallRegistered( jkx::gameVariant_t::JK2SP ) );
static_assert( jkx::WallRegistered( jkx::gameVariant_t::JK3SP ) );
static_assert( jkx::WallRegistered( jkx::gameVariant_t::JK3MP ) );
static_assert( !jkx::WallRegistered( jkx::gameVariant_t::JK2MP ) );
static_assert( !jkx::WallRegistered( jkx::gameVariant_t::NONE ) );
static_assert( jkx::WallChange( jkx::gameVariant_t::JK2SP, false, 1 ) == jkx::wallChange_t::Solid );
static_assert( jkx::WallChange( jkx::gameVariant_t::JK3MP, true, 0 ) == jkx::wallChange_t::Hide );
static_assert( jkx::WallChange( jkx::gameVariant_t::JK3SP, false, 1 ) == jkx::wallChange_t::Hide );
static_assert( jkx::WallChange( jkx::gameVariant_t::JK3SP, false, 0 ) == jkx::wallChange_t::Restore );
static_assert( jkx::BrushControlsPortal( false, true, 64 ) && jkx::BrushControlsPortal( true, true, 128 ) );
static_assert( !jkx::BrushControlsPortal( false, true, 1 ) && !jkx::BrushControlsPortal( true, true, 65 ) );
static_assert( !jkx::BrushControlsPortal( true, false, 0 ) && jkx::BrushControlsPortal( false, false, 0 ) );
