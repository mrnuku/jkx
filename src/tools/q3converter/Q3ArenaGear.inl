// Copyright (C) 2026 JKX
// A cached player mesh may predate the chest binding. Derive the marker
// from the original rig, independently of skin and bot roster selection.
static bool GearAsset( flybyMedia_t &media, const char *path, idList<byte> &bytes ) {
	assetReference_t ref;
	if ( !media.assets.Find( path, ref ) || !media.assets.Read( ref, bytes, 16u * 1024u * 1024u ) ||
		 media.assets.Diagnostic( ).references > media.work ) {
		return false;
	}
	media.work -= media.assets.Diagnostic( ).references;
	return true;
}

static bool ExportJetpack( flybyMedia_t &media ) {
	idList<byte> bones;
	idList<byte> bytes;
	glaView_t	 rig;
	glmView_t	 mesh;
	if ( !GearAsset( media, "models/weapons2/jetpack/jetpack.gla", bones ) ||
		 !GearAsset( media, "models/weapons2/jetpack/model.glm", bytes ) || !rig.Open( bones.Ptr( ), bones.Num( ) ) ||
		 !mesh.Open( bytes.Ptr( ), bytes.Num( ), rig ) ||
		 !DeployableTexture( media, "boba_jetpack", "models/players/boba_fett/" ) ) {
		return false;
	}
	idList<const char *> shaders;
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		shaders.Append( surface.flags & 1 ? NULL : "jk3/deployables/jetpack" );
	}
	idFile_Memory payload;
	if ( !WriteMd5Mesh( payload, mesh, rig, bspSettings_t( ), shaders.Ptr( ), false ) ||
		 !PublishSceneMedia( "models/jk3/deployables/jetpack.md5mesh", payload.GetDataPtr( ), payload.Length( ),
							 media.output, media.owned ) ) {
		return false;
	}
	media.materials += "jk3/deployables/jetpack\n{\ndiffusemap textures/jk3/deployables/boba_jetpack.jpg\n}\n";
	idStr					 defs = "model jk3mp_jetpack\n{\nmesh models/jk3/deployables/jetpack.md5mesh\n}\n";
	idList<assetReference_t> files;
	glaView_t				 humanoid;
	if ( !media.assets.List( "models/players", ".glm", files, bspSettings_t( ), true ) ||
		 !GearAsset( media, "models/players/_humanoid/_humanoid.gla", bones ) ||
		 !humanoid.Open( bones.Ptr( ), bones.Num( ) ) ) {
		return false;
	}
	for ( int i = 0; i < files.Num( ); ++i ) {
		idStr model = files[ i ].name;
		model.ToLower( );
		model.StripLeadingOnce( "models/players/" );
		const int slash = model.Find( '/' );
		if ( slash <= 0 || strcmp( model.c_str( ) + slash, "/model.glm" ) ) {
			continue;
		}
		model = model.Left( slash );
		if ( strspn( model, "abcdefghijklmnopqrstuvwxyz0123456789_-" ) != size_t( model.Length( ) ) ) {
			continue;
		}
		if ( !GearAsset( media, files[ i ].name, bytes ) ) {
			return false;
		}
		const char *animation = glmView_t::SourceAnimation( bytes.Ptr( ), bytes.Num( ) );
		if ( !animation || idStr::Icmp( animation, "models/players/_humanoid/_humanoid" ) ) {
			continue;
		}
		glmView_t player;
		if ( !player.Open( bytes.Ptr( ), bytes.Num( ), humanoid ) ) {
			return false;
		}
		for ( int j = 0; j < player.SurfaceCount( ); ++j ) {
			glmSurface_t surface;
			if ( !player.ReadSurface( j, surface ) ) {
				return false;
			}
			if ( !idStr::Icmp( surface.name, "*chestg" ) ) {
				defs += "entityDef jetpack/" + model + "\n{\n";
				if ( !AppendSaberBolt( player, humanoid, j, "chestg", defs ) ) {
					return false;
				}
				defs += "}\n";
				break;
			}
		}
	}
	return PublishSceneMedia( "def/jk3mp_jetpack.def", defs.c_str( ), defs.Length( ), media.output, media.owned );
}

