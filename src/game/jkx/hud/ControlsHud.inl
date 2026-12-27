#include "Controls.h"
#include "MenuPaint.h"

void jkx::DrawControls( ) {
	const controls_t *state = CurrentControls( );
	if ( !state ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const idDict &page = *state->page;
	state->document->SetStateFloat( "group", state->group );
	state->document->SetStateFloat( "focus", state->row );
	state->document->SetStateBool( "waiting", state->waiting );
	state->document->StateChanged( gameLocal.realClientTime );
	state->document->Redraw( gameLocal.realClientTime );
	renderSystem->SetUseUIViewportFor2D( false );
	if ( !state->academy && !state->multiplayer ) {
		renderSystem->SetColor4( .5f, .5f, .5f, 1 );
		renderSystem->DrawStretchPic( -425, -185, 1000, 1000, 0, 0, 1, 1,
									  declManager->FindMaterial( "jk2/controls/menu2" ) );
		renderSystem->SetColor4( .25f, .25f, .25f, 1 );
		renderSystem->DrawStretchPic( -225, 15, 600, 600, 0, 0, 1, 1,
									  declManager->FindMaterial( "jk2/controls/menu2b" ) );
	}
	const char *desc = "";
	for ( int i = FirstControlTab; i < state->Count( ); ++i ) {
		const int group = ControlTab( i );
		if ( ( i == -2 && !state->waiting ) ||
			 ( group >= 0 && !ControlCount( group, state->academy, state->multiplayer ) ) ) {
			continue;
		}
		const idStr slot   = state->Slot( i );
		const int	action = i >= 0 ? state->actions[ state->group ][ i ] : -1;
		const char *text   = page.GetString( slot + "_text" );
		if ( !*text ) {
			continue;
		}
		const idVec4 rect	= page.GetVec4( slot + "_rect" );
		const float	 offset = page.GetFloat( slot + "_textalignx" );
		const float	 x		= rect.x + offset;
		const float	 y		= rect.y + page.GetFloat( slot + "_textaligny" );
		const float	 bottom = rect.y + ( rect.w > 0 ? rect.w : 24 );
		const int	 face	= page.GetInt( slot + "_font" );
		const float	 scale	= page.GetFloat( slot + "_textscale" );
		idVec4		 color	= page.GetVec4( slot + "_forecolor", "1 1 1 1" );
		// Academy starts the campaign rows transparent before its menu fade.
		if ( color.w == 0 ) {
			color.w = 1;
		}
		// Both controlbutton actions restore the title color on siblings.

		if ( group >= 0 ) {
			color = group == state->group ? colorWhite
					: state->academy	  ? idVec4( 1, .682f, 0, 1 )
										  : idVec4( .64f, .65f, 1, 1 );
		}
		if ( action >= 0 && !ControlCommand( action ) ) {
			color *= .5f;
		} else if ( i == state->row && i != -2 ) {
			desc  = page.GetString( slot + "_desc" );
			color = state->waiting
						? idVec4( 1, .2f, .2f, 1 )
						: page.GetVec4( "focuscolor", "1 1 1 1" ) * MenuFocusPulse( gameLocal.realClientTime );
		} else if ( i >= 0 && ControlInactive( state->multiplayer, state->waiting, false ) ) {
			color *= .5f;
		}
		SetupTextMP( common->GetLocalizedString( text ), x, y,
					 i >= 0		  ? offset
					 : rect.z > 0 ? rect.z
								  : 500,
					 color, face, scale, page.GetInt( slot + "_textalign" ), y, bottom, false );
		if ( i >= 0 && ControlCommand( action ) ) {
			SetupTextMP( state->keys[ action ].c_str( ), x + 8, y, rect.z - offset - 8, color, face, scale, 0, y,
						 bottom, false );
		}
	}
	if ( !state->waiting && *desc ) {
		const float y = page.GetFloat( "descy" );
		SetupTextMP( common->GetLocalizedString( desc ), page.GetFloat( "descx" ), y, 510,
					 page.GetVec4( "desccolor", "1 1 1 1" ), 2, page.GetFloat( "descscale" ),
					 page.GetInt( "descalignment" ), y, y + 24, false );
	}
	renderSystem->SetColor( colorWhite );
	if ( state->pointer ) {
		renderSystem->DrawStretchPic(
			state->x - 16, state->y - 16, 32, 32, 0, 0, 1, 1,
			declManager->FindMaterial( state->academy ? "jk3/controls/cursor1" : "jk2/controls/cursor1" ) );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}
