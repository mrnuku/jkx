// Academy ui/saber.menu and ui/jamp/ingame_saber.menu share hilt and color controls.
// The multiplayer menu_box_ingame shader uses menu_box_dark, not its editor image.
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
	static const char *const campaignKeys[] = { "NEW_SABER",
												"SABER_HILTS",
												"COLOR1",
												"SABERSTYLE",
												"COMBATSTYLEFAST",
												"COMBATSTYLEMEDIUM",
												"COMBATSTYLEHEAVY",
												"FIGHTINGSTYLE_FAST",
												"FIGHTINGSTYLE_MED",
												"FIGHTINGSTYLE_STRONG",
												"BACK",
												"CONTINUE",
												"SABER_TYPE_DESC",
												"SINGLESABER_DESC",
												"DUALSABERS_DESC",
												"SABERSTAFF_DESC",
												"SABER_HILTS_DESC",
												"HILT1_DESC",
												"HILT2_DESC",
												"BLADE_COLOR_DESC",
												"COLOR1_DESC",
												"COLOR2_DESC",
												"FIGHTINGSTYLE",
												"ADDFIGHTINGSTYLE" };
	for ( const char *language : languages ) {
		idStr labels = "{\n";
		if ( !ReadAcademyMenuLabels( assets, language, keys, sizeof( keys ) / sizeof( keys[ 0 ] ), 91200500, labels ) ||
			 !ReadAcademyMenuLabels( assets, language, campaignKeys,
									 sizeof( campaignKeys ) / sizeof( campaignKeys[ 0 ] ), 91200530, labels ) ||
			 !WriteText( va( "strings/%s_jk3_saber_menu.lang", language ), labels + "}\n" ) ) {
			return false;
		}
	}
	static const char *const icons[] = { "menu_box_dark.tga",
										 "menu_buttonback.jpg",
										 "menu_blendbox.jpg",
										 "saber_icon_blue.jpg",
										 "saber_icon_green.jpg",
										 "saber_icon_orange.jpg",
										 "saber_icon_purple.jpg",
										 "saber_icon_yellow.jpg",
										 "saber_icon_red.jpg",
										 "sabermenu_back.jpg",
										 "sabermenu_box.tga",
										 "sabermenu_box_top.tga",
										 "sabermenu_box_middle.tga",
										 "sabermenu_box_bottom.tga",
										 "sabermenu_stylebox_left.tga",
										 "sabermenu_stylebox_right.tga",
										 "menu_boxes_left.tga",
										 "menu_boxes_right.tga",
										 "scrollbar.jpg",
										 "scrollbar_thumb.jpg",
										 "scrollbar_arrow_up_a.tga",
										 "scrollbar_arrow_dwn_a.tga" };
	const char				*noise	 = "textures/jk3/saber_menu/static_menu.jpg";
	if ( !CopyImage( assets, "gfx/hud/static_menu.jpg", noise ) ) {
		return false;
	}
	idStr materials;
	for ( const char *file : icons ) {
		idStr icon = file;
		icon.StripFileExtension( );
		const idStr path = va( "textures/jk3/saber_menu/%s", file );
		if ( !CopyImage( assets, va( "gfx/menus/%s", file ), path ) ) {
			return false;
		}
		const bool button	= icon == "menu_buttonback";
		const bool panel	= icon == "menu_blendbox";
		const bool additive = button || panel || !icon.Cmpn( "saber_icon_", 11 );
		materials += va( "jk3/saber_menu/%s\n{\nnoShadows\n{\nblend %s\nclamp\nmap %s\ncolored\n}\n", icon.c_str( ),
						 additive ? "add" : "blend", path.c_str( ) );
		if ( button || panel ) {
			// ui.shader layers counter-scrolling static over the two additive panels.
			static const char *const buttonRates[] = { "-1", "1", "-1.3", "1.3" };
			static const char *const panelRates[]  = { "1", "-1", "1.7", "-1.7" };
			for ( int i = 0; i < 4; ++i ) {
				materials += va( "{\nblend gl_dst_color, gl_one\nmap %s\nscroll time * %s, 0\n}\n", noise,
								 button ? buttonRates[ i ] : panelRates[ i ] );
			}
		}
		materials += "}\n";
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
