// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/gamesys/ViewFeedback.h"
#include "../../../src/game/jkx/jk3mp/entity/ShakePolicy.h"

static_assert( jkx::ExplosionShake( jkx::gameVariant_t::JK2SP ) );
static_assert( !jkx::ExplosionShake( jkx::gameVariant_t::JK2MP ) );
static_assert( jkx::ExplosionShake( jkx::gameVariant_t::JK3SP ) );
static_assert( jkx::ExplosionShake( jkx::gameVariant_t::JK3MP ) );
static_assert( !jkx::ExplosionShake( jkx::gameVariant_t::NONE ) );
static_assert( jkx::ShakeAmplitude( 18 ) == 16 );
static_assert( jkx::ShakeFov( jkx::gameVariant_t::JK2MP, 110 ) == 90 );
static_assert( jkx::ShakeStrength( 4, 500, 1000, 90 ) == 2 );
static_assert( jkx::ShakeStrength( 4, 500, 1000, 45 ) == 3 );
static_assert( jkx::ShakeStrength( 4, 1001, 1000, 45 ) == 0 );
static_assert( jkx::ShakeStrength( 4, 0, 0, 90 ) == 0 );
