// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/TrainPolicy.h"

static_assert( jkx::TrainFighter( jkx::gameVariant_t::JK2SP, 2048 ) );
static_assert( jkx::TrainFighter( jkx::gameVariant_t::JK3SP, 2049 ) );
static_assert( !jkx::TrainFighter( jkx::gameVariant_t::JK3SP, 256 ) );
static_assert( !jkx::TrainFighter( jkx::gameVariant_t::JK2MP, 2048 ) );
static_assert( !jkx::TrainFighter( jkx::gameVariant_t::JK3MP, 2048 ) );

static_assert( jkx::TrainStarts( jkx::gameVariant_t::JK2MP, true, 0 ) );
static_assert( !jkx::TrainStarts( jkx::gameVariant_t::JK3MP, true, 0 ) );
static_assert( jkx::TrainStarts( jkx::gameVariant_t::JK2SP, false, 0 ) );
static_assert( jkx::TrainStarts( jkx::gameVariant_t::JK3SP, true, 1 ) );
static_assert( !jkx::TrainPathValid( jkx::gameVariant_t::JK2MP, 2, false ) );
static_assert( jkx::TrainPathValid( jkx::gameVariant_t::JK2MP, 2, true ) );
static_assert( jkx::TrainPathValid( jkx::gameVariant_t::JK3MP, 2, false ) );
static_assert( !jkx::TrainPathValid( jkx::gameVariant_t::JK3SP, 1, true ) );
static_assert( !jkx::TrainLinear( jkx::gameVariant_t::JK3MP, false, false ) );
static_assert( jkx::TrainLinear( jkx::gameVariant_t::JK3MP, false, true ) );
static_assert( jkx::TrainLinear( jkx::gameVariant_t::JK2MP, false, false ) );
static_assert( !jkx::TrainLinear( jkx::gameVariant_t::JK2SP, false, true ) );
static_assert( jkx::TrainLinear( jkx::gameVariant_t::JK3SP, true, false ) );
static_assert( jkx::TrainDuration( 50, 0, 0 ) == 500 && jkx::TrainDuration( 50, 60, 0 ) == 833 );
static_assert( jkx::TrainDuration( 50, 60, 200 ) == 250 && jkx::TrainDuration( 50, 60, -3 ) == 50000 );
static_assert( jkx::TrainDuration( 0, 20, 100 ) == 1 );
static_assert( jkx::TrainHiddenSP( 2, false, false ) && jkx::TrainHiddenSP( 2, true, false ) );
static_assert( jkx::TrainHiddenSP( 0, true, true ) && !jkx::TrainHiddenSP( 0, true, false ) );
static_assert( !jkx::TrainHiddenSP( 0, false, true ) );
static_assert( jkx::TrainDamage( 4, 100 ) == 0 && jkx::TrainDamage( 0, 0 ) == 2 && jkx::TrainDamage( 1, 150 ) == 150 );
static_assert( jkx::TrainCrush( jkx::gameVariant_t::JK2MP, 32, 2, true, false, false ) == 2 );
static_assert( jkx::TrainCrush( jkx::gameVariant_t::JK3MP, 32, 7, true, true, false ) == 7 );
static_assert( jkx::TrainCrush( jkx::gameVariant_t::JK3MP, 36, jkx::TrainDamage( 36, 7 ), true, false, false ) == 0 );
static_assert( jkx::TrainCrush( jkx::gameVariant_t::JK3MP, 4, 0, true, true, false ) == 999 );
static_assert( jkx::TrainCrush( jkx::gameVariant_t::JK3MP, 32, 7, false, false, true ) == 999 );
static_assert( jkx::TrainCrush( jkx::gameVariant_t::JK2MP, 32, 7, false, false, true ) == 0 );
static_assert( jkx::TrainCrush( jkx::gameVariant_t::JK2MP, 0, 2, true, false, false ) == 0 );
static_assert( jkx::TrainCrush( jkx::gameVariant_t::JK3SP, 32, 7, true, true, false ) == 0 );
static_assert( jkx::UnlockTrain( jkx::gameVariant_t::JK3MP, 16 ) );
static_assert( !jkx::UnlockTrain( jkx::gameVariant_t::JK2MP, 16 ) );
static_assert( jkx::TrainReverseTime( 5250, 1000, 5000, 6000, false, 0 ) == 4500 );
static_assert( jkx::TrainReverseTime( 5250, 1000, 5000, 6100, false, 0 ) == 4400 );
static_assert( jkx::TrainReverseTime( 5500, 1000, 5000, 0, false, 0 ) == 5000 );
static_assert( jkx::TrainReverseTime( 6250, 1000, 5000, 6000, false, 0 ) == 6250 );
static_assert( jkx::TrainReverseTime( 5250, 1000, 5000, 6000, true, 0 ) == 4250 );
static_assert( jkx::TrainReverseTime( 5250, 1000, 5000, 6000, true, 45 ) == 4750 );
static_assert( jkx::TrainReverseTime( 5250, 1000, 5000, 6000, true, 90 ) == 5250 );
