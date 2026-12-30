// Copyright (C) 2026 JKX
#pragma once

#include "../../game/jkx/jk3/ai/Cultist.h"
#include "Q3Entities.h"
#include "Q3Infantry.h"

namespace q3converter {

// NPC_Jedi chooses a species and appearance. Keep the retail order for
// re-rolling a student matching the player and for the numbered cast meshes.
inline constexpr const char *campaignStudentRoles[] = { "jedi_hf1",	 "jedi_hf2",  "jedi_hm1", "jedi_hm2",
														"jedi_kdm1", "jedi_kdm2", "jedi_rm1", "jedi_rm2",
														"jedi_tf1",	 "jedi_tf2",  "jedi_zf1", "jedi_zf2" };
inline constexpr int arenaStudentCount = int( sizeof( campaignStudentRoles ) / sizeof( campaignStudentRoles[ 0 ] ) );

inline constexpr const char *arenaRoles[] = { "rancor",
											  "minemonster",
											  "glider",
											  "luke",
											  "desann",
											  "tavion",
											  "tavion_new",
											  "tavion_scepter",
											  "tavion_sith_sword",
											  "kyle",
											  "alora",
											  "alora_dual",
											  "shadowtrooper",
											  "shadowtrooper2",
											  "jedi",
											  "jedi2",
											  "jedimaster",
											  "jeditrainer",

											  "wampa",
											  "r5d2",
											  "r5d2_imp",
											  "stormtrooper",
											  "stormtrooper2",
											  "stormpilot",
											  "gran",
											  "gran2",
											  "granshooter",
											  "granboxer",
											  "rodian",
											  "rodian2",
											  "stofficer",
											  "stofficeralt",
											  "stcommander",
											  "rockettrooper",
											  "snowtrooper",
											  "swamptrooper",
											  "swamptrooper2",
											  "tusken",
											  "tuskensniper",
											  "boba_fett",
											  "noghri",
											  "howler",
											  "r2d2",
											  "r2d2_imp",
											  "gonk",
											  "protocol",
											  "protocol_imp",
											  "mouse",
											  "probe",
											  "remote_sp",
											  "remote",
											  "seeker",
											  "sentry",
											  "interrogator",
											  "cultist",
											  "cultist_grip",
											  "cultist_lightning",
											  "cultist_drain",
											  "cultist_destroyer",
											  "cultist_saber",
											  "cultist_saber_med",
											  "cultist_saber_strong",
											  "cultist_saber_all",
											  "cultist_saber_throw",
											  "cultist_saber_med_throw",
											  "cultist_saber_strong_throw",
											  "cultist_saber_all_throw",
											  "cultist_saber2",
											  "cultist_saber_med2",
											  "cultist_saber_strong2",
											  "cultist_saber_all2",
											  "cultist_saber_throw2",
											  "cultist_saber_med_throw2",
											  "cultist_saber_strong_throw2",
											  "cultist_saber_all_throw2",
											  "reborn_new",
											  "reborn_dual",
											  "reborn_staff",
											  "reborn_new2",
											  "reborn_dual2",
											  "reborn_staff2",
											  "rebornmaster",
											  "rebornmasterdual",
											  "rebornmasterstaff",
											  "reborn",
											  "rebornacrobat",
											  "rebornboss",
											  "rebornfencer",
											  "rebornforceuser",
											  "atst" };

// NPC_spawn.c overwrites NPC_type on these named spawners. Only the
// generic spawner honors an explicit NPC_type. ALWAYSDIE does not pick a skin.
struct arenaDroid_t {
	const char *spawner;
	const char *model;
	const char *imperial;
	const char *chatter;
	int			count;
	const char *painExtension;

