#include "../../Game_local.h"
#include "../gamesys/ViewOverlay.h"
#include "../../Weapon.h"
#include "ForceSelector.h"
#include "../jk3sp/weapon/SaberCombat.h"
#include "ClassicHud.h"
#include "../sp/camera/Interface.h"
#include "../vehicle/Mount.h"
#include "../mp/hud/ClassicHud.h"
#include "../mp/Player.h"
#include "../mp/hud/HudState.h"
#include "../weapon/ArsenalPickupPolicy.h"
#include "../weapon/WeaponFire.h"
#include "../sp/WeaponData.h"
#include "../sp/Inventory.h"

// Academy SP and MP consume the signed rectangles from ui/hud.menu.
static void DrawElement( const idDict &layout, const char *key, const char *material ) {
	const idVec4 rect = layout.GetVec4( key );
	jkxClassicHud::ClassicPic( rect.x, rect.y, rect.z, rect.w, material );
}

static void DrawAmount( const idDict &layout, const char *key, int value, const idVec4 &color ) {
	static const char *const digits[] = { "zero", "one", "two",	  "three", "four",
										  "five", "six", "seven", "eight", "nine" };
	const idVec4			 rect	  = layout.GetVec4( key );
	const idStr				 text	  = va( "%d", idMath::ClampInt( 0, 999, value ) );
	float					 x		  = rect.x + 2 + rect.z * ( 3 - text.Length( ) );
	renderSystem->SetColor( color );
	for ( int i = 0; i < text.Length( ); ++i ) {
		jkxClassicHud::ClassicPic( x, rect.y, rect.z, rect.w, va( "jk3/classic/t_%s", digits[ text[ i ] - '0' ] ) );
		x += rect.z + 1;
	}
}

static void DrawTics( const idDict &layout, const char *group, int value, int maximum, bool warning = false ) {
	const float level = 4.0f * value / Max( 1, maximum );
	for ( int i = 4; i > 0; --i ) {
		float alpha = idMath::ClampFloat( 0, 1, level - ( 4 - i ) );
		if ( alpha <= 0 ) {
			break;
		}
		if ( i == 4 && level < 1 && !idStr::Cmp( group, "armor" ) && ( gameLocal.time / 400 ) % 2 ) {
			continue;
		}
		if ( level > 4 && !idStr::Cmp( group, "force" ) ) {
			alpha = 0.75f + idMath::Sin( gameLocal.time * 0.005f ) * ( level - 4 ) * 0.0625f;
		}
		renderSystem->SetColor4( 1, warning ? 0 : 1, warning ? 0 : 1, alpha );
		DrawElement( layout, va( "%s_tic%d", group, i ), va( "jk3/classic/%s_tic_%d", group, i ) );
	}
}

static int SaberStyleIcon( int level ) {
	// CG_DrawSaberStyle groups Tavion with fast, dual and staff with medium.
	switch ( level ) {
		case 1:
		case 5:
			return 0;
		case 2:
		case 6:
		case 7:
			return 1;
		case 3:
		case 4:
			return 2;
		default:
			return -1;
	}
}

