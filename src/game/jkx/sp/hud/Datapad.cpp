// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../hud/ClassicHud.h"
#include "../../hud/MenuPaint.h"
#include "Datapad.h"
#include "DatapadEvents.h"
#include "../../jk3sp/hud/Moves.h"
#include "MenuFocus.h"
#include "MenuStack.h"
#include "../Inventory.h"
#include "MenuSound.h"
idStr Game_RetainedObjectiveShot( const char *shot );

jkx::datapadLayout_t::datapadLayout_t( bool isAcademy, int selectedPage )
	: layout( NULL ), academy( isAcademy ), page( selectedPage ) {
	layout = gameLocal.FindEntityDefDict( academy ? "academy_classic" : "outcast_classic", false );
	// Older HUD exports provide meter positions only.
	if ( layout && !layout->FindKey( va( "pad%d_count", page ) ) ) {
		layout = NULL;
	}
}

int jkx::datapadLayout_t::Hit( int x, int y ) const {
	if ( !layout ) {
		return jkx::DatapadControlSP( academy, page, x, y );
	}
	const int count = layout->GetInt( va( "pad%d_count", page ) );
	for ( int i = 0; i < count; ++i ) {
		const int	 control = layout->GetInt( va( "pad%d_item%d", page, i ), "-1" );
		const idVec4 rect	 = Rect( control );
		if ( jkx::MenuRect( x, y, rect.x, rect.y, rect.z, rect.w ) ) {
			return control;
		}
	}
	return jkx::PAD_NONE;
}

int jkx::datapadLayout_t::Step( int focus, int direction ) const {
	if ( page < 0 || page >= 4 ) {
		return PAD_NONE;
	}
	if ( !layout ) {
		// Pre-layout exports retain the original datapad*.menu order.
		static const int outcast[ 4 ][ 6 ]	   = { { PAD_RESUME, 1, 2, 3 },
												   { 0, PAD_RESUME, PAD_PREV, PAD_NEXT, 2, 3 },
												   { 0, PAD_RESUME, 1, 3, PAD_PREV, PAD_NEXT },
												   { 0, PAD_RESUME, 1, 2, PAD_PREV, PAD_NEXT } };
		static const int jediAcademy[ 4 ][ 6 ] = { { 1, 3, 2, PAD_RESUME },
												   { PAD_PREV, PAD_NEXT, 0, 3, 2, PAD_RESUME },
												   { PAD_CATEGORY, PAD_LIST, 0, 1, 3, PAD_RESUME },
												   { PAD_PREV, PAD_NEXT, 0, 1, 2, PAD_RESUME } };
		return DatapadFocusSP( academy ? jediAcademy[ page ] : outcast[ page ], page ? 6 : 4, focus, direction );
	}
	int		  items[ PAD_LIST + 1 ];
	int		  count = 0;
	const int total = layout->GetInt( va( "pad%d_count", page ) );
	for ( int i = 0; i < total && count < PAD_LIST + 1; ++i ) {
		const int control = layout->GetInt( va( "pad%d_item%d", page, i ), "-1" );
		if ( control >= 0 && control <= PAD_LIST ) {
			items[ count++ ] = control;
		}
	}
	return DatapadFocusSP( items, count, focus, direction );
}

idVec4 jkx::datapadLayout_t::Rect( int control ) const {
	if ( layout ) {
		return layout->GetVec4( va( "pad%d_rect%d", page, control ) );
	}
	if ( control == jkx::PAD_LIST ) {
		return idVec4( 25, 130, 253, 250 );
	}
	const bool next = control == jkx::PAD_NEXT;
	return idVec4( academy ? ( next ? 364 : 245 ) : ( next ? 344 : 265 ), academy ? 382 : 384, 32, 26 );
}

idVec4 jkx::datapadLayout_t::Glow( int control ) const {
	if ( layout ) {
		return layout->GetVec4( va( "pad%d_glow%d", page, control ) );
	}
	if ( control == jkx::PAD_CATEGORY ) {
		return idVec4( 0, 73, 320, 24 );
	}
	const int tab = control == 2 || control == 3 ? 5 - control : control;
	return tab >= 0 && tab <= jkx::PAD_RESUME ? idVec4( 10 + 120 * tab, 419, 150, 30 ) : vec4_zero;
}

