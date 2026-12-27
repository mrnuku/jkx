#include "SaberMenu.h"
#include "../weapon/SaberPreview.h"
#include "SaberHilts.h"

namespace {
const char *SaberLabel( int index ) {
	return common->GetLocalizedString( va( "#str_%d", 91200500 + index ) );
}

void SaberArt( const char *name, float x, float y, float width, float height ) {
	renderSystem->SetColor( colorWhite );
	renderSystem->DrawStretchPic( x, y, width, height, 0, 0, 1, 1,
								  declManager->FindMaterial( va( "jk3/saber_menu/%s", name ) ) );
}

const char *HiltLabel( const char *name ) {
	// The catalog has nine single and five staff labels. Kyle has a
	// literal proper name in the profile, outside the two feeders.
	for ( int i = 2; i < 16; ++i ) {
		if ( !idStr::Icmp( name, jkx::hiltNames[ i ] ) ) {
			return SaberLabel( 10 + i - 2 );
		}
	}
	const idDict *profile = gameLocal.FindEntityDefDict( va( "jk3_saber_%s", name ), false );
	return profile ? profile->GetString( "name" ) : SaberLabel( 24 );
}

void SaberChoice( const char *label, int x, int y, int width, bool selected, bool focused ) {
	if ( focused ) {
		SaberArt( "menu_buttonback", x, y, width, 16 );
	}
	jkxClassicMatchHud::Text( label, x + width / 2, y + 8, width - 6,
							  focused	 ? colorWhite
							  : selected ? idVec4( 1, .68f, 0, 1 )
										 : idVec4( .61f, .61f, .96f, 1 ),
							  1.1f );
}

// Menu_UpdatePosition adds the menu border before Item_SetScreenCoords
// adds the item's own border. The same offsets apply to the mouse bounds.
void SaberBorderMP( int x, int y, int width, int height, const idVec4 &color ) {
	ForcePanelMP( x, y, width, 1, color );
	ForcePanelMP( x, y + height - 1, width, 1, color );
	ForcePanelMP( x, y + 1, 1, height - 2, color );
	ForcePanelMP( x + width - 1, y + 1, 1, height - 2, color );
}

void SaberFrameMP( const jkx::saberMenu_t &menu, bool dual, int focus, int over ) {
	const bool retained = cvarSystem->GetCVarBool( "ui_retained" );
	if ( !retained && menu.document ) {
		uiManager->DeAlloc( menu.document );
		menu.document = NULL;
	}
	if ( retained && !menu.document ) {
		menu.document = uiManager->FindGui( "guis/hud/saber_setup.rui", true, true );
		if ( menu.document ) {
			const char *const keys[]   = { "background", "up", "track", "down", "thumb" };
			const char *const images[] = { "menu_box_dark", "scrollbar_arrow_up_a", "scrollbar",
										   "scrollbar_arrow_dwn_a", "scrollbar_thumb" };
			for ( int i = 0; i < 5; ++i ) {
				const idMaterial *image = declManager->FindMaterial( va( "jk3/saber_menu/%s", images[ i ] ), false );
				if ( !image || image->GetState( ) == DS_DEFAULTED || !image->ImageName( ) || !*image->ImageName( ) ) {
					uiManager->DeAlloc( menu.document );
					menu.document = NULL;
					break;
				}
				menu.document->SetStateString( keys[ i ], image->ImageName( ) );
			}
		}
	}
	if ( menu.document ) {
		menu.document->SetStateBool( "single", !dual );
		menu.document->SetStateBool( "primary", dual );
		menu.document->SetStateBool( "secondary", dual );
	} else {
		SaberArt( "menu_box_dark", 106, 41, 430, 425 );
		SaberBorderMP( 247, 402, 150, 32, idVec4( 1, .682f, 0, 1 ) );
	}
	for ( int hand = 0; hand < ( dual ? 2 : 1 ); ++hand ) {
		const jkx::saberListMP_t list = menu.List( hand + 1 );
		if ( menu.document ) {
			menu.document->SetStateFloat( hand	 ? "secondary_thumb"
										  : dual ? "primary_thumb"
												 : "single_thumb",
										  list.Thumb( ) );
		} else {
			SaberBorderMP( list.left, list.top, list.width, list.height, idVec4( 0, 0, .8f, 1 ) );
			const int x = list.scrollbarX - 1;
			SaberArt( "scrollbar_arrow_up_a", x, list.top + 1, 16, 16 );
			SaberArt( "scrollbar", x, list.top + 16, 16, list.height - 31 );
			SaberArt( "scrollbar_arrow_dwn_a", x, list.top + list.height - 17, 16, 16 );
			SaberArt( "scrollbar_thumb", x, list.Thumb( ), 16, 16 );
		}
		for ( int i = 0; i < 6; ++i ) {
			const float light = focus == 3 + hand && over == i ? 2.f : 1.f;
			if ( menu.document ) {
				menu.document->SetStateFloat( va( "swatch%d", hand * 6 + i ), light );
			} else {
				SaberBorderMP( 122 + hand * 255 + i * 25, 239, 24, 24,
							   idVec4( .33f * light, .33f * light, .5f * light, 1 ) );
			}
		}
	}
	if ( menu.document ) {
		menu.document->StateChanged( gameLocal.realClientTime );
		menu.document->Redraw( gameLocal.realClientTime );
		renderSystem->SetUseUIViewportFor2D( false );
	}
}

bool DrawSaberMenuMP( ) {
	int						row;
	bool					rejected;
	const jkx::saberMenu_t *menu   = jkx::CurrentSaberMenuMP( row, rejected );
	idPlayer			   *player = gameLocal.GetLocalPlayer( );
	if ( !menu || !player || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return false;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const idVec4			 blue( .549f, .854f, 1, 1 );
	const idVec4			 gold( 1, .682f, 0, 1 );
	const bool				 dual	  = menu->Category( ) == 4;
	const int				 type	  = dual ? 1 : menu->Category( ) == 5 ? 2 : 0;
	static const char *const colors[] = { "blue", "green", "orange", "purple", "yellow", "red" };
	int						 over	  = -1;
	const int				 focus	  = menu->pointer ? menu->Hit( over ) : row;
	if ( !menu->pointer ) {
		if ( !row ) {
			over = type;
		} else if ( row == 3 || row == 4 ) {
			for ( int i = 0; i < 6; ++i ) {
				if ( !idStr::Icmp( colors[ i ], menu->Value( row ) ) ) {
					over = i;
					break;
				}
			}
		}
	}
	SaberFrameMP( *menu, dual, focus, over );
	// The highlights scroll four noise passes. The icons add light to
	// the backdrop. A single image layer would lose these shader stages.
	SaberArt( "menu_blendbox", 126, 46, 390, 28 );
	SetupTextMP( SaberLabel( 0 ), 321, 48, 390, colorWhite, 3, .9f, 1, 48, 74 );
	SetupTextMP( SaberLabel( 1 ), 121, 79, 160, blue, 3, .9f, 0, 79, 103 );
	for ( int i = 0; i < 3; ++i ) {
		const int  y		 = 113 + 16 * i;
		const bool highlight = focus == 0 && over == i;
		if ( highlight ) {
			SaberArt( "menu_buttonback", 121, y, 180, 16 );
		}
		SetupTextMP( SaberLabel( 2 + i ), 121, y, 160, highlight || type == i ? colorWhite : idVec4( .65f, .65f, 1, 1 ),
					 4, 1, 0, y, y + 16 );
	}
	for ( int hand = 0; hand < ( dual ? 2 : 1 ); ++hand ) {
		const int				 slot	 = hand + 1;
		const jkx::saberListMP_t list = menu->List( slot );
		const int				 heading = hand ? 146 : 75;
		SetupTextMP( SaberLabel( 5 + hand ), 306, heading, 160, blue, 3, dual ? .7f : .9f, 0, heading, list.top );
		for ( int i = 0; i < list.Rows( ) && list.first + i < list.count; ++i ) {
			const int	index = list.first + i;
			const char *hilt  = menu->Hilt( slot, index - list.selected );
			if ( hilt ) {
				const int y = list.top + 1 + i * 16;
				SetupTextMP( HiltLabel( hilt ), 312, y, 136, idVec4( .615f, .615f, .956f, 1 ), 4, 1, 0, y, y + 16 );
				// Item_ListBox_Paint applies the selection over the feeder text.
				if ( index == list.selected ) {
					ForcePanelMP( 310, y + 2, 140, 16, idVec4( .5f, .5f, .5f, .5f ) );
				}
			}
		}
		const int x = 121 + 255 * hand;
		SetupTextMP( SaberLabel( 7 + hand ), x, 218, 160, blue, 2, .8f, 0, 218, 239 );
		for ( int i = 0; i < 6; ++i ) {
			renderSystem->SetColor( focus == 3 + hand && over == i ? colorWhite : idVec4( .75f, .75f, .75f, 1 ) );
			renderSystem->DrawStretchPic(
				x + 2 + i * 25, 240, 22, 22, 0, 0, 1, 1,
				declManager->FindMaterial( va( "jk3/saber_menu/saber_icon_%s", colors[ i ] ) ) );
		}
	}
	renderSystem->SetColor( colorWhite );
	const int  now	 = Sys_Milliseconds( );
	const bool ready = jkxSaberPreview::DrawLoadout(
		*player, idVec4( 106, 260, 430, 128 ), menu->Category( ), menu->Value( 1 ), menu->Value( 2 ), menu->Value( 3 ),
		menu->Value( 4 ), 180 + ( now / 20 ) % 360, menu->motion.PrimaryY( now, true, dual ) );
	if ( focus == 5 ) {
		SaberArt( "menu_buttonback", 266, 401, 110, 32 );
	}
	SetupTextMP( SaberLabel( 9 ), 321, 403, 144, focus == 5 ? colorWhite : gold, 2, 1, 1, 403, 433 );
	const char *description = NULL;
	if ( !ready || rejected ) {
		description = SaberLabel( 24 );
	} else if ( focus == 0 && over >= 0 ) {
		description = SaberLabel( 43 + over );
	} else if ( focus >= 1 && focus <= 4 ) {
		description = SaberLabel( focus == 4 ? 51 : 46 + focus );
	} else if ( focus == 5 ) {
		description = common->GetLocalizedString( "#str_91208029" );
	}
	if ( description ) {
		SetupTextMP( description, 320, 440, 632, gold, 4, 1, 1, 435, 465, true );
	}
	if ( menu->pointer ) {
		ForcePanelMP( menu->mouseX - 2, menu->mouseY - 2, 4, 4, colorWhite );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
	return true;
}
}