static void DrawAmmo( idPlayer &player, const idDict &layout, int style ) {
	if ( !player.weapon ) {
		return;
	}
	const char *name = player.weapon->spawnArgs.GetString( "classname" );
	if ( !idStr::Icmp( name, "weapon_saber" ) ) {
		const char *const styles[] = { "fast", "medium", "strong" };
		if ( style < 0 ) {
			return;
		}
		renderSystem->SetColor( colorWhite );
		DrawElement( layout, va( "saberstyle_%s", styles[ style ] ),
					 style == 1 ? "jk3/classic/saber_med" : va( "jk3/classic/saber_%s", styles[ style ] ) );
		return;
	}
	const int rounds = player.weapon->TotalAmmoCount( );
	if ( rounds < 0 || !idStr::Icmp( name, "weapon_baton" ) ) {
		return;
	}
	int maximum;
	if ( !player.weapon->ReserveKey( maximum ) ) {
		maximum = player.inventory.MaxAmmoForAmmoClass(
			&player, rvWeapon::GetAmmoNameForIndex( player.weapon->GetAmmoType( ) ) );
	}
	if ( player.classicSelector.lastAmmo >= 0 && rounds > player.classicSelector.lastAmmo ) {
		player.classicSelector.ammoFlashTime = gameLocal.time + 200;
	}
	player.classicSelector.lastAmmo = rounds;
	DrawTics( layout, "ammo", rounds, maximum );
	idVec4 color = layout.GetVec4( "color_ammoamount", "1 .658 .062 1" );
	if ( player.weapon->IsReloading( ) ) {
		color = colorLtGrey;
	} else if ( !rounds ) {
		color = colorRed;
	} else if ( player.classicSelector.ammoFlashTime > gameLocal.time ) {
		color = colorYellow;
	}
	DrawAmount( layout, "ammoamount", rounds, color );
}

int jkxClassicHud::WeaponAmmo( const idPlayer &player, int slot, const char *weapon ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( player.GetGameTitle( ), gameLocal.isMultiplayer );
	const idDict			*data	 = jkx::WeaponDataSP( variant, jkxWeaponFire::FromDefinition( weapon ) );
	if ( data ) {
		// The campaigns use the same weapons.h ammo_t order. The SDK owns
		// blaster and rocket ammunition, the other pools live on the actor.
		static const char *const keys[] = { "",
											"",
											"ammo_blaster",
											"ammo_powercell",
											"ammo_metal_bolts",
											"ammo_rocketlauncher",
											"ammo_emplaced",
											"ammo_thermal",
											"ammo_tripmine",
											"ammo_detpack" };
		const int				 pool	= data->GetInt( "source_ammotype" );
		if ( pool < 2 || pool >= int( sizeof( keys ) / sizeof( keys[ 0 ] ) ) ) {
			return -1;
		}
		if ( pool != 2 && pool != 5 ) {
			return player.spawnArgs.GetInt( keys[ pool ] );
		}
		const int index = player.inventory.AmmoIndexForAmmoClass( keys[ pool ] );
		return index > 0 && index < MAX_AMMO ? player.inventory.ammo[ index ] : 0;
	}
	if ( !idStr::Icmp( weapon, "weapon_saber" ) || !idStr::Icmp( weapon, "weapon_baton" ) ) {
		return -1;
	}
	const arsenalPickupPolicy_t *policy = ArsenalPickupPolicy( slot );
	if ( policy && *policy->ammoKey && !idStr::Icmp( policy->weapon, weapon ) ) {
		return player.spawnArgs.GetInt( policy->ammoKey );
	}
	const int index = player.inventory.AmmoIndexForWeaponClass( weapon );
	return index > 0 && index < MAX_AMMO ? player.inventory.ammo[ index ] : -1;
}

const char *jkxClassicHud::WeaponIconJK3( const char *weapon, bool empty ) {
	static const char *const names[] = {
		"lightsaber", "blaster_pistol", "blaster", "disruptor", "bowcaster", "repeater", "demp2",	  "flechette",
		"c_rifle",	  "merrsonn",		"thermal", "tripmine",	"detpack",	 "melee",	 "stunbaton", "briar" };
	static_assert( sizeof( names ) / sizeof( names[ 0 ] ) == sizeof( academyWeapons ) / sizeof( academyWeapons[ 0 ] ) );
	int i = 0;
	for ( const classicWeaponEntry_t &entry : academyWeapons ) {
		if ( !idStr::Icmp( weapon, entry.weapon ) ) {
			return va( "jk3/classic/w_icon_%s%s", names[ i ], empty && i != 0 ? "_na" : "" );
		}
		++i;
	}
	return "";
}

struct hudItem_t {
	const char *label;
	const char *icon;
	const char *command;
};