idVec4 jkx::datapadLayout_t::Panel( const char *name, const idVec4 &fallback ) const {
	return layout && layout->FindKey( name ) ? layout->GetVec4( name ) : fallback;
}

float jkx::datapadLayout_t::Border( const char *name, float fallback ) const {
	return layout && layout->FindKey( name ) ? layout->GetFloat( name ) : fallback;
}

int jkx::datapadLayout_t::RowHeight( ) const {
	return layout ? Max( 1, layout->GetInt( "pad_moves_height", "16" ) ) : 16;
}

void jkx::datapadLayout_t::PublishColors( idUserInterface &gui ) const {
	for ( int control = 0; control <= PAD_LIST; ++control ) {
		if ( control > PAD_RESUME && !( academy && page == 2 && control >= PAD_CATEGORY ) ) {
			continue;
		}
		// The current tab is decoration, independent of keyboard focus.
		idVec4		tint = !academy					 ? idVec4( 0.509f, 0.609f, 0.847f, 1 )
						   : control == page		 ? colorWhite
						   : control >= PAD_CATEGORY ? idVec4( 0.615f, 0.615f, 0.956f, 1 )
													 : idVec4( 1, 0.682f, 0, 1 );
		const char *key	 = va( "pad%d_color%d", page, control );
		if ( layout && layout->FindKey( key ) ) {
			tint = layout->GetVec4( key );
		}
		for ( int axis = 0; axis < 4; ++axis ) {
			gui.SetStateFloat( va( "datapad_color%d_%d", control, axis ), tint[ axis ] );
		}
	}
}

// Feed the visible part of the Outcast datapad from the same inventory used by saves.
void jkxDatapad::UpdateMissionPage( idPlayer &player, int first ) {
	idUserInterface &gui	= *player.objectiveSystem;
	const int		 active = player.inventory.objectiveNames.Num( );
	const int		 total	= active + player.inventory.completedObjectives.Num( );
	first					= idMath::ClampInt( 0, Max( 0, total - 3 ), first );
	gui.SetStateInt( "mission_first", first );
	for ( int row = 0; row < 3; ++row ) {
		const int			   index = first + row;
		const idObjectiveInfo *entry = NULL;
		if ( index < active ) {
			entry = &player.inventory.objectiveNames[ index ];
		} else if ( index < total ) {
			entry = &player.inventory.completedObjectives[ index - active ];
		}
		gui.SetStateString( va( "mission%d_title", row ), entry ? entry->title.c_str( ) : "" );
		gui.SetStateString( va( "mission%d_shot", row ), entry && !entry->screenshot.IsEmpty( )
															 ? Game_RetainedObjectiveShot( entry->screenshot ).c_str( )
															 : "" );
		gui.SetStateBool( va( "mission%d_complete", row ), entry && index >= active );
	}
}

struct datapadEntry_t {
	idStr title;
	idStr description;
	idStr icon;
	int	  ordinal;
	int	  count = 0;
};

static const char *DatapadText( const idDict &strings, const char *key ) {
	return common->GetLocalizedString( strings.GetString( key ) );
}

