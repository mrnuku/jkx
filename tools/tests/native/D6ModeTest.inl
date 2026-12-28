// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ArenaSpecial.h"

static_assert( jkx::SpecialRulesMP( jkx::gameVariant_t::JK2MP, true, false, false, 1 ) == jkx::HOLOCRON_DM );
static_assert( jkx::SpecialRulesMP( jkx::gameVariant_t::JK3MP, true, false, false, 1 ) == jkx::HOLOCRON_DM );
static_assert( jkx::SpecialRulesMP( jkx::gameVariant_t::JK2MP, true, false, false, 2 ) == jkx::MASTER_DM );
static_assert( jkx::SpecialRulesMP( jkx::gameVariant_t::JK3MP, true, false, false, 2 ) == jkx::MASTER_DM );
static_assert( jkx::SpecialRulesMP( jkx::gameVariant_t::JK2SP, true, false, false, 1 ) == jkx::NORMAL_DM );
static_assert( jkx::SpecialRulesMP( jkx::gameVariant_t::JK3SP, true, false, false, 2 ) == jkx::NORMAL_DM );
static_assert( jkx::SpecialRulesMP( jkx::gameVariant_t::NONE, true, false, false, 2 ) == jkx::NORMAL_DM );
static_assert( jkx::SpecialRulesMP( jkx::gameVariant_t::JK2MP, false, false, false, 2 ) == jkx::NORMAL_DM );
static_assert( jkx::SpecialRulesMP( jkx::gameVariant_t::JK3MP, true, true, false, 2 ) == jkx::NORMAL_DM );
static_assert( jkx::SpecialRulesMP( jkx::gameVariant_t::JK2MP, true, false, true, 1 ) == jkx::NORMAL_DM );
static_assert( jkx::SpecialRulesMP( jkx::gameVariant_t::JK3MP, true, false, false, 3 ) == jkx::NORMAL_DM );

static_assert( jkx::MasterFragMP( 2, 1, 2 ) == 1 );
static_assert( jkx::MasterFragMP( 2, 1, 1 ) == 1 );
static_assert( jkx::MasterFragMP( 2, 1, 3 ) == 3 );
static_assert( jkx::MasterFragMP( 2, 1, -1 ) == -1 );
static_assert( jkx::MasterProtectsMP( false, false, false, false, true ) );
static_assert( !jkx::MasterProtectsMP( false, false, false, false, false ) );
static_assert( !jkx::MasterProtectsMP( false, true, false, false, true ) );
static_assert( !jkx::MasterProtectsMP( false, false, true, false, true ) );
static_assert( !jkx::MasterProtectsMP( false, false, false, true, true ) );
static_assert( !jkx::MasterProtectsMP( true, false, false, false, true ) );
static_assert( jkx::MasterBladeDamageMP( 5, false, true ) == 5 );
static_assert( jkx::MasterBladeDamageMP( 6, false, true ) == 12 );
static_assert( jkx::MasterBladeDamageMP( 1, true, true ) == 1 );
static_assert( jkx::MasterBladeDamageMP( 2, true, true ) == 4 );
static_assert( jkx::MasterBladeDamageMP( 30, true, true ) == 60 );
static_assert( jkx::MasterBladeDamageMP( 30, true, false ) == 30 );
