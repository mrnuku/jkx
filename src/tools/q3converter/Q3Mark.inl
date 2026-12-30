// Copyright (C) 2026 JKX
// Raven's mechanical actors mount weapons and damage effects on real GLM tags.
// Keep the tag transform relative to the converted joint, including its roll.
static bool ReadDroidRig( assetSet_t &assets, const idStr &model, const idStr &rig, idList<byte> &bytes,
						  idList<byte> &bones, glmView_t &mesh, glaView_t &skeleton ) {
	assetReference_t source;
	return assets.Find( rig, source ) && assets.Read( source, bones, 16u * 1024u * 1024u ) &&
		   skeleton.Open( bones.Ptr( ), bones.Num( ) ) && assets.Find( model, source ) &&
		   assets.Read( source, bytes, 16u * 1024u * 1024u ) && mesh.Open( bytes.Ptr( ), bytes.Num( ), skeleton );
}

bool DroidHand( assetSet_t &assets, const idStr &model, const idStr &rig, idStr &output ) {
	idList<byte>		 bytes;
	idList<byte>		 bones;
	glmView_t			 mesh;
	glaView_t			 skeleton;
	skeletalAttachment_t hand = { "*r_hand", idStr( ), vec3_origin, ang_zero };
	if ( !ReadDroidRig( assets, model, rig, bytes, bones, mesh, skeleton ) ||
		 !ReadSkeletalAttachment( mesh, skeleton, hand ) || hand.joint.Find( '"' ) >= 0 ) {
		return false;
	}
	output += va( "\"saber_hand\" \"%s\"\n", hand.joint.c_str( ) );
	output += va( "\"saber_hand_origin\" \"%s\"\n", hand.offset.ToString( 8 ) );
	output += va( "\"saber_hand_axis\" \"%s\"\n", hand.angles.ToMat3( ).ToString( 8 ) );
	return true;
}

static bool MarkSurfaces( assetSet_t &assets, const idStr &model, const idStr &rig, const char *role, idStr &out ) {
	idList<byte> bytes;
	idList<byte> bones;
	glmView_t	 mesh;
	glaView_t	 skeleton;
	if ( !ReadDroidRig( assets, model, rig, bytes, bones, mesh, skeleton ) ) {
		return false;
	}
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		if ( surface.flags & 3 ) {
			continue;
		}
		if ( !idGameDirPolicy::IsPortableSegment( surface.name ) ) {
			return false;
		}
		// Mark II requests the visible pod itself, without the '*' tag
		// prefix. The stock Outcast chassis has no such surfaces.
		if ( !idStr::Icmp( role, "mark2" ) &&
			 ( !idStr::Icmp( surface.name, "torso_canister1" ) || !idStr::Icmp( surface.name, "torso_canister2" ) ||
			   !idStr::Icmp( surface.name, "torso_canister3" ) ) ) {
			skeletalAttachment_t tag = { surface.name, idStr( ), vec3_origin, ang_zero };
			if ( !ReadSkeletalAttachment( mesh, skeleton, tag, true ) || tag.joint.Find( '"' ) >= 0 ) {
				common->Warning( "jkxQ3Convert: unsupported Mark II surface bolt %s", surface.name );
				return false;
			}
			out += va( "\"%s_joint\" \"%s\"\n", surface.name, tag.joint.c_str( ) );
			out += va( "\"%s_offset\" \"%s\"\n", surface.name, tag.offset.ToString( 8 ) );
			out += va( "\"%s_angles\" \"%s\"\n", surface.name, tag.angles.ToString( 8 ) );
		}
		out += va( "\"mtr_%s\" \"textures/jk2/%s_skin_%d/material\"\n", surface.name, role, i );
	}
	return true;
}

