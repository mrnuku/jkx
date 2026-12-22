#pragma once

namespace jkx {
inline int SaberStyleBits( ) {
	return gameLocal.GameVariant( ) == gameVariant_t::JK3MP ? 3 : 2;
}

inline const idDict *SaberDefinition( const char *name ) {
	if ( !name || !*name || strlen( name ) > 64 ||
		 strspn( name, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_" ) != strlen( name ) ) {
		return NULL;
	}
	return gameLocal.FindEntityDefDict( va( "jk3_saber_%s", name ), false );
}

inline bool ValidHilt( const idDict *def ) {
	if ( !def || def->GetFloat( "saberLength", "32" ) <= 0 ) {
		return false;
	}
	const int blades = def->GetInt( "numBlades", "1" );
	if ( blades < 1 || blades > 8 ) {
		return false;
	}
	const idDeclModelDef *model =
		static_cast<const idDeclModelDef *>( declManager->FindType( DECL_MODELDEF, def->GetString( "hilt" ), false ) );
	return model && model->ModelHandle( ) && !model->ModelHandle( )->IsDefaultModel( );
}

inline void BindSabersJK3( idPlayer &actor, const idDict *primary, const idDict *secondary, const char *first,
						   const char *second, const char *primaryColor, const char *secondaryColor,
						   bool retainPrimary = false ) {
	idDict &args = actor.spawnArgs;
	// Two definitions can use the same hilt model with different sockets.
	// Recoloring an unchanged pair leaves the old endpoints valid.
	const bool primaryChanged	= idStr::Icmp( args.GetString( "sab_primary" ), first ) != 0;
	const bool secondaryChanged = idStr::Icmp( args.GetString( "sab_secondary" ), second ) != 0;
	if ( primaryChanged || secondaryChanged ) {
		jkxSaberMoveController::InvalidateHeldPose( actor, primaryChanged, secondaryChanged );
	}
	args.Set( "sab_primary", first );
	args.SetInt( "sab_maxChain", primary->GetInt( "maxChain" ) );
	args.Set( "sab_secondary", second );
	// A campaign off-hand pickup retains the active blades and individual
	// colors of the unchanged primary hilt.
	for ( int i = !primaryChanged && retainPrimary ? 2 : 1; i <= 2; ++i ) {
		const idDict *def	= i == 1 ? primary : secondary;
		const int	  count = def ? def->GetInt( "numBlades", "1" ) : 0;
		for ( int blade = count + 1; blade <= 8; ++blade ) {
			args.Delete( va( "sab_color%d_%d", i, blade ) );
		}
		args.SetInt( va( "sab_mask%d", i ), ( 1 << count ) - 1 );
		for ( int blade = 1; blade <= count; ++blade ) {
			const char *color = i == 1 ? primaryColor : secondaryColor;
			if ( !color || !*color ) {
				color = def->GetString( va( "saberColor%d", blade ), def->GetString( "saberColor", "red" ) );
			}
			args.Set( va( "sab_color%d_%d", i, blade ), color );
		}
	}
}
} // namespace jkx
