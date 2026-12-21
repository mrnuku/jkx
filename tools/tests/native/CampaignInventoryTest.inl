#include "src/game/jkx/sp/Inventory.h"

static_assert( jkx::ForceCrystalGain( 0, 100 ) == 100 );
static_assert( jkx::ForceCrystalGain( 50, 100 ) == 75 );
static_assert( jkx::ForceCrystalGain( 99, 100, 1 ) == 1 );
static_assert( jkx::ForceCrystalGain( 100, 100, 1 ) == 25 );
static_assert( jkx::ForceCrystalGain( 175, 1 ) == 25 );
static_assert( jkx::ForceCrystalGain( 190, 100 ) == 10 );
static_assert( jkx::ForceCrystalGain( 200, 100 ) == 0 );
static_assert( jkx::ForceCrystalGain( 60, 2147483647 ) == 65 );

static_assert( jkx::AcceptSecurityKey( 4 ) && !jkx::AcceptSecurityKey( 5 ) );
static_assert( jkx::SECURITY_KEY_BYTES == 24 );
static_assert( jkx::FreeSecurityKeySlot( { } ) == 0 );
static_assert( jkx::FreeSecurityKeySlot( { "A", "", "B", "", "C" } ) == 1 );
static_assert( jkx::FreeSecurityKeySlot( { "A", "A", "B", "C", "" } ) == 4 );
static_assert( jkx::FreeSecurityKeySlot( { "A", "A", "B", "C", "D" } ) == -1 );
static_assert( jkx::BatteryTransfer( 2499, 1000 ) == 1 && jkx::BatteryTransfer( 2500, 1000 ) == 0 );
static_assert( jkx::BatteryTransfer( 100, 1000 ) == 1000 && jkx::BatteryTransfer( 0, 0 ) == 0 );
static_assert( jkx::GonkReserve( 0 ) == 2000 && jkx::GonkReserve( 1 ) == 1875 );
static_assert( jkx::GonkReserve( 2 ) == 1250 && jkx::GonkReserve( 3 ) == 1250 );
