// Copyright (C) 2026 JKX
// Outcast effect stages retain their material names. Resolve map inputs from the retail archive.
static const char probeExplosionMaterial[] =
	R"mtr(// Outcast gfx/exp/explosion1_a blends between successive images at 3 Hz.
jk2/probe_explosion/fire
{
	translucent
	noShadows
	twoSided
	{
		if ( ( time - parm4 ) * 3 >= 0 ) && ( ( time - parm4 ) * 3 < 1 )
		alpha 1 - ( time - parm4 ) * 3
		blend blend
		map gfx/exp/exp1a_3.tga
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 3 >= 0 ) && ( ( time - parm4 ) * 3 < 1 )
		alpha ( time - parm4 ) * 3 - 0
		blend blend
		map gfx/exp/exp1a_4.tga
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 3 >= 1 ) && ( ( time - parm4 ) * 3 < 2 )
		alpha 2 - ( time - parm4 ) * 3
		blend blend
		map gfx/exp/exp1a_4.tga
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 3 >= 1 ) && ( ( time - parm4 ) * 3 < 2 )
		alpha ( time - parm4 ) * 3 - 1
		blend blend
		map gfx/exp/exp1a_5.tga
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 3 >= 2 ) && ( ( time - parm4 ) * 3 < 3 )
		alpha 3 - ( time - parm4 ) * 3
		blend blend
		map gfx/exp/exp1a_5.tga
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 3 >= 2 ) && ( ( time - parm4 ) * 3 < 3 )
		alpha ( time - parm4 ) * 3 - 2
		blend blend
		map gfx/exp/exp1a_6.tga
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 3 >= 3 ) && ( ( time - parm4 ) * 3 < 4 )
		alpha 1
		blend blend
		map gfx/exp/exp1a_6.tga
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 3 >= 4 ) && ( ( time - parm4 ) * 3 < 5 )
		alpha 1
		blend blend
		map gfx/exp/exp1a_6.tga
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 3 >= 5 ) && ( ( time - parm4 ) * 3 < 6 )
		alpha 1
		blend blend
		map gfx/exp/exp1a_6.tga
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 3 >= 6 ) && ( ( time - parm4 ) * 3 < 7 )
		alpha 7 - ( time - parm4 ) * 3
		blend blend
		map gfx/exp/exp1a_6.tga
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 3 >= 6 ) && ( ( time - parm4 ) * 3 < 7 )
		alpha ( time - parm4 ) * 3 - 6
		blend blend
		map gfx/exp/rocketa_8.tga
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 3 >= 7 )
		blend blend
		map gfx/exp/rocketa_8.tga
		clamp
		vertexColor
	}
}

jk2/probe_explosion/smoke
{
	translucent
	noShadows
	twoSided
	{
		blend blend
		map gfx/effects/alpha_smoke.tga
		clamp
		vertexColor
	}
}

jk2/probe_explosion/dust
{
	translucent
	noShadows
	twoSided
	{
		blend blend
		map gfx/misc/dotfill_a.tga
		clamp
		vertexColor
	}
}

jk2/probe_explosion/flare
{
	translucent
	noShadows
	twoSided
	{
		blend add
		map gfx/effects/whiteflare.jpg
		clamp
		vertexColor
	}
}

jk2/probe_explosion/spark
{
	translucent
	noShadows
	twoSided
	{
		blend add
		map gfx/misc/spark.jpg
		clamp
		vertexColor
	}
}

jk2/probe_explosion/sparkblue
{
	translucent
	noShadows
	twoSided
	{
		blend add
		map gfx/misc/spark3.jpg
		clamp
		vertexColor
	}
}

jk2/probe_explosion/chunk1
{
	translucent
	noShadows
	twoSided
	{
		blend blend
		map gfx/misc/probechunk01.tga
		clamp
		vertexColor
	}
}

jk2/probe_explosion/chunk2
{
	translucent
	noShadows
	twoSided
	{
		blend blend
		map gfx/misc/probechunk02.tga
		clamp
		vertexColor
	}
}

jk2/probe_explosion/chunk3
{
	translucent
	noShadows
	twoSided
	{
		blend blend
		map gfx/misc/probechunk03.tga
		clamp
		vertexColor
	}
}
)mtr";