void jkxDatapad::UpdateDatapadSelection( idPlayer &player, int page, int index ) {
	idUserInterface &gui	 = *player.objectiveSystem;
	const bool		 academy = gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
	const bool		 opening = !player.objectiveSystemOpen && page == 0;
	if ( opening ) {
		page = jkx::DatapadStartSP( player.spawnArgs.FindKey( "datapad_selected_power" ) != NULL );
		gui.SetStateBool( "datapad_strafing", false );
		gui.SetStateBool( "datapad_moving", false );
		gui.SetStateBool( "datapad_press", ( player.usercmd.buttons & BUTTON_ATTACK ) != 0 );
		gui.SetStateBool( "moves_switch", false );
	}
	gui.SetStateBool( "datapad_academy", academy );
	const idDict *strings  = gameLocal.FindEntityDefDict( academy ? "academy_classic" : "classic_datapad_text", false );
	const idDict *moves	   = academy ? gameLocal.FindEntityDefDict( "classic_moves_text", false ) : NULL;
	const bool	  entering = opening || gui.GetStateInt( "datapad_page" ) != page;
	if ( entering ) {
		gui.SetStateInt( "datapad_focus", jkx::PAD_NONE );
	}
	if ( strings == NULL ) {
		return;
	}
	static const char *const tabs[] = { "DP_MISSION", "WEAPONS", "INVENTORY", "DP_FORCE", "RESUME" };
	for ( int tab = 0; tab < 5; ++tab ) {
		gui.SetStateString( va( "datapad_tab%d", tab ), academy && tab == 2
															? ( moves ? DatapadText( *moves, "MOVES" ) : "" )
															: DatapadText( *strings, tabs[ tab ] ) );
	}
	gui.SetStateString( "datapad_title", academy ? DatapadText( *strings, "DATAPADTITLE" ) : "" );
	gui.SetStateBool( "datapad_classic", jkxClassicHud::ClassicHudActive( ) );
	gui.SetStateInt( "datapad_page", page );
	const jkx::datapadLayout_t pad( academy, page );
	if ( entering ) {
		pad.PublishColors( gui );
		gui.SetStateFloat( "datapad_pulse", jkx::MenuFocusPulse( gameLocal.realClientTime ) );
		// Menus_ActivateByName checks for a control already under the
		// cursor. A stationary mouse must work immediately after opening.
		const int hover = pad.Hit( gui.GetStateInt( "datapad_x", "320" ), gui.GetStateInt( "datapad_y", "380" ) );
		gui.SetStateInt( "datapad_hover", hover );
		gui.SetStateInt( "datapad_focus", hover );
		// Closed datapads also receive objective refreshes. Only an
		// active page change should emit a focus cue here.
		if ( hover != jkx::PAD_NONE && player.objectiveSystemOpen && jkxClassicHud::ClassicHudActive( ) ) {
			jkx::MenuFocusSoundSP( player, academy );
		}
	}
	if ( !academy && page ) {
		for ( int i = 0; i < 2; ++i ) {
			const idVec4 rect = pad.Rect( i ? jkx::PAD_NEXT : jkx::PAD_PREV );
			for ( int axis = 0; axis < 4; ++axis ) {
				gui.SetStateFloat( va( "datapad_arrow%d_%d", i, axis ), rect[ axis ] );
			}
		}
	}
	gui.SetStateString( "datapad_heading", DatapadText( *strings, page == 0 ? "OBJECTIVES" : tabs[ page ] ) );
	gui.SetStateString( "datapad_empty", DatapadText( *strings, "OBJNONE" ) );
	if ( academy && page == 2 ) {
		if ( !moves ) {
			return;
		}
		// Academy setMovesListDefault opens medium, without playing the first row.
		const int category = entering ? 2 : gui.GetStateInt( "moves_category" );
		const int count	   = jkx::MoveCount( category );
		if ( !count || !jkx::MoveCategoryAvailable( player, category ) ) {
			return;
		}
		index = entering || gui.GetStateBool( "moves_reset" ) ? -1 : ( index < 0 ? count - 1 : index % count );
		gui.SetStateBool( "moves_reset", false );
		gui.SetStateInt( "moves_category", category );
		if ( index < 0 ) {
			gui.SetStateInt( "moves_last_click", -1 );
		}
		gui.SetStateInt( "datapad_index", index );
		gui.SetStateString( "moves_type", DatapadText( *moves, "MOVE_TYPES" ) );
		gui.SetStateString( "moves_name", DatapadText( *moves, jkx::MoveCategoryTitle( category ) ) );
		for ( int i = 0; i < 12; ++i ) {
			gui.SetStateString( va( "moves_row%d", i ),
								i < count ? DatapadText( *moves, jkx::MoveTitle( category, i ) ) : "" );
		}
		idStr description = index < 0 ? "" : DatapadText( *moves, jkx::MoveDescription( category, index ) );
		// Academy MENUS strings use escaped paragraph breaks. Q4 may
		// normalize their backslashes when it loads the language table.
		description.Replace( "\\n", "\n" );
		description.Replace( "/n", "\n" );
		gui.SetStateString( "datapad_desc", description );
		gui.SetStateBool( "moves_play", true );
		return;
	}
	idList<datapadEntry_t> entries;
	const char			  *slotKey		= page == 1	  ? "datapad_weapon_slot"
										  : page == 2 ? "datapad_inventory_slot"
													  : "datapad_power_slot";
	const int			   previous		= gui.GetStateInt( slotKey, page == 1 ? "-1" : "0" );
	int					   next			= -1;
	int					   updatedIndex = -1;
	if ( page == 1 ) {
		// Only the datapad weapon list clears the pickup, not the live weapon strip.
		if ( player.hud ) {
			player.hud->SetStateInt( "pickup_until", 0 );
		}
		const classicWeaponEntry_t *entriesByTitle = academy ? academyWeapons : classicWeapons;
		const int					weaponCount	   = academy ? sizeof( academyWeapons ) / sizeof( academyWeapons[ 0 ] )
															 : sizeof( classicWeapons ) / sizeof( classicWeapons[ 0 ] );
		for ( int i = 0; i < weaponCount; ++i ) {
			const classicWeaponEntry_t &source = entriesByTitle[ i ];
			const int					slot   = player.GetWeaponIndex( source.weapon );
			if ( slot < 0 || slot >= MAX_WEAPONS || !( player.inventory.weapons & ( 1u << slot ) ) ) {
				continue;
			}
			const idDeclEntityDef *def = player.GetWeaponDef( slot );
			if ( def != NULL && idStr::Icmp( def->GetName( ), source.weapon ) == 0 ) {
				next				  = jkx::NextDatapadIndexSP( previous, i, entries.Num( ), next );
				datapadEntry_t &entry = entries.Alloc( );
				entry.ordinal		  = i;
				entry.title			  = DatapadText( *strings, source.title );
				const bool empty	  = !jkxClassicHud::WeaponIconAvailable( player, slot );
				entry.icon			  = academy ? jkxClassicHud::WeaponIconJK3( source.weapon, empty )
												: jkxClassicHud::WeaponHudIcon( def->dict, empty );
				if ( academy ) {
					entry.count = jkxClassicHud::WeaponAmmo( player, slot, source.weapon );
				}
				entry.description = DatapadText( *strings, source.description );
			}
		}
	} else if ( page == 2 ) {
		// ui/datapadinventory.menu opens via dpinvnext. Only Outcast
		// has this page, and its selection is separate from the HUD item.
		struct itemEntry_t {
			const char *name;
			const char *desc;
			const char *icon;
		};

		static const itemEntry_t sources[] = {
			{ "ITEM_BINOCULARS", "NEURO_SAAV_DESC", "jk2/items/i_icon_zoom" },
			{ "ITEM_BACTA", "BACTA_DESC", "jk2/items/i_icon_bacta" },
			{ "ITEM_SEEKER", "INQUISITOR_DESC", "jk2/items/i_icon_seeker" },
			{ "ITEM_LA_GOGGLES", "LA_GOGGLES_DESC", "jk2/items/i_icon_goggles" },
			{ "ITEM_SENTRY_GUN", "PORTABLE_SENTRY_DESC", "jk2/items/i_icon_sentrygun" },
			{ "ITEM_GOODIE_KEY", "GOODIE_KEY_DESC", "jk2/items/i_icon_goodie_key" },
			{ "ITEM_SECURITY_KEY", "SECURITY_KEY_DP_DESC", "jk2/items/i_icon_security_key" } };
		static_assert( sizeof( sources ) / sizeof( sources[ 0 ] ) == CLASSIC_SP_ITEM_COUNT );
		for ( int i = 0; i < CLASSIC_SP_ITEM_COUNT; ++i ) {
			const int count = jkx::InventoryCountSP( player, jkx::InventorySlotSP( i ) );
			if ( count <= 0 ) {
				continue;
			}
			next				  = jkx::NextDatapadIndexSP( previous, i, entries.Num( ), next );
			datapadEntry_t &entry = entries.Alloc( );
			entry.ordinal		  = i;
			entry.title			  = DatapadText( *strings, sources[ i ].name );
			entry.description	  = DatapadText( *strings, sources[ i ].desc );
			// Retained pictures consume the image selected by the single-stage item material.
			const idMaterial *material = declManager->FindMaterial( sources[ i ].icon, false );
			if ( material && material->GetState( ) != DS_DEFAULTED ) {
				const char *image = material->ImageName( );
				if ( image && idStr::Icmp( image, "_scratch" ) ) {
					entry.icon = image;
				}
			}
			entry.count = count;
		}
	} else if ( page == 3 ) {
		struct powerEntry_t {
			const char *rank;
			const char *name;
			const char *icon;
		};

		static const powerEntry_t sources[] = { { "force_heal_level", "HEAL", "heal" },
												{ "force_jump_level", "JUMP", "levitation" },
												{ "force_speed_level", "SPEED", "speed" },
												{ "force_push_level", "PUSH", "push" },
												{ "force_pull_level", "PULL", "pull" },
												{ "force_mindtrick_level", "MIND_TRICK", "telepathy" },
												{ "force_grip_level", "GRIP", "grip" },
												{ "force_lightning_level", "LIGHTNING", "l1" },
												{ "saber_throw", "SABER_THROW", "saber_throw" },
												{ "saber_defense", "SABER_DEFENSE", "saber_defend" },
												{ "saber_offense", "SABER_OFFENSE", "saber_attack" },
												{ "force_absorb_level", "ABSORB", "lt_absorb" },
												{ "force_protect_level", "PROTECT", "lt_protect" },
												{ "force_sight_level", "SENSE", "sight" },
												{ "force_drain_level", "DRAIN", "dk_drain" },
												{ "force_rage_level", "RAGE", "dk_rage" } };
		static_assert( sizeof( sources ) / sizeof( sources[ 0 ] ) == jkx::PAD_POWER_COUNT );
		const idDict *selection = academy ? gameLocal.FindEntityDefDict( "academy_selection", false ) : NULL;
		const idStr	  updated	= player.spawnArgs.GetString( "datapad_selected_power" );
		player.spawnArgs.Delete( "datapad_selected_power" );
		for ( int i = 0; i < jkx::DatapadPowerCountSP( academy ); ++i ) {
			const jkx::datapadPower_t power	 = jkx::DatapadPowerSP( academy, i );
			const powerEntry_t		 &source = sources[ power ];
			const int				  rank	 = idMath::ClampInt( 0, 3, player.spawnArgs.GetInt( source.rank ) );
			if ( rank > 0 ) {
				if ( updated == source.rank ) {
					updatedIndex = entries.Num( );
				}
				next				  = jkx::NextDatapadIndexSP( previous, i, entries.Num( ), next );
				datapadEntry_t &entry = entries.Alloc( );
				entry.ordinal		  = i;
				const char *title	  = power == jkx::PAD_MIND_TRICK ? "MINDTRICK"
										: power == jkx::PAD_RAGE	 ? "DARK_RAGE"
										: power == jkx::PAD_SENSE	 ? "SEEING"
																	 : source.name;
				entry.title			  = DatapadText( *strings, va( "%s2", title ) );
				// Four Academy descriptions already belong to Force allocation.
				const idDict &descriptions =
					selection && power >= jkx::PAD_ABSORB && power != jkx::PAD_SENSE ? *selection : *strings;
				entry.description = DatapadText( descriptions, va( "FORCE_%s_DESC", source.name ) );
				entry.description += "\n";
				entry.description += DatapadText( descriptions, va( "FORCE_%s_LVL%d_DESC", source.name, rank ) );
				entry.icon =
					academy ? ForceIconJK3( source.icon ) : va( "textures/jk2/gfx/hud/f_icon_%s", source.icon );
				entry.count = rank;
			}
		}
	}
	index = jkx::DatapadIndexSP( entering, index, next, updatedIndex, entries.Num( ) );
	if ( entries.Num( ) ) {
		gui.SetStateInt( slotKey, entries[ index ].ordinal );
	}
	gui.SetStateInt( "datapad_index", index );
	gui.SetStateString( "datapad_name", entries.Num( )
											? entries[ index ].title.c_str( )
											: DatapadText( *strings, !academy && page == 2 ? "EMPTY_INV" : "NONE" ) );
	gui.SetStateString( "datapad_desc", entries.Num( ) ? entries[ index ].description.c_str( ) : "" );
	const int others = Min( 6, Max( 0, entries.Num( ) - 1 ) );
	const int left	 = others / 2;
	for ( int offset = -3; offset <= 3; ++offset ) {
		const char *icon = "";
		if ( entries.Num( ) && offset >= -left && offset <= others - left ) {
			icon = entries[ ( index + offset + entries.Num( ) ) % entries.Num( ) ].icon;
		}
		gui.SetStateString( va( "datapad_icon%d", offset + 3 ), icon );
	}
	gui.SetStateString( "datapad_amount", entries.Num( ) && ( entries[ index ].count > 0 ||
															  ( academy && page == 1 && entries[ index ].count == 0 ) )
											  ? va( "%d", entries[ index ].count )
											  : "" );
}

