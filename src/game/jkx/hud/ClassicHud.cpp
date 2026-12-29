// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Weapon.h"
#include "ClassicHud.h"
#include "Menu.h"
#include "Layers.h"
#include "Text.h"
#include "CampaignClock.h"
#include "PowerIcons.h"
#include "../gamesys/ViewOverlay.h"
#include "../sp/hud/Datapad.h"
#include "../mp/hud/ClassicHud.h"
#include "../weapon/ArsenalPickupPolicy.h"
#include "../weapon/WeaponFire.h"
#include "../mp/Charge.h"
#include "../sp/WeaponData.h"
#include "../sp/WeaponSelection.h"
static idCVar cg_hudStyle( "cg_hudStyle", "classic", CVAR_GAME | CVAR_ARCHIVE, "Jedi gameplay HUD: classic or stock" );

static idCVar cg_missionInfoFlashTime( "cg_missionInfoFlashTime", "10000", CVAR_GAME | CVAR_INTEGER,
									   "Datapad update duration in milliseconds" );

static idCVar cg_drawTimer( "cg_drawTimer", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
							"Show elapsed level or match time on the Classic HUD" );

void jkxClassicHud::LoadHud( const idCmdArgs & ) {
	const char *command = jkx::HudReloadCommand( gameLocal.GameVariant( ) );
	if ( command && gameLocal.GetLocalPlayer( ) ) {
		// Native reloadFile brackets file loading and forces a reparse.
		// Consumers resolve the declaration again on each draw.
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, command );
	}
}

// Raven interleaves these layers with the reticle, selectors and other HUDs.
// Select only this pass so earlier layers never repaint over a later one.
static void PaintCampaignStatus( idUserInterface *status, const char *phase ) {
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	status->SetStateString( "phase", phase );
	status->StateChanged( gameLocal.realClientTime );
	status->Redraw( gameLocal.realClientTime );
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}

void jkxClassicHud::DrawCampaignClock( ) {
	if ( gameLocal.isMultiplayer || !cg_drawTimer.GetInteger( ) || !ClassicHudActive( ) ) {
		return;
	}
	if ( idUserInterface *status = jkx::StatusDocument( jkx::STATUS_CAMPAIGN ) ) {
		const jkx::campaignClock_t clock( gameLocal.time );
		status->SetStateString( "clockText", va( "%d:%02d", clock.minutes, clock.seconds ) );
		PaintCampaignStatus( status, "clock" );
	}
}

#include "Status.inl"

void jkxClassicHud::DrawAmmoWarning( ) {
	if ( idUserInterface *status = jkx::StatusDocument( jkx::STATUS_CAMPAIGN ) ) {
		PaintCampaignStatus( status, "warning" );
	}
}

bool jkxClassicHud::WeaponIconAvailable( const idPlayer &player, int slot ) {
	if ( slot < 0 || slot >= MAX_WEAPONS ) {
		return false;
	}
	const idStr name = player.spawnArgs.GetString( va( "def_weapon%d", slot ) );
	if ( name.IsEmpty( ) ) {
		return false;
	}
	const int  ammo	   = WeaponAmmo( player, slot, name.c_str( ) );
	const bool academy = player.GetGameTitle( ) == jkx::GAME_JK3;
	if ( gameLocal.isMultiplayer ) {
		const jkx::weapon_t weapon = jkx::ArenaWeapon( slot, academy );
		return jkx::WeaponCheck( ammo, jkx::ShotCost( weapon, false, academy ),
								 jkx::ShotCost( weapon, true, academy ) );
	}
	const jkx::weapon_t weapon = jkxWeaponFire::FromDefinition( name.c_str( ) );
	const idDict	   *data   = jkx::WeaponDataSP( jkx::GameVariant( player.GetGameTitle( ), false ), weapon );
	// Follow OpenJK's corrected Outcast reserve comparison as well as Academy's.
	if ( !data || weapon == jkx::weapon_t::WP_SABER || weapon == jkx::weapon_t::WP_STUN_BATON ) {
		return true;
	}
	return jkx::WeaponCheck( ammo, data->GetInt( "source_energypershot" ), data->GetInt( "source_altenergypershot" ) );
}

int jkxClassicHud::MissionInfoFlashTime( ) {
	return Max( 0, cg_missionInfoFlashTime.GetInteger( ) );
}

