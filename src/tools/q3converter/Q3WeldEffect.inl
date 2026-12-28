// Copyright (C) 2026 JKX
// Outcast blueWeldSparks. Tail and particle sources have separate geometry,
// restitution and lifetimes. BSE accepts one bounce coefficient per template,
// so use each authored range's midpoint. The flare distributes ten particles
// across 150 milliseconds (BSE emitter counts are particles per second).
static bool ExportWeldEffect( assetSet_t &assets, const idStr &root, idStr &def, uint64_t &work, uint64_t &output,
							  idList<idStr> &owned ) {
	idList<idStr> shaders;
	idList<idStr> sounds;
	if ( !PanelEffectMedia( assets, "effects/blueweldsparks.efx", shaders, sounds, work ) || shaders.Num( ) != 3 ||
		 sounds.Num( ) ) {
		return false;
	}
	idStr					 materials;
	static const char *const stages[] = { "_tail", "_spark", "_flare" };
	for ( int i = 0; i < shaders.Num( ); ++i ) {
		if ( !PanelImage( assets, root, stages[ i ], shaders[ i ] + ".jpg", "add", "vertexColor", materials, work,
						  output, owned ) ) {
			return false;
		}
	}
	const idStr name = "effects/" + root + "_sparks";
	idStr		fx	 = "effect " + name + "\n{\nsize 448\n";
	fx += va( "spawner \"tails\" { count 20,20\n"
			  "line { duration 0.4,0.5 blend add material \"%s_tail\" gravity 300,500\n"
			  "impact { bounce 0.275 }\n"
			  "start { position { box 0,-4,-4,2,4,4 } velocity { box 200,-200,-200,300,200,200 } "
			  "acceleration { box -350,0,0,-300,0,0 } length { line 7,0,0,10,0,0 } "
			  "size { line 0.3,0.5 } fade { box 0,1 } }\n"
			  "motion { size { envelope linear } length { envelope linear } }\n"
			  "end { length { point 0,0,0 } size { line 0.1,0.3 } }\n}\n}\n",
			  root.c_str( ) );
	fx += va( "spawner \"sparks\" { count 10,10\n"
			  "sprite { duration 0.5,0.8 blend add material \"%s_spark\" gravity 200,600\n"
			  "impact { bounce 0.175 }\n"
			  "start { position { box 0,-6,-6,2,6,6 } velocity { box 80,-150,-150,400,150,150 } "
			  "size { line 0.5,0.5,1,1 } fade { box 0,1 } }\n"
			  "motion { size { envelope linear } }\n"
			  "end { size { line 0.1,0.1,0.3,0.3 } }\n}\n}\n",
			  root.c_str( ) );
	fx += va( "emitter \"flare\" { duration 0.15,0.15 count 66.6667,66.6667\n"
			  "sprite { duration 0.1,0.15 blend add material \"%s_flare\"\n"
			  "start { position { box 5,-5,-5,10,5,5 } size { point 30,30 } "
			  "tint { point 0.502,0.6,1 } fade { point 0.5 } }\n"
			  "motion { size { envelope linear } fade { envelope linear } }\n"
			  "end { size { point 5,5 } fade { point 0 } }\n}\n}\n}\n",
			  root.c_str( ) );
	if ( !PublishSceneMedia( "materials/" + root + "_sparks.mtr", materials.c_str( ), materials.Length( ), output,
							 owned ) ||
		 !PublishSceneMedia( name + ".fx", fx.c_str( ), fx.Length( ), output, owned ) ) {
		return false;
	}
	def += "\"fx_weld\" \"" + name + "\"\n";
	return true;
}
