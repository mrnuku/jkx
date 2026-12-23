#include "../../../src/game/jkx/jk3mp/DuelResult.h"

// Equal scores keep slot order on disconnect, even though Academy uses
// health plus armor to settle a tied round at intermission.
static_assert( jkx::DuelDisconnectWinMP( jkx::gameVariant_t::JK2MP, 3, 5, 1, 2 ) );
static_assert( !jkx::DuelDisconnectWinMP( jkx::gameVariant_t::JK2MP, 3, 5, 2, 1 ) );
static_assert( !jkx::DuelDisconnectWinMP( jkx::gameVariant_t::JK2MP, 3, 5, 1, 1 ) );
static_assert( jkx::DuelDisconnectWinMP( jkx::gameVariant_t::JK2MP, 5, 3, 1, 1 ) );
static_assert( jkx::DuelDisconnectWinMP( jkx::gameVariant_t::JK3MP, 3, 5, 2, 1 ) );
static_assert( jkx::DuelDisconnectWinMP( jkx::gameVariant_t::JK3MP, 5, 3, 1, 2 ) );
static_assert( !jkx::DuelDisconnectWinMP( jkx::gameVariant_t::JK3MP, 3, -1, 2, 1 ) );
static_assert( !jkx::DuelDisconnectWinMP( jkx::gameVariant_t::JK3MP, 3, 3, 1, 2 ) );
static_assert( !jkx::DuelDisconnectWinMP( jkx::gameVariant_t::JK2SP, 3, 5, 1, 2 ) );
static_assert( !jkx::DuelDisconnectWinMP( jkx::gameVariant_t::JK3SP, 3, 5, 1, 2 ) );

// The first fallen double can be spectating when the round ends. A
// winning team awards only its surviving members, a loss includes both.
static_assert( jkx::PowerDuelResultJK3MP( true, false, false, 1 ) == 1 );
static_assert( jkx::PowerDuelResultJK3MP( true, true, true, 100 ) == 0 );
static_assert( jkx::PowerDuelResultJK3MP( true, false, false, 0 ) == 0 );
static_assert( jkx::PowerDuelResultJK3MP( false, true, true, 100 ) == -1 );
static_assert( jkx::PowerDuelResultJK3MP( false, false, false, 0 ) == -1 );
static_assert( jkx::PowerDuelResultJK3MP( false, false, true, 0 ) == 0 );
