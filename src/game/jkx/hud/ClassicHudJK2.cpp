#include "../../Game_local.h"
#include "../gamesys/ViewOverlay.h"
#include "../../Weapon.h"
#include "ClassicHud.h"
#include "../sp/camera/Interface.h"
#include "../sp/hud/Notice.h"
#include "../mp/hud/ClassicHud.h"
#include "../mp/Player.h"
#include "../mp/hud/HudState.h"
#include "../../vehicle/Vehicle.h"
#include "ForceSelector.h"
#include "Meter.inl"
#include "Selector.h"
#include "Menu.h"

// Classic single-player Outcast instrumentation. Layout and colors follow Raven's
// codeJK2 CG_DrawHUD and the lefthud/righthud rectangles in ui/hud.menu.

static void ClassicNumber( int x, int y, int value, bool leadingZeros, bool datapad ) {
	const idStr text	= va( leadingZeros ? "%03d" : "%d", idMath::ClampInt( 0, 999, value ) );
	const int	padding = !leadingZeros || value >= 100 ? 0 : value >= 10 ? 1 : 2;
	x += leadingZeros ? 0 : 2 + 6 * ( 3 - text.Length( ) );
	for ( int i = 0; i < text.Length( ); ++i ) {
		jkxClassicHud::ClassicPic( x, y, 6, 12, va( "jk2/classic/digit%c", text[ i ] ), false, datapad );
		x += jkx::DialDigitStep( 6, i < padding );
	}
}

struct classicTick_t {
	int x;
	int y;
	int width;
	int height;
};

