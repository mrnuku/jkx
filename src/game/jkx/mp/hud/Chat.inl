// Copyright (C) 2026 JKX
#include "Chat.h"

static idCVar cg_teamChatHeight( "cg_teamChatHeight", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
								 "Outcast team chat rows", 0, 8 );
static idCVar cg_teamChatTime( "cg_teamChatTime", "3000", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
							   "Outcast team chat duration in milliseconds" );
static idCVar cg_teamChatsOnly( "cg_teamChatsOnly", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
								"Receive only team chat in the classic arena HUD" );
static idCVar cg_chatBox( "cg_chatBox", "10000", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
						  "Academy chat duration in milliseconds" );
static idCVar cg_chatBoxHeight( "cg_chatBoxHeight", "350", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
								"Academy chat bottom edge" );

bool jkxClassicMatchHud::AcceptChatMP( bool team ) {
	return jkx::AcceptChatMP( cg_teamChatsOnly.GetBool( ), team );
}

static int TeamChatHeightJK2MP( ) {
	return jkx::TeamChatRowsJK2MP( cg_teamChatHeight.GetInteger( ), cg_teamChatTime.GetInteger( ) );
}

static void WrapArenaChatMP( idDict &line, bool academy ) {
	idStr text = line.GetString( "name" );
	text.StripLeadingOnce( "^0" );
	text.Replace( "^0", "^7" );
	text += line.GetInt( "kind" ) == 1 ? "^7: ^5" : "^7: ^2";
	text += line.GetString( "text" );
	const idMaterial  *material = NULL;
	const arenaFont_t *font		= academy ? HudFontMP( true, material ) : NULL;
	const char		  *base		= text.c_str( );
	const char		  *end		= base + text.Length( );
	int				   start	= 0;
	int				   rows		= 0;
	idStr			   color;
	while ( start < text.Length( ) ) {
		const char *cursor = base + start;
		int			space	= -1;
		int			columns = 0;
		float		width  = 0;
		while ( cursor < end && *cursor != '\n' ) {
			const int escape = idStr::ColorEscapeLength( cursor );
			if ( escape ) {
				cursor += escape;
				continue;
			}
			if ( *cursor == ' ' ) {
				space = int( cursor - base );
			}
			const char *next	= cursor;
			const int	letter	= ArenaLetterMP( next, end );
			if ( !academy ) {
				// Outcast counts visible letters, not color escapes or UTF-8 bytes.
				if ( columns == 80 ) {
					cursor = base + jkx::ChatBreakMP( start, int( cursor - base ), space );
					break;
				}
				++columns;
				cursor = next;
				continue;
			}
			const float advance = font ? font->glyphs[ letter ].advance : 0;
			width += advance > 0 ? advance * TextScaleMP( .78f ) * 15 / font->point * TextAspectMP( )
								 : jkxClassicMatchHud::TextWidth( idStr( cursor, 0, int( next - cursor ) ), .78f );
			if ( width >= 550 && cursor > base + start ) {
				cursor = base + jkx::ChatBreakMP( start, int( cursor - base ), space );
				break;
			}
			cursor = next;
		}
		const idStr part( base, start, int( cursor - base ) );
		line.Set( va( "jkxChat%d", rows++ ), ( color + part ).c_str( ) );
		for ( const char *scan = base + start; scan < cursor; ) {
			const int escape = idStr::ColorEscapeLength( scan );
			if ( escape ) {
				color = idStr( scan, 0, escape );
				scan += escape;
			} else {
				scan++;
			}
		}
		start = int( cursor - base );
		if ( cursor < end && ( *cursor == '\n' || ( !academy && *cursor == ' ' ) ) ) {
			++start;
		}
	}
	line.SetInt( "jkxChatRows", rows );
}

void jkxClassicMatchHud::AddToTeamChatJK2MP( idList<idDict> &log, idDict &line ) {
	const int height = TeamChatHeightJK2MP( );
	if ( !height ) {
		// With the retail default of zero, the ordinary chat feed owns the line.
		log.Clear( );
		return;
	}
	WrapArenaChatMP( line, false );
	for ( int i = 0; i < line.GetInt( "jkxChatRows" ); ++i ) {
		idDict row;
		row.Set( "text", line.GetString( va( "jkxChat%d", i ) ) );
		row.SetInt( "time", gameLocal.time );
		while ( log.Num( ) >= height ) {
			log.RemoveIndex( 0 );
		}
		log.Append( row );
	}
}

