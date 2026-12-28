// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/MissileFlight.h"

static_assert( jkx::RestingGrenadeMP( true, false, true, true ) );
static_assert( !jkx::RestingGrenadeMP( false, false, true, true ) );
static_assert( !jkx::RestingGrenadeMP( true, true, true, true ) );
static_assert( !jkx::RestingGrenadeMP( true, false, false, true ) );
static_assert( !jkx::RestingGrenadeMP( true, false, true, false ) );

// The same rest snapshot repairs late visibility and a hidden local impact.
static_assert( jkx::GrenadeCorrectionMP( true, false, true, false, false ) == jkx::grenadeCorrectionMP_t::Hold );
static_assert( jkx::GrenadeCorrectionMP( true, false, true, false, true ) == jkx::grenadeCorrectionMP_t::Hold );
static_assert( jkx::GrenadeCorrectionMP( true, false, false, true, true ) == jkx::grenadeCorrectionMP_t::Resume );
static_assert( jkx::GrenadeCorrectionMP( true, false, false, false, true ) == jkx::grenadeCorrectionMP_t::None );
static_assert( jkx::GrenadeCorrectionMP( true, false, false, true, false ) == jkx::grenadeCorrectionMP_t::None );
static_assert( jkx::GrenadeCorrectionMP( false, false, true, false, false ) == jkx::grenadeCorrectionMP_t::None );
static_assert( jkx::GrenadeCorrectionMP( true, true, true, false, false ) == jkx::grenadeCorrectionMP_t::None );
