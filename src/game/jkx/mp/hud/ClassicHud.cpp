// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "ClassicHud.h"
#include "../../gamesys/Target.h"
#include "HudState.h"
#include "Pickup.h"
#include "../Pickup.h"
#include "Health.h"
#include "Disconnect.h"
#include "Lagometer.h"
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
#include "../../hud/MenuCursor.inl"
#include "../../ai/NPC.h"
#include "../../ai/PortableSentry.h"
#include "../../entity/FloorStation.h"
#include "../PortableShield.h"
#include "../../jk3mp/Siege.h"
#include "../ForceMenu.h"
#include "../Communications.h"
#include "../../jk3mp/hud/SiegeRadar.inl"
static idUserInterface *networkDocumentMP;
static idUserInterface *hackingDocumentJK3MP;
#include "Model.inl"

// Both releases always send status in team games. Keep the existing JKX
// overlay enabled by default and let the viewer hide just the teammate rows.
static idCVar cg_drawTeamOverlay( "cg_drawTeamOverlay", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
								  "Show teammates on the classic arena HUD" );

#include "../../common/gamesys/WorldSound.h"
#include "Overlay.h"
#include "../../jk3mp/hud/VehicleLock.inl"
#include "../../common/hud/RocketLock.inl"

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
		if ( !jkx::PickupNoticeMP( item->type == jkx::arenaItemType_t::TEAM, item->tag[ academy ] ) ) {
			return;
		}
		const idDict *strings = gameLocal.FindEntityDefDict( academy ? "jk3_presentation" : "jk2_presentation", false );
		if ( strings ) {
			const char *prefix = strings->GetString( "pickupMP_PICKUPLINE", strings->GetString( "pickup_PICKUPLINE" ) );
			const char *name   = strings->GetString( va( "pickup_%s", item->classname ) );
			if ( *prefix ) {
				const idStr message = common->GetLocalizedString( prefix );
				gameLocal.Printf( "%s %s\n", message.c_str( ),
								  *name ? common->GetLocalizedString( name ) : item->classname );
			}
		}
	}
}

float jkxMultiplayerPlayer::PickupScaleMP( ) const {
	return pickupLifeMP == predicted.life ? jkx::PickupScaleMP( gameLocal.time - pickupBlendMP ) : 1.f;
}

void jkxMultiplayerPlayer::DrawPickupMP( ) const {
	// CG_DrawWeaponSelect clears the notice without cancelling the reticle pulse.
	if ( !pickupIndexMP || pickupLifeMP != predicted.life ) {
		return;
	}
	const float alpha = jkx::FadeColorMP( pickupBlendMP, 3000, gameLocal.time );
	const char *icon  = jkx::PickupIconJK3MP( pickupIndexMP );
	if ( icon && alpha > 0 ) {
		if ( idUserInterface *gui = jkx::StatusDocument( jkx::STATUS_POWERS ) ) {
			gui->SetStateString( "phase", "pickup" );
			gui->SetStateString( "pickupImage", va( "q4-decl/jk3/classic/%s", icon ) );
			gui->SetStateFloat( "pickupAlpha", alpha );
			gui->StateChanged( gameLocal.realClientTime );
			gui->Redraw( gameLocal.realClientTime );
		}
	}
}

#include "../../common/hud/ArenaFont.inl"
#include "ForceMenu.inl"

#include "../../hud/ControlsHud.inl"

idVec4 jkxClassicMatchHud::ColorForHealth( int health, int armor ) {
	const int count = jkx::EffectiveHealthMP( health, armor );
	return idVec4( health > 0 ? 1.f : 0.f, jkx::HealthGreenMP( count ), jkx::HealthBlueMP( count ), 1 );
}

static idCVar cg_lagometer( "cg_lagometer", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							"Show network latency and packet loss" );

static void DrawLagometerMP( idUserInterface &gui, const jkx::lagometer_t &samples ) {
	// CG_DrawLagometer starts at ax + aw, even when the newest column clips.
	// Raven uses separate time bases. A slow render frame must not erase intervening snapshots.
	for ( unsigned i = 0; i < 48; ++i ) {
		const int	   offset = samples.frames[ ( samples.frameHead - 1 - i ) % samples.count ];
		const unsigned column = ( samples.snapshotHead - 1 - i ) % samples.count;
		const int	   ping	  = samples.snapshots[ column ];
		gui.SetStateFloat( va( "frame%d", i ), idMath::ClampFloat( -16, 16, offset * ( 16.0f / 300 ) ) );
		gui.SetStateFloat( va( "ping%d", i ), ping < 0 ? -24.f : Min( 24.f, ping * ( 24.0f / 900 ) ) );
		gui.SetStateBool( va( "delayed%d", i ), samples.rateDelayed[ column ] );
	}
}