bool GalakAttachments( assetSet_t &assets, idStr &out ) {
	const idStr	 model = "models/players/galak_mech/model.glm";
	const idStr	 rig   = "models/players/galak_mech/galak_mech.gla";
	idList<byte> bytes;
	idList<byte> bones;
	glmView_t	 mesh;
	glaView_t	 skeleton;
	if ( !ReadDroidRig( assets, model, rig, bytes, bones, mesh, skeleton ) ) {
		return false;
	}
	out += "entityDef galak_mech_bindings {\n";
	out += "\"fx_warmup\" \"effects/jk2/galak/beam_warmup\"\n\"fx_beam\" \"effects/jk2/galak/trace_beam\"\n"
		   "\"fx_spark\" \"effects/jk2/galak/spark\"\n\"galakSparkLife\" "
		   "\"3000\"\n"
		   "\"fx_small\" \"effects/jk2/env/small_explode2\"\n\"fx_explode\" \"effects/jk2/env/med_explode2\"\n"
		   "\"fx_death\" \"effects/jk2/galak/explode\"\n";
	const char *tags[] = { "head_eyes",	   "antenna_effect", "flasha",	  "flashb",	  "flashc",
						   "antenna_base", "hip_fr",		 "shldr_l",	  "uchest_r", "l_leg_knee",
						   "r_leg_knee",   "l_leg_foot",	 "r_leg_foot" };
	for ( const char *tag : tags ) {
		const idStr			 name		= idStr( "*" ) + tag;
		skeletalAttachment_t attachment = { name.c_str( ), idStr( ), vec3_origin, ang_zero };
		if ( !ReadSkeletalAttachment( mesh, skeleton, attachment ) || attachment.joint.Find( '"' ) >= 0 ) {
			common->Warning( "jkxQ3Convert: unsupported Galak attachment %s", tag );
			continue;
		}
		out += va( "\"%s_joint\" \"%s\"\n", tag, attachment.joint.c_str( ) );
		out += va( "\"%s_offset\" \"%s\"\n", tag, attachment.offset.ToString( 8 ) );
		out += va( "\"%s_angles\" \"%s\"\n", tag, attachment.angles.ToString( 8 ) );
	}
	if ( !MarkSurfaces( assets, model, rig, "galak_mech", out ) ) {
		return false;
	}
	out += "}\n";
	return true;
}

static bool MarkPartEffects( assetSet_t &assets, idList<idStr> &owned ) {
	uint64_t	  work	 = bspSettings_t( ).maximumReferences;
	uint64_t	  output = 32u * 1024u * 1024u;
	flybyMedia_t  media	 = { assets, work, output, owned, "jk2/mark_parts", "", "", "" };
	runnerStage_t stages[ 6 ];
	int			  count = 0;
	if ( !ExportDroidExplosion( assets, "jk2/droidexplosion1", "droidexplosion1", false, work, output, owned ) ||
		 !ReadRunnerGraph( assets, "effects/blaster/smoke_bolton.efx", stages, count, work ) || count != 1 ||
		 stages[ 0 ].refCount != 1 || stages[ 0 ].refs[ 0 ].Icmp( "gfx/misc/black_smoke" ) ||
		 !media.Image( "_smoke", "gfx/effects/black_smoke.tga", true ) ) {
		return false;
	}
	media.effects = "effect effects/jk2/mark_parts_smoke\n{\nsize 256\n";
	RunnerParticle( media.effects, stages[ 0 ], 0, media.root + "_smoke", false );
	media.effects += "}\neffect effects/jk2/mark_parts_explode\n{\nsize 512\n";
	const char *refs[]	   = { "gfx/exp/explosion1",
							   "gfx/misc/steam",
							   "gfx/misc/spark",
							   "gfx/misc/spark",
							   "sound/weapons/explosions/glasslcar",
							   "gfx/effects/whiteFlare" };
	const char *suffixes[] = { "_burst", "_steam", "_spark", "_spark", "_impact", "_flare" };
	if ( !ReadRunnerGraph( assets, "effects/env/med_explode2.efx", stages, count, work, true ) || count != 6 ||
		 !ExportBurstFrames( assets, media.root + "_burst", 1, media.materials, work, output, owned ) ||
		 !media.Image( "_steam", "gfx/misc/steam.jpg" ) || !media.Image( "_spark", "gfx/misc/spark.jpg" ) ||
		 !media.Image( "_flare", "gfx/effects/whiteflare.jpg" ) ||
		 !media.Audio( "_impact", "sound/weapons/explosions/glasslcar.wav" ) ) {
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		if ( stages[ i ].refCount != 1 || stages[ i ].refs[ 0 ].Icmp( refs[ i ] ) || stages[ i ].sound != ( i == 4 ) ) {
			return false;
		}
		RunnerParticle( media.effects, stages[ i ], i, media.root + suffixes[ i ], false );
	}
	media.effects += "}\n";
	return media.Publish( );
}

