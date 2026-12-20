#include "src/game/jkx/entity/TrainPolicy.h"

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
static_assert( jkx::TrainDamage( 4, 100 ) == 0 && jkx::TrainDamage( 0, 0 ) == 2 && jkx::TrainDamage( 1, 150 ) == 150 );
