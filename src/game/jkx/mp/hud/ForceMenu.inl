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

static void DrawForceStarsMP( const jkx::forceMenu_t &menu, idUserInterface &doc, int power ) {
	const int	rank	 = menu.powers.level[ power ];
	const int level = rank >= 0 && rank <= 3 ? rank : 0;
	const bool	disabled = menu.academy && ( menu.disabled & ( 1 << power ) );
	const char *title	 = menu.academy ? "jk3" : "jk2";
	for ( int i = 1; i <= 3; ++i ) {
		const int		  cost	= ForceStarCostMP( power, i, menu.freeSaber );
		const char *shape = !cost || i <= level ? "forcestar" : "forcecircle";
		const idStr		  key	= va( "%s_%d_%d", title, menu.PowerRow( power ), i - 1 );
		const idMaterial *image = declManager->FindMaterial( va( "%s/classic/%s%d", title, shape, cost ), false );
		if ( image && image->ImageName( ) && *image->ImageName( ) ) {
			doc.SetStateString( key + "_image", image->ImageName( ) );
			doc.SetStateFloat( key + "_tint", disabled ? .2f : 1.f );
			doc.SetStateBool( key, true );
		}
	}
}

// The panel and rank icons are retained. The title and alignment strips use
// the original animated material stages underneath the JK bitmap labels.
static void ForcePageMP( const jkx::forceMenu_t &menu, float unit, int highlight ) {
	idUserInterface *doc = jkx::ForceAllocationDocumentMP( );
	if ( !doc ) {
		return;
	}
	const char *title = menu.academy ? "jk3" : "jk2";
	doc->SetStateFloat( "unit", unit );
	doc->SetStateString( "backdrop", declManager->FindMaterial( va( "%s/hud/menu_box_ingame", title ) )->ImageName( ) );
	doc->SetStateString( "button",
						 declManager->FindMaterial( va( "%s/classic/menu_buttonback", title ) )->ImageName( ) );
	doc->SetStateBool( "applyjoinbutton", highlight == jkx::forceMenu_t::Commit );
	for ( int row = 0; row < 13; ++row ) {
		for ( int step = 0; step < 3; ++step ) {
			doc->SetStateBool( va( "%s_%d_%d", title, row, step ), false );
		}
	}
	const bool active = menu.jedi && !menu.AllocationDisabled( );
	if ( active ) {
		for ( int i = 0; i < jkx::forceLoadout_t::Count; ++i ) {
			if ( menu.ShowPower( i ) ) {
				DrawForceStarsMP( menu, *doc, i );
			}
		}
	}
	doc->StateChanged( gameLocal.realClientTime );
	doc->Redraw( gameLocal.realClientTime );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( colorWhite );
	renderSystem->DrawStretchPic( 320 - 195 * unit, 45, 390 * unit, 28, 0, 0, 1, 1,
								  declManager->FindMaterial( va( "%s/hud/player/menu_blendbox", title ) ) );
	if ( active ) {
		renderSystem->DrawStretchPic( 320 - ( menu.academy ? 215 : 195 ) * unit, 125,
									  ( menu.academy ? 225 : 400 ) * unit, 20, 0, 0, 1, 1,
									  declManager->FindMaterial( va( "%s/hud/player/menu_blendbox%s", title,
																	 menu.powers.side == 2 ? "r" : "" ) ) );
	}
}

#include "../../jk3sp/Character.h"
#include "PlayerSetup.inl"
#include "../../jk3/weapon/SaberMenuArt.inl"
#include "../../jk3mp/SaberMenuHud.inl"
#include "../../jk3sp/weapon/SaberMenuHud.inl"

