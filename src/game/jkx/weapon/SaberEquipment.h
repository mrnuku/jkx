#pragma once

namespace jkx {
inline int SaberStyleBits( ) {
	return gameLocal.GameVariant( ) == gameVariant_t::JK3MP ? 3 : 2;
}

inline const idDict *SaberDefinition( const char *name ) {
	if ( !*name || strlen( name ) > 64 ||
		 strspn( name, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_" ) != strlen( name ) ) {
		return NULL;
	}
	return gameLocal.FindEntityDefDict( va( "jk3_saber_%s", name ), false );
}

inline bool ValidHilt( const idDict *def ) {
	if ( !def || def->GetFloat( "saberLength", "32" ) <= 0 ) {
		return false;
	}
	const idDeclModelDef *model =
		static_cast<const idDeclModelDef *>( declManager->FindType( DECL_MODELDEF, def->GetString( "hilt" ), false ) );
	return model && model->ModelHandle( ) && !model->ModelHandle( )->IsDefaultModel( );
}

inline void BindSabersJK3( idDict &args, const idDict *primary, const idDict *secondary, const char *first,
						   const char *second, const char *primaryColor, const char *secondaryColor ) {
	args.Set( "sab_primary", first );
	args.SetInt( "sab_maxChain", primary->GetInt( "maxChain" ) );
	args.Set( "sab_secondary", second );
	for ( int i = 1; i <= 2; ++i ) {
		const idDict *def	= i == 1 ? primary : secondary;
		const int	  count = def ? def->GetInt( "numBlades", "1" ) : 0;
		for ( int blade = count + 1; blade <= 8; ++blade ) {
			args.Delete( va( "sab_color%d_%d", i, blade ) );
		}
		args.SetInt( va( "sab_mask%d", i ), ( 1 << count ) - 1 );
		for ( int blade = 1; blade <= count; ++blade ) {
			const char *color = i == 1 ? primaryColor : secondaryColor;
			args.Set( va( "sab_color%d_%d", i, blade ), color );
		}
	}
}
} // namespace jkx
