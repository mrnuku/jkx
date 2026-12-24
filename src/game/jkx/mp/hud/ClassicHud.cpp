#include "../../../Game_local.h"
#include "ClassicHud.h"
#include "HudState.h"
#include "Pickup.h"
#include "../Pickup.h"
#include "Health.h"
#include "Disconnect.h"
#include "../ScoreRows.h"
#include "../../jk2mp/Warmup.h"
#include "../Player.h"
#include "../../../Weapon.h"
#include "../../weapon/WeaponRocket.h"
#include "../RocketLock.h"
#include "../SiegeBrush.h"
#include "../../jk3mp/SiegeItem.h"
#include "../vehicle/ArenaEmplaced.h"
#include "../../jk3mp/ai/ArenaTurret.h"
#include "../../jk3mp/ai/ArenaTurretHead.h"
#include "../../jk3mp/vehicle/EWeb.h"
#include "../../jk3mp/vehicle/EWebPolicy.h"
#include "../../jk3mp/hud/Gauges.h"
#include "../../vehicle/Mount.h"
#include "../../hud/ClassicHud.h"
#include "../../ai/NPC.h"
#include "../../jk3mp/Siege.h"
#include "../ForceMenu.h"
#include "ForceMenu.inl"
#include "../../jk3mp/hud/SiegeRadar.inl"
#include "Model.inl"

// Both releases always send status in team games. Keep the existing JKX
// overlay enabled by default and let the viewer hide just the teammate rows.
static idCVar cg_drawTeamOverlay( "cg_drawTeamOverlay", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
								  "Show teammates on the classic arena HUD" );

void jkxClassicMatchHud::DrawRocketLock( idPlayer &view ) {
	if ( view.weapon && view.weapon->IsType( jkxWeaponRocket::Type ) ) {
		const int time = static_cast<jkxWeaponRocket *>( view.weapon )->LockTime( );
		if ( time > 0 ) {
			const int count = jkx::rocketLock_t::Wedges( time, jkx::SiegeJK3MP( ) );
			renderSystem->SetColor4( 1, .15f, .08f, 1 );
			for ( int i = 0; i < count; i++ ) {
				const float angle = i * idMath::PI / 4;
				renderSystem->DrawStretchPic( 318 + 15 * idMath::Cos( angle ), 238 + 20 * idMath::Sin( angle ), 3, 4, 0,
											  0, 1, 1, declManager->FindMaterial( "_white" ) );
			}
			renderSystem->SetColor( colorWhite );
		}
	}
}

#include "CenterPrint.inl"

void jkxMultiplayerPlayer::PresentPickupMP( const idDict &args ) {
	if ( this != gameLocal.GetLocalPlayer( ) || health <= 0 || spectating ) {
		return;
	}
	const bool				   academy = GetGameTitle( ) == jkx::GAME_JK3;
	const jkx::arenaItemDef_t *item	   = args.FindKey( "tossSlot" )
											 ? jkx::FindWeaponForSlotMP( args.GetInt( "tossSlot" ), academy )
											 : jkx::FindItemMP( args.GetString( "arena_item" ), academy );
	if ( item ) {
		pickupIndexMP = item->index[ academy ];
		pickupBlendMP = gameLocal.time;
		pickupLifeMP  = predicted.life;
	}
}

float jkxMultiplayerPlayer::PickupScaleMP( ) const {
	return pickupLifeMP == predicted.life ? jkx::PickupScaleMP( gameLocal.time - pickupBlendMP ) : 1.f;
}

void jkxMultiplayerPlayer::DrawPickupMP( ) const {
	// CG_DrawWeaponSelect clears the notice without cancelling the reticle pulse.
	if ( !pickupIndexMP || pickupLifeMP != predicted.life || gameLocal.time < pickupBlendMP ) {
		return;
	}
	const float alpha = jkx::FadeColor( 3000, gameLocal.time - pickupBlendMP );
	const char *icon  = jkx::PickupIconJK3MP( pickupIndexMP );
	if ( icon && alpha > 0 ) {
		renderSystem->SetColor4( 1, 1, 1, alpha );
		jkxClassicHud::ClassicPic( 573, 300, 48, 48, va( "jk3/classic/%s", icon ) );
		renderSystem->SetColor( colorWhite );
	}
}
#include "ArenaFont.inl"

