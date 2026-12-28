// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/WeaponShooterPolicy.h"

static_assert( jkx::ArenaShooter( jkx::gameVariant_t::JK2MP, true, false ) );
static_assert( jkx::ArenaShooter( jkx::gameVariant_t::JK3MP, true, false ) );
static_assert( jkx::ArenaShooter( jkx::gameVariant_t::JK3MP, false, true ) );
static_assert( !jkx::ArenaShooter( jkx::gameVariant_t::JK3MP, false, false ) );
static_assert( !jkx::ArenaShooter( jkx::gameVariant_t::JK2MP, false, true ) );
static_assert( !jkx::ArenaShooter( jkx::gameVariant_t::JK3SP, false, true ) );
static_assert( !jkx::ArenaShooter( jkx::gameVariant_t::JK2SP, true, false ) );
static_assert( jkx::ShooterLobTarget( false, true, true, false ) );
static_assert( jkx::ShooterLobTarget( false, true, false, true ) );
static_assert( !jkx::ShooterLobTarget( false, true, false, false ) );
static_assert( !jkx::ShooterLobTarget( false, false, false, true ) );
static_assert( !jkx::ShooterLobTarget( true, true, true, true ) );

static_assert( jkx::WeaponShooterWait( false, 0, 0, 0 ) == 500 );
static_assert( jkx::WeaponShooterWait( false, 250, 400, 0.502f ) == 450 );
static_assert( jkx::WeaponShooterWait( true, 250, 400, 0.502f ) == 250 );
static_assert( jkx::WeaponShooterWait( false, 50, 0, 0 ) == 50 );
static_assert( jkx::EarlierShooterTarget( 6, 7 ) );
static_assert( !jkx::EarlierShooterTarget( 7, 6 ) );
static_assert( !jkx::EarlierShooterTarget( 6, 6 ) );
static_assert( jkx::EarlierShooterTarget( 6, 0 ) && !jkx::EarlierShooterTarget( 0, 6 ) );
static_assert( jkx::WeaponShooterAim( false, -18864, -18584 ) == 280 );
static_assert( jkx::WeaponShooterAim( true, -18864, -18584 ) == -18584 );
static_assert( jkx::WeaponShooterMuzzleMP( jkx::weapon_t::WP_ROCKET_LAUNCHER ).right == 8 );
static_assert( jkx::WeaponShooterMuzzleMP( jkx::weapon_t::WP_REPEATER ).right == 4.5f );
static_assert( jkx::WeaponShooterMuzzleMP( jkx::weapon_t::WP_THERMAL ).up == -4 );
static_assert( jkx::WeaponShooterMuzzleMP( jkx::weapon_t::WP_TRIP_MINE ).up == -10 );