static void ClassicTicks( const idVec4 &panel, bool force, float fraction, bool datapad ) {
	static const classicTick_t ammoTicks[] = {
		{ 12, 34, 10, 10 },	 { 13, 28, 10, 10 },  { 15, 23, 10, 10 },  { 19, 19, 10, 10 },	{ 23, 15, 10, 10 },
		{ 29, 12, 10, 10 },	 { 34, 11, 10, 10 },  { 47, 11, -10, 10 }, { 52, 12, -10, 10 }, { 58, 15, -10, 10 },
		{ 62, 19, -10, 10 }, { 66, 23, -10, 10 }, { 68, 28, -10, 10 }, { 69, 34, -10, 10 } };
	static const classicTick_t forceTicks[] = {
		{ 11, 41, 20, 10 },	 { 12, 45, 20, 10 },  { 14, 49, 20, 10 },  { 17, 52, 20, 10 },	{ 22, 55, 10, 10 },
		{ 28, 57, 10, 20 },	 { 34, 59, 10, 10 },  { 46, 59, -10, 10 }, { 52, 57, -10, 20 }, { 58, 55, -10, 10 },
		{ 63, 52, -20, 10 }, { 66, 49, -20, 10 }, { 68, 45, -20, 10 }, { 69, 41, -20, 10 } };
	for ( int i = 13; i >= 0; --i ) {
		const classicTick_t &tick		= force ? forceTicks[ i ] : ammoTicks[ i ];
		const int			 halfIndex	= i < 7 ? i : 13 - i;
		float				 brightness = jkx::DialSegment( fraction * 14, 13 - i );
		if ( force && !gameLocal.isMultiplayer ) {
			brightness =
				fraction > 1 ? jkx::ForceGlow( idMath::Sin( gameLocal.time * .005f ), fraction ) : brightness * .75f;
		}
		renderSystem->SetColor4( brightness, brightness, brightness, 1 );
		const char *name = force ? va( "jk2/classic/force_tick%d", halfIndex + 1 )
						   : gameLocal.isMultiplayer
							   ? va( "jk2/classic/ammo_tick%d", 7 - halfIndex )
							   : va( "jk2/classic/ammo_tick%d_%c", 7 - halfIndex, i < 7 ? 'l' : 'r' );
		jkxClassicHud::ClassicPic( panel.x + tick.x, panel.y + tick.y, tick.width, tick.height, name, false, datapad );
	}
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
	for ( int offset = -left; offset <= visible - left; ++offset ) {
		const int	size = jkx::StripIconSize( selectingForce, offset );
		const int	x	 = jkx::StripIconX( selectingForce, offset, 12 );
		const char *icon = icons[ ( center + offset + icons.Num( ) ) % icons.Num( ) ];
		renderSystem->SetColor4( 1, 1, 1, jkx::StripIconAlpha( selectingForce || gameLocal.isMultiplayer, offset ) );
		jkxClassicHud::ClassicPic(
			x, 440 - size / 2, size, size,
			selectingForce ? va( selectedPower >= 0 ? "jk2/classic/f_icon_%s" : "jk2/classic/force_%s", icon ) : icon,
			true );
	}
	if ( selectingForce ) {
		const int power =
			selectedPower >= 0 ? selectedPower : jkx::SelectedForceMP( jkx::SelectedForcePower( player ) );
		if ( power >= 0 ) {
			jkxClassicHud::SelectorLabel( jkxClassicMatchHud::ForceLabelMP( false, power ), true, false );
		}
		return;
	}
	const idDeclEntityDef *def	   = player.GetWeaponDef( selected );
	const idDict		  *strings = gameLocal.FindEntityDefDict( "classic_datapad_text", false );
	if ( strings && def ) {
		for ( const classicWeaponEntry_t &entry : classicWeapons ) {
			if ( !idStr::Icmp( def->GetName( ), entry.weapon ) ) {
				jkxClassicHud::SelectorLabel( common->GetLocalizedString( strings->GetString( entry.title ) ), false,
											  false );
				break;
			}
		}
	}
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
	const int	offset	 = int( 8 * fraction );
	renderSystem->SetColor( colorWhite );
	const idDict *menu		 = gameLocal.isMultiplayer ? NULL : gameLocal.FindEntityDefDict( "outcast_classic", false );
	const bool	  background = !jkxClassicHud::HideStatus( player ) &&
							   ( gameLocal.isMultiplayer || ( menu && menu->FindKey( "iconbackground" ) ) );
	const idVec4  origin	 = menu ? menu->GetVec4( "iconbackground" ) : idVec4( 30, 410, 0, 0 );
	if ( background && fraction > 0.0f ) {
		const float		  scale	 = idMath::ClampFloat( 0.5f, 2.0f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
		const float		  unit	 = scale * SCREEN_WIDTH * Max( 1, renderSystem->GetScreenHeight( ) ) /
								   ( float( SCREEN_HEIGHT ) * Max( 1, renderSystem->GetScreenWidth( ) ) );
		const float		  margin = ( origin.x + 60 ) * unit;
		const float		  height = int( 60 * fraction ) * scale;
		const float		  center = SCREEN_HEIGHT + ( origin.y + 30 - SCREEN_HEIGHT ) * scale;
		const idMaterial *strip	 = declManager->FindMaterial( selection.inventory ? "jk2/datapad/inventory"
															  : force			  ? "jk2/datapad/force"
																				  : "jk2/datapad/weapons" );
		renderSystem->DrawStretchPic( margin, center - height, SCREEN_WIDTH - 180 * unit, height, 0, 1, 1, 0, strip );
		renderSystem->DrawStretchPic( margin, center - 2 * scale, SCREEN_WIDTH - 180 * unit, height, 0, 0, 1, 1,
									  strip );
	}
	if ( background ) {
		const char *prong = "textures/jk2/datapad/prong_off";
		if ( open ) {
			prong = selection.inventory ? "textures/jk2/datapad/prong_on_i"
					: force				? "textures/jk2/datapad/prong_on_f"
										: "textures/jk2/datapad/prong_on_w";
		}
		renderSystem->SetColor( jkx::MeterTint( player ) );
		jkxClassicHud::ClassicPic( origin.x + 37 + offset, origin.y - 10, 40, 80, prong );
		jkxClassicHud::ClassicPic( origin.x + 544 - offset, origin.y - 10, -40, 80, prong );
	}
	if ( !gameLocal.isMultiplayer && ( !menu || !menu->FindKey( jkx::SelectorMenu( force, selection.inventory ) ) ) ) {
		return;
	}
	if ( open && !selection.inventory && ( gameLocal.isMultiplayer || !force ) ) {
		ClassicSelection( player, selected, force );
	}
}

void jkxClassicHud::DrawStripJK2SP( idPlayer &player ) {
	const jkx::selector_t strip( 0, player.classicSelector.itemEndTime, player.classicSelector.forceEndTime );
	if ( !strip.Visible( gameLocal.time ) ) {
		return;
	}
	const idDict *menu = gameLocal.FindEntityDefDict( "outcast_classic", false );
	if ( !menu || !menu->FindKey( jkx::SelectorMenu( strip.force, strip.inventory ) ) ) {
		return;
	}
	if ( strip.force ) {
		ClassicSelection( player, 0, true );
	} else {
		DrawInventorySP( player );
	}
}

void jkxClassicHud::DrawHUDJK2( idPlayer &player, int selected, int switchTime, bool datapad, const idEntity *boss ) {
	idUserInterface *playerHud = player.IsInVehicle( ) ? player.hud : player.GetHud( );
	// Spectators supply their own GUI to DrawHUD. The followed actor owns
	// the meters but has no local GUI or campaign pickup notices.
	if ( !playerHud && !gameLocal.isMultiplayer ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	if ( datapad ) {
		renderSystem->SetColor4( 0, 0, 0, 1 );
		renderSystem->DrawStretchPic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0, 1, 1,
									  declManager->FindMaterial( "_white" ) );
		static const char *const strips[] = { "jk2/datapad/weapons", "jk2/datapad/inventory", "jk2/datapad/force" };
		const int				 page	  = player.objectiveSystem->GetStateInt( "datapad_page" );
		if ( page >= 1 && page <= 3 ) {
			const idMaterial *strip = declManager->FindMaterial( strips[ page - 1 ] );
			renderSystem->SetColor( colorWhite );
			renderSystem->DrawStretchPic( 110, 265, 410, 60, 0, 1, 1, 0, strip );
			renderSystem->DrawStretchPic( 110, 323, 410, 60, 0, 0, 1, 1, strip );
		}
	}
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
		// CG_DrawStats falls back to the original bottom corners when
		// an Outcast HUD window is absent. Only its origin moves the tics.
		// The arena display context calls Menu_Reset without loading
		// the campaign menu list, then CG_DrawHUD takes its fallback.
		const idDict *menu	= mp ? NULL : gameLocal.FindEntityDefDict( "outcast_classic", false );
		const idVec4  left	= menu ? menu->GetVec4( "lefthud", "0 400 80 80" ) : idVec4( 0, 400, 80, 80 );
		const idVec4  right = menu ? menu->GetVec4( "righthud", "560 400 80 80" ) : idVec4( 560, 400, 80, 80 );
		const idVec4  tint	= jkx::MeterTint( player );
		renderSystem->SetColor( tint );
		jkxClassicHud::ClassicPic( left.x, left.y, 80, 80, "jk2/classic/hudleft_innerframe", false, datapad );
		const int	maximum = Max( 1, player.inventory.maxHealth );
		const float armor =
			float( mp ? Min( maximum, player.inventory.armor ) : player.inventory.armor ) / Max( 1, maximum / 2 );
		for ( int i = 0; i < 2; ++i ) {
			const float level = i == 0 ? Max( 0.f, armor - 1 ) : Min( armor, 1.f );
			renderSystem->SetColor4( 0, 0.613f * level, 0.097f * level, 1 );
			jkxClassicHud::ClassicPic( left.x, left.y, 80, 80, i == 0 ? "jk2/classic/armor1" : "jk2/classic/armor2",
									   false, datapad );
		}
		renderSystem->SetColor4( 0, 0.613f, 0.097f, 1 );
		if ( mp && jkx::ArmorTic( gameLocal.time, player.inventory.armor, maximum, false,
								  player.classicSelector.armorFlashTime, player.classicSelector.armorLit ) ) {
			jkxClassicHud::ClassicPic( left.x, left.y, 80, 80, "jk2/classic/armor_tic" );
		}
		ClassicNumber( int( left.x ) + ( mp ? 32 : 30 ), int( left.y ) + 54, player.inventory.armor, false, datapad );
		const float health = float( mp ? Min( maximum, player.health ) : player.health ) / maximum;
		renderSystem->SetColor4( 0.835f * health, 0.015f * health, 0.015f * health, 1 );
		jkxClassicHud::ClassicPic( left.x, left.y, 80, 80, "jk2/classic/health", false, datapad );
		renderSystem->SetColor4( 0.835f, 0.015f, 0.015f, 1 );
		ClassicNumber( int( left.x ) + 16, int( left.y ) + 40, player.health, !mp, datapad );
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
		renderSystem->SetColor( tint );
		if ( !datapad ) {
			jkxClassicHud::ClassicPic( left.x, left.y, 80, 80, "jk2/classic/hudleft", false, datapad );
		}
		jkxClassicHud::ClassicPic( right.x, right.y, 80, 80, "jk2/classic/hudright_innerframe", false, datapad );
		if ( mp && player.IsType( jkxMultiplayerPlayer::Type ) ) {
			const jkxHudState state( *static_cast<const jkxMultiplayerPlayer *>( &player ) );
			ClassicTicks( right, true, float( state.energy ) / JK2_FORCE_MAX_ENERGY, false );
		} else {
			bool known = player.spawnArgs.GetInt( "force_jump_level" ) > 0 ||
						 player.spawnArgs.GetInt( "saber_offense" ) > 0 ||
						 player.spawnArgs.GetInt( "saber_defense" ) > 0 || player.spawnArgs.GetInt( "saber_throw" ) > 0;
			for ( const jk2ForceBinding_t &binding : JK2_FORCE_BINDINGS ) {
				known = known || player.spawnArgs.GetInt( binding.powerLevelKey ) > 0;
			}
			if ( known ) {
				ClassicTicks( right, true, float( GetForcePower( player.spawnArgs ) ) / JK2_FORCE_MAX_ENERGY, datapad );
			}
		}
		if ( player.weapon != NULL ) {
			const char *name = player.weapon->spawnArgs.GetString( "classname" );
			if ( idStr::Icmp( name, "weapon_saber" ) == 0 ) {
				const int style = player.IsType( jkxMultiplayerPlayer::Type )
									  ? static_cast<const jkxMultiplayerPlayer &>( player ).SaberDrawStyle( )
									  : cvarSystem->GetCVarInteger( "saberStyle" );
				static const char *const styles[] = { "jk2/classic/saber_stylesfast", "jk2/classic/saber_stylesmed",
													  "jk2/classic/saber_stylesstrong" };
				const int				 icon	  = jkx::MeterStyle( style, false, mp );
				if ( icon >= 0 ) {
					renderSystem->SetColor( colorWhite );
					jkxClassicHud::ClassicPic( right.x, right.y, 80, 40, styles[ icon ], false, datapad );
				}
			} else if ( mp || idStr::Icmp( name, "weapon_baton" ) ) {
				const int rounds = mp && !idStr::Icmp( name, "weapon_baton" ) ? 0 : player.weapon->TotalAmmoCount( );
				if ( rounds >= 0 ) {
					const idVec4 orange( 1, .658f, .062f, 1 );
					renderSystem->SetColor( mp ? orange : jkx::CampaignAmmoColor( player, rounds, orange ) );
					ClassicNumber( int( right.x ) + ( mp ? 30 : 29 ), int( right.y ) + 26, rounds, false, datapad );
					ClassicTicks( right, false, rounds ? float( rounds ) / jkx::MeterCapacity( player ) : 0, datapad );
				}
			}
		}
		if ( !mp ) {
			const bool messageLit = jkx::MessageLitJK2SP(
				datapad, player.health > 0, player.spawnArgs.GetBool( "pending_objective_notice" ), gameLocal.time );
			if ( player.objectiveSystem ) {
				if ( messageLit && !player.objectiveSystem->GetStateBool( "message_lit" ) ) {
					player.StartSoundShader( declManager->FindSound( "sound/jk2/interface/update" ), SND_CHANNEL_ANY, 0,
											 false, NULL );
				}
				player.objectiveSystem->SetStateBool( "message_lit", messageLit );
			}
			if ( messageLit ) {
				renderSystem->SetColor4( 0.835f, 0.015f, 0.015f, 1 );
				jkxClassicHud::ClassicPic( right.x + 33, right.y + 41, 16, 16, "jk2/classic/message_on", false,
										   datapad );
			}
			renderSystem->SetColor( colorWhite );
			jkxClassicHud::ClassicPic( right.x + 33, right.y + 41, 16, 16, "jk2/classic/message_off", false, datapad );
		}
		if ( !datapad ) {
			renderSystem->SetColor( tint );
			jkxClassicHud::ClassicPic( right.x, right.y, 80, 80, "jk2/classic/hudrightframe", false, datapad );
		}
		if ( datapad ) {
			renderSystem->SetUseUIViewportFor2D( viewport );
			return;
		}
		if ( mp && player.inventory.armor > 0 && player.inventory.armor < player.inventory.maxHealth / 4 &&
			 ( gameLocal.time / 400 ) % 2 ) {
			renderSystem->SetColor4( 1, .1f, .1f, .65f );
			jkxClassicHud::ClassicPic( 0, 400, 80, 80, "jk2/classic/armor2" );
			renderSystem->SetColor( colorWhite );
		}
		if ( playerHud && boss != NULL && boss->health > 0 ) {
			DrawClassicHealthMeter( boss->health, playerHud->GetStateInt( "boss_maxhealth" ), true );
		}
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