static void DrawNetworkArtMP( bool graph, bool lagged, const jkx::lagometer_t &samples, const idUserInterface &hud,
							  float dialHeight ) {
	if ( !graph && !lagged ) {
		return;
	}
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const bool chart   = graph && samples.lastSequence >= 0;
	const bool jack	   = lagged && jkx::DisconnectIconMP( gameLocal.time );
	if ( chart || jack ) {
		if ( !networkDocumentMP ) {
			networkDocumentMP = uiManager->FindGui( "guis/hud/arena_network.rui", true, true );
		}
		if ( networkDocumentMP ) {
			const char *title = academy ? "jk3" : "jk2";
			networkDocumentMP->SetStateBool( "lag", chart );
			networkDocumentMP->SetStateFloat( "dialHeight", dialHeight );
			networkDocumentMP->SetStateBool( "net", jack );
			networkDocumentMP->SetStateString( "lagImage", va( "q4-decl/%s/classic/lag", title ) );
			networkDocumentMP->SetStateString( "netImage", va( "q4-decl/%s/classic/net", title ) );
			networkDocumentMP->StateChanged( gameLocal.realClientTime );
			networkDocumentMP->Redraw( gameLocal.realClientTime );
		}
	}
	if ( idUserInterface *gui = jkx::StatusDocument( jkx::STATUS_NETWORK ) ) {
		gui->SetStateBool( "chart", chart );
		gui->SetStateFloat( "dialHeight", dialHeight );
		gui->SetStateBool( "graph", graph );
		gui->SetStateBool( "lagged", lagged );
		if ( chart ) {
			DrawLagometerMP( *gui, samples );
		}
		if ( graph ) {
			gui->SetStateString( "figures",
								 va( "%d ms   %d%%", hud.GetStateInt( "oq4_ping" ), hud.GetStateInt( "oq4_loss" ) ) );
		}
		if ( lagged ) {
			const char *message = common->GetLocalizedString( "#str_981196" );
			const char *cursor	= message;
			while ( *cursor && static_cast<byte>( *cursor ) < 127 ) {
				++cursor;
			}
			const int  columns = idStr::LengthWithoutEscapes( message );
			const bool fixed   = !academy && !*cursor && columns > 0;
			gui->SetStateBool( "fixed", fixed );
			gui->SetStateFloat( "size", fixed ? Min( TextScaleMP( 16 ), 636.f / columns )
											  : jkxClassicMatchHud::FontMetrics( "" ).y );
		}
		gui->StateChanged( gameLocal.realClientTime );
		gui->Redraw( gameLocal.realClientTime );
	}
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( colorWhite );
}

static bool RedTeam( int team ) {
	return team == TEAM_MARINE;
}

static int HealthBarTeam( const idPlayer &player ) {
	return player.team == TEAM_MARINE ? 1 : player.team == TEAM_STROGG ? 2 : 0;
}

static jkx::netHealthJK3MP_t TargetHealth( const idEntity &target, int &owner ) {
	owner = target.spawnArgs.GetInt( "teamowner" );
	if ( target.IsType( jkxFloorStation::Type ) ) {
		// check_recharge publishes count directly, without G_ScaleNetHealth.
		owner = 0;
		if ( static_cast<const jkxFloorStation &>( target ).DisplaysReserve( ) ) {
			return { target.spawnArgs.GetInt( "station_remaining" ), target.spawnArgs.GetInt( "station_capacity" ) };
		}
		return { 0, 0 };
	}
	// OpenJK asteroid_field_think gives the launched copy its template's
	// remaining health as the maximum. The template itself has no bar.
	if ( target.IsType( jkxPeriodicMover::Type ) ) {
		const int maximum = static_cast<const jkxPeriodicMover &>( target ).AsteroidMaximumJK3MP( );
		if ( maximum > 0 ) {
			owner = 0;
			return jkx::ScaleNetHealthJK3MP( target.health, maximum );
		}
	}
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
		// G_Damage only publishes health for an authored maximum. The
		// native turret snapshot carries simulation health regardless.
		if ( !gun.DisplayMaximum( ) ) {
			return { 0, 0 };
		}
		return jkx::ScaleNetHealthJK3MP( gun.health, gun.DisplayMaximum( ) );
	}
	return { 0, 0 };
}