static const hudItem_t inventoryItems[] = { { "ITEM_BINOCULARS", "zoom", "use_electrobinoculars" },
											{ "ITEM_BACTA", "bacta", "use_bacta" },
											{ "ITEM_LA_GOGGLES", "goggles", "use_lightamp_goggles" },
											{ "ITEM_SENTRY_GUN", "sentrygun", "use_sentry" },
											{ "ITEM_SEEKER", "seeker", "use_seeker" } };
static constexpr int   itemCount		= sizeof( inventoryItems ) / sizeof( inventoryItems[ 0 ] );
static_assert( itemCount == CLASSIC_SP_ITEM_COUNT );

#include "../jk3mp/hud/Inventory.inl"

void jkxClassicHud::InventoryCommand( const idCmdArgs &args ) {
	if ( MultiplayerActive( ) && gameLocal.GetLocalPlayer( ) ) {
		if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
			CycleInvenJK3MP( *gameLocal.GetLocalPlayer( ), args.Argv( 0 ) );
		} else {
			jkxClassicMatchHud::InventoryCommand( *gameLocal.GetLocalPlayer( ), args.Argv( 0 ) );
		}
		return;
	}
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player || player->health <= 0 ||
		 jkx::CampaignTitle( player->GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ||
		 gameLocal.inCinematic || player->objectiveSystemOpen ) {
		return;
	}
	int &item = player->classicSelector.item;
	if ( !idStr::Icmp( args.Argv( 0 ), "invuse" ) ) {
		if ( jkx::UseSelectedItemSP( player->GetGameTitle( ) == jkx::GAME_JK3, item ) &&
			 jkx::HasHoldableSP( *player, item ) ) {
			cmdSystem->BufferCommandText( CMD_EXEC_INSERT, va( "%s\n", inventoryItems[ item ].command ) );
		}
		return;
	}
	// CG_NextInventory_f and CG_PrevInventory_f first open the selector.
	if ( player->classicSelector.itemEndTime > gameLocal.time ) {
		jkx::SelectHoldableSP( *player, !idStr::Icmp( args.Argv( 0 ), "invprev" ) ? -1 : 1 );
	}
	player->classicSelector.itemEndTime = gameLocal.time + CLASSIC_SELECTOR_HOLD_TIME;
}

