#include "../../../src/game/jkx/weapon/RocketIntercept.h"

static_assert( jkx::RocketHealthMP( jkx::gameVariant_t::JK3MP, true, false ) == 10 );
static_assert( jkx::RocketHealthMP( jkx::gameVariant_t::JK3MP, false, true ) == 10 );
static_assert( jkx::RocketHealthMP( jkx::gameVariant_t::JK3MP, false, false ) == 0 );
static_assert( jkx::RocketHealthMP( jkx::gameVariant_t::JK2MP, true, false ) == 0 );
static_assert( jkx::RocketHealthMP( jkx::gameVariant_t::JK2MP, false, true ) == 0 );
static_assert( jkx::RocketHealthMP( jkx::gameVariant_t::JK3SP, true, false ) == 0 );
static_assert( jkx::RocketHealthMP( jkx::gameVariant_t::JK2SP, false, true ) == 0 );
