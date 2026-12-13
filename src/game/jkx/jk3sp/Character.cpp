// Jedi Academy SP g_client.cpp G_InitPlayerFromCvars and ui_main.cpp UI_SetSexandSoundForModel.
#include "../../../idlib/precompiled.h"
#pragma hdrstop
#include "../../Game_local.h"
#include "Character.h"

namespace {
constexpr int flags = CVAR_GAME | CVAR_ARCHIVE;
idCVar		  charModel( "g_char_model", "jedi_tf", flags, "Academy character family" );
idCVar		  charHead( "g_char_skin_head", "head_a1", flags, "Academy head" );
idCVar		  charTorso( "g_char_skin_torso", "torso_a1", flags, "Academy torso" );
idCVar		  charLegs( "g_char_skin_legs", "lower_a1", flags, "Academy legs" );
idCVar		  charRed( "g_char_color_red", "255", flags | CVAR_INTEGER, "Academy red", 0, 255 );
idCVar		  charGreen( "g_char_color_green", "255", flags | CVAR_INTEGER, "Academy green", 0, 255 );
idCVar		  charBlue( "g_char_color_blue", "255", flags | CVAR_INTEGER, "Academy blue", 0, 255 );

bool ValidPart( const idStr &name ) {
	if ( name.IsEmpty( ) || name.Length( ) > 32 ) {
		return false;
	}
	for ( int i = 0; i < name.Length( ); ++i ) {
		if ( !idStr::CharIsAlpha( name[ i ] ) && !idStr::CharIsNumeric( name[ i ] ) && name[ i ] != '_' ) {
			return false;
		}
	}
	return true;
}
}

namespace jkx {
bool UsesAcademyCharacter( const idEntity &actor ) {
	return GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK3SP &&
		   actor.spawnArgs.GetBool( "custom_character" );
}

void characterSelection_t::FromCvars( ) {
	model = charModel.GetString( );
	head  = charHead.GetString( );
	torso = charTorso.GetString( );
	legs  = charLegs.GetString( );
	color.Set( charRed.GetFloat( ), charGreen.GetFloat( ), charBlue.GetFloat( ) );
}

idStr characterSelection_t::SkinName( ) const {
	return "jk3/" + model + "/" + head + "_" + torso + "_" + legs;
}

bool characterSelection_t::Resolve( ) {
	if ( !ValidPart( model ) || !ValidPart( head ) || !ValidPart( torso ) || !ValidPart( legs ) ) {
		return false;
	}
	const idDict *profile = gameLocal.FindEntityDefDict( "appearance_" + model, false );
	if ( !profile || !declManager->FindSkin( SkinName( ), false ) ) {
		return false;
	}
	voice = profile->GetString( "voice" );
	sex	  = profile->GetString( "sex" );
	return !voice.IsEmpty( ) && !sex.IsEmpty( );
}
}
