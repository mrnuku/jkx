// Copyright (C) 2026 JKX
#include "Q3TurretKind.inl"
#include "Q3ShooterMedia.inl"

static bool FindMapTurrets( const entityView_t &entities, bool multiplayer, bool *needed, bool &chair, bool &web,
							bool &shot ) {
	for ( int i = 1; i < entities.Count( ); ++i ) {
		mapTurret_t kind;
		int			flags;
		if ( !MapTurret( entities, i, outputNamespace.academy, multiplayer, kind, flags ) ) {
			return false;
		}
		needed[ kind ] = true;
		const entityString_t *type = entities.Find( i, "classname" );
		if ( type ) {
			if ( !multiplayer && outputNamespace.academy && entities.Equal( *type, "misc_weapon_shooter" ) ) {
				if ( !ShooterFlags( entities, i, flags ) ) {
					return false;
				}
				shot |= EmplacedShooter( entities, i, flags );
			}
			chair |= entities.Equal( *type, "emplaced_gun" );
			web |= !multiplayer && outputNamespace.academy && entities.Equal( *type, "emplaced_eweb" );
		}
	}
	return true;
}

static bool TurretSound( assetSet_t &assets, const idStr &name, const char *member, bool loop, idStr &sounds,
						 uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	assetReference_t source;
	const idStr		 shader = "sound/" + name;
	idStr			 sample;
	if ( !ResolveIcarusSound( assets, member, source ) ||
		 !BindRetailSound( assets, source, sample, owned, 1024u * 1024u, &output, &work ) ) {
		common->Warning( "jkxQ3Convert: missing turret sound '%s'", member );
		return false;
	}
	sounds += shader + "\n{\n";
	if ( loop ) {
		sounds += "looping\nnoRandomStart\n";
	}
	sounds += sample + "\n}\n";
	return true;
}

static void TurretAttachment( idStr &def, const skeletalAttachment_t &attachment, int index, bool turbo ) {
	// ReadSkeletalAttachment already transforms Ghoul2's -Y into local X.
	// MP's GetBoltMatrix applies the same quarter turn before reading +/-X.
	const idVec3 forward = attachment.angles.ToMat3( )[ 0 ] * ( turbo ? 1.0f : -1.0f );
	const idStr	 key	 = index ? "turret_muzzle2" : "turret_muzzle";
	def += "\"" + key + "_joint\" \"" + attachment.joint + "\"\n";
	def += "\"" + key + "_offset\" \"" + attachment.offset.ToString( 9 ) + "\"\n";
	def += "\"" + key + "_direction\" \"" + forward.ToString( 9 ) + "\"\n";
}

