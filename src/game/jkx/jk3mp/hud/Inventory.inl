// Keep the retail holdable tags separate from SP inventory indices and usercmd impulses.
struct academyHoldable_t {
	int	 tag;
	bool jkxHudState::*owned;
	const char		  *label;
	const char		  *icon;
	int				   impulse;
};

static constexpr academyHoldable_t academyHoldables[] = {
	{ 3, &jkxHudState::medpac, "ITEM_BACTA", "bacta", jkx::useBactaImpulse },
	{ 5, &jkxHudState::binoculars, "ITEM_BINOCULARS", "zoom", jkx::useBinocularsImpulse },
	{ 6, &jkxHudState::sentry, "ITEM_SENTRY_GUN", "sentrygun", jkx::useSentryImpulse } };

static void CycleInvenJK3MP( idPlayer &player, const char *command ) {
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
		if ( state.*item.owned && ( !use || !selected || item.tag == selected ) ) {
			selected = item.tag;
			if ( use ) {
				cmdSystem->BufferCommandText( CMD_EXEC_INSERT, va( "_impulse%d\n", item.impulse ) );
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