void jkxClassicMatchHud::ReticleColorMP( const idPlayer &view, const idEntity &target, idVec4 &color ) {
	const bool academy	= gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const bool teams	= gameLocal.IsTeamGame( );
	const bool station	= academy && target.IsType( jkxFloorStation::Type );
	const bool emplaced = target.IsType( jkxArenaEmplaced::Type );
	const bool npc		= academy && ( target.IsType( jkxNPC::Type ) || target.IsType( jkxMount::Type ) );
	if ( target.IsHidden( ) || target.fl.networkStale || !jkx::ReticleActiveMP( target.health, station, emplaced ) ) {
		return;
	}
	int	 owner	= 0;
	bool mine	= false;
	bool marked = station || emplaced;
	if ( target.IsType( jkxPortableShield::Type ) ) {
		const jkxPortableShield &field = static_cast<const jkxPortableShield &>( target );
		// The shield's definition retains its deployment side across disconnects.
		owner  = !teams ? 16 : !idStr::Icmp( target.GetEntityDefName( ), "portable_shield_red_mp" ) ? 1 : 2;
		mine   = field.DeployerIdMP( ) && field.DeployerIdMP( ) == gameLocal.GetSpawnId( &view );
		marked = true;
	} else if ( target.IsType( jkxPortableSentry::Type ) ) {
		const jkxPortableSentry &sentry = static_cast<const jkxPortableSentry &>( target );
		owner							= sentry.DeploymentSideMP( );
		mine							= sentry.Owner( ) == &view;
		marked = true;
	} else if ( academy ) {
		const jkx::netHealthJK3MP_t display = TargetHealth( target, owner );
		marked |= target.IsType( jkxArenaTurretHead::Type ) ||
				  ( target.IsType( jkxArenaTurret::Type ) &&
					jkx::TurretMarkedJK3MP( !idStr::Icmp( target.spawnArgs.GetString( "source_class" ), "misc_turret" ),
											display.maximum, target.spawnArgs.GetBool( "turretRespawned" ) ) );
		if ( !marked && !npc && !display.health && !( owner && target.IsType( idMover::Type ) ) ) {
			return;
		}
		if ( npc && target.spawnArgs.GetBool( "cloaked" ) ) {
			return;
		}
		if ( !owner && target.IsType( jkxNPC::Type ) ) {
			idEntityPtr<idEntity> seekerOwner;
			const int			  id   = target.spawnArgs.GetInt( "seekerOwnerId" );
			const idEntity		 *user = id && seekerOwner.SetSpawnId( id ) ? seekerOwner.GetEntity( ) : NULL;
			if ( user && user->IsType( idPlayer::Type ) && user->GetInstance( ) == view.GetInstance( ) ) {
				color = teams && static_cast<const idPlayer *>( user )->team == view.team ? colorGreen : colorRed;
				return;
			}
		}
	} else if ( !marked ) {
		return;
	}
	const jkx::reticleTeam_t side =
		marked ? jkx::ReticleObjectMP( academy, owner, mine, teams, HealthBarTeam( view ) )
			   : jkx::ReticleTeamJK3MP( npc, owner, teams, npc && jkx::SiegeJK3MP( ), HealthBarTeam( view ) );
	color = side == jkx::reticleTeam_t::FRIENDLY	? colorGreen
			: side == jkx::reticleTeam_t::HOSTILE	? colorRed
			: side == jkx::reticleTeam_t::UNCLAIMED ? idVec4( 1.f, .8f, .3f, 1.f )
													: colorYellow;
}

static void PublishNameRunsMP( idUserInterface &status, const char *prefix, const idStr &name,
							   const idVec4 &tint = colorWhite, int limit = 16 ) {
	const idStr key	 = prefix;
	idVec4 text = tint;
	int	   runs = 0;
	for ( int i = 0; i < name.Length( ) && runs < limit; ) {
		idVec4	  ink;
		bool	  reset	 = false;
		const int escape = idStr::ColorEscapeLength( name.c_str( ) + i, &ink, &reset );
		if ( escape ) {
			const int index = jkx::HudColorMP( name[ i + 1 ] );
			if ( index >= 0 ) {
				text.Set( index & 1 ? 1 : 0, index & 2 ? 1 : 0, index & 4 ? 1 : 0, tint.w );
			} else {
				text = reset ? tint : ink;
			}
			i += escape;
			continue;
		}
		const int begin = i++;
		while ( i < name.Length( ) && !idStr::ColorEscapeLength( name.c_str( ) + i ) ) {
			++i;
		}
		idStr part = name.Mid( begin, i - begin );
		if ( runs + 1 == limit && i < name.Length( ) ) {
			// A long server name may exceed the available inline colors.
			// Keep the rest of the text in the final run.
			idStr remaining = name.Mid( i, name.Length( ) - i );
			remaining.RemoveColors( );
			part += remaining;
		}
		status.SetStateString( va( "%srun%d", key.c_str( ), runs ), part );
		status.SetStateFloat( va( "%srun%dR", key.c_str( ), runs ), text.x );
		status.SetStateFloat( va( "%srun%dG", key.c_str( ), runs ), text.y );
		status.SetStateFloat( va( "%srun%dB", key.c_str( ), runs ), text.z );
		++runs;
	}
	if ( !key.IsEmpty( ) ) {
		idStr plain = name;
		plain.RemoveColors( );
		status.SetStateString( key + "plain", plain );
	}
	status.SetStateFloat( key + "fade", tint.w );
	status.SetStateInt( key + "runs", runs );
}

#include "CenterPrint.inl"

void jkxClassicMatchHud::ReticleName( idUserInterface &status, const idStr &name, const idVec4 &tint ) {
	// Keep Outcast's name colors in inline text runs. Academy has already
	// stripped escapes to leave the label entirely in its team color.
	PublishNameRunsMP( status, "", name, tint );
	const float scale = TextScaleMP( 1.f );
	status.SetStateFloat( "nameScale", scale * Min( 1.f, 200.f / Max( 1.f, TextWidth( name ) ) ) );
}

float jkxClassicMatchHud::DrawHealthBar( idUserInterface &status, const idPlayer &view, const idEntity &target ) {
	if ( ( target.health <= 0 && !target.IsType( jkxFloorStation::Type ) ) || target.IsHidden( ) ||
		 target.fl.networkStale || target.GetInstance( ) != view.GetInstance( ) ||
		 target.GetGameTitle( ) != jkx::GAME_JK3 || !view.IsType( jkxMultiplayerPlayer::Type ) ||
		 static_cast<const jkxMultiplayerPlayer &>( view ).FallingToDeath( ) ) {
		return 0.f;
	}
	float			offset	= 0.f;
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
			status.SetStateFloat( "health", health );
			status.SetStateFloat( "ammo", ammo );
		}
		// CG_DrawCrosshair reserves the two player rows even when the
		// viewer lacks the class flag to inspect that pilot's stats.
		offset += 20;
	}
	int			owner;
	const float fill = jkx::HealthBarWidthJK3MP( TargetHealth( target, owner ) );
	if ( fill > 0 ) {
		status.SetStateFloat( "target", fill );
		status.SetStateFloat( "offset", offset );
		status.SetStateInt( "team", jkx::HealthBarSideJK3MP( gameLocal.IsTeamGame( ), owner, HealthBarTeam( view ) ) );
		offset += 10;
	}
	return offset;
}

