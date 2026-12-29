// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../gamesys/ViewOverlay.h"
#include "../../../Weapon.h"
#include "../../hud/ClassicHud.h"
#include "../../sp/camera/Interface.h"
#include "../../sp/hud/Notice.h"
#include "../../mp/hud/ClassicHud.h"
#include "../../mp/Player.h"
#include "../../mp/hud/HudState.h"
#include "../../../vehicle/Vehicle.h"
#include "../../hud/ForceSelector.h"
#include "../../hud/Meter.inl"
#include "../../hud/Selector.h"
#include "../../hud/Menu.h"

// Outcast SP and MP use the same dial geometry. CG_DrawHUD uses the
// lefthud/righthud rectangles in ui/hud.menu. Campaign Force and inventory
// strips draw later, with pickup notices, while arena selectors draw here.

static void PublishDialLayoutJK2( idUserInterface &gui, idPlayer &player, bool framing, bool datapad ) {
	gui.SetStateBool( "framing", framing );
	gui.SetStateBool( "datapad", datapad );
	gui.SetStateBool( "arena", gameLocal.isMultiplayer );
	const idVec4 tint = jkx::MeterTint( player );
	gui.SetStateFloat( "tintR", tint.x );
	gui.SetStateFloat( "tintG", tint.y );
	gui.SetStateFloat( "tintB", tint.z );
}

static void PaintDialsJK2( idUserInterface &gui ) {
	renderSystem->SetColor( colorWhite );
	gui.StateChanged( gameLocal.realClientTime );
	gui.Redraw( gameLocal.realClientTime );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( colorWhite );
}

static void DrawDialFrameJK2( idPlayer &player, const idVec4 &origin, bool open, bool force, bool inventory,
							  float fraction ) {
	idUserInterface *gui = jkx::StatusDocument( jkx::STATUS_OUTCAST );
	if ( !gui ) {
		return;
	}
	PublishDialLayoutJK2( *gui, player, true, false );
	gui->SetStateFloat( "selectorX", origin.x );
	gui->SetStateFloat( "selectorY", origin.y );
	gui->SetStateInt( "travel", int( 8 * fraction ) );
	gui->SetStateInt( "stripHeight", int( 60 * fraction ) );
	gui->SetStateInt( "stripPage", inventory ? 2 : force ? 3 : 1 );
	gui->SetStateBool( "stripOpen", open );
	PaintDialsJK2( *gui );
}