static const char mediumExplosionMaterial[] =
	R"mtr(// Outcast gfx/exp/explosion1 crossfades seven frames at seven frames per second.
jk2/med_explode/fire
{
	translucent
	noShadows
	twoSided
	{
		if ( ( time - parm4 ) * 7 >= 0 ) && ( ( time - parm4 ) * 7 < 1 )
		rgb 1 - ( time - parm4 ) * 7
		blend add
		map gfx/exp/exp1_1.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 7 >= 0 ) && ( ( time - parm4 ) * 7 < 1 )
		rgb ( time - parm4 ) * 7 - 0
		blend add
		map gfx/exp/exp1_2.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 7 >= 1 ) && ( ( time - parm4 ) * 7 < 2 )
		rgb 2 - ( time - parm4 ) * 7
		blend add
		map gfx/exp/exp1_2.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 7 >= 1 ) && ( ( time - parm4 ) * 7 < 2 )
		rgb ( time - parm4 ) * 7 - 1
		blend add
		map gfx/exp/exp1_3.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 7 >= 2 ) && ( ( time - parm4 ) * 7 < 3 )
		rgb 3 - ( time - parm4 ) * 7
		blend add
		map gfx/exp/exp1_3.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 7 >= 2 ) && ( ( time - parm4 ) * 7 < 3 )
		rgb ( time - parm4 ) * 7 - 2
		blend add
		map gfx/exp/exp1_4.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 7 >= 3 ) && ( ( time - parm4 ) * 7 < 4 )
		rgb 4 - ( time - parm4 ) * 7
		blend add
		map gfx/exp/exp1_4.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 7 >= 3 ) && ( ( time - parm4 ) * 7 < 4 )
		rgb ( time - parm4 ) * 7 - 3
		blend add
		map gfx/exp/exp1_5.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 7 >= 4 ) && ( ( time - parm4 ) * 7 < 5 )
		rgb 5 - ( time - parm4 ) * 7
		blend add
		map gfx/exp/exp1_5.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 7 >= 4 ) && ( ( time - parm4 ) * 7 < 5 )
		rgb ( time - parm4 ) * 7 - 4
		blend add
		map gfx/exp/exp1_6.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 7 >= 5 ) && ( ( time - parm4 ) * 7 < 6 )
		rgb 6 - ( time - parm4 ) * 7
		blend add
		map gfx/exp/exp1_6.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 7 >= 5 ) && ( ( time - parm4 ) * 7 < 6 )
		rgb ( time - parm4 ) * 7 - 5
		blend add
		map gfx/exp/exp1_7.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 7 >= 6 ) && ( ( time - parm4 ) * 7 < 7 )
		rgb 7 - ( time - parm4 ) * 7
		blend add
		map gfx/exp/exp1_7.jpg
		clamp
		vertexColor
	}
}

jk2/med_explode/steam
{
	translucent
	noShadows
	twoSided
	{
		blend add
		map gfx/misc/steam.jpg
		clamp
		vertexColor
	}
}

jk2/med_explode/spark
{
	translucent
	noShadows
	twoSided
	{
		blend add
		map gfx/misc/spark.jpg
		clamp
		vertexColor
	}
}
)mtr";

static const char ceilingTurretMaterial[] = R"mtr(// Outcast turret/explode and spark_exp_nosnd shader inputs.
jk2/turret/cloud2
{
	translucent
	noShadows
	twoSided
	{
		blend add
		map gfx/misc/exp02_2.jpg
		clamp
		vertexColor
	}
}

jk2/turret/cloud3
{
	translucent
	noShadows
	twoSided
	{
		blend add
		map gfx/misc/exp02_3.jpg
		clamp
		vertexColor
	}
}

jk2/turret/smoke
{
	translucent
	noShadows
	twoSided
	{
		blend blend
		map gfx/effects/alpha_smoke2.tga
		clamp
		vertexColor
	}
}

jk2/turret/spark2
{
	translucent
	noShadows
	twoSided
	{
		blend add
		map gfx/misc/spark2.jpg
		clamp
		vertexColor
	}
}

jk2/turret/scorch
{
	translucent
	noShadows
	twoSided
	polygonOffset
	decalInfo 30 2 ( 1 1 1 1 ) ( 1 1 1 0 )
	{
		blend blend
		map gfx/damage/burnmark1.tga
		clamp
		vertexColor
	}
}