static void DatapadCue( idPlayer &player, bool academy, bool cancel ) {
	if ( cancel && !academy ) {
		return;
	}
	const char			*path = !academy ? "sound/jk2/interface/button1"
								: cancel ? "sound/jk3/interface/esc"
										 : "sound/jk3/interface/button1";
	const idSoundShader *cue  = declManager->FindSound( path, false );
	if ( !cue && academy ) {
		cue = declManager->FindSound( cancel ? "jk3/moves_esc" : "jk3/moves_button", false );
	}
	if ( cue ) {
		player.StartSoundShader( cue, SND_CHANNEL_ITEM, 0, false, NULL );
	}
}

static void StepMovesCategoryJK3( idPlayer &player, int direction ) {
	idUserInterface &gui	  = *player.objectiveSystem;
	const int		 category = gui.GetStateInt( "moves_category" );
	gui.SetStateInt( "moves_category", ( category + direction + jkx::MOVE_CATEGORY_COUNT ) % jkx::MOVE_CATEGORY_COUNT );
	gui.SetStateBool( "moves_reset", true );
	jkxDatapad::UpdateDatapadSelection( player, 2, 0 );
	DatapadCue( player, true, false );
}

void jkxDatapad::MenuKey( idPlayer &player, int horizontal, int vertical, bool enter, bool cancel, bool tab ) {
	idUserInterface &gui	 = *player.objectiveSystem;
	const bool		 academy = gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
	const int		 page	 = gui.GetStateInt( "datapad_page" );
	// Menu_HandleKey dispatches Enter to the focused item, whereas a
	// mouse click also requires the cursor to be inside its rectangle.
	const int focus = gui.GetStateInt( "datapad_focus", "-1" );
	if ( !cancel && ( tab || vertical ) ) {
		const jkx::datapadLayout_t pad( academy, page );
		// A notselectable list consumes up/down while under the cursor.
		// All retail Moves feeders fit without scrolling. Tab still advances.
		if ( !tab && focus == jkx::PAD_LIST &&
			 pad.Hit( gui.GetStateInt( "datapad_x", "320" ), gui.GetStateInt( "datapad_y", "380" ) ) == focus ) {
			return;
		}
		const int next = pad.Step( focus, tab || vertical < 0 ? 1 : -1 );
		if ( next != jkx::PAD_NONE && next != focus ) {
			gui.SetStateInt( "datapad_focus", next );
			gui.SetStateInt( "datapad_hover", next );
			jkx::MenuFocusSoundSP( player, academy );
		}
		return;
	}
	if ( enter && !cancel && focus >= 0 && focus <= jkx::PAD_NEXT ) {
		int		   selected = page;
		int		   delta	= 0;
		const bool resume	= jkx::DatapadActionSP( focus, selected, delta );
		DatapadCue( player, academy, false );
		if ( resume ) {
			player.ToggleObjectives( );
		} else {
			UpdateDatapadSelection( player, selected, delta ? gui.GetStateInt( "datapad_index" ) + delta : 0 );
		}
		return;
	}
	if ( enter && !cancel && academy && page == 2 && focus == jkx::PAD_CATEGORY ) {
		// Item_Multi_HandleKey requires both the focus flag and containment.
		if ( jkx::datapadLayout_t( true, page ).Hit( gui.GetStateInt( "datapad_x" ), gui.GetStateInt( "datapad_y" ) ) ==
			 jkx::PAD_CATEGORY ) {
			StepMovesCategoryJK3( player, 1 );
		}
		return;
	}
	if ( cancel ) {
		player.ToggleObjectives( );
	} else if ( horizontal ) {
		UpdateDatapadSelection( player, jkx::DatapadTab( academy, page, horizontal ), 0 );
	} else {
		return;
	}
	if ( cancel || jkx::DatapadButtonSP( academy, page, gui.GetStateInt( "datapad_page" ) ) ) {
		DatapadCue( player, academy, cancel );
	}
}