void jkx::DrawCampaignCharacter( idPlayer &player ) {
	if ( gameLocal.isMultiplayer ) {
		return;
	}
	const playerSetupMP_t *setup = CurrentPlayerSetupMP( );
	if ( !setup || !setup->page || !setup->page->GetBool( "campaign" ) ) {
		return;
	}
	if ( !UsesAcademyCharacter( player ) || player.health <= 0 || gameLocal.inCinematic || gameLocal.GetCamera( ) ||
		 player.objectiveSystemOpen || player.spawnArgs.GetInt( "selection_page" ) ||
		 player.spawnArgs.GetInt( "selection_reward" ) ) {
		CloseForceMenuMP( );
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	DrawPlayerSetupMP( *setup, *CurrentForceMenuMP( ) );
	renderSystem->SetUseUIViewportFor2D( viewport );
}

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
	const int	 highlight = menu->Highlight( unit );
	const bool	 academy   = menu->academy;
	const idVec4 gold	   = academy ? idVec4( 1, .682f, 0, 1 ) : idVec4( .64f, .65f, 1, 1 );
	const idVec4 blue( .549f, .854f, 1, 1 );
	const idVec4 muted( .5f, .5f, .5f, 1 );
	ForcePageMP( *menu, unit, highlight );
	Text( ForceLabelMP( academy, 25 ), menu->chooseJedi ? 320 - 90 * unit : 320, 59,
		  ( menu->chooseJedi ? 187 : 378 ) * unit, blue, 1.25f );
	if ( menu->chooseJedi ) {
		const idStr label = ForceLabelMP( academy, 26 );
		const idStr value = ForceLabelMP( academy, menu->jedi ? 27 : 28 );
		Text( va( "%s < %s >", label.c_str( ), value.c_str( ) ), 320 + 102 * unit, 59, 181 * unit,
			  highlight == jkx::forceMenu_t::Jedi ? colorWhite : gold );
	}
	if ( !menu->jedi || menu->AllocationDisabled( ) ) {
		Text( MatchLabelMP( "NOFPSET", academy ? "#str_91205149" : "#str_90000576" ), 320, 220, 390 * unit, muted );
	} else {
		const idStr mastery = MatchLabelMP( va( "MASTERY%d", menu->rank ), va( "%d", menu->rank ) );
		Text( va( "%s %s", ForceLabelMP( academy, 18 ), mastery.c_str( ) ), 320, 90, 390 * unit, blue );
		Text( va( "%s %d", ForceLabelMP( academy, 20 ), menu->Remaining( ) ), 320 + 116 * unit, 135, 174 * unit, blue );
		const idStr label	  = ForceLabelMP( academy, 19 );
		const idStr alignment = ForceLabelMP( academy, menu->powers.side == 1 ? 23 : 24 );
		Text( va( "%s %s", label.c_str( ), alignment.c_str( ) ), 320 - ( academy ? 102 : 98 ) * unit, 135, 175 * unit,
			  highlight == jkx::forceMenu_t::Side ? colorWhite
			  : menu->CanChangeSide( )			  ? gold
												  : muted );
		for ( int i = 0; i < jkx::forceLoadout_t::Count; ++i ) {
			if ( !menu->ShowPower( i ) ) {
				continue;
			}
			const bool selected = i == highlight;
			idVec4	   tint		= selected ? colorWhite : idVec4( .8f, .8f, .8f, 1 );
			if ( !menu->Focusable( i ) ) {
				tint = muted;
			} else if ( jkx::forcePowerSide[ i ] == 1 ) {
				tint = selected ? idVec4( .75f, .75f, 1, 1 ) : idVec4( .5f, .5f, 1, 1 );
			} else if ( jkx::forcePowerSide[ i ] == 2 ) {
				tint = selected ? idVec4( 1, .7f, .7f, 1 ) : idVec4( 1, .2f, .2f, 1 );
			}
			Text( ForceLabelMP( academy, i ), 320 + 120 * unit, menu->PowerTop( i ) + 8, 109 * unit, tint, 1, true );
		}
		if ( menu->presetCount ) {
			const float x = 320 - ( academy ? 199 : 195 ) * unit;
			for ( int i = 0; i < 6 && i + menu->PresetStart( ) <= menu->presetCount; ++i ) {
				const int index = menu->PresetStart( ) + i;
				if ( menu->preset == index ) {
					ForcePanelMP( x, 170 + i * 18, 185 * unit, 18, idVec4( .2f, .3f, .5f, .55f ) );
				}
				const bool focused = highlight == jkx::forceMenu_t::Preset &&
									 index == ( menu->pointer ? menu->PresetAtPointer( ) : menu->preset );
				Text( jkx::ForcePresetNameMP( index ), x + 5 * unit, 179 + i * 18, 175 * unit,
					  focused ? colorWhite : gold, 1, false, true );
			}
		}
	}
	Text( ForceLabelMP( academy, 21 ), 320, 426, 150 * unit, highlight == jkx::forceMenu_t::Commit ? colorWhite : gold,
		  1.1f );
	Text( ForceLabelMP( academy, 22 ), 320 - 140 * unit, 426, 118 * unit,
		  highlight == jkx::forceMenu_t::Cancel ? colorWhite : gold );
	if ( menu->pointer ) {
		ForcePanelMP( menu->mouseX - 2, menu->mouseY - 2, 4, 4, colorWhite );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
	return true;
}
