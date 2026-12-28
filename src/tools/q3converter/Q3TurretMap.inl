// Copyright (C) 2026 JKX
#include "Q3TurretKind.inl"

static void EquipmentKey( mapWriter_t &out, const mapSettings_t &settings, const char *key, const char *prefix,
						  const char *stem, const char *suffix, const char *scene ) {
	out.Text( "\"" );
	out.Text( key );
	out.Text( "\" \"" );
	out.Text( prefix );
	out.Text( settings.assetNamespace );
	out.Text( *prefix ? "/" : "_" );
	if ( scene ) {
		out.Text( scene );
	}
	out.Text( stem );
	out.Text( suffix );
	out.Text( "\"\n" );
}

static void TurretKey( mapWriter_t &out, const mapSettings_t &settings, const char *key, const char *prefix,
					   const char *stem, const char *suffix ) {
	EquipmentKey( out, settings, key, prefix, stem, suffix, settings.campaignModelStem );
}

static void CeilingCue( mapWriter_t &out, const mapSettings_t &settings, const char *key, const char *suffix ) {
	EquipmentKey( out, settings, key, "sound/", settings.installedGuns ? "turret" : "_turret", suffix,
				  settings.installedGuns ? NULL : settings.campaignModelStem );
}

static bool WriteMapTurrets( mapWriter_t &out, const mapSettings_t &settings ) {
	const entityView_t &entities = *settings.entities;
	const bool			mp		 = settings.multiplayerArena;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		mapTurret_t kind;
		int			flags;
		if ( !MapTurret( entities, i, settings.academyScene, mp, kind, flags ) ) {
			return false;
		}
		if ( kind == TURRET_NONE ) {
			continue;
		}
		bool  found;
		float origin[ 3 ] = { };
		float angles[ 3 ] = { };
		if ( !settings.campaignModelStem || !*settings.campaignModelStem || !settings.assetNamespace ||
			 !entities.Vector( i, "origin", origin, found ) || !entities.Vector( i, "angles", angles, found ) ||
			 ( !found && !entities.Scalar( i, "angle", angles[ 1 ], found ) ) ) {
			return false;
		}
		out.Text( mp ? "{\n\"classname\" \"arena_turret\"\n\"name\" \"q3_arena_turret_"
					 : "{\n\"classname\" \"map_turret\"\n\"name\" \"q3_ceiling_turret_" );
		out.Integer( i );
		out.Text( "\"\n\"q3_source_entity\" \"" );
		out.Integer( i );
		out.Text( "\"\n" );
		out.VectorKey( "origin", origin );
		out.VectorKey( "source_angles", angles );
		const char *const bindings[][ 2 ] = { { "classname", "source_class" },
											  { "targetname", "source_targetname" },
											  { "script_targetname", "source_script_targetname" },
											  { "target", "source_target" },
											  { "target2", "source_target2" },
											  { "target3", "source_target3" },
											  { "team", "source_team" },
											  { "dmg", "damage" } };
		for ( const char *const( &row )[ 2 ] : bindings ) {
			if ( !WriteTargetString( out, entities, i, row[ 0 ], row[ 1 ] ) ) {
				return false;
			}
		}
		const char *const commonKeys[] = { "spawnflags", "health", "splashDamage", "splashRadius", "wait",	"speed",
										   "radius",	 "delay",  "shotspeed",	   "count",		   "random" };
		for ( const char *key : commonKeys ) {
			if ( !WriteTargetString( out, entities, i, key, key ) ) {
				return false;
			}
		}
		if ( mp ) {
			if ( !WriteSiegeHealing( out, settings, i ) ) {
				return false;
			}
			const char *const arenaKeys[] = { "paintarget", "painwait",	  "customscale", "alliedteam",
											  "teamnodmg",	"showhealth", "icon", "teamowner" };
			for ( const char *key : arenaKeys ) {
				if ( !WriteTargetString( out, entities, i, key, key ) ) {
					return false;
				}
			}
		} else {
			const entityString_t *team = entities.Find( i, "team" );
			if ( team && entities.Equal( *team, "player" ) ) {
				out.Text( "\"turret_protected_team\" \"0\"\n" );
			} else if ( team && entities.Equal( *team, "neutral" ) ) {
				out.Text( "\"turret_protected_team\" \"-1\"\n" );
			}
			if ( !out.SkillExclusions( flags >> 8 ) ) {
				return false;
			}
		}
		const char *suffix = TurretSuffix( kind );
		if ( kind == TURRET_HOTH ) {
			TurretKey( out, settings, "model", "models/", suffix, "_base.lwo" );
			TurretKey( out, settings, "model2", "models/", suffix, "_bottom.lwo" );
		} else {
			const bool	bank  = settings.installedGuns && kind == TURRET_CEILING;
			const char *model = bank ? "turret_canon" : suffix;
			const char *scene = bank ? NULL : settings.campaignModelStem;
			EquipmentKey( out, settings, "model", "", model, "_model", scene );
			EquipmentKey( out, settings, "def_turret", "", model, "_binding", scene );
			if ( kind != TURRET_TURBO ) {
				if ( settings.installedGuns ) {
					EquipmentKey( out, settings, "model2", "models/", CampaignWreck( settings.academyScene ), ".lwo",
								  NULL );
				} else {
					TurretKey( out, settings, "model2", "models/", "_turret", "_damage.lwo" );
				}
			}
		}
		if ( kind == TURRET_HOTH || kind == TURRET_TURBO ) {
			const char *attack = kind == TURRET_HOTH ? "_hoth" : "_turbo";
			TurretKey( out, settings, "def_projectile", "", attack, "_projectile" );
			TurretKey( out, settings, "fx_turret_flash", "effects/", attack, "_flash.fx" );
			TurretKey( out, settings, "snd_move", "sound/", suffix, "_move" );
			if ( kind == TURRET_TURBO && !mp ) {
				TurretKey( out, settings, "snd_fire", "sound/", "_turbo", "_fire" );
				CeilingCue( out, settings, "snd_shutdown", "_shutdown" );
			}
		} else {
			CeilingCue( out, settings, "snd_fire", "_fire" );
			CeilingCue( out, settings, "snd_move", "_move" );
			CeilingCue( out, settings, "snd_ping", "_ping" );
			CeilingCue( out, settings, "snd_startup", "_startup" );
			CeilingCue( out, settings, "snd_shutdown", "_shutdown" );
		}
		if ( !out.Text( "}\n" ) ) {
			return false;
		}
		if ( kind == TURRET_HOTH ) {
			// turret_base_spawn_top creates an independent damageable part.
			// Author both map entities so server and client reserve the same slots.
			out.Text( "{\n\"classname\" \"arena_turret_head\"\n\"name\" \"q3_arena_turret_" );
			out.Integer( i );
			out.Text( "_head\"\n\"turret_base\" \"q3_arena_turret_" );
			out.Integer( i );
			out.Text( "\"\n" );
			origin[ 2 ] += 128.0f;
			out.VectorKey( "origin", origin );
			out.VectorKey( "source_angles", angles );
			TurretKey( out, settings, "model", "models/", suffix, "_top_new.lwo" );
			TurretKey( out, settings, "model2", "models/", suffix, "_top.lwo" );
			if ( !out.Text( "}\n" ) ) {
				return false;
			}
		}
	}
	return true;
}
