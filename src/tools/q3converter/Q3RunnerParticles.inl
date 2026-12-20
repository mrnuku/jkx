static void RunnerVector( idStr &fx, const char *key, const float *v, const char *domain = "box" ) {
	fx += va( "%s { %s %g,%g,%g,%g,%g,%g } ", key, domain, v[ 0 ], v[ 1 ], v[ 2 ], v[ 3 ], v[ 4 ], v[ 5 ] );
}

static void RunnerEnvelope( idStr &fx, const float *size, const float *tint, const float *fade ) {
	fx += va( "size { line %g,%g,%g,%g } fade { box %g,%g } ", size[ 0 ], size[ 0 ], size[ 1 ], size[ 1 ], fade[ 0 ],
			  fade[ 1 ] );
	RunnerVector( fx, "tint", tint, "line" );
}

static void RunnerImpact( idStr &fx, const runnerStage_t &stage ) {
	if ( stage.physics ) {
		// Native BSE takes a single restitution coefficient per primitive.
		fx += va( "impact { bounce %g } ", ( stage.bounce[ 0 ] + stage.bounce[ 1 ] ) * 0.5f );
	}
}

static void RunnerParticle( idStr &fx, const runnerStage_t &stage, int i, const idStr &material ) {
	if ( stage.sound ) {
		fx += "sound \"rocks\" { soundShader \"sound/" + material + "\" }\n";
		return;
	}
	if ( stage.light ) {
		const float lo = stage.size[ 0 ];
		const float hi = stage.size[ 1 ];
		fx += va( "light \"fire\" { light { duration %g,%g material \"lights/defaultPointLight\"\n"
				  "start { size { line %g,%g,%g,%g,%g,%g } ",
				  stage.life[ 0 ] * 0.001f, stage.life[ 1 ] * 0.001f, lo, lo, lo, hi, hi, hi );
		RunnerVector( fx, "tint", stage.tint, "line" );
		fx += "} } }\n";
		return;
	}
	// EFX distributes a total particle count over the delay interval.
	// BSE emitters use a rate. Instantaneous stages remain spawners.
	const float interval = ( stage.delay[ 1 ] - stage.delay[ 0 ] ) * 0.001f;
	const float start	 = stage.delay[ 0 ] * 0.001f;
	const float rate	 = interval > 0 ? 1.0f / interval : 1.0f;
	fx += va( "%s \"stage%d\" { start %g,%g count %g,%g ", interval > 0 ? "emitter" : "spawner", i, start, start,
			  stage.count[ 0 ] * rate, stage.count[ 1 ] * rate );
	if ( interval > 0 ) {
		fx += va( "duration %g,%g ", interval, interval );
	}
	if ( stage.cull > 1 ) {
		fx += va( "attenuateEmitter attenuation %g,%g ", stage.cull - 1, stage.cull );
	}
	// Raven adds world Z acceleration, BSE scales the MP gravity vector.
	const float a = stage.gravity[ 0 ] / -800.0f;
	const float b = stage.gravity[ 1 ] / -800.0f;
	fx += va( "\nsprite { duration %g,%g %s material \"%s\" gravity %g,%g\n", stage.life[ 0 ] * 0.001f,
			  stage.life[ 1 ] * 0.001f, stage.alpha ? "" : "blend add", material.c_str( ), Min( a, b ), Max( a, b ) );
	RunnerImpact( fx, stage );
	fx += "start { ";
	RunnerVector( fx, "position", stage.origin );
	RunnerVector( fx, "velocity", stage.velocity );
	RunnerVector( fx, "acceleration", stage.acceleration );
	fx += va( "rotate { box %g,%g } ", stage.rotation[ 0 ] / 360.0f, stage.rotation[ 1 ] / 360.0f );
	RunnerEnvelope( fx, stage.size, stage.tint, stage.fade );
	fx += "}\nmotion { size { envelope linear } tint { envelope linear } fade { envelope linear } }\nend { ";
	RunnerEnvelope( fx, stage.sizeEnd, stage.tintEnd, stage.fadeEnd );
	fx += "} } }\n";
}

static bool ExportRunnerParticles( assetSet_t &assets, const idStr &root, const char *member, int &choices,
								   uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	flybyMedia_t  media = { assets, work, output, owned, root, "", "", "" };
	runnerStage_t stages[ 6 ];
	int			  count = 0;
	if ( !ReadRunnerGraph( assets, member, stages, count, work ) ) {
		return false;
	}
	choices = 1;
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.light ) {
			continue;
		}
		choices *= stage.refCount;
		if ( choices < 1 || choices > 18 ) {
			return false;
		}
		for ( int j = 0; j < stage.refCount; ++j ) {
			const idStr	 suffix = va( "_s%d_%d", i, j );
			const idStr &ref	= stage.refs[ j ];
			if ( stage.sound ) {
				if ( ref.Icmp( "sound/effects/fallingrocks.mp3" ) || !media.Audio( suffix, ref ) ) {
					return false;
				}
			} else {
				assetReference_t source;
				const idStr		 image = ref + ( assets.Find( ref + ".jpg", source ) ? ".jpg" : ".tga" );
				if ( !media.Image( suffix, image, stage.alpha ) ) {
					return false;
				}
			}
		}
	}
	// A BSE sprite has one fixed material. Enumerate the Cartesian product
	// of independent choices so the pulse can sample each layer uniformly.
	idStr &fx = media.effects;
	for ( int k = 0; k < choices; ++k ) {
		fx += "effect effects/" + root;
		if ( k ) {
			fx += va( "_%d", k );
		}
		fx += "\n{\nsize 256\n";
		int choice = k;
		for ( int i = 0; i < count; ++i ) {
			const int alternatives = Max( 1, stages[ i ].refCount );
			RunnerParticle( fx, stages[ i ], i, root + va( "_s%d_%d", i, choice % alternatives ) );
			choice /= alternatives;
		}
		fx += "}\n";
	}
	return PublishSceneMedia( "materials/" + root + ".mtr", media.materials.c_str( ), media.materials.Length( ), output,
							  owned ) &&
		   ( media.sounds.IsEmpty( ) || PublishSceneMedia( "sound/" + root + ".sndshd", media.sounds.c_str( ),
														   media.sounds.Length( ), output, owned ) ) &&
		   PublishSceneMedia( "effects/" + root + ".fx", fx.c_str( ), fx.Length( ), output, owned );
}
