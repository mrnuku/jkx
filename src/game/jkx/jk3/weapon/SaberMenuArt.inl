// Copyright (C) 2026 JKX
#include "HiltLabel.h"
using jkx::HiltLabel;

namespace {
const char *SaberLabel( int index ) {
	return common->GetLocalizedString( va( "#str_%d", 91200500 + index ) );
}

void BindSaberDocument( idUserInterface *&document, const char *path, const char *const *images,
						const char *const *keys, int count ) {
	if ( !document ) {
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