void jkxClassicMatchHud::DrawHackingJK3MP( const jkxMultiplayerPlayer &view, const idVec2 &screen, float height,
										   float offset ) {
	int until, duration;
	if ( !view.HackingIntervalJK3MP( until, duration ) || view.FallingToDeath( ) ) {
		return;
	}
	const float fill = jkx::HackingWidthJK3MP( until, gameLocal.time, duration );
	if ( fill <= 0 ) {
		return;
	}
	const float x		 = screen.x - 25;
	const float y		 = screen.y + offset + height * .5f + 8;
	if ( !hackingDocumentJK3MP ) {
		hackingDocumentJK3MP = uiManager->FindGui( "guis/hud/arena_hacking.rui", true, true );
	}
	if ( hackingDocumentJK3MP ) {
		renderSystem->SetColor( colorWhite );
		hackingDocumentJK3MP->SetStateFloat( "left", x );
		hackingDocumentJK3MP->SetStateFloat( "top", y );
		hackingDocumentJK3MP->SetStateFloat( "fill", fill );
		hackingDocumentJK3MP->SetStateFloat( "side",
											 jkx::HudBorderMP( renderSystem->GetScreenWidth( ), SCREEN_WIDTH ) );
		hackingDocumentJK3MP->SetStateFloat( "edge",
											 jkx::HudBorderMP( renderSystem->GetScreenHeight( ), SCREEN_HEIGHT ) );
		hackingDocumentJK3MP->StateChanged( gameLocal.realClientTime );
		hackingDocumentJK3MP->Redraw( gameLocal.realClientTime );
		renderSystem->SetUseUIViewportFor2D( false );
	}
}

#include "../../jk3mp/hud/Gauges.inl"

void jkxClassicMatchHud::DrawActionTimer( idUserInterface &status, const jkxMultiplayerPlayer &view ) {
	// CG_DrawRect scales the thickness separately on each axis.
	status.SetStateFloat( "side", jkx::HudBorderMP( renderSystem->GetScreenWidth( ), SCREEN_WIDTH ) );
	status.SetStateFloat( "edge", jkx::HudBorderMP( renderSystem->GetScreenHeight( ), SCREEN_HEIGHT ) );
	const jkxHudState snapshot( view );
	if ( snapshot.ammoTimerHeight > 0 && !view.FallingToDeath( ) ) {
		status.SetStateFloat( "timer", snapshot.ammoTimerHeight );
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) && gameLocal.isNewFrame && gameLocal.framenum % 30 == 0 ) {
			gameLocal.Printf( "JKX_AMMO_TIMER slot=%d time=%d height=%.2f\n", view.entityNumber, gameLocal.time,
							  snapshot.ammoTimerHeight );
		}
	}
}

#include "PowerIcons.inl"
#include "Match.inl"
#include "Chat.inl"
#include "Team.inl"
#include "Summary.inl"
#include "../../jk3mp/hud/SiegeClock.inl"
#include "Flags.inl"

#include "../../weapon/SaberClash.h"

void jkxClassicMatchHud::DrawBeforeStatsMP( idPlayer &view ) {
	DrawFlagStatusMP( view );
	const renderView_t *camera = view.GetRenderView( );
	if ( camera ) {
		jkx::DrawBladeClash( *camera );
	}
}

