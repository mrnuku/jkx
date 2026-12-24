#include "../../Game_local.h"
#include "../gamesys/ViewOverlay.h"
#include "../../Weapon.h"
#include "ForceSelector.h"
#include "PowerIcons.h"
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
#include "../sp/WeaponSelection.h"
#include "Selector.h"
#include "Menu.h"
#include "Vehicle.h"
#include "Meter.inl"
#include "../sp/force/Persistence.h"

// Academy SP and MP consume the signed rectangles from ui/hud.menu.
static void DrawElement( const idDict &layout, const char *key, bool centered = false ) {
	const char *material = layout.GetString( va( "pic_%s", key ) );
	if ( !*material ) {
		return;
	}
	const idVec4 rect = layout.GetVec4( key );
	jkxClassicHud::ClassicPic( rect.x, rect.y, rect.z, rect.w, material, centered );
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
		x += jkx::DialDigitStep( int( rect.z ), false );
	}
}

static void DrawTics( const idDict &layout, const char *group, float level, const idVec4 &color,
					  bool firstLit = true ) {
	for ( int i = 4; i > 0; --i ) {
		const float alpha = jkx::DialSegment( level, 4 - i );
		if ( alpha <= 0 ) {
			break;
		}
		if ( i == 4 && alpha < 1 && !firstLit ) {
			continue;
		}
		renderSystem->SetColor4( color.x, color.y, color.z, alpha );
		DrawElement( layout, va( "%s_tic%d", group, i ) );
	}
}

static void DrawAmmo( idPlayer &player, const idDict &layout, int style, const idVec4 &tint ) {
	if ( !player.weapon ) {
		return;
	}
	const char *name = player.weapon->spawnArgs.GetString( "classname" );
	if ( !idStr::Icmp( name, "weapon_saber" ) ) {
		const char *const styles[] = { "fast", "medium", "strong" };
		if ( style < 0 ) {
			return;
		}
		renderSystem->SetColor( tint );
		DrawElement( layout, va( "saberstyle_%s", styles[ style ] ) );
		return;
	}
	const bool baton = !idStr::Icmp( name, "weapon_baton" );
	if ( gameLocal.isMultiplayer && ( baton || !idStr::Icmp( name, "weapon_melee" ) ) ) {
		// Academy's zero-cost weapons use the separate "--" item and a full dial.
		if ( layout.FindKey( "ammoinfinite" ) ) {
			const idVec4 rect	= layout.GetVec4( "ammoinfinite" );
			const float	 scale	= idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
			const float	 aspect = float( SCREEN_WIDTH ) * Max( 1, renderSystem->GetScreenHeight( ) ) /
								  ( float( SCREEN_HEIGHT ) * Max( 1, renderSystem->GetScreenWidth( ) ) );
			jkxClassicMatchHud::Text( "--", SCREEN_WIDTH + ( rect.x - SCREEN_WIDTH ) * scale * aspect,
									  SCREEN_HEIGHT + ( rect.y - SCREEN_HEIGHT ) * scale, 32,
									  layout.GetVec4( "color_ammoinfinite", "1 .658 .062 1" ), 1.f, false, true, true );
		}
		DrawTics( layout, "ammo", 4, tint );
		return;
	}
	const int rounds = player.weapon->TotalAmmoCount( );
	if ( rounds < 0 || baton ) {
		return;
	}
	const idVec4 normal = layout.GetVec4( "color_ammoamount", "1 .658 .062 1" );
	DrawAmount( layout, "ammoamount", rounds,
				gameLocal.isMultiplayer ? tint : jkx::CampaignAmmoColor( player, rounds, normal ) );
	DrawTics( layout, "ammo", 4.0f * rounds / jkx::MeterCapacity( player ), tint );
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
	const char *outcast;
	const char *command;
};

static const hudItem_t inventoryItems[] = {
	{ "ITEM_BINOCULARS", "zoom", "jk2/classic/holdable1", "use_electrobinoculars" },
	{ "ITEM_BACTA", "bacta", "jk2/classic/holdable0", "use_bacta" },
	{ "ITEM_LA_GOGGLES", "goggles", "textures/jk2/datapad/i_icon_goggles", "use_lightamp_goggles" },
	{ "ITEM_SENTRY_GUN", "sentrygun", "jk2/classic/holdable2", "use_sentry" },
	{ "ITEM_SEEKER", "seeker", "jk2/classic/seeker", "use_seeker" },
	{ "ITEM_GOODIE_KEY", "goodie_key", "textures/jk2/datapad/i_icon_goodie_key", NULL },
	{ "ITEM_SECURITY_KEY", "security_key", "textures/jk2/datapad/i_icon_security_key", NULL } };
