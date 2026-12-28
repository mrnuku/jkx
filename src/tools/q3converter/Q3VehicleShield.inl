// Copyright (C) 2026 JKX
// Academy gfx/misc/personalshield and shields_blue differ only in the
// destination factor and entity alpha on the second texture stage.
static bool ExportVehicleShield( assetSet_t &assets ) {
	if ( !CopyImage( assets, "gfx/effects/p_shield.jpg", "textures/jk3/ships/p_shield.jpg" ) ) {
		return false;
	}
	idStr materials;
	for ( int blue = 0; blue <= 1; ++blue ) {
		materials += blue ? "jk3/ships/shields_blue\n" : "jk3/ships/personalshield\n";
		// The first stage uses the same image as the second. Raven's
		// tcMod turb ignores the base value and perturbs the rotated UVs.
		materials += "{\nnoShadows\ntranslucent\n{\nblend gl_dst_color, gl_one\n"
					 "map textures/jk3/ships/p_shield.jpg\ntexgen environmentTurb time * 200, 0.3, time * 0.6\n}\n{\n";
		materials += blue ? "blend gl_dst_color, gl_src_alpha\nalpha parm11\n" : "blend gl_dst_color, gl_one\n";
		materials += "map textures/jk3/ships/p_shield.jpg\nscale 2,3\nrotate time * 1.66666667\n}\n}\n";
	}
	return WriteText( "materials/jk3/vehicle_shield.mtr", materials );
}
