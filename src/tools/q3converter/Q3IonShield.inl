// Copyright (C) 2026 JKX
// gfx/misc/ion_shield uses entity color for the impact envelope. Keep both
// counter-rotating layers on the animated surface with a shared image.
static bool ExportIonShield( assetSet_t &assets, const idStr &root, idStr &def, uint64_t &work, uint64_t &output,
							 idList<idStr> &owned ) {
	const idStr material = root + "_shield";
	idStr		path	 = "textures/" + material + ".jpg";
	if ( !BindSceneImage( assets, "gfx/effects/p_shield.jpg", path, work, output, owned ) ) {
		return false;
	}
	const idStr layer  = idStr( "{\nblend gl_dst_color, gl_one\ncolored\nmap " ) + path + "\n";
	const idStr shader = material + "\n{\nnoShadows\ntranslucent\n" + layer +
						 "rotate time * -0.55555556\nscale 5, 8\n}\n" + layer +
						 "rotate time * 1.66666667\nscale 4, 6\n}\n}\n";
	def += "\"mtr_ion_shield\" \"" + material + "\"\n";
	return PublishSceneMedia( "materials/" + material + ".mtr", shader.c_str( ), shader.Length( ), output, owned );
}
