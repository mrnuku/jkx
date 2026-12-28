// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Communications.h"
#include "src/game/jkx/mp/ForceMenu.h"

constexpr bool ArenaMenuBoundsX6( bool academy ) {
	jkx::forceMenu_t menu;
	menu.academy = academy;
	menu.mouseX	 = 110;
	menu.mouseY	 = 49;
	if ( menu.Outside( 1.f ) || !menu.Outside( .75f ) || menu.Hit( 1.f ) != -1 ) {
		return false;
	}
	menu.mouseX = 320;
	menu.mouseY = 40;
	if ( !menu.Outside( 1.f ) ) {
		return false;
	}
	menu.mouseY = 130;
	menu.mouseX = academy ? 131 : 135;
	if ( menu.Hit( 1.f ) != -1 ) {
		return false;
	}
	menu.mouseX++;
	if ( menu.Hit( 1.f ) != jkx::forceMenu_t::Side ) {
		return false;
	}
	menu.mouseY = 455;
	return !menu.Outside( 1.f ) && menu.Hit( 1.f ) == -1;
}

constexpr bool ForceTabOrderXL( bool academy, int side ) {
	using fp = jkx::forceLoadout_t;
	jkx::forceMenu_t menu;
	menu.academy	 = academy;
	menu.powers.side = side;
	menu.teams		 = true;
	menu.selected	 = jkx::forceMenu_t::SaveTemplate;
	if ( menu.BackspaceRank( ) ) {
		return false;
	}
	for ( int i = 0; i <= 10; ++i ) {
		menu.Move( 1 );
		if ( menu.selected >= menu.Rank || menu.PowerRow( menu.selected ) != i || menu.BackspaceRank( ) != academy ) {
			return false;
		}
	}
	menu.Move( 1 );
	if ( menu.selected != menu.Commit ) {
		return false;
	}
	menu.powers.level[ fp::SaberOffense ] = 1;
	menu.Move( -1 );
	return menu.selected == fp::SaberThrow;
}

static_assert( ForceTabOrderXL( false, 1 ) && ForceTabOrderXL( false, 2 ) );
static_assert( ForceTabOrderXL( true, 1 ) && ForceTabOrderXL( true, 2 ) );

constexpr bool ForceLayoutXL( bool academy ) {
	jkx::forceMenu_t menu;
	menu.academy										   = academy;
	menu.mouseX											   = menu.PresetLeft( ) + 1;
	menu.mouseY											   = 279;
	if ( !menu.OverPresetList( 1.f ) || menu.OverPresetList( .75f ) || !menu.NeedsSaberAttack( ) ||
		 menu.ShowPower( jkx::forceLoadout_t::SaberDefense ) || menu.ShowPower( jkx::forceLoadout_t::SaberThrow ) ) {
		return false;
	}
	menu.teams											   = true;
	menu.powers.level[ jkx::forceLoadout_t::SaberOffense ] = 1;
	for ( int side = 1; side <= 2; ++side ) {
		menu.powers.side = side;
		int rows		 = 0;
		for ( int i = 0; i < menu.Rank; ++i ) {
			if ( !menu.ShowPower( i ) ) {
				continue;
			}
			menu.mouseX = 400;
			menu.mouseY = menu.PowerTop( i ) + 7;
			if ( menu.Hit( 1 ) != i || menu.Hit( .75f ) != i ) {
				return false;
			}
			rows |= 1 << menu.PowerRow( i );
		}
		if ( rows != 8191 ) {
			return false;
		}
	}
	menu.presetCount = 12;
	menu.preset		 = 9;
	menu.mouseX		 = 210;
	menu.mouseY		 = 177;
	if ( menu.Hit( 1 ) != menu.Preset || menu.PresetAtPointer( ) != 4 ) {
		return false;
	}
	menu.ScrollPresets( 1 );
	if ( menu.PresetAtPointer( ) != 5 || menu.preset != 9 ) {
		return false;
	}
	menu.ScrollPresets( 10 );
	menu.mouseY = 270;
	return menu.PresetAtPointer( ) == 12 && menu.preset == 9;
}

static_assert( ForceLayoutXL( false ) && ForceLayoutXL( true ) );
static_assert( ArenaMenuBoundsX6( false ) && ArenaMenuBoundsX6( true ) );
static_assert( jkx::VoiceShortcutJK3MP( 0, '!' ) == 0 && jkx::VoiceShortcutJK3MP( 0, '^' ) == 5 );
static_assert( jkx::VoiceShortcutJK3MP( 1, '3' ) == 2 && jkx::VoiceShortcutJK3MP( 1, '$' ) == -1 );
static_assert( jkx::VoiceShortcutJK3MP( 5, '5' ) == -1 && jkx::VoiceShortcutJK3MP( 5, '%' ) == -1 );
static_assert( jkx::VoiceShortcutJK3MP( 6, '0' ) == -1 );