	constexpr const char *Role( int flags ) const {
		return imperial && ( flags & 1 ) ? imperial : model;
	}
};

inline constexpr arenaDroid_t arenaDroids[] = { { "NPC_Droid_R2D2", "r2d2", "r2d2_imp", "r2d2talk0", 3, ".wav" },
												{ "NPC_Droid_R5D2", "r5d2", "r5d2_imp", "r5talk", 4, ".mp3" },
												{ "NPC_Droid_Gonk", "gonk", NULL, "gonktalk", 2, NULL },
												{ "NPC_Droid_Protocol", "protocol", "protocol_imp", NULL, 0, ".mp3" },
												{ "NPC_Droid_Mouse", "mouse", NULL, "mousego", 3, ".mp3" } };

struct arenaNPC_t {
	const char *role	  = NULL;
	const char *alternate = NULL;
	bool		randomSaber = false;
	bool		randomStudent = false;
};

constexpr const char *RebornProfile( int flags, bool multiplayer ) {
	if ( !multiplayer && ( flags & 8 ) ) {
		return flags & 1 ? "rebornmasterdual" : flags & 2 ? "rebornmasterstaff" : "rebornmaster";
	}
	if ( flags & 4 ) {
		return flags & 1 ? "reborn_dual2" : flags & 2 ? "reborn_staff2" : "reborn_new2";
	}
	return flags & 1 ? "reborn_dual" : flags & 2 ? "reborn_staff" : "reborn_new";
}

// SP_NPC_Reborn preserves NPC_type, otherwise the first matching flag wins.
// This is the original Reborn family, separate from NPC_Reborn_New.
constexpr const char *LegacyRebornProfile( int flags ) {
	return flags & 1   ? "rebornforceuser"
		   : flags & 2 ? "rebornfencer"
		   : flags & 4 ? "rebornacrobat"
		   : flags & 8 ? "rebornboss"
					   : "reborn";
}

inline arenaNPC_t DuelistSpawner( const entityView_t &entities, int i, const entityString_t &type, bool academy,
								  bool multiplayer ) {
	if ( !academy && multiplayer ) {
		return { };
	}
	const bool generic = entities.Equal( type, "NPC_spawner" );
	const bool reborn  = entities.Equal( type, "NPC_Reborn" );
	const bool shadow  = entities.Equal( type, "NPC_ShadowTrooper" );
	const bool jedi	   = entities.Equal( type, "NPC_Jedi" );
	if ( generic || reborn || shadow || jedi ) {
		const entityString_t *npc = entities.Find( i, "NPC_type" );
		if ( npc && npc->length ) {
			const char *common[] = {
				"luke",			 "tavion",			"desann",		"reborn",		 "rebornboss",
				"rebornacrobat", "rebornforceuser", "rebornfencer", "shadowtrooper", "shadowtrooper2",
				"jedi",			 "jedi2",			"jeditrainer" };
			for ( const char *role : common ) {
				if ( entities.Equal( *npc, role ) ) {
					return { role };
				}
			}
			if ( academy ) {
				const char *roles[] = {
					"jedimaster", "kyle", "alora", "alora_dual", "tavion_new", "tavion_scepter", "tavion_sith_sword" };
				for ( const char *role : roles ) {
					if ( entities.Equal( *npc, role ) ) {
						return { role };
					}
				}
				for ( const char *role : campaignStudentRoles ) {
					if ( entities.Equal( *npc, role ) ) {
						return { role };
					}
				}
				if ( !multiplayer ) {
					const char *campaign[] = { "kyle_boss", "rosh_dark", "dkothos", "vkothos" };
					for ( const char *role : campaign ) {
						if ( entities.Equal( *npc, role ) ) {
							return { role };
						}
					}
				}
			}
			return { };
		}
		if ( generic ) {
			return { };
		}
	}
	float value = 0;
	bool  found;
	if ( !entities.Scalar( i, "spawnflags", value, found ) || !( value >= 0 && value <= 65535 ) ||
		 value != int( value ) ) {
		return { };
	}
	const int flags = found ? int( value ) : 0;
	if ( reborn ) {
		return { LegacyRebornProfile( flags ) };
	}
	if ( shadow ) {
		// The arena spawner picks the alternate on draw zero.
		return multiplayer ? arenaNPC_t{ "shadowtrooper2", "shadowtrooper" } : arenaNPC_t{ "shadow_pair" };
	}
	// Named spawners replace NPC_type, even if a mapper supplied one.
	if ( entities.Equal( type, "NPC_Luke" ) ) {
		return { "luke" };
	}
	if ( entities.Equal( type, "NPC_Desann" ) ) {
		return { "desann" };
	}
	if ( entities.Equal( type, "NPC_Tavion" ) ) {
		return { "tavion" };
	}
	if ( !academy ) {
		// Outcast SP_NPC_Jedi knows TRAINER only. A zero draw selects Jedi2.
		return { jedi ? ( flags & 1 ? "jeditrainer" : "jedi_pair" ) : NULL };
	}
	if ( jedi ) {
		// Retain OpenJK's MASTER and RANDOM arena choices. The released
		// server only checked TRAINER. RANDOM needs a modular student.
		if ( flags & 4 ) {
			return multiplayer ? arenaNPC_t{ campaignStudentRoles[ 0 ], NULL, false, true } : arenaNPC_t{ "student" };
		}
		if ( flags & 3 ) {
			return { flags & 2 ? "jedimaster" : "jeditrainer" };
		}
		return multiplayer ? arenaNPC_t{ "jedi", "jedi2" } : arenaNPC_t{ "jedi_pair" };
	}
	if ( entities.Equal( type, "NPC_Kyle" ) ) {
		return { !multiplayer && ( flags & 1 ) ? "kyle_boss" : "kyle" };
	}
	if ( !multiplayer && entities.Equal( type, "NPC_Kothos" ) ) {
		return { flags & 1 ? "vkothos" : "dkothos" };
	}
	// DARK takes priority over NOFORCE, which uses the companion owner.
	if ( !multiplayer && entities.Equal( type, "NPC_Rosh_Penin" ) && ( flags & 1 ) ) {
		return { "rosh_dark" };
	}
	if ( entities.Equal( type, "NPC_Alora" ) ) {
		return { flags & 1 ? "alora_dual" : "alora" };
	}
	if ( entities.Equal( type, "NPC_Tavion_New" ) ) {
		// Both Academy spawners give SCEPTER priority over SITH_SWORD.
		// MP ignores the profile's unsupported WP_SCEPTER grant, not the profile.
		return { flags & 1 ? "tavion_scepter" : flags & 2 ? "tavion_sith_sword" : "tavion_new" };
	}
	return { };
}

inline const char *LegacyCreature( const entityView_t &entities, const entityString_t &type ) {
	if ( entities.Equal( type, "NPC_MineMonster" ) ) {
		return "minemonster";
	}
	if ( entities.Equal( type, "NPC_Monster_Glider" ) ) {
		return "glider";
	}
	return NULL;
}

inline constexpr const char *campaignBeastRoles[] = {
	"minemonster", "glider", "rancor", "mutant_rancor", "sand_creature", "sand_creature_fast", "wampa" };

inline bool CampaignBeast( const char *role ) {
	for ( const char *name : campaignBeastRoles ) {
		if ( !idStr::Icmp( role, name ) ) {
			return true;
		}
	}
	return false;
}

// The named Outcast spawners overwrite NPC_type even if the mapper supplied it.
// Keep the original profile name separate from the actor declaration (inventory seekers).
struct outcastDroid_t {
	const char *spawner;
	const char *profile;
	const char *actor;
	const char *media[ 3 ];
};

inline const outcastDroid_t *OutcastDroid( const entityView_t &entities, int i, const entityString_t &type ) {
	static constexpr outcastDroid_t ground[][ 2 ] = {
		{ { "NPC_Droid_Protocol", "protocol", "protocol", { "def/mark_droids.def" } },
		  { "NPC_Droid_Protocol", "protocol_imp", "protocol_imp", { "def/mark_droids.def" } } },
		{ { "NPC_Droid_R2D2", "r2d2", "r2d2", { "def/mark_droids.def" } },
		  { "NPC_Droid_R2D2", "r2d2_imp", "r2d2_imp", { "def/mark_droids.def" } } },
		{ { "NPC_Droid_R5D2", "r5d2", "r5d2", { "def/mark_droids.def" } },
		  { "NPC_Droid_R5D2", "r5d2_imp", "r5d2_imp", { "def/mark_droids.def" } } } };
	static constexpr outcastDroid_t profiles[] = {
		{ "NPC_Droid_Gonk", "gonk", "gonk", { "def/gonk_model.def", "sound/gonk.sndshd" } },
		{ "NPC_Droid_Mouse", "mouse", "mouse_droid", { "def/base_mouse.def", "models/jk2/base_mouse.lwo" } },
		{ "NPC_Droid_Interrogator",
		  "interrogator",
		  "interrogator",
		  { "def/interrogator_runtime.def", "def/interrogator_model.def" } },
		{ "NPC_Droid_Sentry",
		  "sentry",
		  "sentry",
		  { "def/sentry_model.def", "models/jk2/sentry.md5mesh", "sound/jk2_sentry.sndshd" } },
		{ "NPC_Droid_Probe",
		  "probe",
		  "probe",
		  { "def/probe_runtime.def", "def/probe_model.def", "def/e11_effects.def" } },
		{ "NPC_Droid_Remote", "remote", "remote", { "def/jk2_remote.def" } },
		{ "NPC_Droid_Seeker",
		  "seeker",
		  "outcast_seeker_npc",
		  { "models/jk2/outcast_seeker.lwo", "sound/jk2/outcast_seeker.wav" } },
		{ "NPC_Droid_Mark1", "mark1", "mark1", { "def/mark_droids.def" } },
		{ "NPC_Droid_Mark2", "mark2", "mark2", { "def/mark_droids.def" } } };
	const entityString_t *npc = entities.Equal( type, "NPC_spawner" ) ? entities.Find( i, "NPC_type" ) : NULL;
	for ( const outcastDroid_t( &pair )[ 2 ] : ground ) {
		for ( const outcastDroid_t &profile : pair ) {
			if ( npc && entities.Equal( *npc, profile.profile ) ) {
				return &profile;
			}
		}
		if ( entities.Equal( type, pair[ 0 ].spawner ) ) {
			float flags = 0;
			bool  found;
			if ( !entities.Scalar( i, "spawnflags", flags, found ) || !( flags >= 0 && flags <= 65535 ) ||
				 flags != float( int( flags ) ) ) {
				return NULL;
			}
			// SP_NPC_Droid_R5D2: ALWAYSDIE does not select the Imperial variant.
			return &pair[ int( flags ) & 1 ];
		}
	}
	for ( const outcastDroid_t &profile : profiles ) {
		if ( entities.Equal( type, profile.spawner ) || ( npc && entities.Equal( *npc, profile.profile ) ) ) {
			return &profile;
		}
	}
	return NULL;
}

inline arenaNPC_t AcademySpecialist( const entityView_t &entities, int i, const entityString_t &type,
									 bool multiplayer ) {
	const char *legacy = LegacyCreature( entities, type );
	if ( legacy ) {
		return { legacy };
	}
	if ( !multiplayer ) {
		if ( entities.Equal( type, "NPC_spawner" ) ) {
			const entityString_t *npc = entities.Find( i, "NPC_type" );
			for ( const char *role : campaignBeastRoles ) {
				if ( npc && entities.Equal( *npc, role ) ) {
					return { role };
				}
			}
		}
		if ( entities.Equal( type, "NPC_Monster_Mutant_Rancor" ) ) {
			return { "mutant_rancor" };
		}
		if ( entities.Equal( type, "NPC_Monster_Wampa" ) ) {
			return { "wampa" };
		}
		const bool sand = entities.Equal( type, "NPC_Monster_Sand_Creature" );
		if ( sand || entities.Equal( type, "NPC_Monster_Rancor" ) ) {
			float flags = 0;
			bool  found = false;
			if ( !entities.Scalar( i, "spawnflags", flags, found ) || !( flags >= 0 && flags <= 65535 ) ||
				 flags != int( flags ) ) {
				return { };
			}
			const bool alternate = ( int( flags ) & 1 ) != 0;
			if ( sand ) {
				return { alternate ? "sand_creature_fast" : "sand_creature" };
			}
			return { alternate ? "mutant_rancor" : "rancor" };
		}
	}
	// These campaign aliases overwrite NPC_type before SP_NPC_spawner.
	if ( !multiplayer ) {
		for ( const arenaDroid_t &profile : arenaDroids ) {
			if ( entities.Equal( type, profile.spawner ) ) {
				float flags = 0;
				bool  found;
				if ( !entities.Scalar( i, "spawnflags", flags, found ) || flags < 0 || flags > 65535 ||
					 flags != float( int( flags ) ) ) {
					return { };
				}
				return { profile.Role( int( flags ) ) };
			}
		}
		if ( entities.Equal( type, "NPC_Droid_Probe" ) ) {
			return { "probe" };
		}
		if ( entities.Equal( type, "NPC_Droid_Seeker" ) ) {
			return { "seeker_npc" };
		}
		if ( entities.Equal( type, "NPC_Droid_Remote" ) ) {
			return { "remote_sp" };
		}
		if ( entities.Equal( type, "NPC_Droid_Sentry" ) ) {
			return { "sentry" };
		}
		if ( entities.Equal( type, "NPC_Droid_Interrogator" ) ) {
			return { "interrogator" };
		}
		// Academy's saber and assassin spawners honor an explicit profile.
		const bool saberDroid = entities.Equal( type, "NPC_Droid_Saber" );
		const bool assassin	  = entities.Equal( type, "NPC_Droid_Assassin" );
		if ( saberDroid || assassin || entities.Equal( type, "NPC_spawner" ) ) {
			const entityString_t *npc = entities.Find( i, "NPC_type" );
			if ( npc && npc->length ) {
				for ( const arenaDroid_t &droid : arenaDroids ) {
					if ( entities.Equal( *npc, droid.model ) ) {
						return { droid.model };
					}
					if ( droid.imperial && entities.Equal( *npc, droid.imperial ) ) {
						return { droid.imperial };
					}
				}
				static constexpr const char *roles[] = { "assassin_droid", "saber_droid", "saber_droid_training",
														 "probe",		   "sentry",	  "interrogator",
														 "remote_sp" };
				for ( const char *role : roles ) {
					if ( entities.Equal( *npc, role ) ) {
						return { role };
					}
				}
				if ( entities.Equal( *npc, "seeker" ) ) {
					return { "seeker_npc" };
				}
			} else if ( assassin ) {
				return { "assassin_droid" };
			} else if ( saberDroid ) {
				float flags = 0;
				bool  found;
				if ( !entities.Scalar( i, "spawnflags", flags, found ) || flags < 0 || flags > 65535 ||
					 flags != float( int( flags ) ) ) {
					return { };
				}
				return { int( flags ) & 1 ? "saber_droid_training" : "saber_droid" };
			}
		}
	}
	const arenaNPC_t duelist = DuelistSpawner( entities, i, type, true, multiplayer );
	if ( duelist.role ) {
		return duelist;
	}
	// Both named spawners overwrite NPC_type. Raven MP spawns an ordinary cultist here.
	if ( entities.Equal( type, "NPC_Cultist_Destroyer" ) ) {
		return { multiplayer ? "cultist" : "cultist_destroyer" };
	}
	const bool saber	= entities.Equal( type, "NPC_Cultist_Saber" );
	const bool powers	= entities.Equal( type, "NPC_Cultist_Saber_Powers" );
	const bool reborn	= entities.Equal( type, "NPC_Reborn_New" );
	const bool commando = entities.Equal( type, "NPC_Cultist_Commando" );
	const bool generic	= entities.Equal( type, "NPC_spawner" );
	const bool jawa		= !multiplayer && entities.Equal( type, "NPC_Jawa" );
	const bool ugnaught = !multiplayer && entities.Equal( type, "NPC_Ugnaught" );
	const bool prisoner = !multiplayer && entities.Equal( type, "NPC_Prisoner" );
	if ( !saber && !powers && !reborn && !commando && !jawa && !ugnaught && !prisoner && !generic &&
		 !entities.Equal( type, "NPC_Cultist" ) ) {
		return { };
	}
	const entityString_t *npc = entities.Find( i, "NPC_type" );
	if ( npc && npc->length ) {
		const char *roles[] = { "cultist",
								"cultistcommando",
								"cultist_grip",
								"cultist_lightning",
								"cultist_drain",
								"cultist_destroyer",
								"cultist_saber",
								"cultist_saber_med",
								"cultist_saber_strong",
								"cultist_saber_all",
								"cultist_saber_throw",
								"cultist_saber_med_throw",
								"cultist_saber_strong_throw",
								"cultist_saber_all_throw",
								"cultist_saber2",
								"cultist_saber_med2",
								"cultist_saber_strong2",
								"cultist_saber_all2",
								"cultist_saber_throw2",
								"cultist_saber_med_throw2",
								"cultist_saber_strong_throw2",
								"cultist_saber_all_throw2",
								"reborn_new",
								"reborn_dual",
								"reborn_staff",
								"reborn_new2",
								"reborn_dual2",
								"reborn_staff2",
								"rebornmaster",
								"rebornmasterdual",
								"rebornmasterstaff" };
		for ( const char *role : roles ) {
			if ( entities.Equal( *npc, role ) ) {
				return { role };
			}
		}
		if ( !multiplayer ) {
			const char *civilians[] = { "jawa",	  "jawa_armed", "ugnaught", "ugnaught2", "elder",
										"elder2", "merchant",	"prisoner", "bartender" };
			for ( const char *role : civilians ) {
				if ( entities.Equal( *npc, role ) ) {
					return { role };
				}
			}
		}
		return { };
	}
	float value = 0;
	bool  found;
	if ( generic || !entities.Scalar( i, "spawnflags", value, found ) || !( value >= 0 && value <= 65535 ) ||
		 value != int( value ) ) {
		return { };
	}
	const int flags = found ? int( value ) : 0;
	if ( prisoner ) {
		// Academy ships the two elder skins but no model_prisoner2.skin.
		return { flags & 1 ? "elder_pair" : NULL };
	}
	if ( jawa ) {
		return { flags & 1 ? "jawa_armed" : "jawa" };
	}
	if ( ugnaught ) {
		return { "ugnaught_pair" };
	}
	if ( commando ) {
		return { "cultistcommando" };
	}
	if ( reborn ) {
		return { RebornProfile( flags, multiplayer ) };
	}
	if ( saber || powers ) {
		return { jkx::CultistSaberProfile( flags, powers ) };
	}
	if ( flags & 1 ) {
		return { "cultist_saber", NULL, true };
	}
	return { flags & 2 ? "cultist_grip" : flags & 4 ? "cultist_lightning" : flags & 8 ? "cultist_drain" : "cultist" };
}

constexpr arenaNPC_t ArenaStormTrooper( int flags, bool officer ) {
	const int effective = officer ? flags | 1 : flags;
	return ( effective & 15 ) ? arenaNPC_t{ StormProfile( effective ) } : arenaNPC_t{ "stormtrooper", "stormtrooper2" };
}

// ICARUS_PrecacheEnt interrogates every behavior in g_spawn's BSET
// table. Keep the emitted function and the spawner's key in lockstep.
struct arenaCallback_t {
	const char *field;
	const char *binding;
	const char *role;
};

inline constexpr arenaCallback_t arenaCallbacks[] = { { "usescript", "actor_use_function", "npc_use" },
													  { "delayscript", "delayed_function", "npc_delayed" },
													  { "attackscript", "attack_function", "npc_attack" },
													  { "victoryscript", "victory_function", "npc_victory" },
													  { "painscript", "actor_pain_function", "npc_pain" },
													  { "awakescript", "awakescript", "npc_awake" },
													  { "fleescript", "fleescript", "npc_flee" },
													  { "spawnscript", "spawnscript", "npc_spawn" },
													  { "angerscript", "anger_function", "npc_anger" },
													  { "blockedscript", "blocked_function", "npc_blocked" },
													  { "deathscript", "death_function", "npc_death" },
													  { "ffirescript", "ffire_function", "npc_ffire" },
													  { "ffdeathscript", "ffdeath_function", "npc_ffdeath" },
													  { "lostenemyscript", "lostenemyscript", "npc_lostenemy" },
													  { "mindtrickscript", "mindtrick_function", "npc_mindtrick" } };

// G_ActivateBehavior recognizes behavior orders before looking up an IBI.
// Keep that decision on the spawned actor, after its hull has settled.
inline bool ArenaNPCScript( const entityView_t &entities, int entity, char ( &path )[ 512 ],
							const char *field = "spawnscript" ) {
	path[ 0 ]					= '\0';
	const entityString_t *value = entities.Find( entity, field );
	if ( !value ) {
		return true;
	}
	if ( !entities.CopyString( *value, path, sizeof( path ) ) ) {
		return false;
	}
	if ( !idStr::Icmpn( path, "bs_", 3 ) || !idStr::Icmp( path, "null" ) || !idStr::Icmp( path, "none" ) ) {
		path[ 0 ] = '\0';
	}
	return true;
}

// codemp NPC_spawn.c selects NPC_type before entering the generic spawner.
// Swamp troopers, Tuskens and Noghri preserve an explicit NPC_type.
inline arenaNPC_t ArenaNPCRole( const entityView_t &entities, int i ) {
	const entityString_t *type = entities.Find( i, "classname" );
	if ( !type ) {
		return { };
	}
	if ( entities.Equal( *type, "NPC_Droid_ATST" ) ) {
		// SP_NPC_Droid_ATST selects atst_vehicle with bit one. Never
		// substitute a walking enemy for the mount profile.
		float flags = 0;
		bool  found;
		if ( entities.Scalar( i, "spawnflags", flags, found ) && flags >= 0 && flags <= 65535 &&
			 !( int( flags ) & 1 ) ) {
			return { "atst" };
		}
		return { };
	}
	if ( entities.Equal( *type, "NPC_Droid_Probe" ) ) {
		return { "probe" };
	}
	// SP_NPC_Droid_Remote in codemp selects remote (CLASS_SEEKER).
	// Only an explicit remote_sp profile selects the enemy practice droid.
	if ( entities.Equal( *type, "NPC_Droid_Remote" ) ) {
		return { "remote" };
	}
	if ( entities.Equal( *type, "NPC_Droid_Seeker" ) ) {
		return { "seeker" };
	}
	if ( entities.Equal( *type, "NPC_Droid_Sentry" ) ) {
		return { "sentry" };
	}
	if ( entities.Equal( *type, "NPC_Droid_Interrogator" ) ) {
		return { "interrogator" };
	}
	if ( entities.Equal( *type, "NPC_Monster_Rancor" ) ) {
		return { "rancor" };
	}
	if ( entities.Equal( *type, "NPC_Monster_Wampa" ) ) {
		return { "wampa" };
	}
	if ( entities.Equal( *type, "NPC_Monster_Howler" ) ) {
		return { "howler" };
	}
	if ( entities.Equal( *type, "NPC_Snowtrooper" ) ) {
		return { "snowtrooper" };
	}
	// Like the snowtrooper alias, SP_NPC_Tie_Pilot overwrites NPC_type.
	if ( entities.Equal( *type, "NPC_Tie_Pilot" ) ) {
		return { "stormpilot" };
	}
	const arenaNPC_t specialist = AcademySpecialist( entities, i, *type, true );
	if ( specialist.role ) {
		return specialist;
	}
	const bool swamp   = entities.Equal( *type, "NPC_SwampTrooper" );
	const bool tusken  = entities.Equal( *type, "NPC_Tusken" );
	const bool noghri  = entities.Equal( *type, "NPC_Noghri" );
	const bool gran	   = entities.Equal( *type, "NPC_Gran" );
	const bool rodian  = entities.Equal( *type, "NPC_Rodian" );
	const bool generic = entities.Equal( *type, "NPC_spawner" );
	if ( generic || swamp || tusken || noghri || gran || rodian ) {
		const entityString_t *npc = entities.Find( i, "NPC_type" );
		if ( generic || ( npc && npc->length ) ) {
			for ( const char *role : arenaRoles ) {
				if ( npc && entities.Equal( *npc, role ) ) {
					return { role };
				}
			}
			return { };
		}
		if ( noghri ) {
			return { "noghri" };
		}
	}
	const bool officer = entities.Equal( *type, "NPC_StormtrooperOfficer" );
	const arenaDroid_t *droid	= NULL;
	for ( const arenaDroid_t &profile : arenaDroids ) {
		if ( entities.Equal( *type, profile.spawner ) ) {
			droid = &profile;
			break;
		}
	}
	if ( !droid && !swamp && !tusken && !gran && !rodian && !officer && !entities.Equal( *type, "NPC_Stormtrooper" ) ) {
		return { };
	}
	float flags = 0;
	bool  found;
	if ( !entities.Scalar( i, "spawnflags", flags, found ) || flags < 0 || flags > 65535 ) {
		return { };
	}
	const bool first = ( int( flags ) & 1 ) != 0;
	if ( gran ) {
		// SP_NPC_Gran gives SHOOTER priority over BOXER. The ordinary
		// spawner selects gran2 on a zero draw before any triggered uses.
		if ( first || ( int( flags ) & 2 ) ) {
			return { first ? "granshooter" : "granboxer" };
		}
		return { "gran", "gran2" };
	}
	if ( rodian ) {
		return { first ? "rodian2" : "rodian" };
	}
	if ( droid ) {
		return { droid->Role( int( flags ) ) };
	}
	if ( swamp ) {
		return { first ? "swamptrooper2" : "swamptrooper" };
	}
	if ( tusken ) {
		return { first ? "tuskensniper" : "tusken" };
	}
	return ArenaStormTrooper( int( flags ), officer );
}

} // namespace q3converter