static bool ExportTurretRig( const char *base, const char *scene, mapTurret_t kind, bool installed, uint64_t &work,
							 uint64_t &output, idList<idStr> &owned ) {
	const bool			 turbo		 = kind == TURRET_TURBO;
	const bool			 ns			 = kind == TURRET_NS;
	const char			*mesh		 = turbo ? "models/map_objects/wedge/laser_cannon_model.glm"
									   : ns	 ? "models/map_objects/nar_shaddar/turret/turret.glm"
											 : "models/map_objects/imp_mine/turret_canon.glm";
	const char			*skeleton	 = turbo ? "models/map_objects/wedge/laser_cannon.gla"
									   : ns	 ? "models/map_objects/nar_shaddar/turret/turret.gla"
											 : "models/map_objects/imp_mine/turret_cannon.gla";
	const char			*glow		 = turbo ? NULL : "models/map_objects/imp_mine/turret_cannon_base";
	const idStr			 stem		 = scene ? idStr( scene ) + TurretSuffix( kind ) : idStr( "turret_canon" );
	const idStr			 name		 = idStr( outputNamespace.assets ) + "_" + stem;
	const idStr			 meshStem	 = !scene && !outputNamespace.academy ? idStr( "base_ceiling_turret" ) : stem;
	const idStr			 path		 = outputNamespace.Assets( "models" ) + meshStem;
	const int			 first		 = owned.Num( );
	skeletalAttachment_t muzzle[ 2 ] = { };
	muzzle[ 0 ].tagName				 = turbo ? "*muzzle1" : ns ? "*flash02" : "*flash03";
	muzzle[ 1 ].tagName				 = "*muzzle2";
	ExportSkeletal( base, mesh, skeleton, meshStem, NULL, NULL, "-", 0.0f, false, &owned, muzzle, NULL, glow,
					turbo ? 2 : 1 );
	if ( owned.Num( ) == first ) {
		// Academy retains SP_misc_ns_turret but ships neither NS model.
		// A map using it needs its own GLM and GLA in the selected archives.
		common->Warning( "jkxQ3Convert: turret needs '%s', '%s' and attachment '%s'", mesh, skeleton,
						 muzzle[ 0 ].tagName );
		return false;
	}
	idStr def = "model " + name + "_model\n{\nmesh " + path + ".md5mesh\n";
	// TurboLaser_SetBoneAnim uses the ranges 4..5, 0..1 and 2..3 with
	// an exclusive end. The controller owns the blend between poses.
	const char *const poses[]  = { "idle", "fire1", "fire2" };
	const int		  frames[] = { turbo ? 4 : 0, 0, 2 };
	for ( int i = 0; i < ( turbo ? 3 : 1 ); ++i ) {
		const int	before	 = owned.Num( );
		const int	clip[]	 = { frames[ i ], 1, 20 };
		const idStr clipName = stem + "_" + poses[ i ];
		ExportSkeletal( base, mesh, skeleton, clipName, clip, NULL, NULL, 0.0f, false, &owned );
		if ( owned.Num( ) == before ) {
			return false;
		}
		def += idStr( "anim " ) + poses[ i ] + " " + outputNamespace.Assets( "models" ) + clipName + ".md5anim\n";
	}
	for ( int i = first; i < owned.Num( ); ++i ) {
		const int length = fileSystem->ReadFile( owned[ i ], NULL );
		if ( length <= 0 || uint64_t( length ) > output || uint64_t( length ) > work ) {
			return false;
		}
		output -= uint64_t( length );
		work -= uint64_t( length );
	}
	def += "}\nentityDef " + name + "_binding\n{\n\"model\" \"" + name + "_model\"\n";
	def += turbo ? "\"turret_pitch_joint\" \"pitch\"\n" : "\"turret_pitch_joint\" \"Bone_body\"\n";
	TurretAttachment( def, muzzle[ 0 ], 0, turbo );
	if ( turbo ) {
		TurretAttachment( def, muzzle[ 1 ], 1, true );
	} else {
		// Both SP turret variants deliberately reference the mine's wreck.
		const idStr wreck =
			!scene || installed ? idStr( CampaignWreck( outputNamespace.academy ) ) : idStr( scene ) + "_turret_damage";
		def += "\"turret_damaged_model\" \"" + outputNamespace.Assets( "models" ) + wreck + ".lwo\"\n";
	}
	def += "}\n";
	return PublishSceneMedia( "def/" + name + ".def", def.c_str( ), def.Length( ), output, owned );
}

#include "Q3Emplaced.inl"

#include "Q3VolumeSounds.inl"
#include "Q3IonShield.inl"
#include "Q3IonEffect.inl"
#include "Q3WeldEffect.inl"
#include "Q3Machinery.inl"
#include "Q3SignalMedia.inl"
#include "Q3FlybyMedia.inl"
#include "Q3Maglock.inl"
#include "Q3RunnerGraph.inl"
#include "Q3RunnerParticles.inl"
#include "Q3RunnerSky.inl"
#include "Q3RunnerBeam.inl"
#include "Q3RotorEffects.inl"
#include "Q3RunnerExplosion.inl"
#include "Q3RunnerMedia.inl"
#include "Q3GhoulMedia.inl"
#include "Q3Rotor.inl"
#include "Q3FlybyTracks.inl"

