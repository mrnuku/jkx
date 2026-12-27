static const char *MatchLabelMP( const char *leaf, const char *fallback );

// Q3ForceMenu publishes the power labels in retail order, followed by
// the controls shared by the two multiplayer menus.
const char *jkxClassicMatchHud::ForceLabelMP( bool academy, int index ) {
	return common->GetLocalizedString( va( "#str_%d", ( academy ? 91200200 : 90066000 ) + index ) );
}

static void ForcePanelMP( float x, float y, float width, float height, const idVec4 &color ) {
	renderSystem->SetColor( color );
	renderSystem->DrawStretchPic( x, y, width, height, 0, 0, 1, 1, declManager->FindMaterial( "_white" ) );
}

// UI_InitForceShaders assigns the free star to both states at cost zero.
// The cost is per step, not the sum of the points spent on the power.
static constexpr int ForceStarCostMP( int power, int level, bool freeSaber ) {
	return level <= jkx::FreeForceLevel( power, freeSaber ) ? 0 : jkx::forcePowerCost[ power ][ level ];
}

static_assert( ForceStarCostMP( jkx::forceLoadout_t::Levitation, 1, false ) == 0 );
static_assert( ForceStarCostMP( jkx::forceLoadout_t::SaberOffense, 1, false ) == 1 );
static_assert( ForceStarCostMP( jkx::forceLoadout_t::SaberDefense, 1, true ) == 0 );
static_assert( ForceStarCostMP( jkx::forceLoadout_t::SaberDefense, 2, true ) == 5 );

static void DrawForceStarsMP( const jkx::forceMenu_t &menu, int power, float x, float y, float aspect ) {
	const int rank	= menu.powers.level[ power ];
	const int level = rank >= 0 && rank <= 3 ? rank : 0;
	// Academy's release uses 24. OpenJK later standardized on Outcast's 16.
	const float size	 = menu.academy ? 24.f : 16.f;
	const bool	disabled = menu.academy && ( menu.disabled & ( 1 << power ) );
	renderSystem->SetColor( disabled ? idVec4( .2f, .2f, .2f, 1 ) : colorWhite );
	for ( int i = 1; i <= 3; ++i ) {
		const int	cost  = ForceStarCostMP( power, i, menu.freeSaber );
		const char *shape = !cost || i <= level ? "forcestar" : "forcecircle";
		const char *path  = va( "%s/classic/%s%d", menu.academy ? "jk3" : "jk2", shape, cost );
		renderSystem->DrawStretchPic( x, y + 6, size * aspect, size, 0, 0, 1, 1, declManager->FindMaterial( path ) );
		x += ( size + 4 ) * aspect;
	}
	renderSystem->SetColor( colorWhite );
}

#include "PlayerSetup.inl"
#include "../../jk3/weapon/SaberMenuArt.inl"
#include "../../jk3mp/SaberMenuHud.inl"
#include "../../jk3sp/weapon/SaberMenuHud.inl"


