#include "UserInfo.h"
#include "ForceLoadout.h"

namespace jkx {
static idCVar g_userinfoValidate( "g_userinfoValidate", "25165823", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
								  "Academy multiplayer userinfo validation mask" );

struct userInfoFieldMP_t {
	int			bit;
	const char *key;
	const char *fallback;
};

// OpenJK 36fda213 and later. Preserve the retail field indices for the
// options that apply to idDict. A null fallback marks a forbidden field.
static constexpr userInfoFieldMP_t userInfoFieldsMP[] = { { 0, "cl_guid", nullptr },
														  { 1, "cl_punkbuster", nullptr },
														  { 3, "ui_name", "badinfo" },
														  { 6, "model", "kyle" },
														  { 7, "forcepowers", defaultForcePowers },
														  { 8, "color1", "4" },
														  { 9, "color2", "4" },
														  { 10, "ui_handicap", "100" },
														  { 13, "saber1", "Kyle" },
														  { 14, "saber2", "none" },
														  { 15, "char_color_red", "255" },
														  { 16, "char_color_green", "255" },
														  { 17, "char_color_blue", "255" } };

bool ValidateUserInfoMP( gameVariant_t variant, const idDict &info ) {
	const bool academy = variant == gameVariant_t::JK3MP;
	if ( !academy && variant != gameVariant_t::JK2MP ) {
		return true;
	}
	const int mask = g_userinfoValidate.GetInteger( );
	for ( int i = 0; i < info.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = info.GetKeyVal( i );
		if ( !ValidUserInfoTextMP( entry->GetKey( ), academy, mask ) ||
			 !ValidUserInfoTextMP( entry->GetValue( ), academy, mask ) ) {
			return false;
		}
	}
	if ( !academy ) {
		return true;
	}
	// Only the mapped fields count against Academy's MAX_INFO_STRING.
	// The engine bounds the full native dictionary independently.
	int bytes = 0;
	for ( const userInfoFieldMP_t &field : userInfoFieldsMP ) {
		const idKeyValue *entry = info.FindKey( field.key );
		if ( ( mask & ( 1 << field.bit ) ) && ( entry != nullptr ) != ( field.fallback != nullptr ) ) {
			return false;
		}
		if ( entry ) {
			bytes += entry->GetKey( ).Length( ) + entry->GetValue( ).Length( ) + 2;
		}
	}
	return !( mask & userInfoSizeJK3MP ) || ( bytes > 0 && bytes < 1024 );
}

static void ResetUserInfoMP( gameVariant_t variant, idDict &info ) {
	// Raven replaces a malformed initial identity with "badinfo". Supply
	// the default Academy fields too so later deltas have a valid base.
	info.Clear( );
	for ( const userInfoFieldMP_t &field : userInfoFieldsMP ) {
		if ( field.fallback && ( variant == gameVariant_t::JK3MP || field.bit == 3 ) ) {
			info.Set( field.key, field.fallback );
		}
	}
}

bool CleanUserNameMP( idDict &info ) {
	char		name[ netNameBytesMP ];
	const char *input = info.GetString( "ui_name" );
	ClientCleanNameMP( input, name );
	if ( !idStr::Cmp( input, name ) ) {
		return false;
	}
	info.Set( "ui_name", name );
	return true;
}

static void ToggleUserInfoValidationJK3MP( const idCmdArgs &args ) {
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != gameVariant_t::JK3MP ) {
		return;
	}
	static constexpr const char *extra[] = { "size", "slashes", "extended ASCII", "control characters" };
	const int					 mask	 = g_userinfoValidate.GetInteger( );
	for ( int bit = 0; bit <= 24; ++bit ) {
		const char *label = bit >= 21 ? extra[ bit - 21 ] : nullptr;
		for ( const userInfoFieldMP_t &field : userInfoFieldsMP ) {
			if ( field.bit == bit ) {
				label = field.key;
				break;
			}
		}
		if ( !label ) {
			continue;
		}
		if ( args.Argc( ) == 1 ) {
			gameLocal.Printf( "%2d [%c] %s\n", bit, mask & ( 1 << bit ) ? 'X' : ' ', label );
		} else if ( args.Argc( ) == 2 && !idStr::Cmp( args.Argv( 1 ), va( "%d", bit ) ) ) {
			g_userinfoValidate.SetInteger( mask ^ ( 1 << bit ) );
			gameLocal.Printf( "%2d [%c] %s\n", bit, mask & ( 1 << bit ) ? ' ' : 'X', label );
			return;
		}
	}
	if ( args.Argc( ) != 1 ) {
		gameLocal.Printf( "usage: toggleuserinfovalidation [index]\n" );
	}
}
} // namespace jkx