static constexpr int itemCount = sizeof( inventoryItems ) / sizeof( inventoryItems[ 0 ] );
static_assert( itemCount == CLASSIC_SP_ITEM_COUNT );

static void InventoryNumber( int offset, int quantity, bool academy ) {
	static const char *const digits[] = { "zero", "one", "two",	  "three", "four",
										  "five", "six", "seven", "eight", "nine" };
	const idStr				 text	  = va( "%d", idMath::ClampInt( 0, 99, quantity ) );
	int						 x = jkx::InventoryIconX( offset ) + ( offset ? 30 : 60 ) + 2 + 6 * ( 2 - text.Length( ) );
	renderSystem->SetColor4( .567f, .685f, 1, .75f );
	for ( int i = 0; i < text.Length( ); ++i ) {
		const char *material =
			academy ? va( "jk3/classic/t_%s", digits[ text[ i ] - '0' ] ) : va( "jk2/classic/digit%c", text[ i ] );
		jkxClassicHud::ClassicPic( x, offset ? 450 : 410, 6, 12, material, true );
		x += 7;
	}
}

void jkxClassicHud::DrawInventorySP( idPlayer &player ) {
	if ( player.health <= 0 || player.GetPrivateCameraView( ) ) {
		return;
	}
	const bool	  academy = player.GetGameTitle( ) == jkx::GAME_JK3;
	const idDict *labels  = gameLocal.FindEntityDefDict( academy ? "academy_classic" : "classic_datapad_text", false );
	const idDict *layout  = academy ? labels : gameLocal.FindEntityDefDict( "outcast_classic", false );
	if ( !layout || !layout->FindKey( "inventoryselecthud" ) ) {
		return;
	}
	if ( player.hud ) {
		player.hud->SetStateInt( "pickup_until", 0 );
	}
	int counts[ itemCount ];
	int visible[ itemCount ];
	int count  = 0;
	int owned  = 0;
	int center = -1;
	for ( int index = 0; index < itemCount; ++index ) {
		const int slot = jkx::InventorySlotSP( index );
		counts[ slot ] = jkx::InventoryCountSP( player, slot );
		if ( counts[ slot ] > 0 ) {
			++owned;
		}
		// CG_DrawInventorySelect counts only owned stacks for side slots,
		// but keeps the spent selection in the middle with a zero count.
		if ( counts[ slot ] > 0 || slot == player.classicSelector.item ) {
			if ( slot == player.classicSelector.item ) {
				center = count;
			}
			visible[ count++ ] = slot;
		}
	}
	if ( !owned ) {
		if ( labels ) {
			// Both CG_DrawInventorySelect callers center using the small
			// font, then CG_DrawProportionalString ignores CG_SMALLFONT.
			const char *empty = common->GetLocalizedString( labels->GetString( "EMPTY_INV" ) );
			const float width = jkxClassicMatchHud::FontMetrics( empty, true ).x;
			const float scale = idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
			jkxClassicMatchHud::FontLine( empty, 320 - width * .5f,
										  480 + ( layout->GetVec4( "inventoryselecthud" ).y + 22 - 480 ) * scale,
										  idVec4( .567f, .685f, 1, .75f ) );
		}
		return;
	}
	if ( center < 0 ) {
		return;
	}
	const int left = ( owned - 1 ) / 2;
	for ( int offset = -left; offset < owned - left; ++offset ) {
		const int		 slot = visible[ ( center + offset + count ) % count ];
		const hudItem_t &item = inventoryItems[ slot ];
		const int		 size = jkx::InventoryIconSize( offset );
		renderSystem->SetColor( colorWhite );
		ClassicPic( jkx::InventoryIconX( offset ), jkx::InventoryIconY( offset ), size, size,
					academy ? va( "jk3/classic/i_icon_%s", item.icon ) : item.outcast, true );
		InventoryNumber( offset, counts[ slot ], academy );
	}
	if ( labels ) {
		const int	slot = visible[ center ];
		const char *name = !academy && slot == 3   ? "#str_90001902"
						   : !academy && slot == 4 ? "#str_90001900"
												   : labels->GetString( inventoryItems[ slot ].label );
		SelectorLabel( common->GetLocalizedString( name ), false, true );
	}
}

