// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/entity/LimbMotion.h"

static_assert( jkx::LimbThinkSP( jkx::gameVariant_t::JK3SP, true, false, 0 ) == jkx::limbThink_t::Captured );
static_assert( jkx::LimbThinkSP( jkx::gameVariant_t::JK3SP, true, true, 1001 ) == jkx::limbThink_t::Captured );
static_assert( jkx::LimbThinkSP( jkx::gameVariant_t::JK3SP, false, true, 1000 ) == jkx::limbThink_t::Flight );
static_assert( jkx::LimbThinkSP( jkx::gameVariant_t::JK3SP, false, true, 1001 ) == jkx::limbThink_t::Expire );
static_assert( jkx::LimbThinkSP( jkx::gameVariant_t::JK2SP, true, true, 1001 ) == jkx::limbThink_t::Expire );
static_assert( jkx::LimbThinkSP( jkx::gameVariant_t::JK3MP, true, false, 0 ) == jkx::limbThink_t::Flight );
static_assert( jkx::LimbThinkSP( jkx::gameVariant_t::JK2MP, true, false, 0 ) == jkx::limbThink_t::Flight );
static_assert( jkx::LimbThinkDelaySP( false, false ) == 100 );
static_assert( jkx::LimbLifetimeSP( true, 0 ) == 10000 && jkx::LimbLifetimeSP( true, 5000 ) == 15000 );
