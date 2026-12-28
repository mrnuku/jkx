// Copyright (C) 2026 JKX
// Keep the retail holdable tags separate from SP inventory indices and usercmd impulses.
struct academyHoldable_t {
	int	 tag;
	bool jkxHudState::*owned;
	const char		  *label;
	const char		  *icon;
};

// The selector counts the jetpack and dispensers but BG_IsItemSelectable skips them.
static constexpr academyHoldable_t academyHoldables[] = {
	{ 1, &jkxHudState::seeker, "ITEM_SEEKER", "seeker" },
	{ 2, &jkxHudState::portableShield, "ITEM_SHIELD", "shieldwall" },
	{ 3, &jkxHudState::medpac, "ITEM_MEDPAC", "bacta" },
	{ 4, &jkxHudState::medpacBig, "ITEM_MEDPAC_BIG", "big_bacta" },
	{ 5, &jkxHudState::binoculars, "ITEM_BINOCULARS", "zoom" },
	{ 6, &jkxHudState::sentry, "ITEM_SENTRY_GUN", "sentrygun" },
	{ 7, &jkxHudState::jetpack, NULL, NULL },
	{ 8, &jkxHudState::healthDispenser, NULL, NULL },
	{ 9, &jkxHudState::ammoDispenser, NULL, NULL },
	{ 10, &jkxHudState::eweb, "ITEM_EWEB_HOLDABLE", "eweb" },
	{ 11, &jkxHudState::cloak, "ITEM_CLOAK", "cloak" } };

void jkxClassicHud::CycleInvenJK3MP( idPlayer &player, const char *command ) {
	if ( !player.IsType( jkxMultiplayerPlayer::Type ) || player.health <= 0 || player.spectating ) {
		return;
	}
	const jkxHudState state( static_cast<const jkxMultiplayerPlayer &>( player ) );
	const bool		  use	   = !idStr::Icmp( command, "invuse" );
	const bool		  previous = !idStr::Icmp( command, "invprev" );
	int				 &selected = player.classicSelector.item;
	const int		  count	   = sizeof( academyHoldables ) / sizeof( academyHoldables[ 0 ] );
	const int		  step	   = previous ? -1 : 1;
	int				  index	   = previous ? 0 : count - 1;
	for ( int i = 0; i < count; ++i ) {
		if ( academyHoldables[ i ].tag == selected ) {
			index = i;
			break;
		}
	}
	for ( int i = 0; i < count; ++i ) {
		if ( !use || !selected ) {
			index = ( index + step + count ) % count;
		}
		const academyHoldable_t &item = academyHoldables[ index ];
		if ( item.icon && state.*item.owned && ( !use || !selected || item.tag == selected ) ) {
			selected = item.tag;
			if ( use ) {
				static_cast<jkxMultiplayerPlayer &>( player ).TapItemMP( );
			} else {
				player.classicSelector.itemEndTime = gameLocal.time + CLASSIC_SELECTOR_HOLD_TIME;
			}
			return;
		}
		if ( use && selected ) {
			return;
		}
	}
}