void jkxDatapad::HandleDatapadInput( idPlayer &player, const usercmd_t &cmd, const usercmd_t &previous ) {
	idUserInterface &gui = *player.objectiveSystem;
	gui.SetStateFloat( "datapad_pulse", jkx::MenuFocusPulse( gameLocal.realClientTime ) );
	const int		 x	 = jkx::MenuCursor( gui.GetStateInt( "datapad_x", "320" ), short( cmd.mx - previous.mx ), 640 );
	const int		 y	 = jkx::MenuCursor( gui.GetStateInt( "datapad_y", "380" ), short( cmd.my - previous.my ), 480 );
	const int oldX = gui.GetStateInt( "datapad_x", "320" );
	const int oldY = gui.GetStateInt( "datapad_y", "380" );
	gui.SetStateInt( "datapad_x", x );
	gui.SetStateInt( "datapad_y", y );
	const bool academy = gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
	const int  page	   = gui.GetStateInt( "datapad_page" );
	const jkx::datapadLayout_t pad( academy, page );
	const int				   control = pad.Hit( x, y );
	const bool				   moved   = x != oldX || y != oldY;
	if ( moved ) {
		gui.SetStateInt( "datapad_hover", control );
	}
	if ( moved && control != jkx::PAD_NONE && control != gui.GetStateInt( "datapad_focus", "-1" ) ) {
		gui.SetStateInt( "datapad_focus", control );
		jkx::MenuFocusSoundSP( player, academy );
	}
	int selected = page;
	int delta	 = 0;
	if ( cmd.rightmove && !gui.GetStateBool( "datapad_strafing" ) ) {
		selected = jkx::DatapadTab( academy, page, cmd.rightmove > 0 ? 1 : -1 );
	}
	if ( selected == page && cmd.forwardmove && !gui.GetStateBool( "datapad_moving" ) ) {
		delta = cmd.forwardmove > 0 ? -1 : 1;
	}
	const bool click = selected == page && !delta && ( cmd.buttons & BUTTON_ATTACK ) &&
					   !gui.GetStateBool( "datapad_press" ) &&
					   jkx::DatapadClickSP( gui.GetStateInt( "datapad_focus", "-1" ), control );
	if ( academy && page == 2 && selected == page && !delta ) {
		const int category = gui.GetStateInt( "moves_category" );
		const idVec4 rect	  = pad.Rect( jkx::PAD_LIST );
		const int	 row =
			jkx::MovesRowJK3SP( x - rect.x, y - rect.y, rect.z, rect.w, pad.RowHeight( ), jkx::MoveCount( category ) );
		if ( ( cmd.upmove && !gui.GetStateBool( "moves_switch" ) ) || ( click && control == jkx::PAD_CATEGORY ) ) {
			StepMovesCategoryJK3( player, cmd.upmove < 0 ? -1 : 1 );
		} else if ( click && control == jkx::PAD_LIST && row >= 0 ) {
			const int now = gameLocal.realClientTime;
			if ( jkx::MovesDoubleClickJK3SP( now, gui.GetStateInt( "moves_last_click", "-1" ) ) ) {
				DatapadCue( player, true, false );
			}
			gui.SetStateInt( "moves_last_click", now );
			UpdateDatapadSelection( player, page, row );
		}
	}
	if ( click ) {
		if ( academy ? ClickJK3( x, y, selected, delta ) : ClickJK2( x, y, selected, delta ) ) {
			// Resume plays the button action. Only onESC uses the cancel cue.
			DatapadCue( player, academy, false );
			player.ToggleObjectives( );
			return;
		}
	}
	gui.SetStateBool( "moves_switch", cmd.upmove != 0 );
	gui.SetStateBool( "datapad_strafing", cmd.rightmove != 0 );
	gui.SetStateBool( "datapad_moving", cmd.forwardmove != 0 );
	gui.SetStateBool( "datapad_press", ( cmd.buttons & BUTTON_ATTACK ) != 0 );
	if ( ( selected != page || delta != 0 ) && jkx::DatapadButtonSP( academy, page, selected ) ) {
		DatapadCue( player, academy, false );
	}
	if ( selected != page ) {
		UpdateDatapadSelection( player, selected, 0 );
	} else if ( delta != 0 && page == 0 ) {
		UpdateMissionPage( player, gui.GetStateInt( "mission_first" ) + delta );
	} else if ( delta != 0 ) {
		UpdateDatapadSelection( player, page, gui.GetStateInt( "datapad_index" ) + delta );
	}
}
