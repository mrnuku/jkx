// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/script/Equipment.h"

static_assert( jkx::ScriptSelectionSP( true, false, false, true ) == jkx::scriptSelection_t::Locked );
static_assert( jkx::ScriptSelectionSP( true, true, true, false ) == jkx::scriptSelection_t::Locked );
static_assert( jkx::ScriptSelectionSP( false, true, false, true ) == jkx::scriptSelection_t::Seat );
static_assert( jkx::ScriptSelectionSP( false, true, true, true ) == jkx::scriptSelection_t::Rider );
static_assert( jkx::ScriptSelectionSP( false, false, false, true ) == jkx::scriptSelection_t::Switch );
static_assert( jkx::ScriptSelectionSP( false, false, false, false ) == jkx::scriptSelection_t::Equip );
