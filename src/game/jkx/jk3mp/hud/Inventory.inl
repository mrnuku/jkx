// Keep the retail holdable tags separate from SP inventory indices and usercmd impulses.
struct academyHoldable_t {
	int	 tag;
	bool jkxHudState::*owned;
	const char		  *label;
	const char		  *icon;
	int				   impulse;
};

// BG_IsItemSelectable excludes the jetpack and both dispensers.
static constexpr academyHoldable_t academyHoldables[] = {
	{ 1, &jkxHudState::seeker, "ITEM_SEEKER", "seeker", jkx::useSeekerImpulse },
	{ 2, &jkxHudState::portableShield, "ITEM_SHIELD", "shieldwall", jkx::useShieldImpulse },
	{ 3, &jkxHudState::medpac, "ITEM_MEDPAC", "bacta", jkx::useBactaImpulse },
	{ 4, &jkxHudState::medpacBig, "ITEM_MEDPAC_BIG", "big_bacta", jkx::useBactaBigImpulse },
	{ 5, &jkxHudState::binoculars, "ITEM_BINOCULARS", "zoom", jkx::useBinocularsImpulse },
	{ 6, &jkxHudState::sentry, "ITEM_SENTRY_GUN", "sentrygun", jkx::useSentryImpulse },
	{ 10, &jkxHudState::eweb, "ITEM_EWEB_HOLDABLE", "eweb", jkx::useEWebImpulse },
	{ 11, &jkxHudState::cloak, "ITEM_CLOAK", "cloak", jkx::useSelectedCloakImpulse } };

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
		if ( state.*item.owned && ( !use || !selected || item.tag == selected ) ) {
			selected = item.tag;
			if ( use ) {
				if ( jkx::AcademyEquipmentImpulse( item.impulse ) ) {
					player.PerformImpulse( item.impulse, true );
				} else {
					cmdSystem->BufferCommandText( CMD_EXEC_INSERT, va( "_impulse%d\n", item.impulse ) );
				}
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
