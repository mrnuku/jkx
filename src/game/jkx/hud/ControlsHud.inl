// Copyright (C) 2026 JKX
#include "Controls.h"
#include "MenuPaint.h"

// The campaign document owns stable controls in menu order. A group change
// can replace the converted itemDef for a binding or a save-list column.
struct controlLabels_t {
	const jkx::controls_t &state;
	controlTypeface_t	   type;
	bool				   refresh = false;

	explicit controlLabels_t( const jkx::controls_t &controls ) : state( controls ), type( !controls.multiplayer ) {
		if ( state.multiplayer ) {
			return;
		}
		const int	group	 = state.pause ? jkx::ControlGroups + state.storage.page : state.group;
		const float scale	 = TextScaleMP( 1 );
		const float aspect	 = TextAspectMP( );
		refresh				 = state.labelGroup != group || state.labelScale != scale || state.labelAspect != aspect ||
							   state.labelPixels != type.py || state.labelTextRatio != type.ratio;
		state.labelGroup	 = group;
		state.labelScale	 = scale;
		state.labelAspect	 = aspect;
		state.labelPixels	 = type.py;
		state.labelTextRatio = type.ratio;
		state.nextLabelRoles.SetNum( 0, false );
	}

	void operator( )( const idStr &role, const char *text, float x, float y, float width, const idVec4 &color, int face,
					  float scale, int align, float upper, float lower, bool caption ) {
		if ( state.multiplayer ) {
			SetupTextMP( text, x, y, width, color, face, scale, align, upper, lower, caption );
			return;
		}
		if ( !text || !*text || width <= 0 || lower <= upper || scale <= 0 ) {
			return;
		}
		state.nextLabelRoles.Append( role );
		idUserInterface &doc   = *state.document;
		const idStr		 key   = "label." + role;
		const idStr		 value = key + ".text";
		// Moving a text caret changes its measured prefix even when its
		// glyph is unchanged. Other labels keep their layout between paints.
		if ( refresh || role == "caret" || idStr::Cmp( doc.State( ).GetString( value ), text ) ) {
			doc.SetStateString( value, text );
			const idMaterial  *material = nullptr;
			const arenaFont_t *font		= ArenaTypefaceMP( face, material );
			const float		   point	= font ? float( font->point ) : 18.f;
			const float		   advance	= type.Advance( text );
			float			   size		= Min( lower - upper, TextScaleMP( scale * point ) );
			if ( advance > 0 ) {
				// Leave room for RmlUi to snap each edge to a physical pixel.
				const float limit = Max( 1.f, idMath::Floor( ( width * type.px - 2 ) / advance ) );
				size			  = Min( size, limit / ( type.py * type.ratio ) );
			} else {
				size = Min( size, TextScaleMP( point * width / Max( 1.f, SetupLabelWidth( text, face ) ) ) );
			}
			doc.SetStateInt( key + ".align", align );
			doc.SetStateFloat( key + ".x", x );
			doc.SetStateFloat( key + ".y", y );
			doc.SetStateFloat( key + ".width", width );
			doc.SetStateFloat( key + ".size", size );
		}
		for ( int i = 0; i < 4; ++i ) {
			doc.SetStateFloat( va( "%s.ink%d", key.c_str( ), i ), color[ i ] );
		}
	}

	void Present( int time ) const {
		if ( state.multiplayer ) {
			return;
		}
		for ( int i = 0; i < state.labelRoles.Num( ); ++i ) {
			const idStr &role = state.labelRoles[ i ];
			if ( state.nextLabelRoles.FindIndex( role ) < 0 ) {
				state.document->SetStateString( "label." + role + ".text", "" );
			}
		}
		state.nextLabelRoles.Swap( state.labelRoles );
		state.document->StateChanged( time );
		state.document->Redraw( time );
		renderSystem->SetUseUIViewportFor2D( false );
	}
};

#include "SetupHud.inl"
#include "../mp/hud/About.inl"
#include "../mp/hud/CallVoteHud.inl"
#include "../sp/hud/StorageHud.inl"