void jkxClassicHud::ClassicPic( float x, float y, float width, float height, const char *material, bool centered,
								bool datapad, bool topAligned ) {
	const float hudScale	= idMath::ClampFloat( 0.5f, 2.0f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
	const float scale		= hudScale * float( SCREEN_WIDTH ) * Max( 1, renderSystem->GetScreenHeight( ) ) /
							  ( float( SCREEN_HEIGHT ) * Max( 1, renderSystem->GetScreenWidth( ) ) );
	const float anchor		= centered ? SCREEN_WIDTH * 0.5f : ( x >= SCREEN_WIDTH * 0.5f ? SCREEN_WIDTH : 0.0f );
	const float screenX		= datapad ? x + ( x < 320 ? 34 : -34 ) : anchor + ( x - anchor ) * scale;
	const float widthScale	= datapad ? 1.0f : scale;
	const float heightScale = datapad ? 1.0f : hudScale;
	const float screenY =
		datapad ? y - 114 : ( topAligned ? y * hudScale : SCREEN_HEIGHT + ( y - SCREEN_HEIGHT ) * hudScale );
	renderSystem->DrawStretchPic( screenX + Min( width, 0.0f ) * widthScale,
								  screenY + Min( height, 0.0f ) * heightScale, idMath::Fabs( width ) * widthScale,
								  idMath::Fabs( height ) * heightScale, width < 0 ? 1 : 0, height < 0 ? 1 : 0,
								  width < 0 ? 0 : 1, height < 0 ? 0 : 1, declManager->FindMaterial( material ) );
}

const char *jkxClassicHud::WeaponHudIcon( const idDict &definition, bool empty ) {
	const char *name = definition.GetString( "classname" );
	if ( !idStr::Icmp( name, "weapon_blaster" ) ) {
		name = "weapon_e11";
	}
	if ( empty ) {
		// The selector retains each pointer while it assembles the whole strip.
		static const char *const depleted[] = { NULL,
												"jk2/classic/w_icon_briar_na",
												"jk2/classic/w_icon_blaster_na",
												"jk2/classic/w_icon_disruptor_na",
												"jk2/classic/w_icon_bowcaster_na",
												"jk2/classic/w_icon_repeater_na",
												"jk2/classic/w_icon_demp2_na",
												"jk2/classic/w_icon_flechette_na",
												"jk2/classic/w_icon_merrsonn_na",
												"jk2/classic/w_icon_thermal_na",
												"jk2/classic/w_icon_tripmine_na",
												"jk2/classic/w_icon_detpack_na",
												"jk2/classic/w_icon_stunbaton_na" };
		static_assert( sizeof( depleted ) / sizeof( depleted[ 0 ] ) ==
					   sizeof( classicWeapons ) / sizeof( classicWeapons[ 0 ] ) );
		for ( int i = 0; i < int( sizeof( depleted ) / sizeof( depleted[ 0 ] ) ); ++i ) {
			if ( depleted[ i ] && !idStr::Icmp( name, classicWeapons[ i ].weapon ) ) {
				return depleted[ i ];
			}
		}
	}
	if ( idStr::Icmp( name, "weapon_e11" ) == 0 ) {
		return "textures/jk2/e11_icon";
	}
	if ( idStr::Icmp( name, "weapon_saber" ) == 0 ) {
		return "textures/jk2/saber_icon";
	}
	if ( idStr::Icmp( name, "weapon_baton" ) == 0 ) {
		return "textures/jk2/baton_icon";
	}
	return definition.GetString( "inv_icon" );
}

bool jkxClassicHud::ClassicHudActive( ) {
	return ( gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET || gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP ||
			 gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) &&
		   idStr::Icmp( cg_hudStyle.GetString( ), "classic" ) == 0;
}

static idCVar cg_draw2D( "cg_draw2D", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER, "Draw Classic gameplay overlays" );

bool jkxClassicHud::Hide2D( ) {
	return jkx::Hide2D( ClassicHudActive( ), cg_draw2D.GetInteger( ) );
}

bool jkxClassicHud::HideStatus( const idPlayer &player ) {
	// Both SP versions skip CG_DrawStats during zoom. The selection strip
	// and pickup feed live outside that test in CG_Draw2D.
	return !cvarSystem->GetCVarInteger( "cg_drawStatus" ) ||
		   ( !gameLocal.isMultiplayer &&
			 ( player.spawnArgs.GetBool( "binoculars_active" ) || player.spawnArgs.GetBool( "goggles_active" ) ||
			   player.spawnArgs.GetBool( "disruptor_zoom" ) ) );
}

bool jkxClassicHud::MultiplayerActive( ) {
	return gameLocal.isMultiplayer && ClassicHudActive( );
}

#include "../sp/hud/Notice.inl"

#include "../sp/hud/Result.inl"

// SingleView begins each campaign pass before drawing the mask. Only
// a normal status pass through DrawHUD admits its post-reticle layers.
static bool campaignStatusDrawn;
static bool campaignUseHint;

void jkxClassicHud::QueueUseHint( ) {
	campaignUseHint = true;
}

void jkxClassicHud::BeginCampaignHud( const idPlayer &player, bool indicators ) {
	campaignStatusDrawn = false;
	campaignUseHint		= false;
	if ( !indicators ) {
		return;
	}
	const bool academy = gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
	// Raven fades the battery only during the last second of a recharge notice.
	const int battery = player.spawnArgs.GetInt( "battery_charge_until" ) - gameLocal.time;
	if ( battery > 0 ) {
		if ( idUserInterface *status = jkx::StatusDocument( jkx::STATUS_CAMPAIGN ) ) {
			status->SetStateFloat( "chargeAlpha", Min( 1.0f, battery / 1000.0f ) );
			status->SetStateString( "battery",
									academy ? "q4-decl/jk3/classic/battery" : "q4-decl/jk2/classic/battery" );
			PaintCampaignStatus( status, "indicators" );
		}
	}
	// The Academy campaign disables the duration row. Only Rage recovery
	// survives CG_DrawActivePowers, independently of the status dials.
	if ( academy && jkx::CampaignRecoveryIcon( gameLocal.time, player.spawnArgs.GetInt( "force_rage_recovery" ),
											   player.spawnArgs.GetBool( "binoculars_active" ) ||
												   player.spawnArgs.GetBool( "goggles_active" ) ||
												   player.spawnArgs.GetBool( "disruptor_zoom" ) ) ) {
		if ( idUserInterface *status = jkx::StatusDocument( jkx::STATUS_CAMPAIGN ) ) {
			PaintCampaignStatus( status, "recovery" );
		}
	}
}

void jkxClassicHud::DrawCampaignPickups( idPlayer &player ) {
	if ( !campaignStatusDrawn ) {
		return;
	}
	jkxClassicMatchHud::DrawRocketLock( player );
	idUserInterface *playerHud = player.IsInVehicle( ) ? player.hud : player.GetHud( );
	if ( !playerHud ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const bool academy = gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
	if ( academy ) {
		DrawStripJK3SP( player );
	} else {
		DrawStripJK2SP( player );
	}
	const float alpha = jkx::FadeColor( playerHud->State( ).GetInt( "pickup_until" ), gameLocal.time );
	const char *icon  = playerHud->State( ).GetString( "itemicon" );
	if ( alpha > 0 && icon[ 0 ] ) {
		if ( idUserInterface *status = jkx::StatusDocument( jkx::STATUS_CAMPAIGN ) ) {
			status->SetStateBool( "academy", academy );
			status->SetStateFloat( "pickupAlpha", alpha );
			status->SetStateString( "pickupImage", va( "q4-decl/%s", icon ) );
			PaintCampaignStatus( status, "pickup" );
		}
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}

void jkxClassicHud::DrawCampaignItems( idPlayer &player ) {
	DrawCampaignPickups( player );
	if ( campaignUseHint ) {
		if ( idUserInterface *status = jkx::StatusDocument( jkx::STATUS_CAMPAIGN ) ) {
			PaintCampaignStatus( status, "hint" );
		}
	}
}

void jkxClassicHud::DrawCampaignMessages( const idPlayer &player ) {
	if ( !campaignStatusDrawn ) {
		return;
	}
	if ( player.objectiveSystem ) {
		DrawObjectiveNoticeSP( player );
	}
	if ( gameLocal.CampaignTitle( ) == jkx::GAME_JK3 &&
		 player.spawnArgs.GetInt( "weaponPickupTextTime" ) > gameLocal.time ) {
		if ( idUserInterface *status = jkx::StatusDocument( jkx::STATUS_CAMPAIGN ) ) {
			status->SetStateString( "weaponName", player.spawnArgs.GetString( "cg_WeaponPickupText" ) );
			PaintCampaignStatus( status, "weapon" );
		}
	}
}

void jkxClassicHud::DrawClassicHud( idPlayer &player, int selected, int switchTime, bool datapad,
									const idEntity *boss ) {
	if ( !ClassicHudActive( ) ) {
		return;
	}
	if ( !gameLocal.isMultiplayer && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET &&
		 ( player.health <= 0 || player.spawnArgs.GetBool( "missionStatusShow" ) ) ) {
		jkx::DrawMissionFailureSP( player );
		return;
	}
	if ( selected > 0 ) {
		switchTime = Max( switchTime, player.classicSelector.spawnWeaponTime );
	}
	if ( MultiplayerActive( ) ) {
		if ( datapad ) {
			return;
		}
		if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
			DrawHUDJK3( player, selected, switchTime, NULL );
		} else {
			DrawHUDJK2( player, selected, switchTime, false, NULL );
		}
		return;
	}
	switchTime = jkx::WeaponStripTimeSP( gameLocal.time, switchTime, player.classicSelector.itemEndTime,
										 player.classicSelector.forceEndTime );
	campaignStatusDrawn = !datapad;
	if ( gameLocal.CampaignTitle( ) == jkx::GAME_JK3 ) {
		if ( datapad ) {
			jkxDatapad::DrawJK3( player );
			return;
		}
		DrawHUDJK3( player, selected, switchTime, boss );
	} else {
		DrawHUDJK2( player, selected, switchTime, datapad, boss );
	}
}

void jkxClassicHud::DrawClassicHealthMeter( int health, int maximum, bool topCenter, bool walker ) {
	if ( idUserInterface *status = jkx::StatusDocument( jkx::STATUS_CAMPAIGN ) ) {
		const bool academy = topCenter && gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
		status->SetStateString( "healthFrame", academy ? "textures/jk3/gfx/hud/health_frame.tga"
													   : "textures/jk2/gfx/hud/atst_health_frame.tga" );
		status->SetStateBool( "walker", walker );
		status->SetStateFloat( "health", idMath::ClampFloat( 0, 1, float( health ) / Max( 1, maximum ) ) );
		PaintCampaignStatus( status, topCenter ? "boss" : "mount" );
	}
}
