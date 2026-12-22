namespace jkx {
static const char *const campaignColors[] = { "blue", "green", "orange", "purple", "yellow" };

const char *campaignSaberMenu_t::Hilt( int slot ) const {
	if ( slot && type != 1 ) {
		return "";
	}
	return va( "%s_%d", type == 2 ? "dual" : "single", hilt[ slot ] + 1 );
}

const char *campaignSaberMenu_t::Color( int slot ) const {
	return campaignColors[ color[ slot ] ];
}

void campaignSaberMenu_t::Open( idPlayer &actor, int allow ) {
	*this	= { };
	upgrade = allow;
	row		= allow == 2 ? 0 : 1;
	// UI_ResetSaberCvars starts a reward from single_1. Reopening the
	// equipment editor outside a reward keeps the saved pair instead.
	if ( !allow ) {
		const idDict *primary = EquippedSaber( &actor );
		type				  = EquippedSaber( &actor, 2 ) ? 1 : primary && primary->GetBool( "twoHanded" ) ? 2 : 0;
		for ( int i = 0; i < ( type == 1 ? 2 : 1 ); ++i ) {
			const char *name = actor.spawnArgs.GetString( i ? "sab_secondary" : "sab_primary" );
			for ( int j = 0; j < ( type == 2 ? 5 : 9 ); ++j ) {
				hilt[ i ] = j;
				if ( !idStr::Icmp( Hilt( i ), name ) ) {
					break;
				}
				hilt[ i ] = 0;
			}
		}
	}
	for ( int i = 0; i < 2; ++i ) {
		const char *current = i ? g_saber2_color.GetString( ) : g_saber_color.GetString( );
		if ( !allow ) {
			current = actor.spawnArgs.GetString( i ? "sab_color2_1" : "sab_color1_1", current );
		}
		for ( int j = 0; j < 5; ++j ) {
			if ( !idStr::Icmp( current, campaignColors[ j ] ) ) {
				color[ i ] = j;
			}
		}
	}
	// UI_UpdateFightingStyleChoices checks Fast first, even for
	// Fast + Strong. Two consecutive styles force the final choice.
	const int known = SaberStylesKnown( actor.spawnArgs );
	if ( !upgrade ) {
		style = idMath::ClampInt( 1, 3, actor.spawnArgs.GetInt( "sab_singleStyle", "2" ) );
	} else if ( known & ( 1 << 1 ) ) {
		style	  = known & ( 1 << 2 ) ? 3 : 2;
		alternate = style == 2 ? 3 : 0;
	} else if ( known & ( 1 << 2 ) ) {
		style	  = 1;
		alternate = known & ( 1 << 3 ) ? 0 : 3;
	} else {
		style	  = 2;
		alternate = known & ( 1 << 3 ) ? 1 : 0;
	}
}

void campaignSaberMenu_t::Cycle( int direction ) {
	rejected = false;
	if ( !row ) {
		type	  = ( type + direction + 3 ) % 3;
		hilt[ 0 ] = hilt[ 1 ] = 0;
	} else if ( row <= 2 ) {
		const int count = type == 2 ? 5 : 9;
		int		 &index = hilt[ row - 1 ];
		index			= ( index + direction + count ) % count;
	} else if ( row <= 4 ) {
		int &index = color[ row - 3 ];
		index	   = ( index + direction + 5 ) % 5;
	} else if ( alternate ) {
		const int old = style;
		style		  = alternate;
		alternate	  = old;
	}
}

bool campaignSaberMenu_t::Apply( idPlayer &actor ) const {
	const idStr	  first		= Hilt( 0 );
	const idStr	  second	= Hilt( 1 );
	const idDict *primary	= SaberDefinition( first );
	const idDict *secondary = SaberDefinition( second );
	if ( !AcademySaber( &actor ) || actor.health <= 0 || !ValidHilt( primary ) ||
		 primary->GetBool( "twoHanded" ) != ( type == 2 ) ||
		 ( type == 1 && ( !ValidHilt( secondary ) || secondary->GetBool( "twoHanded" ) ) ) ) {
		return false;
	}
	g_saber.SetString( first );
	g_saber2.SetString( second );
	g_saber_color.SetString( Color( 0 ) );
	g_saber2_color.SetString( Color( 1 ) );
	if ( !SetSaber( actor, first, second, false, true ) ) {
		return false;
	}
	if ( upgrade ) {
		idDict	 &args	   = actor.spawnArgs;
		const int selected = type == 2 ? 7 : type == 1 ? 6 : style;
		args.SetInt( "sab_stylesKnown", LearnHiltStyleSP( SaberStylesKnown( args ), selected ) );
		args.SetInt( "sab_style", selected );
		if ( !type ) {
			args.SetInt( "sab_singleStyle", style );
			g_fighting_style.SetInteger( style );
		}
		args.Delete( "saber_menu" );
	}
	return true;
}
}
