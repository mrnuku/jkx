// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/WeaponShooterPolicy.h"
#include "src/game/jkx/sp/weapon/Melee.h"
#include "src/game/jkx/weapon/Strike.h"

namespace shooterFollowup {
using namespace jkx;
static_assert( SilentShooterJK3SP( gameVariant_t::JK3SP, "WP_SABER" ) );
static_assert( SilentShooterJK3SP( gameVariant_t::JK3SP, "wp_Turret" ) );
static_assert( SilentShooterJK3SP( gameVariant_t::JK3SP, "WP_NONE" ) );
static_assert( SilentShooterJK3SP( gameVariant_t::JK3SP, "NULL" ) );
static_assert( !SilentShooterJK3SP( gameVariant_t::JK3SP, "" ) );
static_assert( !SilentShooterJK3SP( gameVariant_t::JK3SP, "WP_TURRET_ALT" ) );
static_assert( !SilentShooterJK3SP( gameVariant_t::JK3SP, "WP_TURRE" ) );
static_assert( !SilentShooterJK3SP( gameVariant_t::JK3SP, "WP_BLASTER" ) );
static_assert( !SilentShooterJK3SP( gameVariant_t::JK3SP, "WP_NOGHRI_STICK" ) );
static_assert( !SilentShooterJK3SP( gameVariant_t::JK3MP, "WP_TURRET" ) );
static_assert( !SilentShooterJK3SP( gameVariant_t::JK2SP, "WP_TURRET" ) );
static_assert( !SilentShooterJK3SP( gameVariant_t::JK2MP, "WP_TURRET" ) );
static_assert( ShooterAttackJK3( false, weapon_t::WP_MELEE, true ) == npcAttack_t::Melee );
static_assert( ShooterAttackJK3( true, weapon_t::WP_MELEE, false ) == npcAttack_t::Melee );
static_assert( ShooterAttackJK3( false, weapon_t::WP_JAWA, true ) == npcAttack_t::Primary );
static_assert( ShooterAttackJK3( false, weapon_t::WP_SCEPTER, true ) == npcAttack_t::Primary );
static_assert( ShooterAttackJK3( false, weapon_t::WP_BOT_LASER, true ) == npcAttack_t::Primary );
static_assert( ShooterAttackJK3( false, weapon_t::WP_REPEATER, true ) == npcAttack_t::Secondary );
static_assert( ShooterAttackJK3( false, weapon_t::WP_TUSKEN_RIFLE, false ) == npcAttack_t::Melee );
static_assert( ShooterAttackJK3( false, weapon_t::WP_TUSKEN_RIFLE, true ) == npcAttack_t::Secondary );
static_assert( ShooterAttackJK3( false, weapon_t::WP_TUSKEN_STAFF, false ) == npcAttack_t::Animation );
static_assert( ShooterAttackJK3( false, weapon_t::WP_NOGHRI_STICK, true ) == npcAttack_t::Animation );
static_assert( WalkerShooterIndex( false, true ) == 1 && WalkerShooterIndex( true, false ) == 3 &&
			   WalkerShooterIndex( true, true ) == 4 );
static_assert( MeleeReachSP( false ) == 64 && MeleeDamageSP( false, false, false, false, 2, 1 ) == 15 );
static_assert( PunchDamageJK3MP( 1, false ) == 10 && BatonStrike( gameVariant_t::JK3MP ).shock == 700 );
} // namespace shooterFollowup
