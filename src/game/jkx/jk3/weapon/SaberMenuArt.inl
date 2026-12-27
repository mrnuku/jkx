#include "../../jk3mp/SaberHilts.h"

namespace {
const char *SaberLabel( int index ) {
	return common->GetLocalizedString( va( "#str_%d", 91200500 + index ) );
}

void SaberArt( const char *name, float x, float y, float width, float height ) {
	renderSystem->SetColor( colorWhite );
	renderSystem->DrawStretchPic( x, y, width, height, 0, 0, 1, 1,
								  declManager->FindMaterial( va( "jk3/saber_menu/%s", name ) ) );
}

const char *HiltLabel( const char *name ) {
	// The catalog has nine single and five staff labels. Kyle has a
	// literal proper name in the profile, outside the two feeders.
	for ( int i = 2; i < 16; ++i ) {
		if ( !idStr::Icmp( name, jkx::hiltNames[ i ] ) ) {
			return SaberLabel( 10 + i - 2 );
		}
	}
	const idDict *profile = gameLocal.FindEntityDefDict( va( "jk3_saber_%s", name ), false );
	return profile ? profile->GetString( "name" ) : SaberLabel( 24 );
}

// Menu_UpdatePosition adds the menu border before Item_SetScreenCoords
// adds the item's own border. The same offsets apply to the mouse bounds.
void SaberBorderMP( int x, int y, int width, int height, const idVec4 &color ) {
	ForcePanelMP( x, y, width, 1, color );
	ForcePanelMP( x, y + height - 1, width, 1, color );
	ForcePanelMP( x, y + 1, 1, height - 2, color );
	ForcePanelMP( x + width - 1, y + 1, 1, height - 2, color );
}

void BindSaberDocument( idUserInterface *&document, const char *path, const char *const *images,
						const char *const *keys, int count ) {
	const bool retained = cvarSystem->GetCVarBool( "ui_retained" );
	if ( !retained && document ) {
		uiManager->DeAlloc( document );
		document = NULL;
	}
	if ( retained && !document ) {
		document = uiManager->FindGui( path, true, true );
		if ( document ) {
			for ( int i = 0; i < count; ++i ) {
				const idMaterial *image = declManager->FindMaterial( va( "jk3/saber_menu/%s", images[ i ] ), false );
				if ( !image || image->GetState( ) == DS_DEFAULTED || !image->ImageName( ) || !*image->ImageName( ) ) {
					uiManager->DeAlloc( document );
					document = NULL;
					break;
				}
				// Retain the additive blade chips as well as the scrolling focus panels.
				document->SetStateString( keys ? keys[ i ] : images[ i ],
										  va( "q4-decl/jk3/saber_menu/%s", images[ i ] ) );
			}
		}
	}
}
}
