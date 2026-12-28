// Copyright (C) 2026 JKX
static void GunKey( mapWriter_t &out, const mapSettings_t &settings, const char *key, const char *prefix,
					const char *stem, const char *suffix ) {
	EquipmentKey( out, settings, key, prefix, stem, suffix,
				  settings.installedGuns ? NULL : settings.campaignModelStem );
}

static bool WriteEmplacedGuns( mapWriter_t &out, const mapSettings_t &settings ) {
	const entityView_t &entities = *settings.entities;
	const bool			mp		 = settings.multiplayerArena;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		const bool			  web  = type && !mp && settings.academyScene && entities.Equal( *type, "emplaced_eweb" );
		if ( !type || ( !web && !entities.Equal( *type, "emplaced_gun" ) ) ) {
			continue;
		}
		float origin[ 3 ] = { };
		float angles[ 3 ] = { };
		bool  found;
		int	  flags;
		if ( !settings.assetNamespace || !settings.campaignModelStem || !*settings.campaignModelStem ||
			 !entities.Vector( i, "origin", origin, found ) || !entities.Vector( i, "angles", angles, found ) ||
			 ( !found && !entities.Scalar( i, "angle", angles[ 1 ], found ) ) || !ShooterFlags( entities, i, flags ) ) {
			return false;
		}
		out.Text( "{\n\"classname\" \"" );
		out.Text( mp ? "arena_emplaced" : web ? "emplaced_eweb" : "emplaced" );
		out.Text( "\"\n\"name\" \"q3_emplaced_" );
		out.Integer( i );
		out.Text( "\"\n\"q3_source_entity\" \"" );
		out.Integer( i );
		out.Text( "\"\n\"angle\" \"" );
		out.Scalar( angles[ 1 ] );
		out.Text( "\"\n" );
		out.VectorKey( "origin", origin );
		out.VectorKey( "source_angles", angles );
		const char *const bindings[][ 2 ] = { { "classname", "source_class" },
											  { "targetname", "source_targetname" },
											  { "script_targetname", "source_script_targetname" },
											  { "target", "source_target" },
											  { "paintarget", "source_paintarget" },
											  { "dmg", "damage" },
											  { "painscript", "source_painscript" },
											  { "deathscript", "source_deathscript" } };
		for ( const char *const( &row )[ 2 ] : bindings ) {
			if ( !WriteTargetString( out, entities, i, row[ 0 ], row[ 1 ] ) ) {
				return false;
			}
		}
		const char *const common[] = { "spawnflags", "health", "splashDamage", "splashRadius",
									   "count",		 "wait",   "delay",		   "radius" };
		for ( const char *key : common ) {
			if ( !WriteTargetString( out, entities, i, key, key ) ) {
				return false;
			}
		}
		const char *stem = settings.installedGuns ? CampaignGun( web ) : web ? "_eweb" : "_emplaced";
		GunKey( out, settings, "model", "", stem, "_model" );
		GunKey( out, settings, "fx_emplaced_flash", "effects/", stem, "_flash.fx" );
		GunKey( out, settings, "fx_emplaced_explode", "effects/", stem, "_explode.fx" );
		GunKey( out, settings, "fx_emplaced_smoke", "effects/", stem, "_smoke.fx" );
		GunKey( out, settings, "snd_fire", "sound/", stem, "_fire" );
		GunKey( out, settings, "def_emplaced", "", stem, "_binding" );
		if ( mp ) {
			if ( !WriteSiegeHealing( out, settings, i ) ) {
				return false;
			}
			const char *const keys[] = { "constraint", "teamnodmg", "alliedteam", "teamowner", "showhealth" };
			for ( const char *key : keys ) {
				if ( !WriteTargetString( out, entities, i, key, key ) ) {
					return false;
				}
			}
			GunKey( out, settings, settings.academyScene ? "def_projectile_jk3" : "def_projectile", "", stem,
					"_projectile" );
			// The chair in MP takes a damaged shader, not a second model.
			out.Text( "\"mtr_damaged\" \"" );
			out.Text( settings.assetNamespace );
			out.Text( "/" );
			out.Text( settings.campaignModelStem );
			out.Text( "_emplaced_damaged\"\n" );
		} else {
			if ( !out.SkillExclusions( flags >> 8 ) || !WriteWorldUseCallback( out, settings, i ) ||
				 !WriteTargetString( out, entities, i, "count", "emplaced_ammo" ) ) {
				return false;
			}
			if ( !entities.Find( i, "count" ) ) {
				out.Text( "\"emplaced_ammo\" \"999\"\n" );
			}
			out.Text( flags & 1 ? "\"inactive\" \"1\"\n" : "\"inactive\" \"0\"\n" );
			GunKey( out, settings, "def_emplaced_projectile", "", stem, "_projectile" );
			GunKey( out, settings, "snd_mount", "sound/", stem, "_mount" );
			GunKey( out, settings, "snd_dismount", "sound/", stem, "_dismount" );
			GunKey( out, settings, "snd_move", "sound/", stem, "_move" );
		}
		if ( !out.Text( "}\n" ) ) {
			return false;
		}
	}
	return true;
}
