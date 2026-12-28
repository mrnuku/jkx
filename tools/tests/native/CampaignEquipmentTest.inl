// Copyright (C) 2026 JKX
// Both campaign commands reject dead players and leave overheal intact.
static_assert( jkx::BactaHealthSP( 0, 100 ) == 0 );
static_assert( jkx::BactaHealthSP( 1, 100 ) == 26 );
static_assert( jkx::BactaHealthSP( 69, 70 ) == 70 );
static_assert( jkx::BactaHealthSP( 100, 100 ) == 100 );
static_assert( jkx::BactaHealthSP( 125, 100 ) == 125 );
static_assert( !jkx::SeekerReadySP( 0, 1001, 1000 ) );
static_assert( !jkx::SeekerReadySP( 1, 1000, 1000 ) );
static_assert( jkx::SeekerReadySP( 1, 1001, 1000 ) );
static_assert( jkx::InventorySlotSP( 0 ) == 0 && jkx::InventorySlotSP( 1 ) == 1 );
static_assert( jkx::InventorySlotSP( 2 ) == 4 && jkx::InventorySlotSP( 3 ) == 2 && jkx::InventorySlotSP( 4 ) == 3 );
static_assert( jkx::UseSelectedItemSP( false, 1 ) && !jkx::UseSelectedItemSP( true, 1 ) );
static_assert( jkx::UseSelectedItemSP( true, 4 ) && !jkx::UseSelectedItemSP( true, 5 ) );
