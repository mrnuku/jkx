// Classic single-player Outcast instrumentation. Layout and colors follow Raven's
// codeJK2 CG_DrawHUD and the lefthud/righthud rectangles in ui/hud.menu.
static idCVar cg_hudStyle( "cg_hudStyle", "classic", CVAR_GAME | CVAR_ARCHIVE, "JK2 gameplay HUD: classic or stock" );

static void ClassicPic( float x, float y, float width, float height, const char *material, bool centered = false ) {
	const float hudScale = idMath::ClampFloat( 0.5f, 2.0f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
	const float scale	 = hudScale * float( SCREEN_WIDTH ) * Max( 1, renderSystem->GetScreenHeight( ) ) /
						   ( float( SCREEN_HEIGHT ) * Max( 1, renderSystem->GetScreenWidth( ) ) );
	const float anchor	 = centered ? SCREEN_WIDTH * 0.5f : ( x >= SCREEN_WIDTH * 0.5f ? SCREEN_WIDTH : 0.0f );
	const float screenX	 = anchor + ( x - anchor ) * scale;
	renderSystem->DrawStretchPic( screenX + Min( width, 0.0f ) * scale,
								  SCREEN_HEIGHT + ( y - SCREEN_HEIGHT ) * hudScale, idMath::Fabs( width ) * scale,
								  height * hudScale, width < 0 ? 1 : 0, 0, width < 0 ? 0 : 1, 1,
								  declManager->FindMaterial( material ) );
}

static void ClassicNumber( int x, int y, int value, bool leadingZeros ) {
	const idStr text = va( leadingZeros ? "%03d" : "%d", idMath::ClampInt( 0, 999, value ) );
	x += leadingZeros ? 0 : 2 + 6 * ( 3 - text.Length( ) );
	for ( int i = 0; i < text.Length( ); ++i ) {
		ClassicPic( x, y, 6, 12, va( "jk2/classic/digit%c", text[ i ] ) );
		x += 7;
	}
}

struct classicTick_t {
	int x;
	int y;
	int width;
	int height;
};

static void ClassicTicks( bool force, float fraction ) {
	static const classicTick_t ammoTicks[] = {
		{ 12, 34, 10, 10 },	 { 13, 28, 10, 10 },  { 15, 23, 10, 10 },  { 19, 19, 10, 10 },	{ 23, 15, 10, 10 },
		{ 29, 12, 10, 10 },	 { 34, 11, 10, 10 },  { 47, 11, -10, 10 }, { 52, 12, -10, 10 }, { 58, 15, -10, 10 },
		{ 62, 19, -10, 10 }, { 66, 23, -10, 10 }, { 68, 28, -10, 10 }, { 69, 34, -10, 10 } };
	static const classicTick_t forceTicks[] = {
		{ 11, 41, 20, 10 },	 { 12, 45, 20, 10 },  { 14, 49, 20, 10 },  { 17, 52, 20, 10 },	{ 22, 55, 10, 10 },
		{ 28, 57, 10, 20 },	 { 34, 59, 10, 10 },  { 46, 59, -10, 10 }, { 52, 57, -10, 20 }, { 58, 55, -10, 10 },
		{ 63, 52, -20, 10 }, { 66, 49, -20, 10 }, { 68, 45, -20, 10 }, { 69, 41, -20, 10 } };
	for ( int i = 0; i < 14; ++i ) {
		const classicTick_t &tick	   = force ? forceTicks[ i ] : ammoTicks[ i ];
		const int			 halfIndex = i < 7 ? i : 13 - i;
		const float brightness = idMath::ClampFloat( 0, 1, fraction * 14 - ( 13 - i ) ) * ( force ? 0.75f : 1.0f );
		renderSystem->SetColor4( brightness, brightness, brightness, 1 );
		const char *name = force ? va( "jk2/classic/force_tick%d", halfIndex + 1 )
								 : va( "jk2/classic/ammo_tick%d_%c", 7 - halfIndex, i < 7 ? 'l' : 'r' );
		ClassicPic( 560 + tick.x, 400 + tick.y, tick.width, tick.height, name );
	}
}

// The installed JK2 loadout supplies both the slot order and its weapon icons.
static void ClassicSelection( idPlayer &player, int selected, bool selectingForce ) {
	idStaticList<const char *, MAX_WEAPONS> icons;
	int										center = -1;
	if ( selectingForce ) {
		static const char *const iconsByPower[] = { "heal", "speed", "push", "pull", "telepathy", "grip", "l1" };
		for ( int i = 0; i < JK2_SELECTABLE_FORCE_COUNT; ++i ) {
			if ( player.spawnArgs.GetInt( JK2_FORCE_BINDINGS[ i ].rank ) > 0 ) {
				if ( idStr::Icmp( forcePower.GetString( ), JK2_FORCE_BINDINGS[ i ].name ) == 0 ) {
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
			if ( def == NULL || !WeaponHudIcon( def->dict )[ 0 ] ) {
				continue;
			}
			if ( selected == i ) {
				center = icons.Num( );
			}
			icons.Append( WeaponHudIcon( def->dict ) );
		}
	}
	if ( center < 0 ) {
		return;
	}
	const int visible = Min( 6, icons.Num( ) - 1 );
	const int left	  = visible / 2;
	for ( int offset = -left; offset <= visible - left; ++offset ) {
		const int	size = offset == 0 ? 80 : 40;
		const int	x	 = offset == 0 ? 280 : ( offset < 0 ? 280 + offset * 52 : 320 + offset * 52 );
		const char *icon = icons[ ( center + offset + icons.Num( ) ) % icons.Num( ) ];
		renderSystem->SetColor4( 1, 1, 1, offset == 0 ? 1.0f : 0.6f );
		ClassicPic( x, offset == 0 ? 400 : 420, size, size, selectingForce ? va( "jk2/classic/force_%s", icon ) : icon,
					true );
	}
}

static bool ClassicHudActive( ) {
	return IsJK2ForceWorld( ) && !gameLocal.isMultiplayer && idStr::Icmp( cg_hudStyle.GetString( ), "classic" ) == 0;
}

static void DrawClassicEmplaced( const idPlayer &player, const rvVehicle &mount ) {
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const int	hp		 = mount.fl.takedamage ? mount.health : player.health;
	const int	maximum	 = mount.fl.takedamage ? mount.spawnArgs.GetInt( "health", "100" ) : player.inventory.maxHealth;
	const float fraction = idMath::ClampFloat( 0, 1, float( hp ) / Max( 1, maximum ) );
	renderSystem->SetColor4( 0, 0, 0, 0.3f );
	ClassicPic( 14, 430, 94, 32, "_white" );
	renderSystem->SetColor4( 1, 0, 0, 0.5f );
	ClassicPic( 18, 439, 87 * fraction, 19, "_white" );
	renderSystem->SetColor( colorWhite );
	ClassicPic( 2, 416, 128, 64, "jk2/classic/atst_health_frame" );
	renderSystem->SetUseUIViewportFor2D( viewport );
}

static void DrawClassicHud( idPlayer &player, int selected, int switchTime ) {
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( colorWhite );
	ClassicPic( 0, 400, 80, 80, "jk2/classic/hudleft_innerframe" );
	const float armor = float( player.inventory.armor ) / Max( 1, player.inventory.maxHealth );
	for ( int i = 0; i < 2; ++i ) {
		const float level = idMath::ClampFloat( 0, 1, armor * 2 - ( 1 - i ) );
		renderSystem->SetColor4( 0, 0.613f * level, 0.097f * level, 1 );
		ClassicPic( 0, 400, 80, 80, i == 0 ? "jk2/classic/armor1" : "jk2/classic/armor2" );
	}
	renderSystem->SetColor4( 0, 0.613f, 0.097f, 1 );
	ClassicNumber( 30, 454, player.inventory.armor, false );
	const float health = idMath::ClampFloat( 0, 1, float( player.health ) / Max( 1, player.inventory.maxHealth ) );
	renderSystem->SetColor4( 0.835f * health, 0.015f * health, 0.015f * health, 1 );
	ClassicPic( 0, 400, 80, 80, "jk2/classic/health" );
	renderSystem->SetColor4( 0.835f, 0.015f, 0.015f, 1 );
	ClassicNumber( 16, 440, player.health, true );
	renderSystem->SetColor( colorWhite );
	ClassicPic( 0, 400, 80, 80, "jk2/classic/hudleft" );
	ClassicPic( 560, 400, 80, 80, "jk2/classic/hudright_innerframe" );
	for ( const jk2ForceBinding_t &binding : JK2_FORCE_BINDINGS ) {
		if ( player.spawnArgs.GetInt( binding.rank ) > 0 ) {
			ClassicTicks( true, float( JK2ForceEnergy( player.spawnArgs ) ) / JK2_FORCE_MAX_ENERGY );
			break;
		}
	}
	if ( player.weapon != NULL ) {
		const char *name = player.weapon->spawnArgs.GetString( "classname" );
		if ( idStr::Icmp( name, "weapon_saber" ) == 0 ) {
			static const char *const styles[] = { "jk2/classic/saber_stylesfast", "jk2/classic/saber_stylesmed",
												  "jk2/classic/saber_stylesstrong" };
			renderSystem->SetColor( colorWhite );
			ClassicPic( 560, 400, 80, 40,
						styles[ idMath::ClampInt( 1, 3, cvarSystem->GetCVarInteger( "saberStyle" ) ) - 1 ] );
		} else if ( idStr::Icmp( name, "weapon_baton" ) != 0 && player.weapon->TotalAmmoCount( ) >= 0 ) {
			const int rounds = player.weapon->TotalAmmoCount( );
			int		  maximum;
			if ( player.weapon->ReserveKey( maximum ) == NULL ) {
				maximum = player.inventory.MaxAmmoForAmmoClass(
					&player, rvWeapon::GetAmmoNameForIndex( player.weapon->GetAmmoType( ) ) );
			}
			ClassicTicks( false, float( rounds ) / Max( 1, maximum ) );
			renderSystem->SetColor4( 1, rounds > 0 ? 0.658f : 0, rounds > 0 ? 0.062f : 0, 1 );
			ClassicNumber( 589, 426, rounds, false );
		}
	}
	if ( player.spawnArgs.GetBool( "pending_objective_notice" ) && ( gameLocal.time / 600 ) % 2 == 0 ) {
		renderSystem->SetColor4( 0.835f, 0.015f, 0.015f, 1 );
		ClassicPic( 593, 441, 16, 16, "jk2/classic/message_on" );
	}
	renderSystem->SetColor( colorWhite );
	ClassicPic( 593, 441, 16, 16, "jk2/classic/message_off" );
	ClassicPic( 560, 400, 80, 80, "jk2/classic/hudrightframe" );
	const int forceUntil = player.GetHud( )->State( ).GetInt( "force_select_until" );
	if ( forceUntil > gameLocal.time ||
		 ( switchTime > 0 && switchTime - WEAPON_SWITCH_DELAY + 1400 > gameLocal.time ) ) {
		ClassicSelection( player, selected, forceUntil > gameLocal.time );
	}
	const int	pickupTime = player.GetHud( )->State( ).GetInt( "pickup_until" ) - gameLocal.time;
	const char *pickupIcon = player.GetHud( )->State( ).GetString( "itemicon" );
	if ( pickupTime > 0 && pickupIcon[ 0 ] ) {
		renderSystem->SetColor4( 1, 1, 1, Min( 1.0f, pickupTime / 200.0f ) );
		ClassicPic( 573, 340, 48, 48, pickupIcon );
	}
	const int batteryTime = player.spawnArgs.GetInt( "battery_charge_until" ) - gameLocal.time;
	if ( batteryTime > 0 ) {
		renderSystem->SetColor4( 1, 1, 1, Min( 1.0f, batteryTime / 1000.0f ) );
		ClassicPic( 605, 295, 24, 32, "jk2/classic/battery" );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