static bool BuildMarkActor( const char *base, assetSet_t &assets, bool second, idStr &out, idStr &sounds,
							idList<idStr> &owned ) {
	const char *role  = second ? "mark2" : "mark1";
	const idStr root  = idStr( "models/players/" ) + role + "/";
	const idStr model = root + "model.glm";
	const idStr rig	  = root + role + ".gla";
	idDict		profile;
	if ( !ReadOutcastNPCProfile( assets, role, profile ) || idStr::Icmp( profile.GetString( "playerModel" ), role ) ) {
		return false;
	}

	const char			*tags[] = { "*flash1",		"*flash2",		"*flash3",		"*flash4",
									"*flash5",		"*flash6",		"*flash7",		"*flash8",
									"*flash9",		"*flash10",		"*torso_tube1", "*torso_tube2",
									"*torso_tube3", "*torso_tube4", "*torso_tube5", "*torso_tube6" };
	skeletalAttachment_t sockets[ sizeof( tags ) / sizeof( tags[ 0 ] ) ] = { };
	const int			 count = second ? 1 : int( sizeof( tags ) / sizeof( tags[ 0 ] ) );
	for ( int i = 0; i < count; ++i ) {
		sockets[ i ].tagName = second ? "*flash" : tags[ i ];
	}
	const int start = owned.Num( );
	ExportSkeletal( base, model, rig, role, NULL, NULL, "-", 0.0f, false, &owned, sockets, NULL, NULL, count );
	if ( owned.Num( ) == start ) {
		return false;
	}

	static const char *firstClips[]	 = { "BOTH_STAND1",
										 "BOTH_RUN1",
										 "BOTH_WALK1",
										 "BOTH_ATTACK1",
										 "BOTH_ATTACK2",
										 "BOTH_PAIN1",
										 "BOTH_DEATH1",
										 "BOTH_DEATH2",
										 "BOTH_DEATH3",
										 "BOTH_DEATH4",
										 "BOTH_DEATH5",
										 "BOTH_DEAD1",
										 "BOTH_DEAD2",
										 "BOTH_DEAD3",
										 "BOTH_DEAD4",
										 "BOTH_DEAD5",
										 "BOTH_DUALFIRE",
										 "BOTH_LEFTFIRESTART",
										 "BOTH_LEFTFIRESTOP",
										 "BOTH_SHUTDOWN",
										 "BOTH_STARTUP",
										 "BOTH_ATTACK4_LAUNCHERS",
										 NULL };
	static const char *secondClips[] = { "BOTH_STAND2",		 "BOTH_RUN1",		"BOTH_WALK1",
										 "BOTH_ATTACK1",	 "BOTH_RUN1START",	"BOTH_RUN1STOP",
										 "BOTH_TURN_RIGHT1", "BOTH_TURN_LEFT1", NULL };
	const char *const *clips		 = second ? secondClips : firstClips;
	const char		  *aliases[]	 = { "idle", "run", "walk", "attack" };
	out += va( "model %s_model {\nmesh models/jk2/%s.md5mesh\n", role, role );
	out += second ? "channel torso ( *thoracic )\nchannel legs ( *model_root -*thoracic )\n"
				  : "channel torso ( *cranium )\nchannel legs ( *model_root -*cranium )\n";
	for ( int i = 0; clips[ i ]; ++i ) {
		idStr stem = va( "%s_%s", role, clips[ i ] );
		stem.ToLower( );
		const int before = owned.Num( );
		ExportSkeletal( base, model, rig, stem, NULL, clips[ i ], NULL, 0.0f, false, &owned );
		if ( owned.Num( ) == before ) {
			return false;
		}
		out += va( "anim %s models/jk2/%s.md5anim\n", clips[ i ], stem.c_str( ) );
		if ( i < 4 ) {
			out += va( "anim %s models/jk2/%s.md5anim\n", aliases[ i ], stem.c_str( ) );
		}
	}
	out += va( "}\nentityDef %s {\n\"spawnclass\" \"jkxMark\"\n\"model\" \"%s_model\"\n"
			   "\"npc_type\" \"%s\"\n\"npc_class\" \"%s\"\n",
			   role, role, role, role );
	const int width	 = profile.GetInt( "width", "16" );
	const int height = profile.GetInt( "height", "64" );
	out += va( "\"mins\" \"-%d -%d 0\"\n\"maxs\" \"%d %d %d\"\n\"eye_height\" \"%d\"\n", width, width, width, width,
			   height, height - 6 );
	out += va( "\"health\" \"%d\"\n\"turn_rate\" \"%d\"\n\"use_aas\" \"%s\"\n", profile.GetInt( "health", "100" ),
			   profile.GetInt( "yawSpeed", "90" ), second ? "aas32" : "aas96" );
	if ( !profile.FindKey( "health" ) ) {
		out += "\"npc_default_health\" \"1\"\n";
	}
	out += "\"team\" \"1\"\n\"use_combat_bbox\" \"1\"\n\"offsetModel\" \"0 0 24\"\n"
		   "\"weapon_attack\" \"bot_laser\"\n\"fx_muzzle\" \"effects/jk2/bryar_flash.fx\"\n";
	out += "\"fx_smoke\" \"effects/jk2/mark_parts_smoke\"\n\"fx_explode\" \"effects/jk2/mark_parts_explode\"\n";
	out += "\"fx_death\" \"effects/jk2/droidexplosion1\"\n";
	NPCProfileFields( profile, out, false );
	if ( !MarkSurfaces( assets, model, rig, role, out ) ) {
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		const skeletalAttachment_t &tag = sockets[ i ];
		if ( tag.joint.IsEmpty( ) || tag.joint.Find( '"' ) >= 0 ) {
			return false;
		}
		const char *key = tags[ i ] + 1;
		out += va( "\"%s_joint\" \"%s\"\n", key, tag.joint.c_str( ) );
		out += va( "\"%s_offset\" \"%s\"\n", key, tag.offset.ToString( 8 ) );
		out += va( "\"%s_angles\" \"%s\"\n", key, tag.angles.ToString( 8 ) );
	}
	const char *cues[] = { "fire", "pain", "explo", "wakeup", "death1", "death2" };
	uint64_t	output = 8u * 1024u * 1024u;
	uint64_t	work   = bspSettings_t( ).maximumReferences;
	for ( int i = 0; i < ( second ? 4 : 6 ); ++i ) {
		const bool		 motor	= second && i == 3;
		const idStr		 key	= idStr( role ) + "_" + ( motor ? "move_lp" : cues[ i ] );
		const idStr		 member = idStr( "sound/chars/" ) + role + "/misc/" + ( i >= 4 ? cues[ i ] : key.c_str( ) ) +
								  ( motor || i >= 4 ? ".wav" : ".mp3" );
		idStr			 sample;
		assetReference_t source;
		if ( !ResolveIcarusSound( assets, member, source ) ||
			 !BindRetailSound( assets, source, sample, owned, 1024u * 1024u, &output, &work ) ) {
			common->Warning( "jkxQ3Convert: missing Mark cue %s", member.c_str( ) );
			return false;
		}
		sounds += key + "\n{\n";
		sounds += motor ? RavenLoopSound( false, false ) : idStr( "minDistance 2\nmaxDistance 30.48\n" );
		sounds += sample + "\n}\n";
		out += va( "\"snd_%s\" \"%s\"\n", motor ? "motor" : i == 2 ? "explode" : cues[ i ], key.c_str( ) );
	}
	out += "}\n";
	return true;
}

