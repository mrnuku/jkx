static bool ExportRunnerExplosion( assetSet_t &assets, const idStr &root, bool ion, uint64_t &work, uint64_t &output,
								   idList<idStr> &owned ) {
	flybyMedia_t media = { assets, work, output, owned, root, "", "", "" };
	if ( ion ) {
		// Academy's arena runner selects the same shot graph as the
		// campaign cannon, without its separate death effect.
		return IonFireEffect( assets, root, media.sounds, media.materials, work, output, owned, "" ) &&
			   PublishSceneMedia( "materials/" + root + ".mtr", media.materials.c_str( ), media.materials.Length( ),
								  output, owned ) &&
			   PublishSceneMedia( "sound/" + root + ".sndshd", media.sounds.c_str( ), media.sounds.Length( ), output,
								  owned );
	}
	static const char *const sources[] = { "gfx/misc/steam",   "gfx/misc/steam2",
										   "gfx/misc/steam",   "gfx/misc/dotfill_a",
										   "gfx/misc/exp01_2", "sound/weapons/explosions/cargoexplode.wav" };
	const char *member = outputNamespace.academy ? "effects/explosions/explosion2.efx" : "effects/explosion2.efx";
	if ( !media.Effect( member, sources, sizeof( sources ) / sizeof( sources[ 0 ] ) ) ||
		 !media.Image( "_steam", "gfx/misc/steam.jpg" ) || !media.Image( "_steam2", "gfx/misc/steam2.jpg" ) ||
		 !media.Image( "_dust", "gfx/misc/dotfill_a.tga", true ) || !media.Image( "_fire", "gfx/misc/exp01_2.jpg" ) ||
		 !media.Audio( "_boom", sources[ 5 ] ) ) {
		return false;
	}
	idStr &fx = media.effects;
	fx		  = "effect effects/" + root + "\n{\nsize 512\n";
	// A BSE spawner has a single material. Keep the five OrangeGlow
	// particles across the two alternatives in the retail EFX.
	for ( int i = 0; i < 2; ++i ) {
		fx += va(
			"spawner \"glow%d\" { count %s start 0,0.15\nsprite { duration 0.7,2 blend add material \"%s%s\"\n"
			"start { position { box 0,-20,-20,5,20,20 } velocity { box 5,-5,-5,10,5,5 } rotate { box -0.5,0.5 } "
			"size { line 10,10,20,20 } tint { line 1,0.9725,0.6235,1,0.8353,0.4902 } fade { point 1 } }\n"
			"motion { size { envelope linear } tint { envelope linear } fade { envelope linear } }\n"
			"end { size { line 35,35,50,50 } tint { line 0.502,0,0,0.9451,0.4078,0.01176 } fade { point 0 } }\n}\n}\n",
			i, i ? "2,2" : "3,3", root.c_str( ), i ? "_steam2" : "_steam" );
	}
	// EFX gives gravity in world units. BSE applies a scale to the
	// current gravity vector, with 800 as the Academy baseline.
	fx += "spawner \"smoke\" { count 6,6 start 0.05,0.3\nsprite { duration 1.5,3 blend add gravity -0.03125,-0.00375 "
		  "material \"" +
		  root +
		  "_steam\"\nstart { position { box 0,-25,-25,20,25,25 } velocity { box 0,-20,-20,10,20,20 } "
		  "acceleration { box -4,-8,-8,4,8,8 } rotate { box 0,1 } size { line 5,5,10,10 } "
		  "tint { line 0.9882,0.9098,0.7882,1,1,0.8078 } fade { point 1 } }\n"
		  "motion { size { envelope linear } tint { envelope linear } fade { envelope linear } }\n"
		  "end { size { line 40,40,60,60 } tint { point 1,1,1 } fade { point 0 } }\n}\n}\n"
		  "light \"flash\" { light { duration 0.15,0.15 material \"lights/defaultPointLight\"\n"
		  "start { size { point 512,512,512 } } } }\n"
		  "spawner \"dust\" { count 8,8 start 0.25,0.5\nsprite { duration 0.9,1.4 gravity 0.0375,0.0625 material \"" +
		  root +
		  "_dust\"\nstart { position { box 0,-20,-20,5,20,20 } velocity { box 20,-20,-20,40,20,20 } "
		  "acceleration { box -5,-5,-5,5,5,5 } rotate { box -0.5,0.5 } size { line 1,1,6,6 } "
		  "tint { line 1,1,0.4353,0.9451,0.4078,0.01176 } fade { point 1 } }\n"
		  "motion { size { envelope linear } fade { envelope linear } }\n"
		  "end { size { line 45,45,50,50 } fade { point 0 } }\n}\n}\n"
		  "shake \"shock\" { duration 0.3,0.4 scale 3 attenuateEmitter attenuation 0,250 }\n"
		  "spawner \"fire\" { count 3,3 start 0,0.15\nsprite { duration 0.8,1.3 blend add material \"" +
		  root +
		  "_fire\"\nstart { position { box 0,-20,-20,5,20,20 } velocity { box 5,-5,-5,10,5,5 } rotate { box -0.5,0.5 } "
		  "size { line 10,10,20,20 } fade { line 0.8,1 } }\n"
		  "motion { size { envelope linear } fade { envelope linear } }\n"
		  "end { size { line 45,45,65,65 } fade { point 0 } }\n}\n}\n"
		  "sound \"boom\" { soundShader \"sound/" +
		  root + "_boom\" }\n}\n";
	return media.Publish( );
}