static void DrawSelection( idPlayer &player, const idDict &layout, int selected, int switchTime ) {
	const int weaponEnd = switchTime > 0 ? switchTime - WEAPON_SWITCH_DELAY + CLASSIC_SELECTOR_HOLD_TIME : 0;
	const int end = Max( weaponEnd, Max( player.classicSelector.itemEndTime, player.classicSelector.forceEndTime ) );
	if ( end <= gameLocal.time ) {
		return;
	}
	const bool						 items = end == player.classicSelector.itemEndTime;
	const bool						 force = !items && end == player.classicSelector.forceEndTime;
	idStaticList<idStr, MAX_WEAPONS> icons;
	int								 center = -1;
	const char						*label	= NULL;
	const bool						 mpItems = items && player.IsType( jkxMultiplayerPlayer::Type );
	const char						*forceLabel = NULL;
	if ( mpItems ) {
		const jkxHudState state( static_cast<const jkxMultiplayerPlayer &>( player ) );
		for ( const academyHoldable_t &item : academyHoldables ) {
			if ( !( state.*item.owned ) ) {
				continue;
			}
			if ( player.classicSelector.item == item.tag ) {
				center = icons.Num( );
				label  = item.label;
			}
			icons.Append( va( "jk3/classic/i_icon_%s", item.icon ) );
		}
	} else if ( items ) {
		for ( int slot = 0; slot < itemCount; ++slot ) {
			const int i = jkx::InventorySlotSP( slot );
			if ( !jkx::HasHoldableSP( player, i ) ) {
				continue;
			}
			if ( i == player.classicSelector.item ) {
				center = icons.Num( );
				label  = inventoryItems[ i ].label;
			}
			icons.Append( va( "jk3/classic/i_icon_%s", inventoryItems[ i ].icon ) );
		}
	} else if ( force ) {
		const jkxMultiplayerPlayer *arena =
			player.IsType( jkxMultiplayerPlayer::Type ) ? static_cast<const jkxMultiplayerPlayer *>( &player ) : NULL;
		const jkx::forceOrder_t order = jkx::ForceOrder( gameLocal.GameVariant( ) );
		for ( int i = 0; i < order.count; ++i ) {
			const int				 power	 = order.powers[ i ];
			const jk2ForceBinding_t &binding = jkx::ForceBinding( power );
			const int				 level =
				arena ? arena->ForceRank( binding.powerLevelKey ) : player.spawnArgs.GetInt( binding.powerLevelKey );
			if ( level <= 0 ) {
				continue;
			}
			if ( !idStr::Icmp( jkx::SelectedForcePower( player ), binding.name ) ) {
				center = icons.Num( );
				static const char *const campaignLabels[] = { "HEAL2", "JUMP2",		 "SPEED2", "PUSH2",
															  "PULL2", "MINDTRICK2", "GRIP2",  "LIGHTNING2" };
				if ( arena ) {
					forceLabel = jkxClassicMatchHud::ForceLabelMP( true, power );
				} else if ( power <= jkx::forceLoadout_t::Lightning ) {
					label = campaignLabels[ power ];
				} else {
					forceLabel = common->GetLocalizedString( va( "#str_%d", 91200300 + power ) );
				}
			}
			icons.Append( va( "jk3/classic/f_icon_%s", jkx::ForceIcon( power ) ) );
		}
	} else {
		for ( const classicWeaponEntry_t &entry : academyWeapons ) {
			const int slot = player.GetWeaponIndex( entry.weapon );
			if ( slot < 0 || slot >= MAX_WEAPONS || !( player.inventory.weapons & ( 1u << slot ) ) ) {
				continue;
			}
			const idDeclEntityDef *def = player.GetWeaponDef( slot );
			if ( !def || idStr::Icmp( def->GetName( ), entry.weapon ) ) {
				continue;
			}
			if ( selected == slot ) {
				center = icons.Num( );
				label  = entry.title;
			}
			icons.Append(
				jkxClassicHud::WeaponIconJK3( entry.weapon, !jkxClassicHud::WeaponIconAvailable( player, slot ) ) );
		}
	}
	if ( center < 0 ) {
		return;
	}
	if ( end != player.classicSelector.endTime ) {
		player.classicSelector.endTime = end;
		if ( mpItems && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_MP_ITEM tag=%d icon=%s count=%d\n", player.classicSelector.item,
							  icons[ center ].c_str( ), icons.Num( ) );
		}
		player.StartSoundShader( declManager->FindSound( force || items ? "jk3/hud_select" : "jk3/hud_change" ),
								 SND_CHANNEL_ITEM, 0, false, NULL );
	}
	if ( forceLabel && !gameLocal.isMultiplayer && player.objectiveSystem ) {
		player.objectiveSystem->SetStateString( "selector_weapon_name", forceLabel );
	} else if ( !mpItems && player.objectiveSystem && label ) {
		player.objectiveSystem->SetStateString( "selector_weapon_name",
												common->GetLocalizedString( layout.GetString( label ) ) );
	}
	const int others = Min( 6, icons.Num( ) - 1 );
	const int left	 = others / 2;
	const int size	 = force ? 30 : 40;
	const int pad	 = items ? 16 : 12;
	for ( int offset = -left; offset <= others - left; ++offset ) {
		const int width = offset ? size : size * 2;
		const int x		= 320 + offset * ( size + pad ) +
						  ( offset > 0	 ? size / 2
							: offset < 0 ? -size / 2
										 : 0 ) -
						  width / 2;
		renderSystem->SetColor( colorWhite );
		jkxClassicHud::ClassicPic( x, 440 - width / 2, width, width,
								   icons[ ( center + offset + icons.Num( ) ) % icons.Num( ) ], true );
	}
	if ( forceLabel && gameLocal.isMultiplayer ) {
		jkxClassicMatchHud::Text( forceLabel, 320, 455, 260, idVec4( .312f, .75f, .621f, 1.f ) );
	} else if ( mpItems ) {
		const char *localized = layout.GetString( label );
		if ( !*localized ) {
			const idDict *holdables = gameLocal.FindEntityDefDict( "academy_holdable_labels", false );
			if ( holdables ) {
				localized = holdables->GetString( label );
			}
		}
		jkxClassicMatchHud::Text( common->GetLocalizedString( localized ), 320, 455, 260,
								  idVec4( .312f, .75f, .621f, 1.f ) );
	}
}