static bool ExportMarkAmmo( const char *base, assetSet_t &assets, idStr &out, idList<idStr> &owned, uint64_t &output,
							uint64_t &work ) {
	assetReference_t source;
	idStr			 pickup;
	if ( !ResolveIcarusSound( assets, "sound/weapons/w_pkup.wav", source ) ||
		 !BindRetailSound( assets, source, pickup, owned, 1024u * 1024u, &output, &work ) ) {
		return false;
	}
	const char *classes[] = { "ammo_blaster", "ammo_powercell", "ammo_metallic_bolts" };
	for ( const char *name : classes ) {
		const campaignSupply_t *supply = CampaignSupply( name );
		const idStr				stem	  = idStr( outputNamespace.academy ? "campaign_mark_" : "mark_" ) + name;
		const idStr				classname = idStr( outputNamespace.academy ? "jk3_mark_" : "mark_" ) + name;
		if ( !supply ) {
			return false;
		}
		// The installer already owns the unscaled pickup models. Mark drops
		// need their own item declarations, not another copy of each mesh.
		const staticItem_t item		 = { supply->model };
		const bool		   installed = ConversionContext( ).recipe && ConversionContext( ).recipe->installedOutput;
		if ( !( installed ? item.Export( base, owned ) : ExportStaticMd3( base, supply->model, stem, &owned ) ) ) {
			return false;
		}
		const idStr model = installed ? item.Path( ) : outputNamespace.Assets( "models" ) + stem + ".lwo";
		out += va( "entityDef %s {\n\"inherit\" \"campaign_ammo\"\n\"spawnclass\" \"idMoveableItem\"\n"
				   "\"model\" \"%s\"\n\"source_classname\" \"%s\"\n\"inv_name\" \"%s\"\n"
				   "\"%s\" \"%d\"\n\"snd_acquire\" \"%s\"\n}\n",
				   classname.c_str( ), model.c_str( ), name, supply->label, supply->grant, supply->quantity,
				   pickup.c_str( ) );
	}
	return true;
}