static void DrawStatusJK2( idPlayer &player, bool mp, bool datapad ) {
	idUserInterface *gui = jkx::StatusDocument( jkx::STATUS_OUTCAST );
	if ( !gui ) {
		return;
	}
	PublishDialLayoutJK2( *gui, player, false, datapad );
	gui->SetStateInt( "padPage", datapad ? player.objectiveSystem->GetStateInt( "datapad_page" ) : 0 );
	// The arena display context calls Menu_Reset without loading the
	// campaign list, then CG_DrawHUD takes its bottom-corner fallback.
	const idDict *menu	= mp ? NULL : gameLocal.FindEntityDefDict( "outcast_classic", false );
	const idVec4  left	= menu ? menu->GetVec4( "lefthud", "0 400 80 80" ) : idVec4( 0, 400, 80, 80 );
	const idVec4  right = menu ? menu->GetVec4( "righthud", "560 400 80 80" ) : idVec4( 560, 400, 80, 80 );
	gui->SetStateFloat( "leftX", left.x );
	gui->SetStateFloat( "leftY", left.y );
	gui->SetStateFloat( "rightX", right.x );
	gui->SetStateFloat( "rightY", right.y );
	const int maximum = Max( 1, player.inventory.maxHealth );
	gui->SetStateInt( "health", player.health );
	gui->SetStateInt( "armor", player.inventory.armor );
	gui->SetStateFloat( "healthLevel", float( mp ? Min( maximum, player.health ) : player.health ) / maximum );
	gui->SetStateFloat( "armorLevel", float( mp ? Min( maximum, player.inventory.armor ) : player.inventory.armor ) /
										  Max( 1, maximum / 2 ) );
	gui->SetStateBool( "armorTic",
					   mp && jkx::ArmorTic( gameLocal.time, player.inventory.armor, maximum, false,
											player.classicSelector.armorFlashTime, player.classicSelector.armorLit ) );
	gui->SetStateBool( "armorFlash", mp && player.inventory.armor > 0 &&
										 player.inventory.armor < player.inventory.maxHealth / 4 &&
										 ( gameLocal.time / 400 ) % 2 );
	float force = -1;
	if ( mp && player.IsType( jkxMultiplayerPlayer::Type ) ) {
		const jkxHudState state( *static_cast<const jkxMultiplayerPlayer *>( &player ) );
		force = float( state.energy ) / JK2_FORCE_MAX_ENERGY;
	} else {
		bool known = player.spawnArgs.GetInt( "force_jump_level" ) > 0 ||
					 player.spawnArgs.GetInt( "saber_offense" ) > 0 || player.spawnArgs.GetInt( "saber_defense" ) > 0 ||
					 player.spawnArgs.GetInt( "saber_throw" ) > 0;
		for ( const jk2ForceBinding_t &binding : JK2_FORCE_BINDINGS ) {
			known = known || player.spawnArgs.GetInt( binding.powerLevelKey ) > 0;
		}
		if ( known ) {
			force = float( GetForcePower( player.spawnArgs ) ) / JK2_FORCE_MAX_ENERGY;
		}
	}
	gui->SetStateFloat( "power", force );
	gui->SetStateFloat( "powerGlow", force > 1 ? jkx::ForceGlow( idMath::Sin( gameLocal.time * .005f ), force ) : 1 );
	int icon   = -1;
	int rounds = -1;
	if ( player.weapon ) {
		const char *name = player.weapon->spawnArgs.GetString( "classname" );
		if ( !idStr::Icmp( name, "weapon_saber" ) ) {
			const int style = player.IsType( jkxMultiplayerPlayer::Type )
								  ? static_cast<const jkxMultiplayerPlayer &>( player ).SaberDrawStyle( )
								  : cvarSystem->GetCVarInteger( "saberStyle" );
			icon			= jkx::MeterStyle( style, false, mp );
		} else if ( mp || idStr::Icmp( name, "weapon_baton" ) ) {
			rounds = mp && !idStr::Icmp( name, "weapon_baton" ) ? 0 : player.weapon->TotalAmmoCount( );
		}
	}
	gui->SetStateInt( "style", icon );
	gui->SetStateInt( "ammo", rounds );
	if ( rounds >= 0 ) {
		const idVec4 orange( 1, .658f, .062f, 1 );
		const idVec4 color = mp ? orange : jkx::CampaignAmmoColor( player, rounds, orange );
		gui->SetStateFloat( "ammoR", color.x );
		gui->SetStateFloat( "ammoG", color.y );
		gui->SetStateFloat( "ammoB", color.z );
		gui->SetStateFloat( "ammoLevel", rounds ? float( rounds ) / jkx::MeterCapacity( player ) : 0 );
	}
	const bool lit =
		!mp && jkx::MessageLitJK2SP( datapad, player.health > 0, player.spawnArgs.GetBool( "pending_objective_notice" ),
									 gameLocal.time );
	if ( !mp && player.objectiveSystem ) {
		if ( lit && !player.objectiveSystem->GetStateBool( "message_lit" ) ) {
			player.StartSoundShader( declManager->FindSound( "sound/jk2/interface/update" ), SND_CHANNEL_ANY, 0, false,
									 NULL );
		}
		player.objectiveSystem->SetStateBool( "message_lit", lit );
	}
	gui->SetStateBool( "messageLit", lit );
	PaintDialsJK2( *gui );
}

