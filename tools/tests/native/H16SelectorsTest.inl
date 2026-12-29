// Copyright (C) 2026 JKX
#include "src/game/jkx/hud/Selector.h"
#include "src/game/jkx/sp/WeaponSelection.h"
#include "src/game/jkx/sp/Inventory.h"

static_assert( !jkx::selector_t( 0, 0, 0 ).Visible( 0 ) );
static_assert( jkx::selector_t( 100, 101, 101 ).inventory );
static_assert( !jkx::selector_t( 100, 100, 100 ).inventory && !jkx::selector_t( 100, 100, 100 ).force );
static_assert( jkx::selector_t( 100, 101, 102 ).force && !jkx::selector_t( 100, 101, 102 ).inventory );
static_assert( jkx::selector_t( 0, 100, 0 ).Visible( 100 ) && !jkx::selector_t( 0, 100, 0 ).Visible( 101 ) );
static_assert( jkx::SelectionTimeSP( 100, 100, 0 ) == 100 && jkx::SelectionTimeSP( 100, 0, 101 ) == 230 );
static_assert( jkx::InventorySlotSP( 5 ) == 5 && jkx::InventorySlotSP( 6 ) == 6 );
static_assert( !jkx::UseSelectedItemSP( false, 5 ) && !jkx::UseSelectedItemSP( true, 6 ) );
