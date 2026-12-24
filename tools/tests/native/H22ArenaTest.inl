#include "src/game/jkx/mp/Communications.h"
#include "src/game/jkx/mp/ForceMenu.h"
#include "src/game/jkx/jk3mp/hud/SiegeMenu.h"

static_assert( jkx::VoiceOutsideJK3MP( 9, 110 ) && !jkx::VoiceOutsideJK3MP( 10, 100 ) );
static_assert( !jkx::VoiceOutsideJK3MP( 100, 171 ) && jkx::VoiceHitJK3MP( 1, 100, 171 ) == -1 );
static_assert( jkx::VoiceOutsideJK3MP( 190, 350 ) && jkx::VoiceOutsideJK3MP( 10, 360 ) );
static_assert( jkx::PromptSiegeClassJK3MP( false, false, true, false ) );
static_assert( !jkx::PromptSiegeClassJK3MP( true, false, true, false ) );
static_assert( !jkx::PromptSiegeClassJK3MP( false, true, true, false ) );
static_assert( !jkx::PromptSiegeClassJK3MP( false, false, false, false ) );
static_assert( !jkx::PromptSiegeClassJK3MP( false, false, true, true ) );
static_assert( jkx::SiegeFooterJK3MP( 325, 460 ) == 1 && jkx::SiegeFooterJK3MP( 480, 460 ) == 2 );
static_assert( jkx::SiegeFooterJK3MP( 479, 461 ) == 0 && jkx::SiegeFooterJK3MP( 630, 479 ) == 0 );
static_assert( jkx::SiegeSideHitJK3MP( 355, 66 ) == 1 && jkx::SiegeSideHitJK3MP( 455, 66 ) == 0 );
static_assert( jkx::SiegeSideHitJK3MP( 455, 67 ) == 2 && jkx::SiegeSideHitJK3MP( 500, 70 ) == 0 );
static_assert( jkx::SiegeClassHitJK3MP( 328, 165 ) == 0 && jkx::SiegeClassHitJK3MP( 373, 170 ) == -1 );
static_assert( jkx::SiegeClassHitJK3MP( 627, 209 ) == 5 && jkx::SiegeClassHitJK3MP( 627, 210 ) == -1 );

constexpr bool ForceFocusH22MP( bool academy ) {
	using menu	= jkx::forceMenu_t;
	using power = jkx::forceLoadout_t;
	menu draft;
	draft.academy	  = academy;
	draft.powers.side = 1;
	draft.teamForce	  = 1;
	draft.disabled	  = 1 << power::Push;
	draft.selected	  = menu::Commit;
	draft.Move( -1 );
	// Any disable mask hides Outcast allocation. Academy skips just Push.
	if ( ( academy ? draft.selected >= menu::Rank : draft.selected != menu::Cancel ) ||
		 !draft.Focusable( draft.selected ) || draft.Focusable( power::Push ) || draft.Focusable( power::Lightning ) ||
		 draft.Focusable( power::TeamHeal ) || draft.Focusable( menu::Side ) ) {
		return false;
	}
	draft.disabled = 0;
	draft.selected = menu::Commit;
	draft.Move( -1 );
	if ( draft.selected >= menu::Rank || !draft.Focusable( draft.selected ) || !draft.Focusable( power::Push ) ) {
		return false;
	}
	draft.mouseX = 209;
	draft.mouseY = 424;
	if ( draft.Hit( 1 ) != menu::Commit ) {
		return false;
	}
	draft.mouseX = 403;
	if ( draft.Hit( .75f ) != menu::Cancel ) {
		return false;
	}
	draft.mouseY = 384;
	if ( draft.Hit( 1 ) != -1 ) {
		return false;
	}
	draft.teamForce = 0;
	return draft.Hit( 1 ) == menu::Side;
}

static_assert( ForceFocusH22MP( false ) && ForceFocusH22MP( true ) );
