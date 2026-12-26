#include "src/game/jkx/mp/Communications.h"
#include "src/game/jkx/mp/ForceMenu.h"

constexpr bool ArenaMenuBoundsX6( bool academy ) {
	jkx::forceMenu_t menu;
	menu.academy = academy;
	menu.mouseX	 = 100;
	menu.mouseY	 = 49;
	if ( menu.Outside( 1.f ) || !menu.Outside( .75f ) || menu.Hit( 1.f ) != -1 ) {
		return false;
	}
	menu.mouseX = 320;
	menu.mouseY = 24;
	if ( !menu.Outside( 1.f ) ) {
		return false;
	}
	menu.mouseY = 384;
	menu.mouseX = 189;
	if ( menu.Hit( 1.f ) != -1 ) {
		return false;
	}
	menu.mouseX = 190;
	if ( menu.Hit( 1.f ) != jkx::forceMenu_t::Side ) {
		return false;
	}
	menu.mouseY = 455;
	return !menu.Outside( 1.f ) && menu.Hit( 1.f ) == -1;
}

static_assert( ArenaMenuBoundsX6( false ) && ArenaMenuBoundsX6( true ) );
static_assert( jkx::VoiceShortcutJK3MP( 0, '!' ) == 0 && jkx::VoiceShortcutJK3MP( 0, '^' ) == 5 );
static_assert( jkx::VoiceShortcutJK3MP( 1, '3' ) == 2 && jkx::VoiceShortcutJK3MP( 1, '$' ) == -1 );
static_assert( jkx::VoiceShortcutJK3MP( 5, '5' ) == -1 && jkx::VoiceShortcutJK3MP( 5, '%' ) == -1 );
static_assert( jkx::VoiceShortcutJK3MP( 6, '0' ) == -1 );
