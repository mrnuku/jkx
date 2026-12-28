// Copyright (C) 2026 JKX
void jkxClassicHud::DrawStripJK2SP( idPlayer &player ) {
	const jkx::selector_t strip( 0, player.classicSelector.itemEndTime, player.classicSelector.forceEndTime );
	if ( !strip.Visible( gameLocal.time ) ) {
		return;
	}
	const idDict *menu = gameLocal.FindEntityDefDict( "outcast_classic", false );
	if ( !menu || !menu->FindKey( jkx::SelectorMenu( strip.force, strip.inventory ) ) ) {
		return;
	}
	if ( strip.force ) {
		ClassicSelection( player, 0, true );
	} else {
		DrawInventorySP( player );
	}
}