#include "../mp/hud/RulesHud.inl"

static void FinishControls( const jkx::controls_t &state, bool viewport ) {
	renderSystem->SetColor( colorWhite );
	if ( state.pointer ) {
		jkx::DrawMenuCursor( state.academy, state.multiplayer, state.x, state.y );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}

void jkx::DrawControls( ) {
	const controls_t *state = CurrentControls( );
	if ( !state || state->storage.capturing ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const idDict &page = *state->page;
	const int	  menuTime = state->multiplayer ? gameLocal.realClientTime : Sys_Milliseconds( );
	state->document->SetStateFloat( "focusPulse", MenuFocusPulse( menuTime ) );
	// Both Outcast Item_Model_Paint paths ignore model_rotation and use a 7.2 second turn.
	if ( !state->academy ) {
		state->document->SetStateFloat( "logoYaw", ( menuTime % 7200 ) / 20.0f );
	}
	if ( state->rules.page ) {
		BindRulesMP( *state );
		state->document->StateChanged( menuTime );
		state->document->Redraw( menuTime );
		renderSystem->SetUseUIViewportFor2D( false );
		DrawRulesMP( *state, menuTime );
		FinishControls( *state, viewport );
		return;
	}
	state->document->SetStateFloat( "rulesPage", -1 );
	state->document->SetStateBool( "pause", state->pause );
	state->document->SetStateBool( "siege", state->siege );
	state->document->SetStateFloat( "group", state->group );
	state->document->SetStateInt( "controlToolbar", ControlToolbarButtonSP( state->row ) );
	const bool childFocus = state->quit && state->row >= QuitFirst;
	const bool popup	  = state->popup != pausePopup_t::CLOSED;
	BindStorage( *state );
	BindSetup( *state );
	BindCallVoteMP( *state );
	state->document->SetStateBool( "about", state->popup == pausePopup_t::ABOUT );
	const bool join = state->popup == pausePopup_t::JOIN;
	state->document->SetStateBool( "join", join );
	state->document->SetStateFloat( "joinStrip", join && state->JoinVisible( state->joinHover )
													 ? state->page->GetInt( va( "join%d_strip", state->joinHover ) )
													 : -1 );
	state->document->SetStateBool( "vote", state->popup == pausePopup_t::VOTE );
	state->document->SetStateFloat( "voteFocus", state->popup == pausePopup_t::VOTE ? state->row : -1 );
	state->document->SetStateFloat( "focus", childFocus || popup || state->row >= StorageFirst ? -1 : state->row );
	state->document->SetStateFloat( "quit", state->quit );
	state->document->SetStateFloat( "quitFocus", childFocus ? state->row - QuitFirst : -1 );
	state->document->SetStateBool( "waiting", state->waiting );
	const bool side = ControlTab( state->row ) >= 0;
	idVec4	   glow( 0, 0, 0, 0 );
	if ( !state->pause && !state->waiting && ( side || state->row >= 0 ) ) {
		const idStr slot  = state->Slot( state->row );
		const char *strip = page.GetString( slot + "_strip" );
		glow			  = page.GetVec4( *strip ? idStr( "rollover_" ) + strip : slot + "_glow" );
	}
	RulePanelMP( *state, "controlGlow", glow );
	state->document->SetStateBool( "controlSide", side );
	if ( state->group == 8 ) {
		for ( int i = 0; i < state->Count( ); ++i ) {
			const idStr slot = state->Slot( i );
			if ( !MenuEqual( page.GetString( slot + "_type" ), "slider" ) ) {
				continue;
			}
			const char *command = page.GetString( slot + "_command" );
			float		value	= 0;
			if ( ReadControlOption( command, value ) ) {
				const float t =
					ControlFraction( value, page.GetFloat( slot + "_min" ), page.GetFloat( slot + "_max" ) );
				const char *key = MenuEqual( command, "sensitivity" ) ? "sensitivity" : "threshold";
				state->document->SetStateFloat( key, t );
				state->document->SetStateBool( va( "%sFocus", key ), state->row == i );
			}
		}
	}
	controlLabels_t labels( *state );
	if ( state->multiplayer ) {
		state->document->StateChanged( menuTime );
		state->document->Redraw( menuTime );
		renderSystem->SetUseUIViewportFor2D( false );
	}
	if ( state->setup.page == 7 ) {
		DrawVideoWarning( *state, menuTime, labels );
		labels.Present( menuTime );
		FinishControls( *state, viewport );
		return;
	}
	if ( state->setup.driver ) {
		DrawDriver( *state, menuTime, labels );
		labels.Present( menuTime );
		FinishControls( *state, viewport );
		return;
	}
	const char *desc = "";
	const int	count = state->pause ? ( state->multiplayer ? 9 : 6 ) : state->Count( );
	const int	end	  = count + ( state->quit ? page.GetInt( "quit_count" ) : 0 );
	// ingamecontrols.menu opens movecontrols at zero alpha. Fade advances
	// only when painted and does not rewind when another tab hides the group.
	const bool	bindings	  = !state->pause && !state->multiplayer;
	const float movementAlpha = bindings && state->academy && state->group == 0
									? state->movementFade.Paint( menuTime, 1.0f, 1, 10, .1f )
									: 1.0f;
	const int	first		  = state->pause ? 0 : bindings ? ControlToolbarFocusSP( 4 ) : FirstControlTab;
	for ( int index = first; index < end; ++index ) {
		const bool child = index >= count;
		const int  item	 = index - count;
		if ( child && !( state->multiplayer ? LeaveVisible( item, state->quit ) : QuitVisible( item, state->quit ) ) ) {
			continue;
		}
		const int i = child			 ? QuitFirst + item
					  : state->pause ? PauseRow( index, state->academy, state->multiplayer, state->siege )
									 : index;
		if ( state->quit && !state->multiplayer && i == 4 ) {
			continue;
		}
		const int button = ControlToolbarButtonSP( i );
		const int group = ControlTab( i );
		if ( ( i == -2 && !state->waiting ) ||
			 ( group >= 0 && !ControlCount( group, state->academy, state->multiplayer ) ) ) {
			continue;
		}
		const idStr slot   = child			? va( "quit%d", item )
							 : button >= 0	? va( "pause%d", button )
							 : state->pause ? va( "pause%d", i )
											: state->Slot( i );
		const int	action = !state->pause && i >= 0 ? state->actions[ state->group ][ i ] : -1;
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
			color.w = i >= 0 ? movementAlpha : 1;
		}
		if ( !state->multiplayer && i == -2 ) {
			// UI_OwnerDrawWidth measures the message in the medium font,
			// even on Academy's narrow-font page. Only the blank caption
			// inherits Item_TextColor's inactive grey while capturing a key.
			const char *message = common->GetLocalizedString( text );
			const int	blank	= int( SetupLabelWidth( " ", face ) * scale );
			const int	width	= int( SetupLabelWidth( message, 0 ) * scale );
			const float left	= x + BindStatusOffsetSP( blank, width );
			labels( "capture", message, left, y, 640 - left, color, face, scale, 0, y, bottom, false );
			continue;
		}
		// Both controlbutton actions restore the title color on siblings.
		if ( group >= 0 ) {
			color = group == state->group ? colorWhite
					: state->academy	  ? idVec4( 1, .682f, 0, 1 )
										  : idVec4( .64f, .65f, 1, 1 );
		}
		const bool preference  = !state->pause && ControlPreference( state->group, i );
		float	   value	   = 0;
		const bool unavailable = preference && !ReadControlOption( page.GetString( slot + "_command" ), value );
		const bool label	   = child && ( state->multiplayer ? state->quit > 1 && item % 3 == 0 : item >= 6 );
		if ( button == 2 ) {
			color = colorWhite;
		}
		if ( ControlInactive( state->multiplayer, state->waiting, i == state->row ) ) {
			// Campaign Item_TextColor overrides all inactive items, including
			// the tab strip, with a solid grey while the key is captured.
			color.Set( .5f, .5f, .5f, 1 );
		} else if ( state->storage.page && i == state->storage.page - 1 ) {
			color = colorWhite;
		} else if ( ( state->pause && !label && !PauseAvailable( i ) ) ||
					( button >= 0 && !PauseAvailable( button ) ) || unavailable ||
					( action >= 0 && !ControlCommand( action ) ) ) {
			color *= .5f;
		} else if ( !popup && i == state->row && i != -2 ) {
			desc  = page.GetString( slot + "_desc" );
			color = page.GetVec4( child			 ? "quit_focuscolor"
								  : state->pause ? "pause_focuscolor"
												 : "focuscolor",
								  "1 1 1 1" ) *
					MenuFocusPulse( menuTime );
		}
		const idStr role =
			child || button >= 0 || state->pause ? slot : idStr( i < 0 ? va( "tab%d", -i ) : va( "action%d", i ) );
		labels( role, common->GetLocalizedString( text ), x, y,
				state->pause || button >= 0 ? rect.z
				: i >= 0					? offset
				: rect.z > 0				? rect.z
											: 500,
				color, face, scale, page.GetInt( slot + "_textalign" ), y, bottom, false );
		if ( preference && !unavailable && !MenuEqual( page.GetString( slot + "_type" ), "slider" ) ) {
			const char *label = MenuEqual( page.GetString( slot + "_type" ), "multi" )
									? va( "autoswitch%d_text", idMath::ClampInt( 0, 2, int( value ) ) )
								: value ? "yes_text"
										: "no_text";
			labels( va( "value%d", i ), common->GetLocalizedString( page.GetString( label ) ), x + 8, y,
					rect.z - offset - 8, color, face, scale, 0, y, bottom, false );
		} else if ( i >= 0 && ControlCommand( action ) ) {
			// Item_Bind_Paint pulses only the key names toward red. The
			// caption stays on the ordinary Item_Text_Paint focus cycle.
			if ( state->waiting && i == state->row ) {
				const float fraction = float( .5 + .5 * sin( double( MenuFocusPhase( menuTime ) ) ) );
				color.Lerp( page.GetVec4( "focuscolor", "1 1 1 1" ), idVec4( .8f, 0, 0, .8f ), fraction );
			}
			labels( va( "value%d", i ), state->keys[ action ].c_str( ), x + 8, y, rect.z - offset - 8, color, face,
					scale, 0, y, bottom, false );
		}
	}
	if ( state->setup.page ) {
		DrawSetup( *state, menuTime, labels );
	} else if ( state->storage.page ) {
		DrawStorage( *state, menuTime, labels );
	} else if ( state->popup == pausePopup_t::CALL_VOTE ) {
		DrawCallVoteMP( *state, menuTime );
	} else if ( popup ) {
		DrawPausePopupMP( *state, menuTime );
	}
	if ( !state->waiting && *desc ) {
		const float y = page.GetFloat( state->quit ? "quit_descy" : state->pause ? "pause_descy" : "descy" );
		labels( state->quit ? "quitHelp" : "help", common->GetLocalizedString( desc ),
				page.GetFloat( state->quit	  ? "quit_descx"
							   : state->pause ? "pause_descx"
											  : "descx" ),
				y, 510,
				page.GetVec4( state->quit	 ? "quit_desccolor"
							  : state->pause ? "pause_desccolor"
											 : "desccolor",
							  "1 1 1 1" ),
				2,
				page.GetFloat( state->quit	  ? "quit_descscale"
							   : state->pause ? "pause_descscale"
											  : "descscale" ),
				page.GetInt( state->quit	? "quit_descalignment"
							 : state->pause ? "pause_descalignment"
											: "descalignment" ),
				y, y + 24, false );
	}
	labels.Present( menuTime );
	FinishControls( *state, viewport );
}
