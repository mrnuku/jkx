// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/TargetPolicy.h"

static_assert( jkx::NullMarkerLifetime( jkx::gameVariant_t::JK2SP, 0 ) == 300 );
static_assert( jkx::NullMarkerLifetime( jkx::gameVariant_t::JK2SP, 1 ) == 300 );
static_assert( jkx::NullMarkerLifetime( jkx::gameVariant_t::JK3SP, 128 ) == 300 );
static_assert( jkx::NullMarkerLifetime( jkx::gameVariant_t::JK3SP, 129 ) == 0 );
static_assert( jkx::NullMarkerLifetime( jkx::gameVariant_t::JK2MP, 0 ) == 0 );
static_assert( jkx::NullMarkerLifetime( jkx::gameVariant_t::JK3MP, 0 ) == 0 );
