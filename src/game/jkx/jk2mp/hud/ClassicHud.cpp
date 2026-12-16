#include "../../../Game_local.h"
#include "ClassicHud.h"
#include "../../mp/RocketLock.h"
#include "../../mp/hud/HudState.h"
#include "../../mp/Player.h"
#include "../../hud/ClassicHud.h"
#include "../../gamesys/ForceBindings.h"
#include "../../../Weapon.h"
#include "../../weapon/WeaponRocket.h"

void jkxClassicMatchHud::Text( const char *text, float x, float y, float width, const idVec4 &color, float size ) {
	if ( !text || !*text ) {
		return;
	}
	idList<uiHudPrimitive_t> glyphs;
	uiManager->BuildHudText( text, .18f, 1024, 15, glyphs );
	if ( !glyphs.Num( ) ) {
		return;
	}
	float left	= 1024;
	float right = 0;
	for ( int i = 0; i < glyphs.Num( ); i++ ) {
		for ( int n = 0; n < 4; n++ ) {
			left  = Min( left, glyphs[ i ].points[ n ].x );
			right = Max( right, glyphs[ i ].points[ n ].x );
		}
	}
	const float center = ( left + right ) * .5f;
	const float aspect = float( SCREEN_WIDTH ) * Max( 1, renderSystem->GetScreenHeight( ) ) /
						 ( float( SCREEN_HEIGHT ) * Max( 1, renderSystem->GetScreenWidth( ) ) );
	const float scale  = Min( size * idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) ),
							  width / Max( 1.f, ( right - left + 4 ) * aspect ) );
	for ( int shadow = 1; shadow >= 0; shadow-- ) {
		renderSystem->SetColor( shadow ? idVec4( 0, 0, 0, color.w * .85f ) : color );
		for ( int i = 0; i < glyphs.Num( ); i++ ) {
			const uiHudPrimitive_t &item = glyphs[ i ];
			idVec2					quad[ 4 ];
			for ( int n = 0; n < 4; n++ ) {
				quad[ n ].Set( x + ( item.points[ n ].x - center + shadow ) * scale * aspect,
							   y + ( item.points[ n ].y - 7.5f + shadow ) * scale );
			}
			const idVec2 uv[ 4 ] = { idVec2( item.uv.x, item.uv.y ), idVec2( item.uv.z, item.uv.y ),
									 idVec2( item.uv.z, item.uv.w ), idVec2( item.uv.x, item.uv.w ) };
			renderSystem->DrawStretchTri( quad[ 0 ], quad[ 3 ], quad[ 2 ], uv[ 0 ], uv[ 3 ], uv[ 2 ], item.material );
			renderSystem->DrawStretchTri( quad[ 0 ], quad[ 2 ], quad[ 1 ], uv[ 0 ], uv[ 2 ], uv[ 1 ], item.material );
		}
	}
	renderSystem->SetColor( colorWhite );
}

static bool HasHoldable( const jkxHudState &state, int item ) {
	switch ( item ) {
		case 0:
			return state.medpac;
		case 1:
			return state.binoculars;
		case 2:
			return state.sentry;
		default:
			return false;
	}
}

void jkxClassicMatchHud::InventoryCommand( idPlayer &view, const char *command ) {
	if ( !view.IsType( jkxMultiplayerPlayer::Type ) || view.health <= 0 || view.spectating ) {
		return;
	}
	const jkxHudState state( *static_cast<jkxMultiplayerPlayer *>( &view ) );
	int				 &item = view.classicSelector.item;
	if ( !idStr::Icmp( command, "invuse" ) ) {
		if ( HasHoldable( state, item ) ) {
			static const int impulses[] = { jkx::useBactaImpulse, jkx::useBinocularsImpulse, jkx::useSentryImpulse };
			cmdSystem->BufferCommandText( CMD_EXEC_APPEND, va( "_impulse%d\n", impulses[ item ] ) );
		}
		return;
	}
	const int step = !idStr::Icmp( command, "invprev" ) ? 2 : 1;
	for ( int i = 0; i < 3; i++ ) {
		item = ( item + step ) % 3;
		if ( HasHoldable( state, item ) ) {
			view.classicSelector.itemEndTime = gameLocal.time + CLASSIC_SELECTOR_HOLD_TIME;
			return;
		}
	}
}

