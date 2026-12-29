// Copyright (C) 2026 JKX
#include "../PlayerSetup.h"
#include "../../hud/MenuPaint.h"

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

// Publish panel, stars and labels together so the list, hover and blink
// all describe the same input frame on either title.
static void ForcePageMP( const jkx::forceMenu_t &menu, idUserInterface *doc, float unit, int highlight ) {
	const char *title = menu.academy ? "jk3" : "jk2";
	doc->SetStateFloat( "unit", unit );
	doc->SetStateString( "backdrop", declManager->FindMaterial( va( "%s/hud/menu_box_ingame", title ) )->ImageName( ) );
	doc->SetStateBool( "darkSide", menu.powers.side == 2 );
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
}

#include "../../jk3sp/Character.h"
#include "PlayerSetup.inl"
#include "../../jk3/weapon/SaberMenuArt.inl"
#include "../../jk3mp/SaberMenuHud.inl"
#include "../../jk3sp/weapon/SaberMenuHud.inl"

#include "../../jk3sp/hud/CharacterMenu.inl"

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
	const idVec4 pulse = colorWhite * jkx::MenuFocusPulse( gameLocal.realClientTime );
	idUserInterface *doc   = jkx::ForceAllocationDocumentMP( );
	if ( !doc ) {
		renderSystem->SetUseUIViewportFor2D( viewport );
		return false;
	}
	ForcePageMP( *menu, doc, unit, highlight );
	const controlTypeface_t type( true );
	auto publish = [ & ]( const idStr &role, const idStr &text, float x, float y, float width, const idVec4 &ink,
						  float size, int align ) {
		const idStr key = "label." + role;
		doc->SetStateString( key + ".text", text );
		doc->SetStateInt( key + ".align", align );
		doc->SetStateFloat( key + ".x", x );
		doc->SetStateFloat( key + ".y", y );
		doc->SetStateFloat( key + ".width", width );
		doc->SetStateFloat( key + ".size", size );
		for ( int i = 0; i < 4; ++i ) {
			doc->SetStateFloat( va( "%s.ink%d", key.c_str( ), i ), ink[ i ] );
		}
	};
	auto labelMP = [ & ]( const idStr &role, const idStr &text, float x, float y, float width, const idVec4 &ink,
						  float scale = 1.f, bool right = false, bool left = false ) {
		const float size = type.Fit( text, width, TextScaleMP( 15 * scale ) );
		publish( role, text, x, y - size * .5f, width, ink, size, right ? 2 : left ? 0 : 1 );
	};
	// A side switch, a server restriction or a smaller list may remove a row.
	for ( const char *role :
		  { "jedi", "disabled", "hint", "saberA", "saberB", "mastery", "points", "side", "templates", "rank", "level0",
			"level1", "level2", "fieldLabel", "fieldValue", "caret", "save", "feedback" } ) {
		doc->SetStateString( va( "label.%s.text", role ), "" );
	}
	for ( int i = 0; i < 13; ++i ) {
		doc->SetStateString( va( "label.power%d.text", i ), "" );
	}
	for ( int i = 0; i < 6; ++i ) {
		doc->SetStateString( va( "label.preset%d.text", i ), "" );
	}
	labelMP( "title", menu->chooseJedi ? ForceLabelMP( academy, 25 ) : common->GetLocalizedString( "#str_989934" ),
			 menu->chooseJedi ? 320 - 90 * unit : 320, 59, ( menu->chooseJedi ? 187 : 378 ) * unit, heading, .9f );
	if ( menu->chooseJedi ) {
		const idStr label = ForceLabelMP( academy, 26 );
		const idStr value = ForceLabelMP( academy, menu->jedi ? 27 : 28 );
		labelMP( "jedi", va( "%s < %s >", label.c_str( ), value.c_str( ) ), 320 + 102 * unit, 59, 181 * unit,
				 highlight == jkx::forceMenu_t::Jedi ? pulse : gold );
	}
	if ( !menu->jedi || menu->AllocationDisabled( ) ) {
		labelMP( "disabled", MatchLabelMP( "NOFPSET", academy ? "#str_91205149" : "#str_90000576" ), 320, 220,
				 390 * unit, muted );
	} else {
		const float hintScale = academy ? 1.f : .7f;
		labelMP( "hint", common->GetLocalizedString( "#str_989935" ), 320 + 5 * unit, 110, 385 * unit, rankColor,
				 hintScale );
		if ( menu->NeedsSaberAttack( ) ) {
			labelMP( "saberA", common->GetLocalizedString( "#str_989936" ), 320 + 103 * unit, 380, 175 * unit, muted,
					 hintScale );
			labelMP( "saberB", common->GetLocalizedString( "#str_989937" ), 320 + 103 * unit, 397, 175 * unit, muted,
					 hintScale );
		}
		const idStr mastery = MatchLabelMP( va( "MASTERY%d", menu->rank ), va( "%d", menu->rank ) );
		labelMP( "mastery", va( "%s %s", ForceLabelMP( academy, 18 ), mastery.c_str( ) ), 320 + 5 * unit, 90,
				 390 * unit, rankColor, rowScale );
		labelMP( "points", va( "%s %d", ForceLabelMP( academy, 20 ), menu->Remaining( ) ), 320 + 116 * unit, 135,
				 174 * unit, heading, rowScale );
		const idStr label	  = ForceLabelMP( academy, 19 );
		const idStr alignment = ForceLabelMP( academy, menu->powers.side == 1 ? 23 : 24 );
		labelMP( "side", va( "%s %s", label.c_str( ), alignment.c_str( ) ), 320 - ( academy ? 102 : 98 ) * unit, 135,
				 175 * unit,
				 highlight == jkx::forceMenu_t::Side ? pulse
				 : menu->CanChangeSide( )			 ? ( academy ? idVec4( .615f, .615f, .956f, 1 ) : colorWhite )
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
			labelMP( va( "power%d", menu->PowerRow( i ) ), ForceLabelMP( academy, i ), 320 + 120 * unit,
					 menu->PowerTop( i ) + 8, 109 * unit, tint, rowScale, true );
		}
		{
			const float	 x		   = 320 + ( menu->PresetLeft( ) - 320 ) * unit;
			const float	 field	   = 320 - ( academy ? 210 : 195 ) * unit;
			const float	 top	   = menu->FilenameTop( );
			const idVec4 listColor = academy ? idVec4( .615f, .615f, .956f, 1 ) : idVec4( .509f, .609f, .847f, 1 );
			labelMP( "templates", common->GetLocalizedString( "#str_989928" ), x + ( academy ? 4 : 20 ) * unit, 159,
					 160 * unit, academy ? blue : rankColor, academy ? 1.f : .8f, false, true );
			labelMP( "rank", common->GetLocalizedString( "#str_989929" ), 320 + 119 * unit, 159, 103 * unit, heading,
					 headingScale, true );
			for ( int step = 0; step < 3; ++step ) {
				labelMP( va( "level%d", step ), va( "%d", step + 1 ), 320 + ( 130 + 8 + step * 20 ) * unit, 159,
						 18 * unit, heading, headingScale );
			}
			auto edit = [ & ]( const char *role, const char *value, float left, float y, float width, const idVec4 &ink,
							   int face, float scale, int align, float upper, float lower, bool ) {
				const idMaterial  *material = nullptr;
				const arenaFont_t *font		= ArenaTypefaceMP( face, material );
				const float		   point	= font ? float( font->point ) : 18.f;
				const float		   size		= Min( lower - upper, TextScaleMP( point * scale ) );
				if ( width > 0 ) {
					publish( role, value, left, y, width, ink, size, align );
				}
			};
			const jkx::nameFieldMP_t &name = menu->filename;
			PaintEditField( edit, name.value, name.cursor, name.editing && menu->selected == jkx::forceMenu_t::Filename,
							name.overstrike, name.paintOffset, name.maxPaintChars,
							common->GetLocalizedString( "#str_989930" ), field, top, 185 * unit, top + 30,
							highlight == jkx::forceMenu_t::Filename ? pulse
							: academy								? listColor
																	: colorWhite,
							academy ? 4 : 0, academy ? 1.f : .8f, academy, true );
			labelMP( "save", common->GetLocalizedString( "#str_989931" ), x + 92 * unit, top + 46, 180 * unit,
					 highlight == jkx::forceMenu_t::SaveTemplate ? pulse : gold, academy ? 1.f : .9f );
			if ( menu->saveFailed || ( academy && highlight == jkx::forceMenu_t::SaveTemplate ) ) {
				labelMP( "feedback", common->GetLocalizedString( menu->saveFailed ? "#str_989933" : "#str_989932" ), x,
						 top + 79, 185 * unit, menu->saveFailed ? colorRed : gold, .8f, false, true );
			}
			for ( int i = 0; i < 6 && i + menu->PresetStart( ) <= menu->presetCount; ++i ) {
				const int index = menu->PresetStart( ) + i;
				const bool focused = highlight == jkx::forceMenu_t::Preset &&
									 index == ( menu->pointer ? menu->PresetAtPointer( ) : menu->preset );
				labelMP( va( "preset%d", i ), jkx::ForcePresetNameMP( index ), x + 5 * unit, 180 + i * 17, 160 * unit,
						 focused ? colorWhite : listColor, .75f, false, true );
			}
		}
	}
	labelMP( "apply", ForceLabelMP( academy, 21 ), 320, 426, 150 * unit,
			 highlight == jkx::forceMenu_t::Commit ? pulse : gold, rowScale );
	labelMP( "cancel", ForceLabelMP( academy, 22 ), 320 - 140 * unit, 426, 118 * unit,
			 highlight == jkx::forceMenu_t::Cancel ? pulse : gold );
	doc->StateChanged( gameLocal.realClientTime );
	doc->Redraw( gameLocal.realClientTime );
	renderSystem->SetUseUIViewportFor2D( false );
	if ( menu->pointer ) {
		jkx::DrawMenuCursor( academy, true, menu->mouseX, menu->mouseY );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
	return true;
}
