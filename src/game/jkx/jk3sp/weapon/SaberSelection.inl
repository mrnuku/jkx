// Copyright (C) 2026 JKX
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

// UI_ResetSaberCvars resets only the hilt pair. Color survives re-entry.
void campaignSaberMenu_t::ResetHiltPreferences( ) const {
	g_saber.SetString( Hilt( 0 ) );
	g_saber2.SetString( Hilt( 1 ) );
}

void campaignSaberMenu_t::Open( idPlayer &actor, int allow, bool create ) {
	*this	= { };
	upgrade = allow;
	row		= allow == 2 ? 0 : 1;
	story	= actor.spawnArgs.GetInt( "selection_reward" );
	// resetsabercvardefaults only runs for character creation. A reward
	// starts from the campaign's own hilts, not another save's preferences.
	creation = create && !allow && !story;
	if ( creation ) {
		ResetHiltPreferences( );
	} else if ( !allow || story ) {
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
		if ( !creation && ( !allow || story ) ) {
			current = actor.spawnArgs.GetString( i ? "sab_color2_1" : "sab_color1_1", current );
		}
		for ( int j = 0; j < 5; ++j ) {
			if ( !idStr::Icmp( current, campaignColors[ j ] ) ) {
				color[ i ] = j;
			}
		}
	}
	if ( !upgrade ) {
		style = CurrentFightingStyleSP( actor.spawnArgs.GetInt( "sab_singleStyle", "2" ) );
	} else {
		const int			   known   = SaberStylesKnown( actor.spawnArgs );
		const styleChoicesSP_t choices = FightingStyleChoicesSP( known );
		// UI_UpdateFightingStyleChoices leaves the allowed group at zero
		// for a player without a known single style, even with Fast as default.
		fixedStyle					   = !choices.alternate && ( known & ( ( 1 << 1 ) | ( 1 << 2 ) | ( 1 << 3 ) ) );
		style						   = choices.first;
		alternate					   = choices.alternate;
	}
	if ( story ) {
		const idDict &args = actor.spawnArgs;
		currentStyle	   = CurrentFightingStyleSP( args.GetInt( "sab_style", "2" ) );
		if ( story == 7 ) {
			// saberstyle.menu offers Fast and Strong and leaves equipment alone.
			row		  = 5;
			style	  = 1;
			alternate = 3;
		} else {
			type   = idMath::ClampInt( 0, 2, args.GetInt( "selection_type", va( "%d", type ) ) );
			option = type;
			for ( int i = 0; i < 2; ++i ) {
				hilt[ i ] = idMath::ClampInt( 0, type == 2 ? 4 : 8,
											  args.GetInt( va( "selection_hilt%d", i ), va( "%d", hilt[ i ] ) ) );
				color[ i ] =
					idMath::ClampInt( 0, 4, args.GetInt( va( "selection_color%d", i ), va( "%d", color[ i ] ) ) );
			}
		}
		if ( alternate && args.GetInt( "selection_style" ) == alternate ) {
			const int prior = style;
			style			= alternate;
			alternate		= prior;
		}
	}
	// Restoring the pending selection is not another type-button action.
	motion.RestoreCampaign( type );
}

void campaignSaberMenu_t::SaveChoices( idPlayer &actor ) const {
	idDict &args = actor.spawnArgs;
	args.SetInt( "selection_style", style );
	args.SetInt( "selection_type", type );
	for ( int i = 0; i < 2; ++i ) {
		args.SetInt( va( "selection_hilt%d", i ), hilt[ i ] );
		args.SetInt( va( "selection_color%d", i ), color[ i ] );
	}
}

void campaignSaberMenu_t::Cycle( int direction ) {
	rejected = false;
	if ( !row ) {
		type	  = ( type + direction + 3 ) % 3;
		motion.Select( false, type );
		hilt[ 0 ] = hilt[ 1 ] = 0;
	} else if ( row <= 2 ) {
		const int count = type == 2 ? 5 : 9;
		int		 &index = hilt[ row - 1 ];
		index			= ( index + direction + count ) % count;
	} else if ( row <= 4 ) {
		int &index = color[ row - 3 ];
		index	   = ( index + direction + 5 ) % 5;
	} else if ( story == 7 && row == 5 && alternate ) {
		const int old = style;
		style		  = alternate;
		alternate	  = old;
	}
}

void campaignSaberMenu_t::SavePreferences( ) const {
	g_saber.SetString( Hilt( 0 ) );
	g_saber2.SetString( Hilt( 1 ) );
	g_saber_color.SetString( Color( 0 ) );
	g_saber2_color.SetString( Color( 1 ) );
}

bool campaignSaberMenu_t::Apply( idPlayer &actor ) const {
	if ( !AcademySaber( &actor ) || actor.health <= 0 ) {
		return false;
	}
	if ( story == 7 ) {
		// UI_UpdateFightingStyle teaches the live player the new style.
		// Switching to it or replacing the current hilt is not part of this reward.
		actor.spawnArgs.SetInt( "sab_stylesKnown", LearnHiltStyleSP( SaberStylesKnown( actor.spawnArgs ), style ) );
		actor.spawnArgs.Delete( "saber_menu" );
		return true;
	}
	const idStr	  first		= Hilt( 0 );
	const idStr	  second	= Hilt( 1 );
	const idDict *primary	= SaberDefinition( first );
	const idDict *secondary = SaberDefinition( second );
	if ( !ValidHilt( primary ) || primary->GetBool( "twoHanded" ) != ( type == 2 ) ||
		 ( type == 1 && ( !ValidHilt( secondary ) || secondary->GetBool( "twoHanded" ) ) ) ) {
		return false;
	}
	SavePreferences( );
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
