#include "../PlayerSetup.h"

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
		const idStr		  key	= va( "rank_%d_%d", menu.PowerRow( power ), i - 1 );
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
			doc->SetStateBool( va( "rank_%d_%d", row, step ), false );
		}
	}
	const bool active = menu.jedi && !menu.AllocationDisabled( );
	doc->SetStateBool( "academy", menu.academy );
	doc->SetStateBool( "templates", active );
	doc->SetStateBool( "templateHover", active && menu.pointer && menu.OverPresetList( unit ) );
	if ( active ) {
		const jkx::setupScrollMP_t scroll = { false, menu.presetCount + 1, 110, menu.PresetStart( ), 17 };
		doc->SetStateInt( "selection", menu.preset - scroll.first );
		doc->SetStateInt( "thumb", scroll.DrawThumb( menu.mouseY - 170, menu.draggingPreset ) );
		doc->SetStateBool( "saveFocus", highlight == jkx::forceMenu_t::SaveTemplate );
		for ( const char *key : { "scrollbar", "scrollbar_arrow_up_a", "scrollbar_arrow_dwn_a", "scrollbar_thumb" } ) {
			const idMaterial *image = declManager->FindMaterial( va( "%s/controls/%s", title, key ), false );
			doc->SetStateString( key, image && image->ImageName( ) ? image->ImageName( ) : "" );
		}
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
	const idVec4 rankColor	  = academy ? gold : idVec4( .7f, .7f, .7f, 1 );
	const idVec4 heading	  = academy ? blue : colorWhite;
	const float	 rowScale	  = academy ? 1.f : .9f;
	const float	 headingScale = academy ? 1.f : .57f;
	const idVec4 muted( .5f, .5f, .5f, 1 );
	ForcePageMP( *menu, unit, highlight );
	Text( menu->chooseJedi ? ForceLabelMP( academy, 25 ) : common->GetLocalizedString( "#str_989934" ),
		  menu->chooseJedi ? 320 - 90 * unit : 320, 59, ( menu->chooseJedi ? 187 : 378 ) * unit, heading, .9f );
	if ( menu->chooseJedi ) {
		const idStr label = ForceLabelMP( academy, 26 );
		const idStr value = ForceLabelMP( academy, menu->jedi ? 27 : 28 );
		Text( va( "%s < %s >", label.c_str( ), value.c_str( ) ), 320 + 102 * unit, 59, 181 * unit,
			  highlight == jkx::forceMenu_t::Jedi ? colorWhite : gold );
	}
	if ( !menu->jedi || menu->AllocationDisabled( ) ) {
		Text( MatchLabelMP( "NOFPSET", academy ? "#str_91205149" : "#str_90000576" ), 320, 220, 390 * unit, muted );
	} else {
		const float hintScale = academy ? 1.f : .7f;
		Text( common->GetLocalizedString( "#str_989935" ), 320 + 5 * unit, 110, 385 * unit, rankColor, hintScale );
		if ( menu->NeedsSaberAttack( ) ) {
			Text( common->GetLocalizedString( "#str_989936" ), 320 + 103 * unit, 380, 175 * unit, muted, hintScale );
			Text( common->GetLocalizedString( "#str_989937" ), 320 + 103 * unit, 397, 175 * unit, muted, hintScale );
		}
		const idStr mastery = MatchLabelMP( va( "MASTERY%d", menu->rank ), va( "%d", menu->rank ) );
		Text( va( "%s %s", ForceLabelMP( academy, 18 ), mastery.c_str( ) ), 320 + 5 * unit, 90, 390 * unit, rankColor,
			  rowScale );
		Text( va( "%s %d", ForceLabelMP( academy, 20 ), menu->Remaining( ) ), 320 + 116 * unit, 135, 174 * unit,
			  heading, rowScale );
		const idStr label	  = ForceLabelMP( academy, 19 );
		const idStr alignment = ForceLabelMP( academy, menu->powers.side == 1 ? 23 : 24 );
		Text( va( "%s %s", label.c_str( ), alignment.c_str( ) ), 320 - ( academy ? 102 : 98 ) * unit, 135, 175 * unit,
			  highlight == jkx::forceMenu_t::Side ? colorWhite
			  : menu->CanChangeSide( )			  ? ( academy ? idVec4( .615f, .615f, .956f, 1 ) : colorWhite )
												  : muted,
			  rowScale );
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
			Text( ForceLabelMP( academy, i ), 320 + 120 * unit, menu->PowerTop( i ) + 8, 109 * unit, tint, rowScale,
				  true );
		}
		{
			const float	 x		   = 320 + ( menu->PresetLeft( ) - 320 ) * unit;
			const float	 field	   = 320 - ( academy ? 210 : 195 ) * unit;
			const float	 top	   = menu->FilenameTop( );
			const idVec4 listColor = academy ? idVec4( .615f, .615f, .956f, 1 ) : idVec4( .509f, .609f, .847f, 1 );
			Text( common->GetLocalizedString( "#str_989928" ), x + ( academy ? 4 : 20 ) * unit, 159, 160 * unit,
				  academy ? blue : rankColor, academy ? 1.f : .8f, false, true );
			Text( common->GetLocalizedString( "#str_989929" ), 320 + 119 * unit, 159, 103 * unit, heading, headingScale,
				  true );
			for ( int step = 0; step < 3; ++step ) {
				Text( va( "%d", step + 1 ), 320 + ( 130 + 8 + step * 20 ) * unit, 159, 18 * unit, heading,
					  headingScale );
			}
			SetupNameMP( menu->filename, common->GetLocalizedString( "#str_989930" ), field, top, 185 * unit, top + 30,
						 highlight == jkx::forceMenu_t::Filename ? colorWhite
						 : academy								 ? listColor
																 : colorWhite,
						 academy ? 4 : 0, academy ? 1.f : .8f, menu->selected == jkx::forceMenu_t::Filename, academy );
			Text( common->GetLocalizedString( "#str_989931" ), x + 92 * unit, top + 46, 180 * unit,
				  highlight == jkx::forceMenu_t::SaveTemplate ? colorWhite : gold, academy ? 1.f : .9f );
			if ( menu->saveFailed || ( academy && highlight == jkx::forceMenu_t::SaveTemplate ) ) {
				Text( common->GetLocalizedString( menu->saveFailed ? "#str_989933" : "#str_989932" ), x, top + 79,
					  185 * unit, menu->saveFailed ? colorRed : gold, .8f, false, true );
			}
			for ( int i = 0; i < 6 && i + menu->PresetStart( ) <= menu->presetCount; ++i ) {
				const int index = menu->PresetStart( ) + i;
				const bool focused = highlight == jkx::forceMenu_t::Preset &&
									 index == ( menu->pointer ? menu->PresetAtPointer( ) : menu->preset );
				Text( jkx::ForcePresetNameMP( index ), x + 5 * unit, 180 + i * 17, 160 * unit,
					  focused ? colorWhite : listColor, .75f, false, true );
			}
		}
	}
	Text( ForceLabelMP( academy, 21 ), 320, 426, 150 * unit, highlight == jkx::forceMenu_t::Commit ? colorWhite : gold,
		  rowScale );
	Text( ForceLabelMP( academy, 22 ), 320 - 140 * unit, 426, 118 * unit,
		  highlight == jkx::forceMenu_t::Cancel ? colorWhite : gold );
	if ( menu->pointer ) {
		jkx::DrawMenuCursor( academy, true, menu->mouseX, menu->mouseY );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
	return true;
}
