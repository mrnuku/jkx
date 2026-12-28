// Copyright (C) 2026 JKX
// Scoreboards use the resolved skin icon, including team recolours. Modular
// Academy players keep one body declaration and select the portrait by head.
static bool ExportPortraits( assetSet_t &assets ) {
	const idStr title		= outputNamespace.assets;
	idStr		declaration = "entityDef " + title + "/hud/portraits\n{\n";
	idStr		materials;
	idStrList	owned;
	idDict		bindings;
	const char *extensions[] = { ".tga", ".jpg", ".png" };
	for ( const char *extension : extensions ) {
		idList<assetReference_t> files;
		if ( !assets.List( "models/players", extension, files, bspSettings_t( ), true ) ) {
			return false;
		}
		for ( int i = 0; i < files.Num( ); ++i ) {
			idStr source = files[ i ].name;
			source.ToLower( );
			idStr part = source;
			part.StripLeadingOnce( "models/players/" );
			const int slash = part.Find( '/' );
			if ( slash <= 0 ) {
				continue;
			}
			const idStr model = part.Left( slash );
			part			  = part.Mid( slash + 1, part.Length( ) - slash - 1 );
			part.StripFileExtension( );
			if ( !part.StripLeadingOnce( "icon_" ) || !idGameDirPolicy::IsPortableSegment( model ) ||
				 !idGameDirPolicy::IsPortableSegment( part ) ) {
				continue;
			}
			assetReference_t ref;
			const idStr		 folder = "models/players/" + model + "/";
			// Scoreboards use heads. The player customization lists also request
			// matching upper and lower skin icons from the same character family.
			const bool modular =
				outputNamespace.academy &&
				( !part.Icmpn( "head_", 5 ) || !part.Icmpn( "torso_", 6 ) || !part.Icmpn( "lower_", 6 ) ) &&
				assets.Find( folder + "playerchoice.txt", ref ) && assets.Find( folder + part + ".skin", ref );
			if ( !modular && !assets.Find( folder + "model_" + part + ".skin", ref ) ) {
				continue;
			}
			const idStr key =
				modular ? model + "_model/" + part
						: idStr( outputNamespace.academy ? "mp3bot_" : "mpbot_" ) + model + "_" + part + "_model";
			if ( bindings.FindKey( key ) ) {
				continue;
			}
			const idStr directory = "portraits/" + model + "/";
			const idStr material  = title + "/" + directory + part;
			idStr		image;
			// Keep the declaration namespace independent of the PK3 image path.
			if ( !ExportHudImage( assets, owned, source, image, NULL ) ) {
				return false;
			}
			bindings.Set( key, material );
			declaration += va( "\t\"%s\" \"%s\"\n", key.c_str( ), material.c_str( ) );
			materials += material + "\n{\n{\nblend blend\nclamp\nmap " + image + "\ncolored\n}\n}\n";
		}
	}
	declaration += "}\n";
	return !materials.IsEmpty( ) &&
		   PublishGeneratedFile( outputNamespace.Assets( "materials" ) + "portraits.mtr", materials.c_str( ),
								 materials.Length( ) ) &&
		   PublishGeneratedFile( "def/" + title + "mp_portraits.def", declaration.c_str( ), declaration.Length( ) );
}