idVec4 jkxClassicMatchHud::ColorForHealth( int health, int armor ) {
	const int count = jkx::EffectiveHealthMP( health, armor );
	return idVec4( health > 0 ? 1.f : 0.f, jkx::HealthGreenMP( count ), jkx::HealthBlueMP( count ), 1 );
}

void jkxClassicMatchHud::Text( const char *text, float x, float y, float width, const idVec4 &color, float size,
							   bool alignRight, bool alignLeft, bool smallFont ) {
	if ( !text || !*text ) {
		return;
	}
	if ( PaintArenaTextMP( text, x, y, width, color, size, alignRight, alignLeft, smallFont ) ) {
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
	const float anchor = alignRight ? right : alignLeft ? left : ( left + right ) * .5f;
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
				quad[ n ].Set( x + ( item.points[ n ].x - anchor + shadow ) * scale * aspect,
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

static idCVar cg_lagometer( "cg_lagometer", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							"Show network latency and packet loss" );

static bool RedTeam( int team ) {
	return team == TEAM_MARINE;
}

static int HealthBarTeam( const idPlayer &player ) {
	return player.team == TEAM_MARINE ? 1 : player.team == TEAM_STROGG ? 2 : 0;
}

static jkx::netHealthJK3MP_t TargetHealth( const idEntity &target, int &owner ) {
	owner = target.spawnArgs.GetInt( "teamowner" );
	if ( target.IsType( jkxMount::Type ) && target.spawnArgs.GetInt( "showhealth" ) ) {
		return jkx::ScaleNetHealthJK3MP( target.health, static_cast<const jkxMount &>( target ).MaxHealth( ) );
	}
	if ( target.IsType( jkxSiegeItem::Type ) && target.spawnArgs.GetBool( "showhealth" ) ) {
		return jkx::ScaleNetHealthJK3MP( target.health, target.spawnArgs.GetInt( "health" ) );
	}
	if ( target.IsType( jkxSiegeBrush::Type ) ) {
		return static_cast<const jkxSiegeBrush &>( target ).DisplayHealth( );
	}
	if ( target.IsType( jkxArenaEmplaced::Type ) ) {
		// SP_emplaced_gun always publishes a maximum, even without showhealth.
		return jkx::ScaleNetHealthJK3MP( target.health,
										 static_cast<const jkxArenaEmplaced &>( target ).DisplayMaximum( ) );
	}
	if ( target.IsType( jkxEWeb::Type ) ) {
		const jkxMultiplayerPlayer *user = static_cast<const jkxEWeb &>( target ).ResolveOwner( );
		owner							 = user ? HealthBarTeam( *user ) : 0;
		return jkx::ScaleNetHealthJK3MP( target.health, jkx::EWebHealth( 0 ) );
	}
	if ( target.IsType( jkxNPC::Type ) && target.spawnArgs.GetInt( "showhealth" ) ) {
		// A replica without the spawner's maximum cannot infer it from
		// current health. It may have entered the PVS after taking damage.
		return jkx::ScaleNetHealthJK3MP( target.health, target.spawnArgs.GetInt( "maxhealth" ) );
	}
	const idEntity *base = &target;
	if ( target.IsType( jkxArenaTurretHead::Type ) ) {
		base = gameLocal.FindEntity( target.spawnArgs.GetString( "turret_base" ) );
	}
	if ( base && base->GetInstance( ) == target.GetInstance( ) && base->IsType( jkxArenaTurret::Type ) ) {
		const jkxArenaTurret &gun = static_cast<const jkxArenaTurret &>( *base );
		owner					  = gun.DisplayTeam( );
		return jkx::ScaleNetHealthJK3MP( gun.health, gun.DisplayMaximum( ) );
	}
	return { 0, 0 };
}

// CG_DrawRect scales the thickness separately on each axis before
// submitting the four edges in the 640 by 480 HUD coordinate space.
static void DrawBarBorderMP( float x, float y, float width, float height, const idMaterial *white ) {
	const float side = jkx::HudBorderMP( renderSystem->GetScreenWidth( ), SCREEN_WIDTH );
	const float edge = jkx::HudBorderMP( renderSystem->GetScreenHeight( ), SCREEN_HEIGHT );
	renderSystem->SetColor( colorBlack );
	renderSystem->DrawStretchPic( x, y, width, edge, 0, 0, 0, 0, white );
	renderSystem->DrawStretchPic( x, y + height - edge, width, edge, 0, 0, 0, 0, white );
	renderSystem->DrawStretchPic( x, y, side, height, 0, 0, 0, 0, white );
	renderSystem->DrawStretchPic( x + width - side, y, side, height, 0, 0, 0, 0, white );
}

static void DrawCrosshairBarJK3MP( float x, float y, float fill, int side ) {
	// CG_DrawHealthBar follows the projected crosshair, including the
	// actual reticle size. Its two translucent fills never overlap.
	const idMaterial *white = declManager->FindMaterial( "_white" );
	DrawBarBorderMP( x, y, 50, 5, white );
	if ( fill > 1 ) {
		renderSystem->SetColor4( side > 0 ? 0 : 1, side < 0 ? 0 : 1, 0, 0.4f );
		renderSystem->DrawStretchPic( x + 1, y + 1, fill - 1, 4, 0, 0, 1, 1, white );
	}
	if ( fill < 49 ) {
		renderSystem->SetColor4( 0.5f, 0.5f, 0.5f, 0.4f );
		renderSystem->DrawStretchPic( x + fill, y + 1, 49 - fill, 4, 0, 0, 1, 1, white );
	}
}

void jkxClassicMatchHud::DrawHealthBar( const idPlayer &view, const idEntity &target, const idVec2 &screen,
										float height ) {
	if ( target.health <= 0 || target.IsHidden( ) || target.GetGameTitle( ) != jkx::GAME_JK3 ||
		 !view.IsType( jkxMultiplayerPlayer::Type ) ||
		 static_cast<const jkxMultiplayerPlayer &>( view ).FallingToDeath( ) ) {
		return;
	}
	const float x = screen.x - 25;
	float			y		= screen.y + height * 0.5f + 8;
	const idEntity *subject = &target;
	if ( target.IsType( jkxMount::Type ) ) {
		const jkxMount &mount = static_cast<const jkxMount &>( target );
		const idActor  *pilot = mount.GetNumPositions( ) ? mount.GetPosition( 0 )->GetDriver( ) : NULL;
		if ( pilot && mount.OwnsSeatMP( *pilot ) ) {
			subject = pilot;
		}
	}
	if ( subject->IsType( jkxMultiplayerPlayer::Type ) && jkx::SiegeJK3MP( ) ) {
		const jkxMultiplayerPlayer &viewer = static_cast<const jkxMultiplayerPlayer &>( view );
		float						health;
		float						ammo;
		if ( viewer.SiegeBarsJK3MP( static_cast<const jkxMultiplayerPlayer &>( *subject ), health, ammo ) ) {
			DrawCrosshairBarJK3MP( x, y, health, 1 );
			DrawCrosshairBarJK3MP( x, y + 7, ammo, 0 );
		}
		// CG_DrawCrosshair reserves the two player rows even when the
		// viewer lacks the class flag to inspect that pilot's stats.
		y += 20;
	}
	int			owner;
	const float fill = jkx::HealthBarWidthJK3MP( TargetHealth( target, owner ) );
	if ( fill > 0 ) {
		DrawCrosshairBarJK3MP( x, y, fill,
							   jkx::HealthBarSideJK3MP( gameLocal.IsTeamGame( ), owner, HealthBarTeam( view ) ) );
	}
}

#include "../../jk3mp/hud/Gauges.inl"

static void DrawGenericTimerBar( float height ) {
	// Released Academy anchors the 10 by 50 bar above the right meter.
	// OpenJK later moved this towards the bottom edge of the screen.
	constexpr float	  x		= SCREEN_WIDTH - 10.0f - 53.0f;
	constexpr float	  y		= SCREEN_HEIGHT - 50.0f - 96.0f;
	const idMaterial *white = declManager->FindMaterial( "_white" );
	DrawBarBorderMP( x, y, 10, 50, white );
	if ( height > 1 ) {
		renderSystem->SetColor( idVec4( 1, 1, 0, 1 ) );
		renderSystem->DrawStretchPic( x + 1, y + 51 - height, 8, height - 1, 0, 0, 1, 1, white );
	}
	if ( height < 50 ) {
		renderSystem->SetColor( idVec4( 0.5f, 0.5f, 0.5f, 0.1f ) );
		renderSystem->DrawStretchPic( x + 1, y + 1, 8, 50 - height, 0, 0, 1, 1, white );
	}
	renderSystem->SetColor( colorWhite );
}

void jkxClassicMatchHud::DrawActionTimer( const jkxMultiplayerPlayer &view ) {
	const jkxHudState snapshot( view );
	if ( snapshot.ammoTimerHeight > 0 && !view.FallingToDeath( ) ) {
		DrawGenericTimerBar( snapshot.ammoTimerHeight );
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) && gameLocal.isNewFrame && gameLocal.framenum % 30 == 0 ) {
			gameLocal.Printf( "JKX_AMMO_TIMER slot=%d time=%d height=%.2f\n", view.entityNumber, gameLocal.time,
							  snapshot.ammoTimerHeight );
		}
	}
}

void jkxClassicMatchHud::DrawMatch( idPlayer &view, idUserInterface &hud ) {
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !local ) {
		return;
	}
	const bool trace =
		cvarSystem->GetCVarBool( "d_predictionLog" ) && gameLocal.isNewFrame && gameLocal.framenum % 30 == 0;
	const bool academy	= local == &view && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	if ( academy && !local->scoreBoardOpen && view.health > 0 ) {
		DrawSiegeHUDItemJK3MP( view );
	}
	if ( ( trace || gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) &&
		 view.IsType( jkxMultiplayerPlayer::Type ) ) {
		const jkxHudState snapshot( static_cast<const jkxMultiplayerPlayer &>( view ) );
		if ( trace ) {
			gameLocal.Printf( "JKX_MP_HUD local=%d view=%d hp=%d force=%d style=%d clock=%s\n", local->entityNumber,
							  view.entityNumber, view.health, snapshot.energy, snapshot.style,
							  hud.GetStateString( "oq4_clock" ) );
		}
		if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP && view.health > 0 && !view.spectating ) {
			DrawEquipmentGaugesJK3MP( static_cast<const jkxMultiplayerPlayer &>( view ), snapshot );
			if ( academy && !local->scoreBoardOpen ) {
				static_cast<const jkxMultiplayerPlayer &>( view ).DrawPickupMP( );
			}
		}
	}
	const idVec4 gold( 1, .79f, .24f, 1 );
	const idVec4 cyan( .48f, .9f, 1, 1 );
	const int	 state = hud.GetStateInt( "oq4_state" );
	const float	 scale = idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
	Text( hud.GetStateString( "oq4_clock" ), 595, 15, 79, gold, 1.22f );
	if ( gameLocal.IsTeamGame( ) ) {
		const float radarHeight = academy ? DrawSiegeRadarJK3MP( view, scale ) : 0;
		if ( cg_drawTeamOverlay.GetBool( ) && view.team >= 0 && view.team < TEAM_MAX && !view.spectating ) {
			const int count = Min( 5, hud.GetStateInt( va( "oq4_ts%d_count", view.team ) ) );
			for ( int i = 0; i < count; i++ ) {
				const idStr name   = hud.GetStateString( va( "oq4_ts%d_%d_name", view.team, i ) );
				const int	health = hud.GetStateInt( va( "oq4_ts%d_%d_health", view.team, i ) );
				const int	armor  = hud.GetStateInt( va( "oq4_ts%d_%d_armor", view.team, i ) );
				idStr		location = hud.GetStateString( va( "oq4_ts%d_%d_location", view.team, i ) );
				if ( !location.IsEmpty( ) && location[ 0 ] == '@' &&
					 gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
					location = ServerText( location );
				}
				if ( !location.IsEmpty( ) ) {
					// CG_DrawTeamOverlay caps the location column at 16 in
					// Outcast and 64 in Academy. Keep UTF-8 glyphs together.
					const int limit = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ? 64 : 16;
					int		  shown = 0;
					for ( int j = 0; j < location.Length( ); ++j ) {
						if ( idStr::IsColor( location.c_str( ) + j ) ) {
							++j;
						} else if ( ( location[ j ] & 0xc0 ) != 0x80 && ++shown > limit ) {
							location.CapLength( j );
							break;
						}
					}
					location.Insert( "   ", 0 );
				}
				const int y = 106 + radarHeight + 16 * i;
				Text( va( "%s%s", name.c_str( ), location.c_str( ) ), 436, y, 122, colorWhite, 1, false, true );
				Text( va( "%3d %3d", health, armor ), 628, y, 68, ColorForHealth( health, armor ), 1, true );
			}
		}
		for ( int i = 0; i < 2; i++ ) {
			const idVec4 teamColor = RedTeam( i ) ? idVec4( 1, .36f, .25f, 1 ) : cyan;
			Text( va( "%d", gameLocal.mpGame.GetScoreForTeam( i ) ), 605, 36 + radarHeight + 17 * i, 56, teamColor );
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
	} else if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		// Academy's mini-scoreboard has no two-place FFA list.
		if ( !local->spectating && view.health > 0 && !rvDuelGameState::PowerDuel( ) ) {
			const bool	duel = gameLocal.gameType == GAME_DUEL;
			const int	row	 = duel && gameLocal.mpGame.GetRankedPlayer( 0 ) == &view ? 2 : 1;
			const idStr name = hud.GetStateString( va( "player%d_name", row ) );
			if ( !name.IsEmpty( ) ) {
				Text( name, 630, 82, 155, colorWhite, 1.f, true );
				if ( !duel ) {
					Text( hud.GetStateString( "player1_score" ), 630, 97, 60, colorWhite, 1.f, true );
				}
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
	// Raven CG_DrawLagometer keeps the disconnect warning active even when
	// the graph is off. In the Academy release this was its only job.
	if ( hud.GetStateBool( "IsLagged" ) ) {
		Text( common->GetLocalizedString( "#str_981196" ), 320, 116, 430, colorRed, 1.3f );
		if ( jkx::DisconnectIconMP( gameLocal.time ) ) {
			const bool		  academyMap = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
			const idMaterial *icon =
				declManager->FindMaterial( academyMap ? "jk3/classic/net" : "jk2/classic/net", false );
			if ( icon ) {
				renderSystem->SetColor( colorWhite );
				renderSystem->DrawStretchPic( SCREEN_WIDTH - 48, SCREEN_HEIGHT - 48, 48, 48, 0, 0, 1, 1, icon );
			}
		}
	}
	if ( cg_lagometer.GetBool( ) ) {
		Text( va( "%d ms   %d%%", hud.GetStateInt( "oq4_ping" ), hud.GetStateInt( "oq4_loss" ) ), 582, 83, 106, cyan );
	}
	if ( state == WARMUP ) {
		rvGameState *match = gameLocal.mpGame.GetGameState( );
		if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP && match &&
			 match->GetNextMPGameState( ) == COUNTDOWN ) {
			if ( !hud.GetStateBool( "oq4_following" ) ) {
				const int end		= match->GetNextMPGameStateTime( );
				const int remaining = jkx::WarmupSecondsJK2MP( gameLocal.time, end );
				// CG_DrawWarmup plays each count once, even when several
				// rendered frames show the same movement tick.
				if ( remaining != hud.GetStateInt( "jkx_warmupCount" ) ) {
					hud.SetStateInt( "jkx_warmupCount", remaining );
					if ( remaining >= 1 && remaining <= 3 ) {
						const announcerSound_t cues[] = { AS_GENERAL_ONE, AS_GENERAL_TWO, AS_GENERAL_THREE };
						gameLocal.mpGame.ScheduleAnnouncerSound( cues[ remaining - 1 ], gameLocal.time );
					}
				}
				if ( !end ) {
					Text( common->GetLocalizedString( "#str_41318" ), 320, 78, 450, gold, 1.3f );
				} else if ( remaining ) {
					Text( va( common->GetLocalizedString( "#str_41446" ), va( "%d", remaining ) ), 320, 78, 450, gold,
						  1.3f );
				}
			}
		} else {
			Text( hud.GetStateString( "oq4_warmup_status" ), 320, 78, 450, gold, 1.3f );
			Text( hud.GetStateString( "readytext" ), 320, 98, 440, colorWhite );
		}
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
			const bool	smallFont = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
			Text( va( "%s%s%s", name.c_str( ), name.IsEmpty( ) ? "" : ": ", body.c_str( ) ), 163,
				  SCREEN_HEIGHT - 118 * scale - ( 3 - i ) * 16, 316,
				  hud.GetStateInt( va( "oq4_chat%d_kind", i ) ) == 1 ? cyan : colorWhite, smallFont ? 0.78f : 1.0f,
				  false, false, smallFont );
		}
	}
	if ( hud.GetStateBool( "oq4_chatting" ) ) {
		Text( va( "%s|%s", hud.GetStateString( "oq4_chatin_before" ), hud.GetStateString( "oq4_chatin_after" ) ), 320,
			  192, 550, cyan );
	}
	if ( state != GAMEREVIEW ) {
		DrawCenterString( *local );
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
	const bool	 teams = gameLocal.IsTeamGame( );
	const bool	 duel  = gameLocal.gameType == GAME_DUEL && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const idVec4 red( 1, .35f, .25f, 1 );
	Text( review ? common->GetLocalizedString( "#str_981207" ) : gameLocal.serverInfo.GetString( "si_name" ), 320, 71,
		  teams ? 350 : 485, gold, 1.45f );
	if ( teams ) {
		const int redTeam = RedTeam( 0 ) ? 0 : 1;
		Text( va( "%d", gameLocal.mpGame.GetScoreForTeam( redTeam ) ), 108, 71, 57, red, 1.45f );
		Text( va( "%d", gameLocal.mpGame.GetScoreForTeam( 1 - redTeam ) ), 532, 71, 57, blue, 1.45f );
	}
	Text( common->GetLocalizedString( "#str_981203" ), 189, 97, 209, blue );
	Text( common->GetLocalizedString( "#str_981195" ), 345, 97, 79, blue );
	Text( common->GetLocalizedString( "#str_981204" ), 431, 97, 75, blue );
	Text( common->GetLocalizedString( "#str_981205" ), 517, 97, 75, blue );
	for ( int i = scroll; i < Min( count, scroll + 15 ); i++ ) {
		const jkxScoreRow &row	= rows[ i ];
		const int		   y	= 119 + ( i - scroll ) * 20;
		const bool		   mine = row.client == local;
		const idVec4	   tint = row.team < 0 ? colorWhite : RedTeam( row.team ) ? red : blue;
		renderSystem->SetColor( mine ? idVec4( .96f, .68f, .18f, .31f )
									 : idVec4( tint.x, tint.y, tint.z, i % 2 ? .13f : .06f ) );
		renderSystem->DrawStretchPic( 76, y - 9, 488, 18, 0, 0, 1, 1, white );
		const int flag = row.powerups & ( jkx::SCORE_NEUTRAL_FLAG | jkx::SCORE_RED_FLAG | jkx::SCORE_BLUE_FLAG );
		if ( flag && cg_drawIcons.GetBool( ) && !DrawFlagModelMP( flag, y ) ) {
			renderSystem->SetColor( flag & jkx::SCORE_NEUTRAL_FLAG ? colorWhite
									: flag & jkx::SCORE_RED_FLAG   ? red
																   : blue );
			renderSystem->DrawStretchPic( 81, y - 6, 2, 13, 0, 0, 1, 1, white );
			renderSystem->DrawStretchPic( 83, y - 6, 9, 6, 0, 0, 1, 1, white );
		}
		Text( row.name.c_str( ), flag ? 196 : 189, y, flag ? 193 : 207, mine ? gold : tint );
		if ( row.ping < 0 && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
			Text( "-", 345, y, 79, colorWhite );
			Text( "-", 431, y, 75, colorWhite );
			Text( "-", 517, y, 75, colorWhite );
			continue;
		}
		const char *score = duel			? va( "%d/%d", row.wins, row.losses )
							: row.spectator ? common->GetLocalizedString( "#str_981206" )
											: va( "%d", row.score );
		Text( score, 345, y, 79, mine ? gold : colorWhite );
		Text( va( "%d", row.ping ), 431, y, 75, colorWhite );
		Text( va( "%d", row.minutes ), 517, y, 75, colorWhite );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