void jkxClassicMatchHud::DrawPlayer( idPlayer &view ) {
	if ( !view.IsType( jkxMultiplayerPlayer::Type ) ) {
		return;
	}
	const jkxHudState state( *static_cast<jkxMultiplayerPlayer *>( &view ) );
	const int		  now	= gameLocal.time;
	const float		  scale = idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
	int				  y		= 340;
	if ( view.weapon && view.weapon->IsType( jkxWeaponRocket::Type ) ) {
		const int time = static_cast<jkxWeaponRocket *>( view.weapon )->LockTime( );
		if ( time > 0 ) {
			const int count = idMath::ClampInt( 1, 8, 8 * time / jkx::rocketLock_t::feedback );
			renderSystem->SetColor4( 1, .15f, .08f, 1 );
			for ( int i = 0; i < count; i++ ) {
				const float angle = i * idMath::PI / 4;
				renderSystem->DrawStretchPic( 318 + 15 * idMath::Cos( angle ), 238 + 20 * idMath::Sin( angle ), 3, 4, 0,
											  0, 1, 1, declManager->FindMaterial( "_white" ) );
			}
			renderSystem->SetColor( colorWhite );
		}
	}
	if ( view.inventory.armor > 0 && view.inventory.armor < view.inventory.maxHealth / 4 && ( now / 400 ) % 2 ) {
		renderSystem->SetColor4( 1, .1f, .1f, .65f );
		jkxClassicHud::ClassicPic( 0, 400, 80, 80, "jk2/classic/armor2" );
		renderSystem->SetColor( colorWhite );
	}
	int maxAmmo = 0;
	if ( view.weapon && view.weapon->ReserveKey( maxAmmo ) != NULL && view.weapon->TotalAmmoCount( ) == 0 ) {
		Text( common->GetLocalizedString( "#str_981194" ), 320, 280, 230, colorRed );
	}
	const bool				 active[] = { state.speed, state.trick, state.grip, state.lightning };
	static const char *const icons[]  = { "speed", "telepathy", "grip", "l1" };
	for ( int i = 0; i < 4; i++ ) {
		if ( active[ i ] ) {
			renderSystem->SetColor( colorWhite );
			jkxClassicHud::ClassicPic( 603, y, 28, 28, va( "jk2/classic/force_%s", icons[ i ] ) );
			y -= 30;
		}
	}
	if ( &view != gameLocal.GetLocalPlayer( ) ) {
		return;
	}
	if ( view.classicSelector.itemEndTime > now &&
		 view.classicSelector.itemEndTime > view.classicSelector.forceEndTime &&
		 HasHoldable( state, view.classicSelector.item ) ) {
		const int item = view.classicSelector.item;
		for ( int i = 0; i < 3; i++ ) {
			if ( !HasHoldable( state, i ) ) {
				continue;
			}
			const int offset = ( i - item + 4 ) % 3 - 1;
			const int size	 = offset ? 36 : 60;
			jkxClassicHud::ClassicPic( 320 + offset * 60 - size / 2, 438 - size / 2, size, size,
									   va( "jk2/classic/holdable%d", i ), true );
		}
		Text( common->GetLocalizedString( item == 0	  ? "#str_90001899"
										  : item == 1 ? "#str_90001898"
													  : "#str_981193" ),
			  320, 480 - 94 * scale, 260, colorWhite );
	}
}

static idCVar cg_lagometer( "cg_lagometer", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							"Show network latency and packet loss" );