// Outcast's R5 has its own skeleton and embedded materials. Neither skin file
// exists, so both classes keep the GLM material and only their profile differs.
static bool BuildOutcastGroundDroids( const char *base, assetSet_t &assets, idStr &out, idList<idStr> &owned ) {
	idDict seen;
	for ( const arenaDroid_t &droid : arenaDroids ) {
		const bool r5		= !idStr::Icmp( droid.model, "r5d2" );
		const bool protocol = !idStr::Icmp( droid.model, "protocol" );
		if ( !protocol && !r5 && idStr::Icmp( droid.model, "r2d2" ) ) {
			continue;
		}
		const idStr root  = idStr( "models/players/" ) + droid.model + "/";
		const idStr sound = outputNamespace.Assets( "sound" ) + "ground_" + droid.model;
		for ( int imperial = 0; imperial < 2; ++imperial ) {
			const char *role = droid.Role( imperial );
			idDict		profile;
			if ( !ReadOutcastNPCProfile( assets, role, profile ) ||
				 idStr::Icmp( profile.GetString( "playerModel" ), droid.model ) ||
				 idStr::Icmp( profile.GetString( "class" ), droid.model ) ) {
				return false;
			}
			const int width	 = profile.GetInt( "width" );
			const int height = profile.GetInt( "height" );
			if ( width <= 0 || width > 1024 || height <= 0 || height > 1024 ) {
				return false;
			}
			const char *stem = r5 ? droid.model : role;
			if ( !seen.FindKey( stem ) ) {
				idStr skin = root + "model_" + profile.GetString( "customSkin", "default" ) + ".skin";
				if ( r5 ) {
					assetReference_t ref;
					if ( !assets.Find( skin, ref ) ) {
						skin = "-";
					}
				}
				// Outcast's Imperial protocol model swaps two actual surfaces.
				// Academy instead selects headb with model_imp.skin.
				const char *on	  = profile.GetString( "surfOn", NULL );
				const char *off	  = profile.GetString( "surfOff", NULL );
				const int	start = owned.Num( );
				ExportSkeletal( base, root + "model.glm", root + droid.model + ".gla", stem, NULL, NULL, skin, 0.0f,
								false, &owned, NULL, off, NULL, 1, false, NULL, false, false, false, false, false,
								false, 1.0f, on );
				if ( start == owned.Num( ) ) {
					return false;
				}
				seen.Set( stem, role );
				out += va( "model %s_model {\nmesh models/jk2/%s.md5mesh\n", stem, stem );
				if ( protocol ) {
					if ( !BindProtocolRig( assets, stem, true, seen, out ) ) {
						return false;
					}
				} else {
					idDict clips;
					if ( !ReadJK2GameplayClips( stem, clips ) || !clips.FindKey( "BOTH_STAND1" ) ||
						 !clips.FindKey( "BOTH_WALK1" ) || !clips.FindKey( "BOTH_RUN1" ) ) {
						return false;
					}
					out +=
						va( "anim idle \"%s\"\nanim walk \"%s\"\nanim run \"%s\"\n", clips.GetString( "BOTH_STAND1" ),
							clips.GetString( "BOTH_WALK1" ), clips.GetString( "BOTH_RUN1" ) );
					for ( int i = 0; i < clips.GetNumKeyVals( ); ++i ) {
						const idKeyValue *clip = clips.GetKeyVal( i );
						out += va( "anim %s \"%s\"\n", clip->GetKey( ).c_str( ), clip->GetValue( ).c_str( ) );
					}
				}
				out += "}\n";
			}
			out += va( "entityDef %s {\n\"spawnclass\" \"%s\"\n\"title\" \"jk2\"\n\"model\" \"%s_model\"\n"
					   "\"npc_class\" \"%s\"\n\"npc_type\" \"%s\"\n",
					   role, protocol ? "jkxNPC" : "jkxGroundDroid", stem, droid.model, role );
			out += va( "\"mins\" \"-%d -%d 0\"\n\"maxs\" \"%d %d %d\"\n\"eye_height\" \"%d\"\n", width, width, width,
					   width, height, height - 6 );
			out += "\"use_combat_bbox\" \"1\"\n\"offsetModel\" \"0 0 24\"\n\"use_aas\" \"aas32\"\n\"team\" \"2\"\n"
				   "\"weapon_none\" \"1\"\n\"can_pickup_weapons\" \"0\"\n";
			out += va( "\"health\" \"%d\"\n\"npc_default_health\" \"%d\"\n\"turn_rate\" \"%d\"\n"
					   "\"script_walk_speed\" \"%d\"\n\"script_run_speed\" \"%d\"\n",
					   profile.GetInt( "health", "100" ), int( !profile.FindKey( "health" ) ),
					   profile.GetInt( "yawSpeed" ), profile.GetInt( "walkSpeed" ), profile.GetInt( "runSpeed" ) );
			NPCProfileFields( profile, out, false );
			if ( protocol ) {
				out += "\"voice_profile\" \"protocol\"\n\"fx_droid_death\" \"effects/jk2/med_explode\"\n";
				out += va( "\"snd_droid_death\" \"%s_explode\"\n", sound.c_str( ) );
			} else {
				out += "\"fx_death\" \"effects/jk2/med_explode\"\n";
				out +=
					va( "\"snd_motor\" \"%s_motor\"\n\"snd_death\" \"%s_explode\"\n", sound.c_str( ), sound.c_str( ) );
			}
			for ( int i = 1; i <= droid.count; ++i ) {
				out += va( "\"snd_chatter%d\" \"%s_%s%d\"\n", i, sound.c_str( ), droid.chatter, i );
			}
			for ( int i = 25; i <= 100; i += 25 ) {
				out += va( "\"snd_pain%d\" \"%s_pain%d\"\n", i, sound.c_str( ), i );
			}
			out += "}\n";
		}
	}
	uint64_t work	= bspSettings_t( ).maximumReferences;
	uint64_t output = 32u * 1024u * 1024u;
	return ExportArenaDroidSounds( assets, "ground", &seen, false, work, output, owned );
}

