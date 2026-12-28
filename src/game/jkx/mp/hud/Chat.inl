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
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	for ( int i = first; i < log.Num( ); ++i ) {
		if ( gameLocal.time - log[ i ].GetInt( "time" ) <= cg_teamChatTime.GetInteger( ) ) {
			Text( log[ i ].GetString( "text" ), 4, 302 - 13 * ( log.Num( ) - i ), 632, colorWhite, .78f, false, true,
				  true );
		}
	}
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
	if ( cg_chatBox.GetInteger( ) <= 0 ) {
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
	float y = jkx::ChatTopJK3MP( board, cg_chatBoxHeight.GetInteger( ), rows );
	for ( int i = 0; i < count; i++ ) {
		for ( int j = 0; j < items[ i ]->GetInt( "jkxChatRows" ); j++ ) {
			Text( items[ i ]->GetString( va( "jkxChat%d", j ) ), 30, y + 6, 550, colorWhite, .78f, false, true, true );
			y += 13;
		}
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}

static void DrawVotesMP( idUserInterface &hud, float &stackBottom, bool upperRight ) {
	const bool academy = MatchAcademyMP( );
	const int  end	   = jkx::ArenaVoteMP( academy, false, upperRight ) ? hud.GetStateInt( "jkx_vote_end" ) : 0;
	const int  teamEnd = jkx::ArenaVoteMP( academy, true, upperRight ) ? hud.GetStateInt( "jkx_teamvote_end" ) : 0;
	if ( !end && !teamEnd ) {
		return;
	}
	const char *vote = common->GetLocalizedString( "#str_200189" );
	const char *yes	 = common->GetLocalizedString( "#str_104341" );
	const char *no	 = common->GetLocalizedString( "#str_104342" );
	if ( end ) {
		const int seconds = jkx::VoteSecondsMP( end, gameLocal.time );
		idStr	  tally =
			va( "%s: %d %s: %d", yes, hud.GetStateInt( "oq4_vote_yes" ), no, hud.GetStateInt( "oq4_vote_no" ) );
		if ( !hud.GetStateBool( "oq4_vote_voted" ) ) {
			tally +=
				va( " [%s / %s]", hud.GetStateString( "oq4_vote_yes_key" ), hud.GetStateString( "oq4_vote_no_key" ) );
		}
		const char *proposal = hud.GetStateString( "jkx_vote" );
		if ( academy ) {
			jkxClassicMatchHud::Text( va( "%s %d", vote, seconds ), 590, stackBottom + 7, 126, colorWhite, .93f, true );
			jkxClassicMatchHud::Text( va( "%s  %s", proposal, tally.c_str( ) ), 4, stackBottom + 7, 450, colorWhite,
									  .93f, false, true );
			stackBottom += 14;
		} else {
			jkxClassicMatchHud::Text( va( "%s(%d): %s %s", vote, seconds, proposal, tally.c_str( ) ), 4, 58, 632,
									  colorWhite, 1, false, true );
			jkxClassicMatchHud::Text( MatchLabelMP( "OR_PRESS_ESC_THEN_CLICK_VOTE", "#str_90000614" ), 4, 76, 632,
									  colorWhite, 1, false, true );
		}
	}
	if ( teamEnd ) {
		const char *leader = MatchLabelMP( "LEADER", academy ? "#str_91205197" : "#str_90000624" );
		jkxClassicMatchHud::Text( va( "%s %s(%d): %s %s^7  %s: %d %s: %d", common->GetLocalizedString( "#str_101991" ),
									  vote, jkx::VoteSecondsMP( teamEnd, gameLocal.time ), leader,
									  hud.GetStateString( "jkx_teamvote_name" ), yes,
									  hud.GetStateInt( "jkx_teamvote_yes" ), no, hud.GetStateInt( "jkx_teamvote_no" ) ),
								  4, 90, 632, colorWhite, 1, false, true );
	}
}