// CG_General uses this graph on both halves of a cut. ExportSeekerSmoke
// already owns the same black-smoke shader and image in this title bank.
static bool ExportLimbSmoke( flybyMedia_t &media ) {
	runnerStage_t stages[ 6 ];
	int			  count = 0;
	if ( !ReadRunnerGraph( media.assets, "effects/blaster/smoke_bolton.efx", stages, count, media.work ) ||
		 count != 1 || !stages[ 0 ].alpha || stages[ 0 ].refCount != 1 ||
		 stages[ 0 ].refs[ 0 ].Icmp( "gfx/misc/black_smoke" ) ) {
		return false;
	}
	const idStr name = "effects/" + media.root + "/limb_smoke";
	idStr		fx	 = "effect " + name + "\n{\nsize 256\n";
	RunnerParticle( fx, stages[ 0 ], 0, media.root + "/black_smoke", true );
	fx += "}\n";
	return PublishSceneMedia( name + ".fx", fx.c_str( ), fx.Length( ), media.output, media.owned );
}

static bool ExportArenaGear( flybyMedia_t &media ) {
	const char *images[] = { "ysalshell", "boonshell", "enlightshell", "invulnshell" };
	for ( const char *image : images ) {
		if ( !DeployableTexture( media, image, "gfx/mp/" ) ) {
			return false;
		}
	}
	const idStr texture = "textures/" + media.root + "/";
	const char *names[] = { "ysalamiri", "boon", "light", "dark", "ysalired", "ysaliblue" };
	for ( int i = 0; i < ( outputNamespace.academy ? 4 : 6 ); ++i ) {
		const bool	shell = !i || i >= 4;
		const idStr map	  = "map " + texture + images[ shell ? 0 : Min( i, 2 ) ] + ".jpg\n";
		const char *blend = i == 3 ? "blend gl_zero, gl_one_minus_src_color\n" : "blend add\n";
		media.materials += media.root + "/" + names[ i ] + "\n{\nnoShadows\ntranslucent\ntwoSided\n";
		for ( int pass = 0; pass < 2; ++pass ) {
			media.materials += "{\n" + map + blend;
			if ( i == 4 ) {
				media.materials += pass ? "color 0.3,0,0,1\n" : "color 0.4,0,0,1\n";
			} else if ( i == 5 ) {
				media.materials += pass ? "color 0.1,0.1,0.4,1\n" : "color 0,0,0.3,1\n";
			} else if ( !i ) {
				media.materials += "color 0.2,0.2,0,1\n";
			} else if ( i == 3 ) {
				media.materials += pass ? "rgb 0.75 + sinTable[time] * 0.25\n" : "rgb 0.7\n";
			} else {
				media.materials += pass ? va( "rgb 0.2 + sinTable[time] * %g\n", i == 1 ? 0.1 : 0.05 ) : "rgb 0.2\n";
			}
			media.materials +=
				va( "rotate time * %.9g\n}\n", ( pass ? ( shell ? 18 : 7 ) : ( shell ? -30 : -10 ) ) / 360.0 );
		}
		media.materials += "}\n";
	}
	media.materials += media.root + "/invulnerable\n{\nnoShadows\ntranslucent\ntwoSided\n{\nmap " + texture +
					   "invulnshell.jpg\nblend gl_src_alpha, gl_one\ncolor 0,0.5,0,parm3\n"
					   "centerScale 1 / ( 1.2 + sinTable[ time * 0.1 ] * 0.2 ), 1 / ( 1.2 + sinTable[ time * 0.1 ] * "
					   "0.2 )\nrotate time * 0.0833333333\n}\n}\n";
	if ( !outputNamespace.academy ) {
		return true;
	}
	media.materials +=
		"jk3/deployables/refract\n{\nnoShadows\ntranslucent\ntwoSided\n{\nblend gl_src_alpha, gl_src_color\n"
		"map _currentRender\ncolor parm0,parm1,parm2,parm3\ntranslate parm4,parm5\nscale parm6,parm7\ncenterScale "
		"parm8,parm8\n}\n}\n";
	return ExportJetpack( media );
}