static void ExportJK2MarkMedia( const char *base ) {
	const idStr def		= "def/mark_droids.def";
	const idStr shaders = "sound/mark_droids.sndshd";
	if ( fileSystem->ReadFile( def, NULL ) >= 0 || fileSystem->ReadFile( def + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( shaders, NULL ) >= 0 || fileSystem->ReadFile( shaders + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Mark bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idStr		  out;
	idStr		  sounds;
	idList<idStr> owned;
	uint64_t	  output = 1024u * 1024u;
	uint64_t	  work	 = bspSettings_t( ).maximumReferences;
	const bool	  ok = MarkPartEffects( assets, owned ) && BuildMarkActor( base, assets, false, out, sounds, owned ) &&
					   BuildMarkActor( base, assets, true, out, sounds, owned ) &&
					   ExportMarkAmmo( base, assets, out, owned, output, work ) &&
					   BuildOutcastGroundDroids( base, assets, out, owned );
	assets.Close( );
	if ( ok && PublishGeneratedFile( shaders, sounds.c_str( ), sounds.Length( ) ) ) {
		owned.Append( shaders );
		if ( PublishGeneratedFile( def, out.c_str( ), out.Length( ) ) ) {
			common->Printf(
				"jkxQ3Convert: exported protocol, R2, R5, Mark I and II models, profiles, tags, motions and sounds\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Mark bundle failed; incomplete owned outputs removed" );
}