// The installed JK2 loadout supplies both the slot order and its weapon icons.
static void ClassicSelection( idPlayer &player, int selected, bool selectingForce ) {
	idStaticList<const char *, MAX_WEAPONS> icons;
	int										center = -1;
	int										selectedPower = -1;
	if ( selectingForce && player.IsType( jkxMultiplayerPlayer::Type ) ) {
		const jkxMultiplayerPlayer &arena = static_cast<const jkxMultiplayerPlayer &>( player );
		for ( int power : jkx::forceOrder::arena ) {
			const jk2ForceBinding_t &binding = jkx::ForceBinding( power );
			if ( arena.ForceRank( binding.powerLevelKey ) <= 0 ) {
				continue;
			}
			if ( !idStr::Icmp( jkx::SelectedForcePower( player ), binding.name ) ) {
				center		  = icons.Num( );
				selectedPower = power;
			}
			icons.Append( jkx::ForceIcon( power ) );
		}
	} else if ( selectingForce ) {
		static const char *const iconsByPower[] = { "heal", "speed", "push", "pull", "telepathy", "grip", "l1" };
		for ( int i = 0; i < JK2_SELECTABLE_FORCE_COUNT; ++i ) {
			if ( player.spawnArgs.GetInt( JK2_FORCE_BINDINGS[ i ].powerLevelKey ) > 0 ) {
				if ( !idStr::Icmp( jkx::SelectedForcePower( player ), JK2_FORCE_BINDINGS[ i ].name ) ) {
					center = icons.Num( );
				}
				icons.Append( iconsByPower[ i ] );
			}
		}
	} else {
		for ( int i = 0; i < MAX_WEAPONS; ++i ) {
			if ( ( player.inventory.weapons & ( 1u << i ) ) == 0 ) {
				continue;
			}
			const idDeclEntityDef *def = player.GetWeaponDef( i );
			if ( def == NULL ) {
				continue;
			}
			const char *icon =
				jkxClassicHud::WeaponHudIcon( def->dict, !jkxClassicHud::WeaponIconAvailable( player, i ) );
			if ( !icon[ 0 ] ) {
				continue;
			}
			if ( selected == i ) {
				center = icons.Num( );
			}
			icons.Append( icon );
		}
	}
	if ( center < 0 ) {
		return;
	}
	if ( !gameLocal.isMultiplayer && selectingForce && player.hud ) {
		player.hud->SetStateInt( "pickup_until", 0 );
	}
	const int visible = Min( 6, icons.Num( ) - 1 );
	const int left	  = visible / 2;
	jkx::selectorIcons_t row;
	for ( int offset = -left; offset <= visible - left; ++offset ) {
		const char *icon = icons[ ( center + offset + icons.Num( ) ) % icons.Num( ) ];
		row.Set( offset, selectingForce
							 ? va( selectedPower >= 0 ? "jk2/classic/f_icon_%s" : "jk2/classic/force_%s", icon )
							 : icon );
	}
	if ( selectingForce ) {
		const int power =
			selectedPower >= 0 ? selectedPower : jkx::SelectedForceMP( jkx::SelectedForcePower( player ) );
		row.Present( power >= 0 ? jkxClassicMatchHud::ForceLabelMP( false, power ) : "", true, false );
		return;
	}
	const idDeclEntityDef *def	   = player.GetWeaponDef( selected );
	const idDict		  *strings = gameLocal.FindEntityDefDict( "classic_datapad_text", false );
	if ( strings && def ) {
		for ( const classicWeaponEntry_t &entry : classicWeapons ) {
			if ( !idStr::Icmp( def->GetName( ), entry.weapon ) ) {
				row.Present( common->GetLocalizedString( strings->GetString( entry.title ) ), false, false );
				return;
			}
		}
	}
	row.Present( "", false, false );
}

