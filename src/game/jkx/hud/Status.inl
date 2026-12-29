// Copyright (C) 2026 JKX
namespace jkx {
static idUserInterface *statusPages[ STATUS_COUNT ];

idUserInterface *StatusDocument( statusPage_t page ) {
	static const char *const paths[] = {
		"guis/hud/status_outcast.rui",	 "guis/hud/status_academy.rui", "guis/hud/status_campaign.rui",
		"guis/hud/status_selector.rui",	 "guis/hud/pad_academy.rui",	"guis/hud/status_vehicle.rui",
		"guis/hud/status_lock.rui",		 "guis/hud/status_blob.rui",	"guis/hud/status_tint.rui",
		"guis/hud/status_optics.rui",	 "guis/hud/status_target.rui",	"guis/hud/status_sight.rui",
		"guis/hud/status_messages.rui",	 "guis/hud/status_flash.rui",	"guis/hud/status_network.rui",
		"guis/hud/status_powers.rui",	 "guis/hud/status_scores.rui",	"guis/hud/status_radar.rui",
		"guis/hud/status_siege.rui",	 "guis/hud/status_duel.rui",	"guis/hud/status_team.rui",
		"guis/hud/status_chat.rui",		 "guis/hud/status_center.rui",	"guis/hud/status_damage.rui",
		"guis/hud/status_standings.rui", "guis/hud/status_notices.rui", "guis/hud/status_credits.rui" };
	static_assert( sizeof( paths ) / sizeof( paths[ 0 ] ) == STATUS_COUNT );
	idUserInterface *&gui = statusPages[ page ];
	if ( !gui ) {
		gui = uiManager->FindGui( paths[ page ], true, true );
	}
	if ( gui ) {
		// Standalone HUD documents do not pass through the stock HUD adapter.
		gui->SetStateFloat( "hud.scale", idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) ) );
		gui->SetStateFloat( "hud.width",
							720.f * renderSystem->GetScreenWidth( ) / Max( 1, renderSystem->GetScreenHeight( ) ) );
		gui->SetStateFloat( "hud.height", 720.f );
	}
	return gui;
}

void ReleaseStatusDocuments( ) {
	for ( auto &gui : statusPages ) {
		if ( gui ) {
			uiManager->DeAlloc( gui );
			gui = nullptr;
		}
	}
}

selectorIcons_t::selectorIcons_t( ) {
	for ( int &count : counts ) {
		count = -1;
	}
}

void selectorIcons_t::Set( int offset, const char *material, int count ) {
	assert( offset >= -radius && offset <= radius );
	if ( material && *material ) {
		icons[ offset + radius ] = "q4-decl/";
		icons[ offset + radius ] += material;
		counts[ offset + radius ] = count;
	}
}

void selectorIcons_t::Present( const char *name, bool force, bool inventory, bool empty ) const {
	idUserInterface *gui = StatusDocument( STATUS_SELECTOR );
	if ( !gui ) {
		return;
	}
	gui->SetStateBool( "jk.academy", gameLocal.gameTitle == GAME_JK3 );
	gui->SetStateBool( "jk.arena", gameLocal.isMultiplayer );
	gui->SetStateBool( "jk.force", force );
	gui->SetStateBool( "jk.inventory", inventory );
	gui->SetStateBool( "jk.empty", empty );
	gui->SetStateString( "jk.label", name ? name : "" );
	for ( int i = 0; i <= 2 * radius; ++i ) {
		gui->SetStateString( va( "jk.icon%d", i ), icons[ i ] );
		gui->SetStateInt( va( "jk.count%d", i ), counts[ i ] );
	}
	const int now = gameLocal.isMultiplayer ? gameLocal.realClientTime : gameLocal.time;
	gui->StateChanged( now );
	gui->Redraw( now );
}
} // namespace jkx
