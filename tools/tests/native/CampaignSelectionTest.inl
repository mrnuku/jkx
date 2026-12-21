#include "../../../src/game/jkx/sp/WeaponSelection.h"

static_assert( !jkx::WeaponChangeReadySP( 999, 1000, false ) );
static_assert( jkx::WeaponChangeReadySP( 1000, 1000, false ) );
static_assert( jkx::WeaponChangeReadySP( 999, 0, false ) );
static_assert( jkx::WeaponChangeReadySP( 999, 1000, true ) );