// Academy G_PrecacheDispensers registers both supplies before spawning
// the map. A Siege class can supply either without a placed pickup.
static bool ExportDispenserMedia( const char *base, const char *stem, assetSet_t &assets, uint64_t held,
							  const char *item, const char *parent, const char *key, const char *model, const char *sound,
							  idList<mapVolumeCue_t> &cues, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const idStr name = idStr( outputNamespace.assets ) + "_" + stem + "_" + item;
	const idStr root = idStr( outputNamespace.assets ) + "/" + stem + "_" + item;
	mapScriptRunner_t pose	= { };
	for ( float &factor : pose.placedScale ) {
		factor = 1;
	}
	const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output };
	idStr sounds;
	if ( !ExportStaticMd3( base, model, NULL, &owned, NULL, &placed, true ) ||
		 !TurretSound( assets, root, sound, false, sounds, work, output, owned ) ) {
		common->Warning( "jkxQ3Convert: missing Academy %s pickup media", item );
		return false;
	}
	idStr def = "entityDef " + name + "\n{\n\"inherit\" \"" + parent + "\"\n";
	if ( !idStr::Cmp( parent, "arena_pickup" ) ) {
		def += va( "\"arena_item\" \"%s\"\n", item );
	}
	def += "\"model\" \"" + StaticModelPath( model, idVec3( 1, 1, 1 ) ) + "\"\n\"snd_acquire\" \"sound/" + root + "\"\n}\n";
	return PublishSceneMedia( "sound/" + root + ".sndshd", sounds.c_str( ), sounds.Length( ), output, owned ) &&
		   PublishSceneMedia( "def/" + root + ".def", def.c_str( ), def.Length( ), output, owned ) &&
		   RotorCue( cues, 0, key, name );
}

static bool ExportAmmoSupply( const char *base, const char *stem, assetSet_t &assets, uint64_t held,
							  idList<mapVolumeCue_t> &cues, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	return ExportDispenserMedia( base, stem, assets, held, "ammo_all", "arena_ammo_all", "def_ammo_all",
								 "models/items/battery.md3", "sound/player/pickupenergy.wav", cues, work, output, owned );
}

static bool ExportHealthSupply( const char *base, const char *stem, assetSet_t &assets, uint64_t held,
								idList<mapVolumeCue_t> &cues, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	return ExportDispenserMedia( base, stem, assets, held, "item_medpak_instant", "arena_pickup", "def_medpak_instant",
								 "models/map_objects/mp/medpac.md3", "sound/player/pickuphealth.wav", cues, work, output, owned );
}

// The wreck has a switchable glow stage. Its geometry alone cannot
// identify it with the animated scenery material for the same MD3.
static bool ExportCeilingMedia( const char *base, assetSet_t &assets, const idStr &damage, const idStr &gun,
								const mapScriptRunner_t &pose, uint64_t held, idStr &sounds, uint64_t &work,
								uint64_t &output, idList<idStr> &owned ) {
	const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output };
	if ( !ExportStaticMd3( base, "models/map_objects/imp_mine/turret_damage.md3", damage, &owned,
						   "models/map_objects/imp_mine/turret_cannon_base", &placed ) ) {
		common->Warning( "jkxQ3Convert: cannot export ceiling turret wreck '%s'", damage.c_str( ) );
		return false;
	}
	const char *const cues[] = { "startup", "ping", "move" };
	for ( const char *cue : cues ) {
		const bool	loop   = !idStr::Cmp( cue, "move" );
		const idStr source = idStr( "sound/chars/turret/" ) + cue + ( loop ? ".wav" : ".mp3" );
		if ( !TurretSound( assets, gun + "_" + cue, source, loop, sounds, work, output, owned ) ) {
			return false;
		}
	}
	// The ordinary gun gets its fire sound from the blaster muzzle
	// effect. Resolve the authored WAV name through retail MP3 lookup.
	idList<idStr> shaders;
	idList<idStr> samples;
	if ( !PanelEffectMedia( assets, "effects/blaster/muzzle_flash.efx", shaders, samples, work ) ||
		 samples.Num( ) != 1 ||
		 !TurretSound( assets, gun + "_fire", samples[ 0 ], false, sounds, work, output, owned ) ) {
		return false;
	}

	return true;
}