void jkxClassicHud::DrawHUDJK3( idPlayer &player, int selected, int switchTime, const idEntity *boss ) {
	idUserInterface *playerHud = player.IsInVehicle( ) ? player.hud : player.GetHud( );
	if ( !playerHud ) {
		return;
	}
	const idDict *layout = gameLocal.FindEntityDefDict( "academy_classic", false );
	if ( !layout ) {
		return;
	}
	bool known;
	int	 force;
	int	 style;
	if ( player.IsType( jkxMultiplayerPlayer::Type ) ) {
		const jkxMultiplayerPlayer &view = static_cast<const jkxMultiplayerPlayer &>( player );
		const jkxHudState			snapshot( view );
		known = view.HasForcePowersJK3MP( );
		force = snapshot.energy;
		style = SaberStyleIcon( snapshot.style );
		if ( snapshot.zoom ) {
			return;
		}
	} else {
		known = player.spawnArgs.GetInt( "saber_offense" ) > 0 || player.spawnArgs.GetInt( "saber_defense" ) > 0 ||
				player.spawnArgs.GetInt( "saber_throw" ) > 0;
		known = known || player.spawnArgs.GetInt( "force_jump_level" ) > 0;
		for ( int power : jkx::forceOrder::academy ) {
			if ( player.spawnArgs.GetInt( jkx::ForceBinding( power ).powerLevelKey ) > 0 ) {
				known = true;
				break;
			}
		}
		force = GetForcePower( player.spawnArgs );
		style = SaberStyleIcon( jkx::SaberStyleJK3( player ) );
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( colorWhite );
	if ( !jkxClassicHud::HideStatus( player ) ) {
		DrawElement( *layout, "lefthud", "jk3/classic/hudleft" );
		DrawElement( *layout, "righthud", "jk3/classic/hudleft" );
		DrawTics( *layout, "health", player.health, player.inventory.maxHealth );
		DrawTics( *layout, "armor", player.inventory.armor, player.inventory.maxHealth );
		DrawAmount( *layout, "healthamount", player.health,
					layout->GetVec4( "color_healthamount", ".835 .015 .015 1" ) );
		DrawAmount( *layout, "armoramount", player.inventory.armor,
					layout->GetVec4( "color_armoramount", "0 .613 .097 1" ) );
		if ( known ) {
			const bool warning = player.classicSelector.forceFlashTime > gameLocal.time &&
								 ( ( player.classicSelector.forceFlashTime - gameLocal.time ) / 400 ) % 2 == 0;
			DrawTics( *layout, "force", force, JK2_FORCE_MAX_ENERGY, warning );
			DrawAmount( *layout, "forceamount", force,
						warning ? colorRed : layout->GetVec4( "color_forceamount", ".359 .524 .722 1" ) );
		}
		if ( gameLocal.isMultiplayer && !rvDuelGameState::PowerDuel( ) ) {
			// ui/hud.menu score_line is relative to the signed righthud frame.
			const idVec4 frame	= layout->GetVec4( "righthud" );
			const float	 x		= layout->FindKey( "score_x" ) ? layout->GetFloat( "score_x" ) : frame.x - 150;
			const float	 y		= layout->FindKey( "score_y" ) ? layout->GetFloat( "score_y" ) : frame.y + 92;
			const float	 scale	= idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
			const float	 aspect = float( SCREEN_WIDTH ) * Max( 1, renderSystem->GetScreenHeight( ) ) /
								  ( float( SCREEN_HEIGHT ) * Max( 1, renderSystem->GetScreenWidth( ) ) );
			idStr		 score =
				va( "%s: %d", common->GetLocalizedString( "#str_981195" ), gameLocal.mpGame.GetScore( &player ) );
			if ( gameLocal.gameType == GAME_DUEL ) {
				score += va( "/%d", gameLocal.serverInfo.GetInt( "si_fragLimit" ) );
			}
			jkxClassicMatchHud::Text( score.c_str( ), frame.x + ( x - frame.x ) * scale * aspect,
									  SCREEN_HEIGHT + ( y - SCREEN_HEIGHT ) * scale, 125, colorWhite, 1.f, true );
		}
		if ( gameLocal.isMultiplayer ) {
			jkxClassicMatchHud::DrawRocketLock( player );
		}
		DrawAmmo( player, *layout, style );
		if ( boss && boss->health > 0 ) {
			DrawClassicHealthMeter( boss->health, playerHud->GetStateInt( "boss_maxhealth" ), true );
		}
	}
	DrawSelection( player, *layout, selected, switchTime );
	const float pickupAlpha = jkx::FadeColor( playerHud->State( ).GetInt( "pickup_until" ), gameLocal.time );
	const char *icon   = playerHud->State( ).GetString( "itemicon" );
	if ( pickupAlpha > 0 && icon[ 0 ] ) {
		renderSystem->SetColor4( 1, 1, 1, pickupAlpha );
		ClassicPic( 573, 320, 48, 48, icon );
	}
	const int battery = player.spawnArgs.GetInt( "battery_charge_until" ) - gameLocal.time;
	// Raven CG_DrawBatteryCharge shows a recent recharge, independent of
	// the amount left. Fade only during the last second of the notice.
	if ( battery > 0 ) {
		renderSystem->SetColor4( 1, 1, 1, Min( 1.0f, battery / 1000.0f ) );
		ClassicPic( 605, 295, 24, 32, "jk3/classic/battery" );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}

static void VehicleTics( int x, int y, int count, float fraction, const char *material ) {
	const bool wide = count == 12;
	renderSystem->SetColor( colorWhite );
	jkxClassicHud::ClassicPic( x - ( wide ? 13 : 1 ), y, wide ? 256 : 115, 16,
							   wide ? "jk3/classic/vehicle_grid" : "jk3/classic/vehicle_grid2", true );
	const float filled = fraction * count;
	for ( int i = 0; i < count && i < filled; ++i ) {
		renderSystem->SetColor4( 1, 1, 1, Min( 1.0f, filled - i ) );
		jkxClassicHud::ClassicPic( x + i * ( wide ? 18 : 12 ), y, wide ? 31 : 14, 16, material, true );
	}
}

void jkxClassicHud::DrawPanelTurret( const idEntity &panel ) {
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const idDict &args	  = panel.spawnArgs;
	const char	 *overlay = args.GetString( "mtr_panel_overlay" );
	renderSystem->SetColor( colorWhite );
	if ( *overlay ) {
		ClassicPic( 30, 90, 128, 300, overlay );
		ClassicPic( 610, 90, -128, 300, overlay );
	}
	if ( args.GetInt( "spawnflags" ) & 1 ) {
		const float fraction =
			idMath::ClampFloat( 0, 1, float( panel.health ) / Max( 1, args.GetInt( "health", "200" ) ) );
		if ( panel.GetGameTitle( ) == jkx::GAME_JK3 ) {
			// CG_DrawPanelTurretHud uses the swoop shield meter for gun health.
			ClassicPic( 200, 430, 16, 64, "jk3/classic/vehicle_frame", true );
			ClassicPic( 436, 430, -16, 64, "jk3/classic/vehicle_frame", true );
			VehicleTics( 203, 432, 12, fraction, "jk3/classic/vehicle_health_tick" );
		} else {
			renderSystem->SetColor4( 0, 0, 0, 0.3f );
			ClassicPic( 14, 430, 94, 32, "_white" );
			renderSystem->SetColor4( 0, 1, 0, 0.5f );
			ClassicPic( 18, 439, 87 * fraction, 19, "_white" );
			renderSystem->SetColor( colorWhite );
			const char *frame = args.GetString( "mtr_panel_health" );
			if ( *frame ) {
				ClassicPic( 2, 416, 128, 64, frame );
			}
		}
	}
	renderSystem->SetColor( colorWhite );
	const char *crosshair = args.GetString( "mtr_panel_crosshair" );
	if ( *crosshair ) {
		// The panel reticle is twice the default 24-unit crosshair.
		ClassicPic( 296, 216, 48, 48, crosshair, true );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}

void jkxClassicHud::DrawVehicleHud( const idPlayer &player, const jkxMount &mount ) {
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const idDict &args	 = mount.spawnArgs;
	const bool	  legacy = args.GetBool( "legacy_walker" );
	if ( mount.GetGameTitle( ) == jkx::GAME_JK2 ) {
		const float fraction = idMath::ClampFloat(
			0, 1, float( player.health + mount.health ) / Max( 1, player.inventory.maxHealth + mount.MaxHealth( ) ) );
		renderSystem->SetColor4( 0, 0, 0, 0.3f );
		ClassicPic( 14, 430, 94, 32, "_white" );
		renderSystem->SetColor4( 0, 0.25f, 1, 0.5f );
		ClassicPic( 18, 439, 87 * fraction, 19, "_white" );
		renderSystem->SetColor( colorWhite );
		ClassicPic( 2, 416, 128, 64, "jk2/classic/atst_health_frame" );
	} else {
		const bool animal	= !idStr::Icmp( args.GetString( "veh_type" ), "VH_ANIMAL" );
		const int  recharge = args.GetInt( "veh_turboRecharge" );
		if ( recharge > 0 ) {
			const int elapsed = gameLocal.time - mount.TurboTime( );
			renderSystem->SetColor( elapsed > recharge ? colorGreen : colorRed );
			ClassicPic( 207, 470, 3, -14 * idMath::ClampFloat( 0, 1, float( elapsed ) / recharge ), "_white", true );
		}
		renderSystem->SetColor( colorWhite );
		ClassicPic( 200, 430, 16, 64, "jk3/classic/vehicle_frame", true );
		ClassicPic( 436, 430, -16, 64, "jk3/classic/vehicle_frame", true );
		VehicleTics( 203, 432, 12, float( mount.health ) / Max( 1, mount.MaxHealth( ) ),
					 "jk3/classic/vehicle_health_tick" );
		if ( !legacy ) {
			VehicleTics( animal ? 286 : 216, 455, 5, mount.Speed( ) / Max( 1, args.GetInt( "veh_speedMax" ) ),
						 "jk3/classic/vehicle_turbo_tick" );
			// SP CG_DrawVehicleHud draws the primary bank only, even on dual-bank walkers.
			const int capacity = args.GetInt( "veh_weap1AmmoMax" );
			if ( !animal && capacity > 0 && *args.GetString( "veh_weap1" ) ) {
				int rounds = capacity;
				args.GetInt( "rounds1", va( "%d", capacity ), rounds );
				VehicleTics( 358, 455, 5, float( rounds ) / capacity, "jk3/classic/vehicle_ammo_tick" );
			}
		}
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