void jkxClassicMatchHud::DrawMatch( idPlayer &view, idUserInterface &hud ) {
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !local ) {
		return;
	}
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) && gameLocal.isNewFrame && gameLocal.framenum % 30 == 0 &&
		 view.IsType( jkxMultiplayerPlayer::Type ) ) {
		const jkxHudState snapshot( static_cast<const jkxMultiplayerPlayer &>( view ) );
		gameLocal.Printf( "JKX_MP_HUD local=%d view=%d hp=%d force=%d style=%d clock=%s\n", local->entityNumber,
						  view.entityNumber, view.health, snapshot.energy, snapshot.style,
						  hud.GetStateString( "oq4_clock" ) );
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const idVec4 gold( 1, .79f, .24f, 1 );
	const idVec4 cyan( .48f, .9f, 1, 1 );
	const int	 state = hud.GetStateInt( "oq4_state" );
	const float	 scale = idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
	Text( hud.GetStateString( "oq4_clock" ), 595, 15, 79, gold, 1.22f );
	if ( gameLocal.IsTeamGame( ) ) {
		if ( view.team >= 0 && view.team < TEAM_MAX && !view.spectating ) {
			const int count = Min( 5, hud.GetStateInt( va( "oq4_ts%d_count", view.team ) ) );
			for ( int i = 0; i < count; i++ ) {
				const idStr name   = hud.GetStateString( va( "oq4_ts%d_%d_name", view.team, i ) );
				const int	health = hud.GetStateInt( va( "oq4_ts%d_%d_health", view.team, i ) );
				const int	armor  = hud.GetStateInt( va( "oq4_ts%d_%d_armor", view.team, i ) );
				Text( va( "%s   %d / %d", name.c_str( ), health, armor ), 532, 106 + 16 * i, 192,
					  health > 0 ? cyan : colorRed );
			}
		}
		for ( int i = 0; i < 2; i++ ) {
			const idVec4 teamColor = i ? idVec4( 1, .36f, .25f, 1 ) : cyan;
			Text( va( "%d", gameLocal.mpGame.GetScoreForTeam( i ) ), 605, 36 + 17 * i, 56, teamColor );
			if ( gameLocal.IsFlagGameType( ) ) {
				const int status = hud.GetStateInt( va( "oq4_flag%d_state", i ) );
				if ( status == 1 ) {
					Text( hud.GetStateString( va( "oq4_flag%d_carrier", i ) ), 428, 36 + 17 * i, 90, teamColor );
				}
				Text( common->GetLocalizedString( status == 1	? "#str_981201"
												  : status == 2 ? "#str_981202"
																: "#str_981200" ),
					  525, 36 + 17 * i, 90, teamColor );
			}
		}
	} else {
		for ( int i = 1; i <= 2; i++ ) {
			const char *score = hud.GetStateString( va( "player%d_score", i ) );
			if ( *score ) {
				Text( hud.GetStateString( va( "player%d_name", i ) ), 530, 19 + 17 * i, 120, colorWhite );
				Text( score, 612, 19 + 17 * i, 44, gold );
			}
		}
		if ( !local->spectating ) {
			const int	score = gameLocal.mpGame.GetScore( local );
			const int	gap	  = hud.GetStateInt( "oq4_gap" );
			const idStr delta = hud.GetStateBool( "oq4_gap_show" )
									? ( gap == 0 && hud.GetStateBool( "oq4_tied" )
											? va( " (%s %s)", common->GetLocalizedString( "#str_107693" ),
												  hud.GetStateString( "oq4_rank1" ) )
											: va( " (%+d)", gap ) )
									: "";
			Text( va( "%s %d%s", common->GetLocalizedString( "#str_981195" ), score, delta.c_str( ) ), 586,
				  SCREEN_HEIGHT - 100 * scale, 103, gold );
		}
	}
	if ( hud.GetStateBool( "IsLagged" ) ) {
		Text( common->GetLocalizedString( "#str_981196" ), 320, 116, 430, colorRed, 1.3f );
	}
	if ( cg_lagometer.GetBool( ) ) {
		Text( va( "%d ms   %d%%", hud.GetStateInt( "oq4_ping" ), hud.GetStateInt( "oq4_loss" ) ), 582, 83, 106, cyan );
	}
	if ( state == WARMUP ) {
		Text( hud.GetStateString( "oq4_warmup_status" ), 320, 78, 450, gold, 1.3f );
		Text( hud.GetStateString( "readytext" ), 320, 98, 440, colorWhite );
	} else if ( hud.GetStateBool( "oq4_countdown" ) ) {
		Text( hud.GetStateString( "oq4_clock" ), 320, 78, 212, gold, 1.8f );
	} else if ( state == SUDDENDEATH ) {
		Text( common->GetLocalizedString( "#str_981197" ), 320, 78, 430, gold, 1.3f );
	}
	if ( local->spectating ) {
		if ( hud.GetStateBool( "oq4_following" ) ) {
			Text( hud.GetStateString( "oq4_follow_name" ), 320, 346, 290, cyan, 1.25f );
		}
		for ( int i = 0; i < 3; i++ ) {
			Text( hud.GetStateString( va( "spectatetext%d", i ) ), 320, 374 + 18 * i, 330, i ? colorWhite : gold );
		}
	} else if ( hud.GetStateInt( "oq4_respawn" ) ) {
		const int remaining = hud.GetStateInt( "oq4_respawn_in" );
		Text( remaining ? va( "%d", remaining ) : common->GetLocalizedString( "#str_981198" ), 320, 344, 360, gold,
			  1.2f );
	}
	if ( hud.GetStateInt( "oq4_vote_left" ) > 0 && *hud.GetStateString( "oq4_vote_caller" ) ) {
		Text( hud.GetStateString( "jkx_vote" ), 320, 136, 438, gold );
		Text( va( "%s +%d   %s -%d", hud.GetStateString( "oq4_vote_yes_key" ), hud.GetStateInt( "oq4_vote_yes" ),
				  hud.GetStateString( "oq4_vote_no_key" ), hud.GetStateInt( "oq4_vote_no" ) ),
			  320, 154, 360, colorWhite );
	}
	for ( int i = 0; i < 4; i++ ) {
		if ( hud.GetStateBool( va( "oq4_feed%d_live", i ) ) ) {
			const idStr attacker = hud.GetStateString( va( "oq4_feed%d_attacker", i ) );
			const idStr victim	 = hud.GetStateString( va( "oq4_feed%d_victim", i ) );
			Text( va( "%s > %s", attacker.c_str( ), victim.c_str( ) ), 115, 15 + i * 16, 214, gold );
		}
		if ( hud.GetStateBool( va( "oq4_chat%d_live", i ) ) ) {
			const idStr name = hud.GetStateString( va( "oq4_chat%d_name", i ) );
			const idStr body = hud.GetStateString( va( "oq4_chat%d_text", i ) );
			Text( va( "%s%s%s", name.c_str( ), name.IsEmpty( ) ? "" : ": ", body.c_str( ) ), 163,
				  SCREEN_HEIGHT - 118 * scale - ( 3 - i ) * 16, 316,
				  hud.GetStateInt( va( "oq4_chat%d_kind", i ) ) == 1 ? cyan : colorWhite );
		}
	}
	if ( hud.GetStateBool( "oq4_chatting" ) ) {
		Text( va( "%s|%s", hud.GetStateString( "oq4_chatin_before" ), hud.GetStateString( "oq4_chatin_after" ) ), 320,
			  192, 550, cyan );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}

void jkxClassicMatchHud::DrawScoreboard( const jkxScoreRow *rows, int count, int local, bool review, int scroll ) {
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const idVec4	  gold( 1, .82f, .34f, 1 );
	const idVec4	  blue( .42f, .83f, 1, 1 );
	const idMaterial *white = declManager->FindMaterial( "_white" );
	renderSystem->SetColor( idVec4( .01f, .025f, .055f, .84f ) );
	renderSystem->DrawStretchPic( 68, 53, 504, 374, 0, 0, 1, 1, white );
	Text( review ? common->GetLocalizedString( "#str_981207" ) : gameLocal.serverInfo.GetString( "si_name" ), 320, 71,
		  485, gold, 1.45f );
	Text( common->GetLocalizedString( "#str_981203" ), 189, 97, 209, blue );
	Text( common->GetLocalizedString( "#str_981195" ), 345, 97, 79, blue );
	Text( common->GetLocalizedString( "#str_981204" ), 431, 97, 75, blue );
	Text( common->GetLocalizedString( "#str_981205" ), 517, 97, 75, blue );
	for ( int i = scroll; i < Min( count, scroll + 15 ); i++ ) {
		const jkxScoreRow &row	= rows[ i ];
		const int		   y	= 119 + ( i - scroll ) * 20;
		const bool		   mine = row.client == local;
		const idVec4	   tint = row.team == 0 ? blue : row.team == 1 ? idVec4( 1, .35f, .25f, 1 ) : colorWhite;
		renderSystem->SetColor( mine ? idVec4( .96f, .68f, .18f, .31f )
									 : idVec4( tint.x, tint.y, tint.z, i % 2 ? .13f : .06f ) );
		renderSystem->DrawStretchPic( 76, y - 9, 488, 18, 0, 0, 1, 1, white );
		Text( row.name.c_str( ), 189, y, 207, mine ? gold : tint );
		Text( row.spectator ? common->GetLocalizedString( "#str_981206" ) : va( "%d", row.score ), 345, y, 79,
			  mine ? gold : colorWhite );
		Text( va( "%d", row.ping ), 431, y, 75, colorWhite );
		Text( va( "%d", row.minutes ), 517, y, 75, colorWhite );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