#include "../jk3mp/hud/Inventory.h"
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
	// CG_FadeColor expires at equality. The first press opens silently.
	const int  now	   = gameLocal.time;
	const bool cycling = player->classicSelector.itemEndTime > now;
	if ( cycling ) {
		jkx::SelectHoldableSP( *player, !idStr::Icmp( args.Argv( 0 ), "invprev" ) ? -1 : 1 );
		if ( !jkx::HasHoldableSP( *player, item ) ) {
			return;
		}
		const idDict *assets = gameLocal.FindEntityDefDict( "force_assets", false );
		const char	 *cue	 = player->GetGameTitle( ) == jkx::GAME_JK3 ? "jk3/hud_select"
							   : assets									? assets->GetString( "snd_select" )
																		: "";
		if ( *cue ) {
			soundSystem->PlayShaderDirectly( SOUNDWORLD_GAME, cue );
		}
	}
	const int selected =
		jkx::WeaponStripTimeSP( now, Max( player->WeaponSelectionTime( ), player->classicSelector.spawnWeaponTime ),
								player->classicSelector.itemEndTime, player->classicSelector.forceEndTime );
	const int weaponEnd = selected > 0 ? selected - WEAPON_SWITCH_DELAY + CLASSIC_SELECTOR_HOLD_TIME : 0;
	player->classicSelector.itemEndTime =
		jkx::SelectionTimeSP( now, weaponEnd, player->classicSelector.forceEndTime ) + CLASSIC_SELECTOR_HOLD_TIME;
	player->classicSelector.forceEndTime = 0;
}