jk2/turret/rocket
{
	translucent
	noShadows
	twoSided
	{
		if ( ( time - parm4 ) * 9 >= 0 ) && ( ( time - parm4 ) * 9 < 1 )
		rgb 1 - ( time - parm4 ) * 9
		blend add
		map gfx/exp/rocket_1.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 9 >= 0 ) && ( ( time - parm4 ) * 9 < 1 )
		rgb ( time - parm4 ) * 9 - 0
		blend add
		map gfx/exp/rocket_2.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 9 >= 1 ) && ( ( time - parm4 ) * 9 < 2 )
		rgb 2 - ( time - parm4 ) * 9
		blend add
		map gfx/exp/rocket_2.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 9 >= 1 ) && ( ( time - parm4 ) * 9 < 2 )
		rgb ( time - parm4 ) * 9 - 1
		blend add
		map gfx/exp/rocket_3.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 9 >= 2 ) && ( ( time - parm4 ) * 9 < 3 )
		rgb 3 - ( time - parm4 ) * 9
		blend add
		map gfx/exp/rocket_3.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 9 >= 2 ) && ( ( time - parm4 ) * 9 < 3 )
		rgb ( time - parm4 ) * 9 - 2
		blend add
		map gfx/exp/rocket_4.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 9 >= 3 ) && ( ( time - parm4 ) * 9 < 4 )
		rgb 4 - ( time - parm4 ) * 9
		blend add
		map gfx/exp/rocket_4.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 9 >= 3 ) && ( ( time - parm4 ) * 9 < 4 )
		rgb ( time - parm4 ) * 9 - 3
		blend add
		map gfx/exp/rocket_5.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 9 >= 4 ) && ( ( time - parm4 ) * 9 < 5 )
		rgb 5 - ( time - parm4 ) * 9
		blend add
		map gfx/exp/rocket_5.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 9 >= 4 ) && ( ( time - parm4 ) * 9 < 5 )
		rgb ( time - parm4 ) * 9 - 4
		blend add
		map gfx/exp/rocket_6.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 9 >= 5 ) && ( ( time - parm4 ) * 9 < 6 )
		rgb 6 - ( time - parm4 ) * 9
		blend add
		map gfx/exp/rocket_6.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 9 >= 5 ) && ( ( time - parm4 ) * 9 < 6 )
		rgb ( time - parm4 ) * 9 - 5
		blend add
		map gfx/exp/rocket_7.jpg
		clamp
		vertexColor
	}
	{
		if ( ( time - parm4 ) * 9 >= 6 ) && ( ( time - parm4 ) * 9 < 7 )
		rgb 7 - ( time - parm4 ) * 9
		blend add
		map gfx/exp/rocket_7.jpg
		clamp
		vertexColor
	}
}
)mtr";

static const char gogglesMaterial[] = R"mtr(lights/jk2/light_amplification
{
	ambientLight
	noShadows
	lightFalloffImage _white
	{
		map _white
		rgb 0.63
	}
}
lights/jk2/goggles_fog
{
	fogLight
	noPortalFog
	noShadows
	lightFalloffImage _noFalloff
	{
		map _white
		red 0.75
		green 0.4325
		blue 0.07
		alpha 900
	}
}
jk2/goggles/window
{
	{
		blend gl_dst_color, gl_src_color
		map gfx/2d/lagoggleswindow.jpg
		scale 3, 2
		scroll time * 70, time * 45.5
		vertexColor
	}
}
jk2/optics/binoculars
{
	{
		blend blend
		clamp
		map gfx/2d/binmask.tga
		vertexColor
	}
}
jk2/optics/disruptor
{
	{
		blend gl_dst_color, gl_src_color
		map gfx/misc/scanline.jpg
		scale 1, 10.5
	}
	{
		blend blend
		clamp
		map gfx/2d/cropcircle2.tga
		vertexColor
	}
}
jk2/optics/insert
{
	{
		blend blend
		clamp
		map gfx/2d/cropcircle.tga
		vertexColor
	}
}
)mtr";

static const char gogglesMaskMaterial[] = R"mtr(jk2/goggles/mask
{
	{
		blend blend
		clamp
		map gfx/2d/amp_mask.tga
		vertexColor
	}
}
)mtr";
