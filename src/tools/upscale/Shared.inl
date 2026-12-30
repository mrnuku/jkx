// Copyright (C) 2026 JKX
// Included in jkxUpscale after the mounted-file cache and job implementation.
namespace {
bool SelectedNamespace( const char *path, int titles ) {
	return ( titles && !idStr::Icmpn( path, "textures/jkx/", 13 ) ) ||
		   ( ( titles & 1 ) && !idStr::Icmpn( path, "textures/jk2/", 13 ) ) ||
		   ( ( titles & 2 ) && !idStr::Icmpn( path, "textures/jk3/", 13 ) );
}

bool SharedImage( const idStr &image, int titles ) {
	if ( !SelectedNamespace( image, titles ) || image.Find( ".." ) >= 0 || image.Find( '\\' ) >= 0 ||
		 image.Find( ':' ) >= 0 ) {
		return false;
	}
	const char *asset = image.c_str( ) + 13;
	return !idStr::Icmpn( image, "textures/jkx/", 13 ) || !idStr::Icmpn( asset, "models/players/", 15 ) ||
		   !idStr::Icmpn( asset, "models/weapons2/", 16 ) || !idStr::Icmpn( asset, "models/weapons/", 15 );
}

// Inspect converted declarations without forcing a parse. Parsing all these
// materials would upload and pin images from every campaign before the menu.
// Both view and world skins name their canonical diffuse source here.
void CollectSharedImages( int titles, idDict &images ) {
	const int	 count = declManager->GetNumDecls( DECL_MATERIAL );
	idList<char> text;
	for ( int i = 0; i < count; ++i ) {
		const idDecl *decl = declManager->DeclByIndex( DECL_MATERIAL, i, false );
		if ( !decl || !SelectedNamespace( decl->GetName( ), titles ) || decl->IsImplicit( ) ) {
			continue;
		}
		const int length = decl->GetTextLength( );
		if ( length <= 0 ) {
			continue;
		}
		text.SetNum( length + 1, false );
		decl->GetText( text.Ptr( ) );
		if ( !strstr( text.Ptr( ), "textures/jkx/" ) && !strstr( text.Ptr( ), "models/players/" ) &&
			 !strstr( text.Ptr( ), "models/weapons" ) ) {
			continue;
		}
		idLexer lexer( text.Ptr( ), length, decl->GetName( ),
					   LEXFL_ALLOWPATHNAMES | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOFATALERRORS );
		idToken token;
		idToken image;
		bool	flat	 = false;
		bool	specular = false;
		int		diffuse	 = 0;
		while ( lexer.ReadToken( &token ) ) {
			if ( token == "bumpmap" ) {
				flat = lexer.CheckTokenString( "_flat" );
			} else if ( token == "blend" && lexer.CheckTokenString( "specularmap" ) ) {
				specular = lexer.CheckTokenString( "map" ) &&
						   ( lexer.CheckTokenString( "_white" ) || lexer.CheckTokenString( "_black" ) );
			} else if ( token == "blend" && lexer.CheckTokenString( "diffusemap" ) ) {
				++diffuse;
				// Skip tints, alpha tests, texture transforms and image programs.
				if ( !lexer.CheckTokenString( "map" ) || !lexer.ReadToken( &image ) ||
					 !lexer.CheckTokenString( "}" ) ) {
					image.Clear( );
					break;
				}
			}
		}
		if ( flat && specular && diffuse == 1 && !lexer.HadError( ) && SharedImage( image, titles ) ) {
			images.Set( image, "1" );
		}
	}
}
}

bool PrepareShared( const char *model, int titles, bool ( *progress )( int, int, const char * ) ) {
	if ( !model || !idStr::Icmp( model, "original" ) || !progress || active ) {
		return true;
	}
	idDict images;
	CollectSharedImages( titles, images );
	const int total		= images.GetNumKeyVals( );
	int		  hits		= 0;
	int		  generated = 0;
	idStr	  selected;
	for ( int i = 0; i < total; ++i ) {
		const char *image = images.GetKeyVal( i )->GetKey( );
		if ( !progress( i, total, image ) ) {
			return false;
		}
		idStr base;
		if ( Lookup( image, model, base ) ) {
			++hits;
			continue;
		}
		if ( selected.IsEmpty( ) ) {
			int workers;
			selected = model;
			if ( !Recommend( selected, workers ) || selected == "original" ) {
				break;
			}
		}
		bool cached = false;
		if ( !Begin( image, selected, cached ) ) {
			continue;
		}
		Uint64 nextUpdate = SDL_GetTicks( ) + 32;
		int	   result;
		while ( ( result = Poll( base ) ) == 0 ) {
			AllowTile( );
			if ( SDL_GetTicks( ) >= nextUpdate ) {
				if ( !progress( i, total, image ) ) {
					Cancel( );
					return false;
				}
				nextUpdate = SDL_GetTicks( ) + 32;
			}
			SDL_Delay( 1 );
		}
		if ( result > 0 ) {
			if ( cached ) {
				++hits;
			} else {
				++generated;
			}
		}
	}
	common->Printf( "JKX shared PBR: %d images, %d cached, %d generated, %d skipped or failed\n", total, hits,
					generated, total - hits - generated );
	return progress( total, total, "" );
}
