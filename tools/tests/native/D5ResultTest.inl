// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/DuelResult.h"
#include "../../../src/game/jkx/mp/DuelResult.h"

constexpr bool ExitDiagnosticsJK3MP( ) {
	using namespace jkx;
	constexpr gameVariant_t arena = gameVariant_t::JK3MP;
	return !ExitDiagnosticJK3MP( gameVariant_t::JK2MP, true, exitReasonJK3MP_t::Kills ) &&
		   !ExitDiagnosticJK3MP( arena, false, exitReasonJK3MP_t::Time ) &&
		   !ExitDiagnosticJK3MP( arena, true, exitReasonJK3MP_t::Other ) &&
		   ExitDiagnosticJK3MP( arena, true, exitReasonJK3MP_t::Time )[ 0 ] == 'T' &&
		   ExitDiagnosticJK3MP( arena, true, exitReasonJK3MP_t::DuelWins )[ 0 ] == 'D' &&
		   ExitDiagnosticJK3MP( arena, true, exitReasonJK3MP_t::Red )[ 12 ] == '1' &&
		   ExitDiagnosticJK3MP( arena, true, exitReasonJK3MP_t::Blue )[ 12 ] == '2' &&
		   ExitDiagnosticJK3MP( arena, true, exitReasonJK3MP_t::Kills )[ 12 ] == '3';
}

static_assert( ExitDiagnosticsJK3MP( ) );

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
