// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/DuelQueue.h"
#include "../../../src/game/jkx/mp/DuelSession.h"

static_assert( jkx::RegularDuelQueueMP( jkx::gameVariant_t::JK2MP, false, false ) );
static_assert( jkx::RegularDuelQueueMP( jkx::gameVariant_t::JK3MP, false, false ) );
static_assert( !jkx::RegularDuelQueueMP( jkx::gameVariant_t::NONE, false, false ) );
static_assert( !jkx::RegularDuelQueueMP( jkx::gameVariant_t::JK3MP, true, false ) );
static_assert( !jkx::RegularDuelQueueMP( jkx::gameVariant_t::JK3MP, false, true ) );
static_assert( jkx::DuelAdmissionMP( jkx::gameVariant_t::JK2MP, false, true, 200, 200, false ) );
static_assert( jkx::DuelAdmissionMP( jkx::gameVariant_t::JK3MP, true, true, 200, 200, false ) );
static_assert( !jkx::DuelAdmissionMP( jkx::gameVariant_t::JK3MP, false, false, 699, 200, true ) );
static_assert( jkx::DuelAdmissionMP( jkx::gameVariant_t::JK3MP, false, false, 700, 200, true ) );
static_assert( !jkx::DuelAdmissionMP( jkx::gameVariant_t::JK3MP, false, true, 700, 200, true ) );
static_assert( !jkx::DuelAdmissionMP( jkx::gameVariant_t::JK3MP, false, false, 700, 200, false ) );
static_assert( jkx::DuelQueueBeforeMP( 1, 3 ) );
static_assert( jkx::DuelQueueBeforeMP( 3, 0 ) );
static_assert( !jkx::DuelQueueBeforeMP( 2, 1 ) );
static_assert( !jkx::DuelQueueBeforeMP( 0, 3 ) );

constexpr bool CheckDuelQueueSessionMP( ) {
	const jkx::gameVariant_t variant = jkx::gameVariant_t::JK2MP;
	jkx::duelSession_t		 saved	 = { { 1, variant, 9, false, 1 }, 3, 2, jkx::duelTeam_t::UNASSIGNED, true, -1, 4 };
	return saved.Take( { 1, variant, 9, false } ) && saved.position == 4 && saved.seat < 0 &&
		   !saved.Take( { 1, variant, 9, false } );
}

static_assert( CheckDuelQueueSessionMP( ) );