// The selector spans the gap between the two independently anchored HUD dials.
static void DrawClassicSelector( idPlayer &player, int selected, int switchTime ) {
	const int travelTime = 130;
	const int forceEnd	 = player.classicSelector.forceEndTime;
	const int weaponEnd	 = switchTime > 0 ? switchTime - WEAPON_SWITCH_DELAY + CLASSIC_SELECTOR_HOLD_TIME : 0;
	const jkx::selector_t selection( weaponEnd, player.classicSelector.itemEndTime, forceEnd );
	const int			  end		  = selection.end;
	const bool			  force		  = selection.force;
	const int			  now		  = gameLocal.time;
	const int			  previousEnd = player.classicSelector.endTime;
	if ( end != previousEnd ) {
		const int start = end - CLASSIC_SELECTOR_HOLD_TIME;
		if ( !previousEnd || start >= previousEnd || end < previousEnd ) {
			player.classicSelector.openTime = start;
		}
		player.classicSelector.endTime = end;
	}
	const bool	open	 = selection.Visible( now );
	const float opening	 = float( now - player.classicSelector.openTime ) / travelTime;
	const float closing	 = 1.0f - float( now - end ) / travelTime;
	const float fraction = end > 0 ? idMath::ClampFloat( 0, 1, open ? opening : closing ) : 0.0f;
	renderSystem->SetColor( colorWhite );
	const idDict *menu		 = gameLocal.isMultiplayer ? NULL : gameLocal.FindEntityDefDict( "outcast_classic", false );
	const bool	  background = !jkxClassicHud::HideStatus( player ) &&
							   ( gameLocal.isMultiplayer || ( menu && menu->FindKey( "iconbackground" ) ) );
	const idVec4  origin	 = menu ? menu->GetVec4( "iconbackground" ) : idVec4( 30, 410, 0, 0 );
	if ( background ) {
		DrawDialFrameJK2( player, origin, open, force, selection.inventory, fraction );
	}
	if ( !gameLocal.isMultiplayer && ( !menu || !menu->FindKey( jkx::SelectorMenu( force, selection.inventory ) ) ) ) {
		return;
	}
	if ( open && !selection.inventory && ( gameLocal.isMultiplayer || !force ) ) {
		ClassicSelection( player, selected, force );
	}
}

#include "../../jk2sp/hud/Strip.inl"

void jkxClassicHud::DrawHUDJK2( idPlayer &player, int selected, int switchTime, bool datapad, const idEntity *boss ) {
	idUserInterface *playerHud = player.IsInVehicle( ) ? player.hud : player.GetHud( );
	// Spectators supply their own GUI to DrawHUD. The followed actor owns
	// the meters but has no local GUI or campaign pickup notices.
	if ( !playerHud && !gameLocal.isMultiplayer ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const bool mp = MultiplayerActive( );
	if ( !datapad && ( !mp || &player == gameLocal.GetLocalPlayer( ) ) ) {
		DrawClassicSelector( player, selected, switchTime );
	}
	if ( mp ) {
		jkxClassicMatchHud::DrawPlayer(
			player, switchTime > 0 ? switchTime - WEAPON_SWITCH_DELAY + CLASSIC_SELECTOR_HOLD_TIME : 0 );
		jkxClassicMatchHud::DrawBeforeStatsMP( player );
	}
	renderSystem->SetColor( colorWhite );
	// CG_DrawStats does not own the selector, pickups or battery notice.
	if ( datapad || !jkxClassicHud::HideStatus( player ) ) {
		DrawStatusJK2( player, mp, datapad );
		if ( datapad ) {
			renderSystem->SetUseUIViewportFor2D( viewport );
			return;
		}
		if ( mp ) {
			// UI_DrawScaledProportionalString centers UI_RIGHT at 640-124.
			const float scale  = idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
			const float aspect = float( SCREEN_WIDTH ) * Max( 1, renderSystem->GetScreenHeight( ) ) /
								 ( float( SCREEN_HEIGHT ) * Max( 1, renderSystem->GetScreenWidth( ) ) );
			const idStr score =
				va( "%s: %d", common->GetLocalizedString( "#str_981195" ), gameLocal.mpGame.GetScore( &player ) );
			jkxClassicMatchHud::Proportional( score, SCREEN_WIDTH - 124 * scale * aspect, SCREEN_HEIGHT - 23 * scale,
											  88 * scale * aspect, colorWhite, .7f, true, false, true );
		}
		if ( playerHud && boss != NULL && boss->health > 0 ) {
			DrawClassicHealthMeter( boss->health, playerHud->GetStateInt( "boss_maxhealth" ), true );
		}
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
