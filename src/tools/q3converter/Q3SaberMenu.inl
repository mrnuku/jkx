// Academy MP ui/jamp/ingame_saber.menu. The menu_box_ingame shader
// uses menu_box_dark, not its editor image.
static bool ExportSaberMenu( assetSet_t &assets ) {
	static const char *const keys[] = { "LIGHTSABER_CREATION",
										"SABER_TYPE",
										"SINGLESABER",
										"DUALSABERS",
										"SABERSTAFF",
										"HILT1",
										"HILT2",
										"BLADE_COLOR",
										"COLOR2",
										"APPLY_CHANGES",
										"SINGLE_HILT1",
										"SINGLE_HILT2",
										"SINGLE_HILT3",
										"SINGLE_HILT4",
										"SINGLE_HILT5",
										"SINGLE_HILT6",
										"SINGLE_HILT7",
										"SINGLE_HILT8",
										"SINGLE_HILT9",
										"STAFF_HILT1",
										"STAFF_HILT2",
										"STAFF_HILT3",
										"STAFF_HILT4",
										"STAFF_HILT5" };
	for ( const char *language : languages ) {
		idStr labels = "{\n";
		if ( !ReadAcademyMenuLabels( assets, language, keys, sizeof( keys ) / sizeof( keys[ 0 ] ), 91200500, labels ) ||
			 !WriteText( va( "strings/%s_jk3_saber_menu.lang", language ), labels + "}\n" ) ) {
			return false;
		}
	}
	static const char *const icons[] = { "menu_box_dark",	  "menu_buttonback",   "menu_blendbox",
										 "saber_icon_blue",	  "saber_icon_green",  "saber_icon_orange",
										 "saber_icon_purple", "saber_icon_yellow", "saber_icon_red" };
	idStr					 materials;
	for ( const char *icon : icons ) {
		const bool	box	 = !idStr::Cmp( icon, "menu_box_dark" );
		const idStr file = va( "%s.%s", icon, box ? "tga" : "jpg" );
		const idStr path = "textures/jk3/saber_menu/" + file;
		if ( !CopyImage( assets, "gfx/menus/" + file, path ) ) {
			return false;
		}
		materials += va( "jk3/saber_menu/%s\n{\nnoShadows\n{\nblend %s\nclamp\nmap %s\ncolored\n}\n}\n", icon,
						 box ? "blend" : "add", path.c_str( ) );
	}
	idStr					 sounds;
	static const char *const choices[] = { "choose_saber", "choose_hilt", "choose_blade" };
	for ( const char *choice : choices ) {
		const idStr	  source = va( "sound/interface/%s.mp3", choice );
		const idStr	  path	 = va( "sound/jk3/saber_menu/%s.wav", choice );
		idFile_Memory audio;
		if ( !BuildCampaignSound( assets, source, audio ) ||
			 !WriteAsset( path, audio.GetDataPtr( ), audio.Length( ) ) ) {
			return false;
		}
		sounds += va( "jk3/saber_menu/%s\n{\nglobal\n%s\n}\n", choice, path.c_str( ) );
	}
	return WriteText( "materials/jk3/saber_menu.mtr", materials ) && WriteText( "sound/jk3_saber_menu.sndshd", sounds );
}
