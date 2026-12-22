#pragma once
#include "SaberProfile.h"
#include "HiltAttack.h"

namespace jkx {
inline bool ManualBladeOffJK3( const idDict &def, int zeroBasedBlade ) {
	return ManualBladeOffJK3( zeroBasedBlade, def.GetInt( "bladeStyle2Start" ), def.GetBool( "noManualDeactivate" ),
							  def.GetBool( "noManualDeactivate2" ) );
}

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

inline int HiltAttackJK3( const idDict &args, const char *key, int hilt = 0 ) {
	const idDict *primary =
		hilt == 2 ? NULL : SaberDefinition( args.GetString( "sab_primary", args.GetString( "saber" ) ) );
	const idDict *secondary =
		hilt == 1 ? NULL : SaberDefinition( args.GetString( "sab_secondary", args.GetString( "saber2" ) ) );
	const int	  first		= primary ? HiltMoveNameJK3( primary->GetString( key ), idStr::Icmp ) : -1;
	const int	  second	= secondary ? HiltMoveNameJK3( secondary->GetString( key ), idStr::Icmp ) : -1;
	return HiltAttackChoiceJK3( first, second );
}

// PM_CheckJump and PM_TryRoll check the equipment even when a paired
// blade is dark. Keep the script keys separate from the .sab keywords.
inline bool HiltRestrictsMovementJK3( const idDict &args, const char *flag ) {
	const idDict *primary	= SaberDefinition( args.GetString( "sab_primary" ) );
	const idDict *secondary = SaberDefinition( args.GetString( "sab_secondary" ) );
	return ( primary && primary->GetBool( flag ) ) || ( secondary && secondary->GetBool( flag ) );
}

inline int HiltStyleJK3( const char *name ) {
	static const char *const styles[] = { "", "fast", "medium", "strong", "desann", "tavion", "dual", "staff" };
	for ( int i = 1; i < 8; ++i ) {
		if ( !idStr::Icmp( name, styles[ i ] ) ) {
			return i;
		}
	}
	return 0;
}

// Original saberStyle grants exactly one style. Later Academy definitions
// can teach and prohibit styles independently, including on the same hilt.
inline int HiltStylesLearnedJK3( const idDict *def ) {
	if ( !def ) {
		return 0;
	}
	const int style = HiltStyleJK3( def->GetString( "saberStyle" ) );
	return def->FindKey( "stylesLearned" ) ? def->GetInt( "stylesLearned" ) & 0xfe : style ? 1 << style : 0;
}

inline int HiltStylesForbiddenJK3( const idDict *def ) {
	if ( !def ) {
		return 0;
	}
	const int style = HiltStyleJK3( def->GetString( "saberStyle" ) );
	return def->FindKey( "stylesForbidden" ) ? def->GetInt( "stylesForbidden" ) & 0xfe
		   : style							 ? 0xfe & ~( 1 << style )
											 : 0;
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
