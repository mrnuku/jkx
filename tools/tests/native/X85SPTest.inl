#include "src/game/jkx/sp/NPCFire.h"
#include "src/game/jkx/jk3sp/ai/Infantry.h"
#include "src/game/jkx/sp/script/Equipment.h"

static_assert( jkx::ScriptAimSP( 0.99f ) == 0 && jkx::ScriptAimSP( 1 ) == 1 );
static_assert( jkx::ScriptAimSP( 5.99f ) == 5 && jkx::ScriptAimSP( 6 ) == 0 );
static_assert( !jkx::SuppressChargeSP( true, true ) && jkx::SuppressChargeSP( true, false ) );
static_assert( !jkx::SuppressChargeSP( false, false ) );
static_assert( jkx::SparePrisonerSP( false, false, true, false, 0 ) );
static_assert( !jkx::SparePrisonerSP( true, false, true, false, 1 ) );
static_assert( !jkx::SparePrisonerSP( true, false, true, true, 0 ) );
static_assert( jkx::SparePrisonerSP( true, false, true, true, 4 ) );
static_assert( !jkx::SparePrisonerSP( true, true, false, false, 1 ) );
static_assert( jkx::SparePrisonerSP( true, false, false, false, 0 ) );
static_assert( jkx::ScriptWeaponOrderSP( "WP_BLASTER_PISTOL", false ) == -2 );
static_assert( jkx::ScriptWeaponOrderSP( "WP_BLASTER_PISTOL", true ) == 2 );
static_assert( jkx::ScriptWeaponSP( 2 ) == jkx::weapon_t::WP_BLASTER_PISTOL );
static_assert( jkx::ScriptWeaponSP( jkx::ScriptWeaponOrderSP( "WP_BRYAR_PISTOL", true ) ) ==
			   jkx::weapon_t::WP_BRYAR_PISTOL );
static_assert( jkx::BobaAlternateCommandJK3( jkx::weapon_t::WP_BLASTER, true ) );
static_assert( jkx::BobaAlternateCommandJK3( jkx::weapon_t::WP_DISRUPTOR, true ) );
static_assert( !jkx::BobaAlternateCommandJK3( jkx::weapon_t::WP_ROCKET_LAUNCHER, false ) );
static_assert( !jkx::BobaAlternateCommandJK3( jkx::weapon_t::WP_MELEE, true ) );
