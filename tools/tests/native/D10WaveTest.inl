// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/SiegeWave.h"

static_assert( jkx::SiegeWaveDelayJK3MP( 20 ) == 20000 );
static_assert( jkx::SiegeWaveDelayJK3MP( 2147484 ) == 0 );
static_assert( !jkx::SiegeWaveDueJK3MP( 20000, 0, 20000 ) );
static_assert( jkx::SiegeWaveDueJK3MP( 20016, 0, 20000 ) );
static_assert( !jkx::SiegeWaveDueJK3MP( 40016, 20016, 20000 ) );
static_assert( jkx::SiegeWaveDueJK3MP( 40017, 20016, 20000 ) );
static_assert( !jkx::SiegeWaveDueJK3MP( 40017, 0, 0 ) );
static_assert( !jkx::SiegeQueueJK3MP( 1500, 1500, true ) );
static_assert( jkx::SiegeQueueJK3MP( 1501, 1500, true ) );
static_assert( !jkx::SiegeQueueJK3MP( 2500, 1500, false ) );
static_assert( jkx::SiegeQueueJK3MP( 2501, 1500, false ) );
