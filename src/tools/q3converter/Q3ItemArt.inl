// Copyright (C) 2026 JKX


// Campaign item records retain the original gfx/hud icon name. Give them
// world materials separate from menus, sharing identical source images.
static bool ExportItemArt( assetSet_t &assets ) {
	const idStr prefix = idStr( outputNamespace.assets ) + "/items/";
	idStrList	owned;
	idStr		materials;
	idStr		glow;
	idStr		white = "_white";
	if ( !ExportHudImage( assets, owned, "gfx/effects/sabers/yellow_glow.tga", glow ) ||
		 ( !outputNamespace.academy && !ExportHudImage( assets, owned, "gfx/effects/solidwhite.jpg", white ) ) ) {
		return false;
	}
	materials += prefix + "yellow_glow\n{\ntwoSided\nnoShadows\n{\nblend blend\ncolored\nmap " + glow + "\n}\n}\n";
	materials += prefix + "solidWhite_cull\n{\nnoShadows\n{\nblend add\ncolored\nmap " + white + "\n}\n}\n";
	static const char *const common[]  = { "energy_cell",
										   "i_icon_bacta",
										   "i_icon_goggles",
										   "i_icon_goodie_key",
										   "i_icon_medkit",
										   "i_icon_security_key",
										   "i_icon_seeker",
										   "i_icon_sentrygun",
										   "i_icon_shieldwall",
										   "i_icon_zoom",
										   "metallic_bolts",
										   "power_cell",
										   "psd_medium",
										   "psd_small",
										   "rockets",
										   "w_icon_atst",
										   "w_icon_atstside",
										   "w_icon_blaster",
										   "w_icon_bowcaster",
										   "w_icon_briar",
										   "w_icon_demp2",
										   "w_icon_detpack",
										   "w_icon_disruptor",
										   "w_icon_flechette",
										   "w_icon_lightsaber",
										   "w_icon_merrsonn",
										   "w_icon_repeater",
										   "w_icon_stunbaton",
										   "w_icon_thermal",
										   "w_icon_tripmine",
										   NULL };
	static const char *const outcast[] = { "battery",		 "f_icon_grip", "f_icon_heal",	"f_icon_levitation",
										   "f_icon_pull",	 "f_icon_push", "f_icon_speed", "f_icon_telepathy",
										   "forcegem_icon2", NULL };
	static const char *const academy[] = { "w_icon_blaster_pistol", "w_icon_c_rifle", "w_icon_melee", NULL };
	const char *const		*sets[]	   = { common, outputNamespace.academy ? academy : outcast };
	for ( const char *const *set : sets ) {
		for ( int i = 0; set[ i ]; ++i ) {
			idStr image;
			if ( !ExportHudImage( assets, owned, va( "gfx/hud/%s.tga", set[ i ] ), image, "items/" ) ) {
				return false;
			}
			materials += prefix + set[ i ] + "\n{\ntwoSided\nnoShadows\n{\nblend blend\ncolored\nclamp\nmap " + image +
						 "\n}\n}\n";
		}
	}
	return PublishGeneratedFile( outputNamespace.Assets( "materials" ) + "items.mtr", materials.c_str( ),
								 materials.Length( ) );
}
