// Academy SP equipment. The player owns the saved selection independently of weapon switches.
namespace jkx {
static idCVar g_saber( "g_saber", "single_1", CVAR_GAME | CVAR_ARCHIVE, "Academy primary hilt" );
static idCVar g_saber2( "g_saber2", "", CVAR_GAME | CVAR_ARCHIVE, "Academy secondary hilt" );
static idCVar g_saber_color( "g_saber_color", "yellow", CVAR_GAME | CVAR_ARCHIVE, "Academy primary color" );
static idCVar g_saber2_color( "g_saber2_color", "yellow", CVAR_GAME | CVAR_ARCHIVE, "Academy secondary color" );

static bool AcademySaber( const idPlayer *player ) {
	return player && GameVariant( player->GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK3SP;
}

static const idDict *SaberDefinition( const char *name ) {
	if ( !*name || strlen( name ) > 64 ||
		 strspn( name, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_" ) != strlen( name ) ) {
		return NULL;
	}
	return gameLocal.FindEntityDefDict( va( "jk3_saber_%s", name ), false );
}

static const idDict *EquippedSaber( const idPlayer *player, int slot = 1 ) {
	if ( !AcademySaber( player ) ) {
		return NULL;
	}
	return SaberDefinition( player->spawnArgs.GetString( slot == 1 ? "sab_primary" : "sab_secondary" ) );
}

static bool ValidHilt( const idDict *def ) {
	if ( !def || def->GetFloat( "saberLength", "32" ) <= 0 ) {
		return false;
	}
	const idDeclModelDef *model =
		static_cast<const idDeclModelDef *>( declManager->FindType( DECL_MODELDEF, def->GetString( "hilt" ), false ) );
	return model && model->ModelHandle( ) && !model->ModelHandle( )->IsDefaultModel( );
}

static bool SetSaber( idPlayer &actor, const char *first, const char *second ) {
	const idDict *primary	= SaberDefinition( first );
	const idDict *secondary = *second ? SaberDefinition( second ) : NULL;
	if ( !ValidHilt( primary ) ||
		 ( *second && ( !ValidHilt( secondary ) || primary->GetBool( "twoHanded" ) ||
						secondary->GetBool( "twoHanded" ) || secondary->GetBool( "notInOffhand" ) ) ) ) {
		gameLocal.Printf( "Saber selection rejected [%s] [%s]\n", first, second );
		return false;
	}
	idDict &args = actor.spawnArgs;
	args.Set( "sab_primary", first );
	args.Set( "sab_secondary", second );
	for ( int i = 1; i <= 2; ++i ) {
		const idDict *def	= i == 1 ? primary : secondary;
		const int	  count = def ? def->GetInt( "numBlades", "1" ) : 0;
		args.SetInt( va( "sab_mask%d", i ), ( 1 << count ) - 1 );
		for ( int blade = 1; blade <= count; ++blade ) {
			const char *color = i == 1 ? g_saber_color.GetString( ) : g_saber2_color.GetString( );
			args.Set( va( "sab_color%d_%d", i, blade ), color );
		}
	}
	return true;
}

static void InitSabers( idPlayer &actor ) {
	if ( AcademySaber( &actor ) && !actor.spawnArgs.FindKey( "sab_primary" ) &&
		 !SetSaber( actor, g_saber.GetString( ), g_saber2.GetString( ) ) ) {
		actor.spawnArgs.Set( "sab_primary", "" );
	}
}

static int SaberStyleJK3( const idPlayer &actor ) {
	const idDict &args = actor.spawnArgs;
	if ( args.GetInt( "sab_mask2" ) ) {
		return 6;
	}
	const idDict *primary = EquippedSaber( &actor );
	if ( primary && primary->GetInt( "numBlades", "1" ) > 1 ) {
		return args.GetInt( "sab_mask1" ) > 1 ? 7 : 2;
	}
	return idMath::ClampInt( 1, 3, args.GetInt( "sab_singleStyle", "2" ) );
}

static void CopySaberState( const idDict &from, idDict &to ) {
	if ( &from == &to ) {
		return;
	}
	const idKeyValue *entry = NULL;
	while ( ( entry = from.MatchPrefix( "sab_", entry ) ) != NULL ) {
		to.Set( entry->GetKey( ), entry->GetValue( ) );
	}
}

static bool CanThrowSaber( const idPlayer &actor ) {
	const idDict *def = EquippedSaber( &actor );
	return !def || def->GetBool( "throwable", "1" ) ||
		   ( actor.spawnArgs.GetInt( "sab_mask1" ) == 1 && def->GetBool( "singleBladeThrowable" ) );
}

static void SaberCommand( const idCmdArgs &cmd ) {
	idPlayer  *actor = gameLocal.GetLocalPlayer( );
	const bool cycle = !idStr::Icmp( cmd.Argv( 0 ), "saberAttackCycle" );
	const bool color = !idStr::Icmp( cmd.Argv( 0 ), "saberColor" );
	if ( !AcademySaber( actor ) ) {
		if ( cycle && actor && !gameLocal.isMultiplayer && actor->GetGameTitle( ) == GAME_JK2 ) {
			saberStyle.SetInteger( saberStyle.GetInteger( ) % 3 + 1 );
		} else if ( color && cmd.Argc( ) == 2 ) {
			saberColor.SetString( cmd.Argv( 1 ) );
		} else if ( color ) {
			gameLocal.Printf( "saberColor %s\n", saberColor.GetString( ) );
		}
		return;
	}
	InitSabers( *actor );
	idDict		 &args	  = actor->spawnArgs;
	const idDict *primary = EquippedSaber( actor );
	if ( !idStr::Icmp( cmd.Argv( 0 ), "saber" ) ) {
		if ( cmd.Argc( ) > 1 && idStr::Icmp( cmd.Argv( 1 ), "?" ) ) {
			const char *second = cmd.Argv( 2 );
			if ( !idStr::Icmp( second, "none" ) || !idStr::Icmp( second, "remove" ) ) {
				second = "";
			}
			if ( cmd.Argc( ) > 3 || !SetSaber( *actor, cmd.Argv( 1 ), second ) ) {
				return;
			}
			g_saber.SetString( cmd.Argv( 1 ) );
			g_saber2.SetString( second );
		}
	} else if ( cycle && primary ) {
		if ( EquippedSaber( actor, 2 ) ) {
			args.SetInt( "sab_mask2", args.GetInt( "sab_mask2" ) ? 0 : 1 );
		} else if ( primary->GetInt( "numBlades", "1" ) > 1 ) {
			args.SetInt( "sab_mask1",
						 args.GetInt( "sab_mask1" ) > 1 ? 1 : ( 1 << primary->GetInt( "numBlades" ) ) - 1 );
		} else {
			args.SetInt( "sab_singleStyle", SaberStyleJK3( *actor ) % 3 + 1 );
		}
	} else {
		const int	  slot = atoi( cmd.Argv( 1 ) );
		const idDict *def  = EquippedSaber( actor, slot );
		if ( slot < 1 || slot > 2 || !def ) {
			return;
		}
		const int count = def->GetInt( "numBlades", "1" );
		if ( color ) {
			if ( cmd.Argc( ) < 3 || cmd.Argc( ) > count + 2 ) {
				return;
			}
			for ( int i = 2; i < cmd.Argc( ); ++i ) {
				const char *value = cmd.Argv( i );
				if ( idStr::Icmp( value, "yellow" ) && idStr::Icmp( value, "orange" ) && idStr::Icmp( value, "blue" ) &&
					 idStr::Icmp( value, "green" ) && idStr::Icmp( value, "purple" ) && idStr::Icmp( value, "red" ) ) {
					return;
				}
			}
			for ( int i = 2; i < cmd.Argc( ); ++i ) {
				args.Set( va( "sab_color%d_%d", slot, i - 1 ), cmd.Argv( i ) );
			}
			( slot == 1 ? g_saber_color : g_saber2_color ).SetString( cmd.Argv( 2 ) );
		} else {
			const int blade = atoi( cmd.Argv( 2 ) );
			if ( blade < 1 || blade > count ) {
				return;
			}
			const int	bit	   = 1 << ( blade - 1 );
			const char *key	   = slot == 1 ? "sab_mask1" : "sab_mask2";
			const int	mask   = args.GetInt( key );
			const bool	enable = cmd.Argc( ) == 3 ? !( mask & bit ) : atoi( cmd.Argv( 3 ) ) != 0;
			args.SetInt( key, enable ? mask | bit : mask & ~bit );
		}
	}
	gameLocal.Printf( "Academy saber [%s] [%s] blades=%d/%d style=%d colors=%s/%s/%s\n",
					  args.GetString( "sab_primary" ), args.GetString( "sab_secondary" ), args.GetInt( "sab_mask1" ),
					  args.GetInt( "sab_mask2" ), SaberStyleJK3( *actor ), args.GetString( "sab_color1_1" ),
					  args.GetString( "sab_color1_2" ), args.GetString( "sab_color2_1" ) );
}
}

void jkxWeaponSaber::RegisterCommands( ) {
	cmdSystem->AddCommand( "saber", jkx::SaberCommand, CMD_FL_GAME, "select Academy hilts" );
	cmdSystem->AddCommand( "saberBlade", jkx::SaberCommand, CMD_FL_GAME, "toggle an Academy blade" );
	cmdSystem->AddCommand( "saberColor", jkx::SaberCommand, CMD_FL_GAME, "select blade color" );
	cmdSystem->AddCommand( "saberAttackCycle", jkx::SaberCommand, CMD_FL_GAME, "cycle saber style or active blades" );
}