bool jkxClassicMatchHud::DrawForceMenu( ) {
	if ( gameLocal.isMultiplayer && jkx::CurrentForceMenuMP( ) &&
		 ( gameLocal.mpGame.GetCurrentMenu( ) || gameLocal.mpGame.RetainedMenuCovered( ) ||
		   gameLocal.GetDemoState( ) == DEMO_PLAYING || gameLocal.isRepeater || jkx::SiegeJK3MP( ) ) ) {
		jkx::CloseForceMenuMP( );
		return false;
	}
	if ( DrawSaberMenuMP( ) ) {
		return true;
	}
	const jkx::forceMenu_t *menu = jkx::CurrentForceMenuMP( );
	if ( !menu || !gameLocal.isMultiplayer ||
		 gameLocal.GameVariant( ) != ( menu->academy ? jkx::gameVariant_t::JK3MP : jkx::gameVariant_t::JK2MP ) ) {
		return false;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	if ( const jkx::playerSetupMP_t *setup = jkx::CurrentPlayerSetupMP( ) ) {
		DrawPlayerSetupMP( *setup, *menu );
		renderSystem->SetUseUIViewportFor2D( viewport );
		return true;
	}
	const float	 aspect = float( SCREEN_WIDTH ) * Max( 1, renderSystem->GetScreenHeight( ) ) /
						  ( float( SCREEN_HEIGHT ) * Max( 1, renderSystem->GetScreenWidth( ) ) );
	const float	 unit	= Min( 1.1f, aspect );
	const float	 left	= 320 - 276 * unit;
	const int	 highlight = menu->Highlight( unit );
	const idVec4 gold( 1, .82f, .34f, 1 );
	const idVec4 blue( .49f, .84f, 1, 1 );
	const idVec4 muted( .55f, .61f, .67f, 1 );
	const idVec4 focus( .16f, .31f, .45f, .96f );
	const bool	 academy = menu->academy;
	ForcePanelMP( 0, 0, 640, 480, idVec4( 0, 0, 0, .56f ) );
	ForcePanelMP( left, 24, 552 * unit, 432, idVec4( .01f, .025f, .055f, .95f ) );
	ForcePanelMP( left, 24, 552 * unit, 2, blue );
	if ( menu->chooseJedi ) {
		Text( ForceLabelMP( academy, 25 ), 320 - 135 * unit, 49, 252 * unit, gold, 1.3f );
		const bool selected = highlight == jkx::forceMenu_t::Jedi;
		if ( selected ) {
			ForcePanelMP( 320 + 4 * unit, 35, 262 * unit, 28, focus );
		}
		const idStr label = ForceLabelMP( academy, 26 );
		const idStr value = ForceLabelMP( academy, menu->jedi ? 27 : 28 );
		Text( va( "%s < %s >", label.c_str( ), value.c_str( ) ), 320 + 135 * unit, 49, 258 * unit,
			  selected ? gold : blue );
	} else {
		Text( ForceLabelMP( academy, 25 ), 320, 49, 480 * unit, gold, 1.55f );
	}
	if ( !menu->jedi || menu->AllocationDisabled( ) ) {
		Text( MatchLabelMP( "NOFPSET", academy ? "#str_91205149" : "#str_90000576" ), 320, 220, 480 * unit, muted );
	} else {
		const idStr mastery = MatchLabelMP( va( "MASTERY%d", menu->rank ), va( "%d", menu->rank ) );
		Text( va( "%s %s", ForceLabelMP( academy, 18 ), mastery.c_str( ) ), 320 - 136 * unit, 78, 238 * unit, blue );
		Text( va( "%s %d", ForceLabelMP( academy, 20 ), menu->Remaining( ) ), 320 + 136 * unit, 78, 238 * unit, blue );
		for ( int i = 0; i < jkx::forceLoadout_t::Count; ++i ) {
			if ( !menu->VisiblePower( i ) ) {
				continue;
			}
			const float x		 = left + ( 10 + ( i / 9 ) * 270 ) * unit;
			const int	row		 = i % 9;
			const float y		 = 110 + row * 31;
			const bool	selected = i == highlight;
			const bool	decrease = menu->CanAdjust( i, -1 );
			const bool	increase = menu->CanAdjust( i, 1 );
			if ( selected ) {
				ForcePanelMP( x, y - 14, 262 * unit, 28, focus );
				ForcePanelMP( x, y - 14, 3 * unit, 28, gold );
			} else if ( row % 2 == 0 ) {
				ForcePanelMP( x, y - 14, 262 * unit, 28, idVec4( .22f, .43f, .58f, .13f ) );
			}
			idVec4 labelColor = selected ? gold : ( decrease || increase ) ? colorWhite : muted;
			if ( menu->pointer && menu->Focusable( i ) ) {
				// Both arena menus tint the text and ownerdraw by alignment.
				switch ( jkx::forcePowerSide[ i ] ) {
					case 1:
						labelColor = selected ? idVec4( .75f, .75f, 1, 1 ) : idVec4( .5f, .5f, 1, 1 );
						break;
					case 2:
						labelColor = selected ? idVec4( 1, .7f, .7f, 1 ) : idVec4( 1, .2f, .2f, 1 );
						break;
					default:
						labelColor = selected ? colorWhite : idVec4( .8f, .8f, .8f, 1 );
						break;
				}
			}
			Text( ForceLabelMP( academy, i ), x + 140 * unit, y, 132 * unit, labelColor, 1, true );
			const float width = academy ? 80 : 56;
			DrawForceStarsMP( *menu, i, x + ( 201 - width * .5f ) * unit, y - ( academy ? 18 : 14 ), unit );
			if ( selected && decrease ) {
				Text( "<", x + 151 * unit, y, 12 * unit, gold );
			}
			if ( selected && increase ) {
				Text( ">", x + 251 * unit, y, 12 * unit, gold );
			}
		}
		const bool	side  = highlight == jkx::forceMenu_t::Side;
		const float sideX = menu->presetCount ? 320 - 135 * unit : 320;
		const float sideY = menu->presetCount ? 389 : 384;
		if ( side ) {
			ForcePanelMP( sideX - 131 * unit, sideY - 14, 262 * unit, 28, focus );
		}
		const idStr label	  = ForceLabelMP( academy, 19 );
		const idStr alignment = ForceLabelMP( academy, menu->powers.side == 1 ? 23 : 24 );
		Text( va( side && menu->CanChangeSide( ) ? "%s < %s >" : "%s %s", label.c_str( ), alignment.c_str( ) ), sideX,
			  sideY, 258 * unit,
			  side					   ? gold
			  : menu->CanChangeSide( ) ? blue
									   : muted );
		if ( menu->presetCount ) {
			const bool selected = highlight == jkx::forceMenu_t::Preset;
			if ( menu->pointer ) {
				ForcePanelMP( 320 + 3 * unit, 374, 264 * unit, 30, selected ? colorRed : idVec4( .5f, .5f, .5f, 1 ) );
				ForcePanelMP( 320 + 4 * unit, 375, 262 * unit, 28, idVec4( .01f, .025f, .055f, 1 ) );
			}
			if ( selected ) {
				ForcePanelMP( 320 + 4 * unit, 375, 262 * unit, 28, focus );
			}
			Text( va( "< %s >", jkx::ForcePresetNameMP( ) ), 320 + 135 * unit, 389, 258 * unit,
				  selected ? gold : blue );
		}
	}
	for ( int i = 0; i < 2; ++i ) {
		const bool	selected = highlight == jkx::forceMenu_t::Commit + i;
		const float x		 = 320 + ( i ? 111 : -111 ) * unit;
		ForcePanelMP( x - 102 * unit, 409, 204 * unit, 30, selected ? focus : idVec4( .07f, .15f, .22f, 1 ) );
		Text( ForceLabelMP( academy, 21 + i ), x, 424, 188 * unit, selected ? gold : colorWhite, 1.1f );
	}
	if ( menu->pointer ) {
		ForcePanelMP( menu->mouseX - 2, menu->mouseY - 2, 4, 4, colorWhite );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
	return true;
}