void jkxClassicMatchHud::DrawBeforeZoomMP( idPlayer &view ) {
	if ( jkx::SiegePanelActiveJK3MP( ) || view.spectating || view.health <= 0 ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	DrawRocketLock( view );
	if ( view.IsType( jkxMultiplayerPlayer::Type ) ) {
		const jkxMultiplayerPlayer &actor	= static_cast<const jkxMultiplayerPlayer &>( view );
		const bool					academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
		jkx::DrawActivePowersMP( actor, academy );
		if ( academy ) {
			DrawEquipmentGaugesJK3MP( actor, jkxHudState( actor ) );
		}
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}

static void DrawWarmupMP( int seconds ) {
	// The host can still be choosing a bot when the countdown starts.
	// Keep the whole announcement below ingame_addbot (y = 40..168).
	const float			   offset = jkx::BotMenuActiveMP( ) ? 128.f : 0.f;
	const rvDuelGameState *duel = MatchDuelMP( );
	if ( duel ) {
		const idStr title = DuelTitleMP( *duel );
		if ( !title.IsEmpty( ) ) {
			MatchLineMP( title, 60 + offset, .6f );
		}
	} else {
		MatchLineMP( gameLocal.mpGame.GetLongGametypeName( gameLocal.serverInfo.GetString( "si_gameType" ) ),
					 90 + offset, 1.5f );
	}
	const char *label = MatchLabelMP( "STARTS_IN", MatchAcademyMP( ) ? "#str_91205201" : "#str_90000628" );
	MatchLineMP( va( "%s: %d", label, seconds ), 125 + offset, jkx::WarmupScaleMP( seconds ) );
}

// A retained page can outlive the local client, a scoreboard and a map.
// Reset visibility even when the previous row was the only one shown.
static void ClearMatchRowsMP( idUserInterface &doc, const char *prefix, int count ) {
	for ( int i = 0; i < count; ++i )
		doc.SetStateInt( va( "%s%druns", prefix, i ), 0 );
}

static void MatchRowMP( idUserInterface &doc, const char *key, const char *text, const idVec4 &ink, float width,
						float size = 1.f ) {
	const idStr field = key;
	const idStr value = text;
	PublishNameRunsMP( doc, field, value, ink );
	doc.SetStateFloat( field + "Scale",
					   TextScaleMP( 1 ) *
						   Min( 1.f, width / Max( 1.f, jkxClassicMatchHud::TextWidth( value, size ) ) ) );
}

static void MatchFeedMP( idUserInterface &doc, const idUserInterface &hud ) {
	const idVec4 gold( 1, .79f, .24f, 1 );
	const idVec4 cyan( .48f, .9f, 1, 1 );
	const bool	 chatting = hud.GetStateBool( "oq4_chatting" );
	doc.SetStateBool( "academy", MatchAcademyMP( ) );
	ClearMatchRowsMP( doc, "feed", 4 );
	ClearMatchRowsMP( doc, "chat", 4 );
	for ( int i = 0; i < 4; i++ ) {
		if ( hud.GetStateBool( va( "oq4_feed%d_live", i ) ) ) {
			const idStr attacker = hud.GetStateString( va( "oq4_feed%d_attacker", i ) );
			const idStr victim	 = hud.GetStateString( va( "oq4_feed%d_victim", i ) );
			// The native feed omits the attacker for world and self kills.
			MatchRowMP( doc, va( "feed%d", i ),
						attacker.IsEmpty( ) ? victim.c_str( ) : va( "%s > %s", attacker.c_str( ), victim.c_str( ) ),
						gold, 214 );
		}
		if ( !hud.GetStateBool( va( "oq4_chat%d_live", i ) ) )
			continue;
		const int kind = hud.GetStateInt( va( "oq4_chat%d_kind", i ) );
		if ( !chatting && kind != 2 && ( MatchAcademyMP( ) || ( TeamChatHeightJK2MP( ) && kind == 1 ) ) )
			continue;
		idStr name = hud.GetStateString( va( "oq4_chat%d_name", i ) );
		idStr body = hud.GetStateString( va( "oq4_chat%d_text", i ) );
		if ( kind == 2 ) {
			body.Replace( "^0", "^7" );
		}
		// The Q4 sender separator uses ^0 as a reset. Raven interprets it as black.
		name.StripLeadingOnce( "^0" );
		name.Replace( "^0", "^7" );
		if ( !name.IsEmpty( ) )
			name += kind == 1 ? "^7: ^5" : "^7: ";
		name += body;
		MatchRowMP( doc, va( "chat%d", i ), name, kind == 1 ? cyan : colorWhite, 316, MatchAcademyMP( ) ? .78f : 1.f );
	}
	if ( chatting ) {
		MatchRowMP( doc, "entry",
					va( "%s|%s", hud.GetStateString( "oq4_chatin_before" ), hud.GetStateString( "oq4_chatin_after" ) ),
					cyan, 550 );
	} else
		doc.SetStateInt( "entryruns", 0 );
}

void jkxClassicMatchHud::DrawMatch( idPlayer &view, idUserInterface &hud ) {
	idPlayer *local = gameLocal.GetLocalPlayer( );
	const int state = hud.GetStateInt( "oq4_state" );
	if ( !local || state == GAMEREVIEW || state == NEXTGAME || jkx::SiegePanelActiveJK3MP( ) ) {
		return;
	}
	// Scores belong to the local client, including the release tail and
	// automatic death board. Following a player never inherits their Tab key.
	const bool board	= local->IsType( jkxMultiplayerPlayer::Type )
							  ? static_cast<const jkxMultiplayerPlayer *>( local )->scoreDisplay.visible
							  : local->scoreBoardOpen;
	const bool liveView = !view.spectating && view.health > 0;
	const bool trace =
		cvarSystem->GetCVarBool( "d_predictionLog" ) && gameLocal.isNewFrame && gameLocal.framenum % 30 == 0;
	const bool academy	= local == &view && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	if ( ( trace || gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) &&
		 view.IsType( jkxMultiplayerPlayer::Type ) ) {
		const jkxHudState snapshot( static_cast<const jkxMultiplayerPlayer &>( view ) );
		if ( trace ) {
			gameLocal.Printf( "JKX_MP_HUD local=%d view=%d hp=%d force=%d style=%d clock=%s\n", local->entityNumber,
							  view.entityNumber, view.health, snapshot.energy, snapshot.style,
							  hud.GetStateString( "oq4_clock" ) );
		}
		if ( academy && liveView && !board ) {
			static_cast<const jkxMultiplayerPlayer &>( view ).DrawPickupMP( );
		}
	}
	const idVec4 gold( 1, .79f, .24f, 1 );
	const idVec4 cyan( .48f, .9f, 1, 1 );
	const float	 scale = idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
	float stackBottom = 24.f;
	DrawVotesMP( hud, stackBottom, false );
	// CG_DrawDisconnect remains independent of the graph. OpenJK restored
	// the graph and blinking jack in Academy alongside the text warning.
	const bool				lagged	= hud.GetStateBool( "IsLagged" );
	const bool				graph	= cg_lagometer.GetBool( ) && !gameLocal.isServer;
	const jkx::lagometer_t &samples = jkx::LagometerMP( );
	// Academy's highest Force tic starts at 363, Outcast's frame at 400.
	// A followed player's dial uses the same dimensions as a local one.
	const float dialHeight = graph && liveView && !board && !jkxClassicHud::HideStatus( view )
								 ? ( MatchAcademyMP( ) ? 117.f : 80.f ) * scale
								 : 0.f;
	DrawNetworkArtMP( graph, lagged, samples, hud, dialHeight );
	// Classic controls capture local input without freezing a network
	// match. Keep the upper-right stack clear of the pause strip.
	const bool frozen = gameLocal.mpGame.IsGameplayFrozen( ) || cvarSystem->GetCVarInteger( "ui_classicControls" ) != 0;
	// CG_Draw2D paints the brackets underneath the upper-right stack.
	// Holding Scores covers these layers later, but does not stop radar alarms.
	const bool summaries   = !frozen && !board;
	const bool activeRadar = !frozen && academy && liveView && !local->wantSpectate;
	if ( activeRadar && !board ) {
		DrawVehicleBracketsJK3MP( view );
	}
	// CG_DrawUpperRight stacks the timer below all teammate rows. OpenJK
	// restores this Outcast ordering for Academy's optional overlay too.
	const float teamBottom = summaries && gameLocal.IsTeamGame( ) ? DrawTeamOverlayMP( view, hud, 0 ) : 0;
	const bool	elapsed =
		summaries && gameLocal.mpGame.ArenaIntermissionMP( ) && cvarSystem->GetCVarInteger( "cg_drawTimer" );
	// CG_DrawUpperRight passes the timer's actual lower edge to the radar.
	// Reserve the alternate match clock's slot if elapsed time is disabled.
	const float clockBottom = elapsed ? DrawElapsedMP( hud, teamBottom ) : teamBottom + 15.f + TextScaleMP( 12 );
	stackBottom				= Max( stackBottom, clockBottom );
	float radarBottom		= 0;
	if ( activeRadar ) {
		radarBottom = DrawSiegeRadarJK3MP( view, scale, clockBottom, board );
		stackBottom = Max( stackBottom, radarBottom );
	}
	idUserInterface *standings = jkx::StatusDocument( jkx::STATUS_STANDINGS );
	if ( standings ) {
		standings->SetStateBool( "graph", graph );
		standings->SetStateFloat( "dialHeight", dialHeight );
		standings->SetStateInt( "clockruns", 0 );
		standings->SetStateInt( "gapruns", 0 );
		for ( const char *field : { "carrier", "flag", "rank", "score" } )
			ClearMatchRowsMP( *standings, field, 2 );
	}
	const float timerTop = Max( 175.f, stackBottom + 2 );
	if ( DrawSiegeClockJK3MP( *local, timerTop ) ) {
		stackBottom = Max( stackBottom, timerTop + 47 );
	} else if ( standings && summaries && !elapsed ) {
		standings->SetStateFloat( "teamBottom", teamBottom );
		MatchRowMP( *standings, "clock", hud.GetStateString( "oq4_clock" ), gold, 79, 1.22f );
	}
	// Pausing skips the upper-right stack, but not team votes, notices or the Siege clock.
	if ( summaries ) {
		if ( gameLocal.IsTeamGame( ) ) {
			stackBottom = DrawTeamSummaryMP( Max( stackBottom, 29.f ) );
			if ( gameLocal.IsFlagGameType( ) ) {
				for ( int i = 0; i < 2; i++ ) {
					const idVec4 teamColor = RedTeam( i ) ? idVec4( 1, .36f, .25f, 1 ) : cyan;
					const int status = hud.GetStateInt( va( "oq4_flag%d_state", i ) );
					if ( standings ) {
						standings->SetStateFloat( va( "rankTop%d", i ), stackBottom + 8 );
						if ( status == 1 )
							MatchRowMP( *standings, va( "carrier%d", i ),
										hud.GetStateString( va( "oq4_flag%d_carrier", i ) ), teamColor, 90 );
						MatchRowMP( *standings, va( "flag%d", i ),
									common->GetLocalizedString( status == 1	  ? "#str_981201"
																: status == 2 ? "#str_981202"
																			  : "#str_981200" ),
									teamColor, 90 );
					}
					stackBottom += TextScaleMP( 17 );
				}
			}
		} else if ( !DrawDuelOpponentMP( view, stackBottom ) ) {
			const bool leader = DrawLeaderSummaryMP( view, stackBottom );
			if ( !MatchAcademyMP( ) ) {
				// Retain the additional Outcast comparison without repeating the leader.
				for ( int i = leader ? 2 : 1; i <= 2; i++ ) {
					const char *score = hud.GetStateString( va( "player%d_score", i ) );
					if ( *score ) {
						if ( standings ) {
							standings->SetStateFloat( va( "rankTop%d", i - 1 ), stackBottom + 10 );
							MatchRowMP( *standings, va( "rank%d", i - 1 ),
										hud.GetStateString( va( "player%d_name", i ) ), colorWhite, 120 );
							MatchRowMP( *standings, va( "score%d", i - 1 ), score, gold, 44 );
						}
						stackBottom += TextScaleMP( 17 );
					}
				}
				if ( !local->spectating && hud.GetStateBool( "oq4_gap_show" ) ) {
					// Keep the JKX rank gap above the restored Outcast score dial.
					const int	gap	  = hud.GetStateInt( "oq4_gap" );
					const idStr delta = gap == 0 && hud.GetStateBool( "oq4_tied" )
											? va( "(%s %s)", common->GetLocalizedString( "#str_107693" ),
												  hud.GetStateString( "oq4_rank1" ) )
											: va( "(%+d)", gap );
					if ( standings )
						MatchRowMP( *standings, "gap", delta, gold, 103 );
				}
			}
		}
	}
	if ( standings && summaries )
		PresentMatchMP( *standings );
	if ( !frozen && MatchAcademyMP( ) ) {
		DrawVotesMP( hud, stackBottom, true );
	}
	if ( view.IsType( jkxMultiplayerPlayer::Type ) ) {
		const jkxMultiplayerPlayer &actor		 = static_cast<const jkxMultiplayerPlayer &>( view );
		const bool					arenaAcademy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
		const int					powers		 = trace ? jkx::ActivePowerMaskMP( actor ) : 0;
		// CG_DrawUpperRight skips the timed pickup stack on pause. The
		// duration strip is drawn independently, before the zoom mask.
		const int pickups =
			summaries && liveView ? jkx::DrawPowerupIconsMP( actor, arenaAcademy, stackBottom, scale ) : 0;
		if ( trace ) {
			gameLocal.Printf( "JKX_MP_POWERS local=%d view=%d time=%d active=%d pickups=%d\n", local->entityNumber,
							  view.entityNumber, gameLocal.time, powers, pickups );
		}
	}
	const bool	 following = local->spectating && local != &view && !view.spectating &&
							 local->spectator == view.entityNumber && hud.GetStateBool( "oq4_following" );
	rvGameState *match	   = gameLocal.mpGame.GetGameState( );
	const bool	 outcastWarmup =
		state == WARMUP && !MatchAcademyMP( ) && match && match->GetNextMPGameState( ) == COUNTDOWN;
	if ( !outcastWarmup ) {
		hud.SetStateInt( "jkx_warmupCount", 0 );
	}
	idUserInterface *notices = jkx::StatusDocument( jkx::STATUS_NOTICES );
	if ( notices ) {
		for ( const char *key : { "readyruns", "countdownruns", "suddenruns", "respawnruns" } )
			notices->SetStateInt( key, 0 );
	}
	if ( state == WARMUP && !following ) {
		const float waitingY = jkx::BotMenuActiveMP( ) ? 188.f : ( MatchAcademyMP( ) ? 60.f : 24.f );
		if ( outcastWarmup ) {
			const int end		= match->GetNextMPGameStateTime( );
			const int remaining = jkx::WarmupSecondsJK2MP( gameLocal.time, end );
			if ( remaining != hud.GetStateInt( "jkx_warmupCount" ) ) {
				hud.SetStateInt( "jkx_warmupCount", remaining );
				if ( remaining >= 1 && remaining <= 3 ) {
					const announcerSound_t cues[] = { AS_GENERAL_ONE, AS_GENERAL_TWO, AS_GENERAL_THREE };
					gameLocal.mpGame.ScheduleAnnouncerSound( cues[ remaining - 1 ], gameLocal.time );
				}
			}
			if ( !end ) {
				MatchLineMP( MatchLabelMP( "WAITING_FOR_PLAYERS", "#str_41318" ), waitingY );
			} else if ( remaining ) {
				DrawWarmupMP( remaining );
			}
		} else {
			const char *status = hud.GetStateString( "oq4_warmup_status" );
			MatchLineMP( *status ? status : MatchLabelMP( "WAITING_FOR_PLAYERS", "#str_41318" ), waitingY );
			if ( notices )
				MatchRowMP( *notices, "ready", hud.GetStateString( "readytext" ), colorWhite, 440 );
		}
	} else if ( hud.GetStateBool( "oq4_countdown" ) && !following ) {
		// Academy clears the original warmup clock. A native countdown still
		// has an authoritative end time and owns its own announcer sounds.
		if ( state == COUNTDOWN && match && match->GetNextMPGameStateTime( ) > gameLocal.time ) {
			DrawWarmupMP( 1 + ( match->GetNextMPGameStateTime( ) - gameLocal.time - 1 ) / 1000 );
		} else {
			if ( notices )
				MatchRowMP( *notices, "countdown", hud.GetStateString( "oq4_clock" ), gold, 212, 1.8f );
		}
	} else if ( state == SUDDENDEATH ) {
		if ( notices )
			MatchRowMP( *notices, "sudden", common->GetLocalizedString( "#str_981197" ), gold, 430, 1.3f );
	}
	if ( following && !board ) {
		DrawFollowMP( view, hud );
	} else if ( !local->spectating && local->health <= 0 && hud.GetStateInt( "oq4_respawn" ) ) {
		const int remaining = hud.GetStateInt( "oq4_respawn_in" );
		const char *prompt	  = remaining > 0 ? va( "%d", remaining ) : common->GetLocalizedString( "#str_981198" );
		// The automatic death board occupies the ordinary prompt row.
		if ( board ) {
			MatchLineMP( prompt, 8, Min( 1.f, 1.f / scale ) );
		} else if ( notices ) {
			MatchRowMP( *notices, "respawn", prompt, gold, 360, 1.2f );
		}
	}
	if ( academy && !board && liveView ) {
		DrawSiegeHUDItemJK3MP( view );
	}
	if ( notices ) {
		MatchFeedMP( *notices, hud );
		PresentMatchMP( *notices );
	}
	if ( !board ) {
		DrawCenterString( *local );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}

#include "Scoreboard.inl"

void jkxClassicMatchHud::DrawScoreboard( const jkxScoreRow *rows, int count, int local, bool review, int scroll ) {
	if ( jkx::SiegePanelActiveJK3MP( ) || jkx::CurrentForceMenuMP( ) ) {
		return;
	}
	idUserInterface *status = jkx::StatusDocument( jkx::STATUS_SCORES );
	if ( !status ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const bool	teams	 = gameLocal.IsTeamGame( );
	const bool	duel	 = gameLocal.gameType == GAME_DUEL;
	const bool	academy	 = MatchAcademyMP( );
	const int	line	 = jkx::BoardHeightMP( count );
	const int	capacity = jkx::BoardCapacityMP( count );
	static_assert( jkx::BoardCapacityMP( 13 ) + 1 == 20 );
	int			mine	 = -1;
	int			rank	 = -1;
	for ( int i = 0; i < count; ++i ) {
		if ( rows[ i ].client == local ) {
			mine = i;
			if ( !teams && !rows[ i ].spectator && rows[ i ].ping >= 0 ) {
				rank = i;
				while ( rank > 0 && jkx::BoardSharesRankMP( rows[ i ].score, rows[ rank - 1 ].score,
															rows[ rank - 1 ].spectator, rows[ rank - 1 ].ping ) ) {
					--rank;
				}
			}
			break;
		}
	}
	BoardSummaryMP( *status, rows, count, mine, rank, review );
	status->SetStateBool( "academy", academy );
	status->SetStateInt( "line", line );
	status->SetStateInt( "rank", rank );
	status->SetStateString( "headingName", MatchLabelMP( "NAME", "#str_981203" ) );
	status->SetStateString( "score",
							duel ? MatchLabelMP( "W_L", "#str_981132" ) : MatchLabelMP( "SCORE", "#str_981195" ) );
	// Keep JKX's ping column. Academy's PC release disabled this column.
	status->SetStateString( "ping", MatchLabelMP( "PING", "#str_981204" ) );
	status->SetStateString( "time", MatchLabelMP( "TIME", "#str_981205" ) );
	status->SetStateString( "ready", MatchLabelMP( "READY", "#str_41711" ) );
	// Spectator is localized in the score cell. Keep the 64-unit column
	// fixed so a long translation cannot displace the adjacent ping.
	const controlTypeface_t scoreFace( true, "profont" );
	const float				scoreSize = ( line == 25 ? 18.f : 13.5f ) * Min( 1.f, TextScaleMP( 1 ) );
	int y		 = 118 + ( teams ? line / 2 : 0 );
	int previous = -2;
	int shown	 = 0;
	for ( int i = 0; i <= capacity; ++i ) {
		const int index = jkx::BoardIndexMP( i, scroll, capacity, mine );
		if ( index < 0 || index >= count ) {
			break;
		}
		const jkxScoreRow &row	 = rows[ index ];
		const int		   group = row.spectator || row.ping < 0 ? -1 : teams ? row.team : 0;
		if ( jkx::BoardBreakMP( i, capacity, previous, group ) ) {
			y += 16;
		}
		const idStr key	   = va( "row%d_", i );
		int			length = 0;
		if ( previous != group && teams && group >= 0 && i < capacity ) {
			length = 1;
			while ( i + length < capacity && index + length < count && rows[ index + length ].team == group ) {
				++length;
			}
		}
		previous = group;
		status->SetStateInt( key + "y", y );
		status->SetStateInt( key + "teamRows", length );
		status->SetStateBool( key + "red", RedTeam( group ) );
		status->SetStateBool( key + "local", index == mine );
		BoardMarkerMP( *status, key, row, y, line == 25 );
		PublishNameRunsMP( *status, key, row.name );
		const bool	connecting = row.ping < 0 && academy;
		const char *score = connecting ? "-"
							: duel ? ( row.losses < 0 ? va( "%d/-", row.wins ) : va( "%d/%d", row.wins, row.losses ) )
							: row.spectator ? common->GetLocalizedString( "#str_981206" )
											: va( "%d", row.score );
		status->SetStateString( key + "score", score );
		status->SetStateFloat( key + "scoreSize", scoreFace.Fit( score, 64, scoreSize ) );
		status->SetStateString( key + "ping", connecting ? "-" : va( "%d", row.ping ) );
		status->SetStateString( key + "time", connecting ? "-" : va( "%d", row.minutes ) );
		++shown;
		y += line;
	}
	status->SetStateInt( "shown", shown );
	renderSystem->SetColor( colorWhite );
	status->StateChanged( gameLocal.realClientTime );
	status->Redraw( gameLocal.realClientTime );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