static bool ExportInstalledTurret( const char *base, assetSet_t &assets, uint64_t &work, uint64_t &output,
								   idList<idStr> &owned ) {
	mapScriptRunner_t pose = { };
	for ( float &factor : pose.placedScale ) {
		factor = 1.0f;
	}
	idStr		sounds;
	const idStr gun	 = idStr( outputNamespace.assets ) + "/turret";
	const idStr path = idStr( "sound/" ) + outputNamespace.assets + "_turrets.sndshd";
	return ExportCeilingMedia( base, assets, CampaignWreck( outputNamespace.academy ), gun, pose, 0, sounds, work,
							   output, owned ) &&
		   TurretSound( assets, gun + "_shutdown", "sound/chars/turret/shutdown.mp3", false, sounds, work, output,
						owned ) &&
		   ExportTurretRig( base, NULL, TURRET_CEILING, true, work, output, owned ) &&
		   PublishSceneMedia( path, sounds.c_str( ), sounds.Length( ), output, owned );
}

static bool ExportMapEquipment( const bspView_t &bsp, const char *base, const char *stem, bool multiplayer,
								assetSet_t &assets, const shaderLibrary_t &library, idList<mapVolumeCue_t> &volumeCues,
								campaignRunners_t &campaign, uint64_t held, uint64_t &work, uint64_t &output,
								uint64_t &imageWork, idList<idStr> &owned ) {
	bool needed[ TURRET_COUNT ] = { };
	bool shot					= false;
	bool chair					= false;
	bool web					= multiplayer && outputNamespace.academy;
	campaign.installedGuns		= !multiplayer && InstalledCampaignEffects( assets );
	{
		entityView_t	 entities;
		entitySettings_t limits;
		const uint64_t	 resident = held + assets.MemoryBytes( ) + PathMemory( owned );
		if ( resident >= limits.limits.memoryLimit || resident < uint64_t( bsp.FileBytes( ) ) ) {
			return false;
		}
		limits.limits.memoryLimit -= size_t( resident - uint64_t( bsp.FileBytes( ) ) );
		limits.limits.maximumReferences = work;
		if ( !entities.Open( bsp, limits ) ) {
			return false;
		}
		work -= entities.Diagnostic( ).references;
		if ( !FindMapTurrets( entities, multiplayer, needed, chair, web, shot ) ||
			 !ExportMoverModels( bsp, entities, base, stem, multiplayer, assets, campaign, volumeCues, held, work,
								 output, owned ) ||
			 ( multiplayer && outputNamespace.academy &&
			   !ExportArenaNPCs( entities, base, stem, assets, work, output, owned ) ) ||
			 ( multiplayer && outputNamespace.academy &&
			   !ExportRotors( entities, base, stem, assets, campaign, volumeCues, held, work, output, owned ) ) ||
			 ( !multiplayer && !ExportCampaignChunks( entities, base, stem, assets, library, campaign, volumeCues, held,
													  work, output, owned ) ) ||
			 ( multiplayer && !outputNamespace.academy &&
			   !ExportDebrisJK2MP( entities, base, stem, assets, campaign, volumeCues, held, work, output, owned ) ) ||
			 ( !multiplayer && !ExportGhoulMedia( entities, assets, stem, work, output, owned ) ) ||
			 ( !multiplayer && !ExportMachinery( entities, base, stem, assets, held, work, output, owned ) ) ||
			 ( !multiplayer && !ExportSignalMedia( entities, base, stem, assets, held, work, output, owned ) ) ||
			 ( !multiplayer &&
			   !ExportFlybyMedia( entities, base, stem, assets, held, work, output, owned, campaign ) ) ||
			 ( !multiplayer && !ExportFlightTracks( entities, stem, assets, work, output, owned ) ) ||
			 ( !multiplayer && !ExportMaglockMedia( campaign, assets, stem, volumeCues, work, output, owned ) ) ||
			 !ExportRunnerMedia( base, entities, assets, stem, multiplayer, campaign, volumeCues, work, output,
								 owned ) ||
			 !ExportVolumeSounds( entities, assets, stem, multiplayer, volumeCues, campaign.entries, work, output,
								  owned ) ) {
			return false;
		}
	}
	if ( ( multiplayer && outputNamespace.academy &&
		   ( !ExportAmmoSupply( base, stem, assets, held, volumeCues, work, output, owned ) ||
			 !ExportHealthSupply( base, stem, assets, held, volumeCues, work, output, owned ) ) ) ||
		 ( !campaign.installedGuns &&
		   ( ( shot && !chair && !ExportShooterBolt( stem, assets, work, output, owned ) ) ||
			 ( chair && !ExportEmplaced( base, stem, false, multiplayer, assets, work, output, owned, &imageWork ) ) ||
			 ( web &&
			   !ExportEmplaced( base, stem, true, multiplayer, assets, work, output, owned, &imageWork ) ) ) ) ) {
		common->Warning( "jkxQ3Convert: cannot export dispensers or emplacements in '%s'", stem );
		return false;
	}
	const bool normal = needed[ TURRET_CEILING ] || needed[ TURRET_NS ];
	const bool turbo  = needed[ TURRET_TURBO ];
	const bool hoth	  = needed[ TURRET_HOTH ];
	if ( !normal && !turbo && !hoth ) {
		return true;
	}
	const idStr		  root = idStr( outputNamespace.assets ) + "/" + stem;
	idStr			  sounds;
	mapScriptRunner_t pose = { };
	for ( int axis = 0; axis < 3; ++axis ) {
		pose.placedScale[ axis ] = 1.0f;
	}
	if ( normal && !campaign.installedGuns &&
		 !ExportCeilingMedia( base, assets, idStr( stem ) + "_turret_damage", root + "_turret", pose, held, sounds,
							  work, output, owned ) ) {
		return false;
	}
	// SP turret_turnoff still plays shutdown for a scripted turbo laser,
	// even though finish_spawning_turret precaches only its turning sound.
	if ( !campaign.installedGuns && ( normal || ( turbo && !multiplayer ) ) &&
		 !TurretSound( assets, root + "_turret_shutdown", "sound/chars/turret/shutdown.mp3", false, sounds, work,
					   output, owned ) ) {
		return false;
	}
	if ( hoth ) {
		const char *const parts[] = { "_base", "_bottom", "_top", "_top_new" };
		for ( const char *part : parts ) {
			const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output };
			const idStr				source = idStr( "models/map_objects/hoth/turret" ) + part + ".md3";
			if ( !ExportStaticMd3( base, source, idStr( stem ) + "_turret_hoth" + part, &owned, NULL, &placed ) ) {
				return false;
			}
		}
		if ( !TurretSound( assets, root + "_turret_hoth_move", "sound/vehicles/weapons/hoth_turret/turn.wav", true,
						   sounds, work, output, owned ) ) {
			return false;
		}
	}
	if ( turbo && !TurretSound( assets, root + "_turret_turbo_move", "sound/vehicles/weapons/turbolaser/turn.wav", true,
								sounds, work, output, owned ) ) {
		return false;
	}
	const mapTurret_t rigs[] = { TURRET_CEILING, TURRET_NS, TURRET_TURBO };
	for ( mapTurret_t rig : rigs ) {
		if ( rig == TURRET_CEILING && campaign.installedGuns ) {
			continue;
		}
		if ( needed[ rig ] && !ExportTurretRig( base, stem, rig, campaign.installedGuns, work, output, owned ) ) {
			return false;
		}
	}
	if ( sounds.IsEmpty( ) ) {
		return true;
	}
	const idStr soundPath = idStr( "sound/" ) + outputNamespace.assets + "_" + stem + "_turrets.sndshd";
	return PublishSceneMedia( soundPath, sounds.c_str( ), sounds.Length( ), output, owned ) &&
		   ExportTurretShots( assets, stem, multiplayer, turbo, hoth, work, output, owned );
}
