// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/Inventory.h"
#include "src/game/jkx/sp/force/Persistence.h"

// A negative scripted count can cross zero, and subsequent pickups must
// pay back that balance before any Force power becomes available.
static constexpr int crystalDebt = 5 + jkx::ForceCrystalGain( 5, 100, -15 );
static_assert( crystalDebt == -10 );
static_assert( crystalDebt + jkx::ForceCrystalGain( crystalDebt, 100, 4 ) == -6 );
static_assert( crystalDebt + jkx::ForceCrystalGain( crystalDebt, 100 ) == 90 );
static_assert( crystalDebt + jkx::ForceCrystalGain( crystalDebt, 500 ) == 125 );
static_assert( jkx::ForceCrystalGain( 0, -7 ) == -7 );
static_assert( jkx::ForceCrystalGain( 100, 100, -15 ) == 25 );
static constexpr int crystalMinimum = -2147483647 - 1;
static_assert( jkx::ForceCrystalGain( crystalMinimum, 100, -1 ) == 0 );
static_assert( jkx::ForceCrystalGain( crystalMinimum, 100, 2147483647 ) == 2147483647 );
static_assert( jkx::ForceRegenBalanceJK3( crystalMinimum, 100, 0 ) == crystalMinimum + 1 );
static_assert( jkx::ForceRegenBalanceJK3( crystalDebt, 100, 0 ) == -9 );
static_assert( jkx::ForceRegenBalanceJK3( crystalDebt, 100, 12 ) == 2 );
static_assert( jkx::CampaignEntryPowerSP( 100, false, true, crystalDebt ) == crystalDebt );
static_assert( jkx::CampaignEntryPowerSP( 100, true, true, crystalDebt ) == 100 );