static void DrawSelection( idPlayer &player, const idDict &layout, int selected, int switchTime ) {
	const int weaponEnd = switchTime > 0 ? switchTime - WEAPON_SWITCH_DELAY + CLASSIC_SELECTOR_HOLD_TIME : 0;
	const jkx::selector_t strip( weaponEnd, player.classicSelector.itemEndTime, player.classicSelector.forceEndTime );
	if ( !strip.Visible( gameLocal.time ) ) {
		return;
	}
	const int  end	 = strip.end;
	const bool items = strip.inventory;
	const bool force = strip.force;
	if ( !gameLocal.isMultiplayer && !layout.FindKey( jkx::SelectorMenu( force, items ) ) ) {
		return;
	}
	if ( items && !gameLocal.isMultiplayer ) {
		jkxClassicHud::DrawInventorySP( player );
		return;
	}
	idStaticList<idStr, MAX_WEAPONS> icons;
	int								 center		= -1;
	const char						*label		= NULL;
	const bool						 mpItems	= items && player.IsType( jkxMultiplayerPlayer::Type );
	int								 itemCount	 = 0;
	int								 itemCenter	 = -1;
	unsigned						 hiddenItems = 0;
	const char						*forceLabel = NULL;
	if ( mpItems ) {
		const jkxHudState state( static_cast<const jkxMultiplayerPlayer &>( player ) );
		for ( const academyHoldable_t &item : academyHoldables ) {
			if ( !( state.*item.owned ) ) {
				continue;
			}
			const int index = itemCount++;
			if ( !item.icon ) {
				hiddenItems |= 1u << index;
				continue;
			}
			if ( player.classicSelector.item == item.tag ) {
				itemCenter = index;
				center = icons.Num( );
				label  = item.label;
			}
			icons.Append( va( "jk3/classic/i_icon_%s", item.icon ) );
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
	if ( gameLocal.isMultiplayer && !force && !items && player.IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer &>( player ).ClearPickupMP( );
	} else if ( !gameLocal.isMultiplayer && force && player.hud ) {
		player.hud->SetStateInt( "pickup_until", 0 );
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
	const int others = Min( 6, icons.Num( ) - 1 );
	const int left	 = mpItems ? jkx::InventorySideJK3MP( itemCount, itemCenter, hiddenItems, false ) : others / 2;
	const int right	 = mpItems ? jkx::InventorySideJK3MP( itemCount, itemCenter, hiddenItems, true ) : others - left;
	const int pad	 = items ? 16 : 12;
	for ( int offset = -left; offset <= right; ++offset ) {
		const int width = jkx::StripIconSize( force, offset );
		const int x		= jkx::StripIconX( force, offset, pad );
		renderSystem->SetColor4( 1, 1, 1, jkx::StripIconAlpha( gameLocal.isMultiplayer || force, offset ) );
		jkxClassicHud::ClassicPic( x, 440 - width / 2, width, width,
								   icons[ ( center + offset + icons.Num( ) ) % icons.Num( ) ], true );
	}
	if ( forceLabel ) {
		jkxClassicHud::SelectorLabel( forceLabel, true, false );
	} else if ( label ) {
		const char *localized = layout.GetString( label );
		if ( mpItems && !*localized ) {
			const idDict *holdables = gameLocal.FindEntityDefDict( "academy_holdable_labels", false );
			if ( holdables ) {
				localized = holdables->GetString( label );
			}
		}
		jkxClassicHud::SelectorLabel( common->GetLocalizedString( localized ), force, items );
	}
}

void jkxClassicHud::DrawHUDJK3( idPlayer &player, int selected, int switchTime, const idEntity *boss ) {
	idUserInterface *playerHud = player.IsInVehicle( ) ? player.hud : player.GetHud( );
	if ( !playerHud && !gameLocal.isMultiplayer ) {
		return;
	}
	const idDict *layout = gameLocal.FindEntityDefDict( "academy_classic", false );
	if ( !layout ) {
		return;
	}
	bool known;
	int	 force;
	int	 maximumForce = JK2_FORCE_MAX_ENERGY;
	int	 style;
	if ( player.IsType( jkxMultiplayerPlayer::Type ) ) {
		const jkxMultiplayerPlayer &view = static_cast<const jkxMultiplayerPlayer &>( player );
		const jkxHudState			snapshot( view );
		known = true; // CG_DrawHUD always draws the arena Force reserve.
		force = snapshot.energy;
		style = jkx::MeterStyle( snapshot.style, true, true );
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
		maximumForce = jkx::CampaignReserveSP( true, player.spawnArgs.GetInt( "forcePowerMax" ) );
		force		 = GetForcePower( player.spawnArgs, maximumForce );
		style		 = jkx::MeterStyle( jkx::SaberStyleJK3( player ), true, false );
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( colorWhite );
	if ( !jkxClassicHud::HideStatus( player ) ) {
		const idVec4 tint = jkx::MeterTint( player );
		renderSystem->SetColor( tint );
		DrawElement( *layout, "lefthud" );
		DrawElement( *layout, "righthud" );
		const bool lit	   = jkx::ArmorTic( gameLocal.time, player.inventory.armor, player.inventory.maxHealth, true,
											player.classicSelector.armorFlashTime, player.classicSelector.armorLit );
		const int  maximum = player.inventory.maxHealth;
		DrawTics( *layout, "armor", jkx::VitalLevelJK3( player.inventory.armor, maximum, gameLocal.isMultiplayer ),
				  tint, lit );
		DrawTics( *layout, "health", jkx::VitalLevelJK3( player.health, maximum, gameLocal.isMultiplayer ), tint );
		DrawAmount( *layout, "healthamount", player.health,
					layout->GetVec4( "color_healthamount", ".835 .015 .015 1" ) );
		DrawAmount( *layout, "armoramount", player.inventory.armor,
					layout->GetVec4( "color_armoramount", "0 .613 .097 1" ) );
		if ( known ) {
			// CG_DrawForcePower pulses the sound, not the red warning color.
			const bool warning = player.classicSelector.forceFlashTime > gameLocal.time;
			if ( jkx::ForceWarningCue( gameLocal.time, player.classicSelector.forceFlashTime,
									   player.classicSelector.forceNextFlashTime ) ) {
				player.StartSoundShader( declManager->FindSound( "jk3/noforce" ), SND_CHANNEL_ANY, 0, false, NULL );
			}
			idVec4 strength = warning ? colorRed : colorWhite;
			if ( !gameLocal.isMultiplayer && force > maximumForce ) {
				const float glow =
					jkx::ForceGlow( idMath::Sin( gameLocal.time * .005f ), float( force ) / maximumForce );
				strength.Set( glow, glow, glow, 1 );
			}
			DrawTics( *layout, "force", 4.0f * force / maximumForce, strength );
			DrawAmount( *layout, "forceamount", force,
						warning && !gameLocal.isMultiplayer
							? colorRed
							: layout->GetVec4( "color_forceamount", ".359 .524 .722 1" ) );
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
			// Raven's UI_RIGHT subtracts half the width, just like UI_CENTER.
			jkxClassicMatchHud::Proportional( score.c_str( ), frame.x + ( x - frame.x ) * scale * aspect,
											  SCREEN_HEIGHT + ( y - SCREEN_HEIGHT ) * scale, 125, colorWhite, .7f, true,
											  false, true );
		}
		DrawAmmo( player, *layout, style, tint );
		if ( playerHud && boss && boss->health > 0 ) {
			DrawClassicHealthMeter( boss->health, playerHud->GetStateInt( "boss_maxhealth" ), true );
		}
	}
	// The Academy campaign disables the duration row. Only Rage recovery
	// survives CG_DrawActivePowers, independently of the status dials.
	if ( !gameLocal.isMultiplayer &&
		 jkx::CampaignRecoveryIcon( gameLocal.time, player.spawnArgs.GetInt( "force_rage_recovery" ),
									player.spawnArgs.GetBool( "binoculars_active" ) ||
										player.spawnArgs.GetBool( "goggles_active" ) ||
										player.spawnArgs.GetBool( "disruptor_zoom" ) ) ) {
		renderSystem->SetColor( colorWhite );
		ClassicPic( 96, 400, 40, 40, "jk3/classic/f_icon_ragerec" );
	}
	// Only the local client owns a GUI and selector. Following another
	// player still displays that actor's replicated reserves above.
	if ( !playerHud || ( gameLocal.isMultiplayer && &player != gameLocal.GetLocalPlayer( ) ) ) {
		renderSystem->SetColor( colorWhite );
		renderSystem->SetUseUIViewportFor2D( viewport );
		return;
	}
	DrawSelection( player, *layout, selected, switchTime );
	if ( !gameLocal.isMultiplayer && player.spawnArgs.GetInt( "weaponPickupTextTime" ) > gameLocal.time ) {
		jkxClassicMatchHud::Text( player.spawnArgs.GetString( "cg_WeaponPickupText" ), 320, 13, 640, colorWhite,
								  1.06f );
	}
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

static void VehicleImage( const idDict &layout, const char *key, const idVec4 &tint ) {
	const idVec4 color = layout.GetVec4( va( "color_%s", key ), "1 1 1 1" );
	renderSystem->SetColor4( tint.x * color.x, tint.y * color.y, tint.z * color.z, tint.w * color.w );
	DrawElement( layout, key, true );
}

void jkxClassicHud::VehicleBar( const char *key, int elapsed, int recharge ) {
	const idDict *layout = gameLocal.FindEntityDefDict( "academy_classic", false );
	if ( layout && layout->FindKey( key ) ) {
		const idVec4 rect = layout->GetVec4( key );
		ClassicPic( rect.x, rect.y, rect.z, jkx::TurboHeightJK3( elapsed, recharge, int( rect.w ) ), "_white", true );
	}
}

void jkxClassicHud::VehicleFrame( float fraction ) {
	const idDict *layout = gameLocal.FindEntityDefDict( "academy_classic", false );
	if ( layout ) {
		VehicleImage( *layout, "swoopvehiclehud_leftframe", colorWhite );
		VehicleImage( *layout, "swoopvehiclehud_rightframe", colorWhite );
		VehicleTics( "swoopvehiclehud_shield", 12, fraction );
	}
}

void jkxClassicHud::VehicleTics( const char *group, int count, float fraction, const idVec4 &color, bool dual ) {
	const idDict *layout = gameLocal.FindEntityDefDict( "academy_classic", false );
	if ( !layout ) {
		return;
	}
	VehicleImage( *layout, va( "%sbackground", group ), colorWhite );
	const float filled = fraction * count;
	// Both arena dual-bank loops stop before MAX_VHUD_AMMO_TICS
	// although the menu and the increment include the final tick.
	for ( int i = 0; i < count - ( dual ? 1 : 0 ) && i < filled; ++i ) {
		const idVec4 tint( color.x, color.y, color.z, color.w * Min( 1.f, filled - i ) );
		VehicleImage( *layout, va( "%s_tic%d", group, i + 1 ), tint );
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
			VehicleFrame( fraction );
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

#include "../sp/hud/Vehicle.inl"