void jkxClassicMatchHud::DrawTeamChatJK2MP( const idList<idDict> &log ) {
	const int  first	= Max( 0, log.Num( ) - TeamChatHeightJK2MP( ) );
	if ( first == log.Num( ) || jkx::CurrentForceMenuMP( ) ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	arenaMessageRowsMP_t rows( jkx::STATUS_CHAT );
	const float			 size = TextScaleMP( 15 * .78f );
	const float			 step = Max( 13.f, size + 1.f );
	for ( int i = first; i < log.Num( ); ++i ) {
		const int posted = log[ i ].GetInt( "time" );
		if ( posted <= gameLocal.time && gameLocal.time - posted <= cg_teamChatTime.GetInteger( ) ) {
			rows.Add( log[ i ].GetString( "text" ), 302 - step * ( log.Num( ) - i ) - size * .5f, size, 632, 4, true );
		}
	}
	rows.Present( );
	renderSystem->SetUseUIViewportFor2D( viewport );
}

// Server notices never evict Academy's five timed chat messages. A
// wrapped message still occupies one slot and retains its original lifetime.
void jkxClassicMatchHud::StoreChatJK3MP( idDict &line ) {
	const int duration = cg_chatBox.GetInteger( );
	if ( duration <= 0 ) {
		return;
	}
	WrapArenaChatMP( line, true );
	line.SetInt( "jkxChatUntil", gameLocal.time + Min( duration, idMath::INT_MAX - Max( gameLocal.time, 0 ) ) );
}

void jkxClassicMatchHud::DrawChatJK3MP( const idList<idDict> &log, bool board ) {
	if ( cg_chatBox.GetInteger( ) <= 0 || jkx::SiegePanelActiveJK3MP( ) || jkx::CurrentForceMenuMP( ) ) {
		return;
	}
	const idDict *items[ jkx::chatSlotsJK3MP ];
	int			  count = 0;
	int			  rows	= 0;
	int			  slots = 0;
	for ( int i = log.Num( ) - 1; i >= 0 && slots < jkx::chatSlotsJK3MP; i-- ) {
		const int until = log[ i ].GetInt( "jkxChatUntil" );
		if ( !until ) {
			continue;
		}
		slots++;
		if ( until < gameLocal.time ) {
			continue;
		}
		// Expiration order can change when cg_chatBox changes mid-match.
		int index = count++;
		while ( index && items[ index - 1 ]->GetInt( "jkxChatUntil" ) >= until ) {
			items[ index ] = items[ index - 1 ];
			index--;
		}
		items[ index ] = &log[ i ];
		rows += log[ i ].GetInt( "jkxChatRows" );
	}
	if ( !count ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	arenaMessageRowsMP_t chat( jkx::STATUS_CHAT );
	const float			 size = TextScaleMP( 15 * .78f );
	// The board has its own baseline. During play leave room for the
	// viewed player's left dial when the HUD is enlarged.
	const float		step = Max( 13.f, size + 1.f );
	const idPlayer *view = gameLocal.GetLocalPlayer( );
	if ( view && view->spectating ) {
		view = gameLocal.GetClientByNum( view->spectator );
	}
	const float dial = view && !view->spectating && view->health > 0 && !jkxClassicHud::HideStatus( *view )
						   ? TextScaleMP( 117.f )
						   : 0.f;
	float		y	 = jkx::ChatTopJK3MP( board, cg_chatBoxHeight.GetInteger( ), rows, step, dial );
	for ( int i = 0; i < count; i++ ) {
		for ( int j = 0; j < items[ i ]->GetInt( "jkxChatRows" ); j++ ) {
			chat.Add( items[ i ]->GetString( va( "jkxChat%d", j ) ), y + 6 - size * .5f, size, 550, 30, true );
			y += step;
		}
	}
	chat.Present( );
	renderSystem->SetUseUIViewportFor2D( viewport );
}

static void DrawVotesMP( idUserInterface &hud, float &stackBottom, bool upperRight ) {
	const bool academy = MatchAcademyMP( );
	const int  end	   = jkx::ArenaVoteMP( academy, false, upperRight ) ? hud.GetStateInt( "jkx_vote_end" ) : 0;
	const int  teamEnd = jkx::ArenaVoteMP( academy, true, upperRight ) ? hud.GetStateInt( "jkx_teamvote_end" ) : 0;
	if ( end <= gameLocal.time && teamEnd <= gameLocal.time ) {
		return;
	}
	const char *vote = common->GetLocalizedString( "#str_200189" );
	const char *yes	 = common->GetLocalizedString( "#str_104341" );
	const char *no	 = common->GetLocalizedString( "#str_104342" );
	arenaMessageRowsMP_t rows( jkx::STATUS_CHAT );
	// The Outcast vote, its hint and the team ballot occupy fixed rows.
	const float size = Min( TextScaleMP( 15 ), 15.f );
	if ( end > gameLocal.time ) {
		const int seconds = jkx::VoteSecondsMP( end, gameLocal.time );
		idStr	  tally =
			va( "%s: %d %s: %d", yes, hud.GetStateInt( "oq4_vote_yes" ), no, hud.GetStateInt( "oq4_vote_no" ) );
		if ( !hud.GetStateBool( "oq4_vote_voted" ) ) {
			tally +=
				va( " [%s / %s]", hud.GetStateString( "oq4_vote_yes_key" ), hud.GetStateString( "oq4_vote_no_key" ) );
		}
		const char *proposal = hud.GetStateString( "jkx_vote" );
		if ( academy ) {
			const float height = size * .93f;
			const float top	   = stackBottom + 7 - height * .5f;
			rows.Add( va( "%s %d", vote, seconds ), top, height, 126, 590, false, true );
			rows.Add( va( "%s  %s", proposal, tally.c_str( ) ), top, height, 450, 4 );
			stackBottom += 14;
		} else {
			rows.Add( va( "%s(%d): %s %s", vote, seconds, proposal, tally.c_str( ) ), 58 - size * .5f, size, 632, 4 );
			rows.Add( MatchLabelMP( "OR_PRESS_ESC_THEN_CLICK_VOTE", "#str_90000614" ), 76 - size * .5f, size, 632, 4 );
		}
	}
	if ( teamEnd > gameLocal.time ) {
		const char *leader = MatchLabelMP( "LEADER", academy ? "#str_91205197" : "#str_90000624" );
		rows.Add( va( "%s %s(%d): %s %s^7  %s: %d %s: %d", common->GetLocalizedString( "#str_101991" ), vote,
					  jkx::VoteSecondsMP( teamEnd, gameLocal.time ), leader, hud.GetStateString( "jkx_teamvote_name" ),
					  yes, hud.GetStateInt( "jkx_teamvote_yes" ), no, hud.GetStateInt( "jkx_teamvote_no" ) ),
				  90 - size * .5f, size, 632, 4 );
	}
	rows.Present( );
}
