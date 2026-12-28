// Copyright (C) 2026 JKX
static void DroidProfileXL( ) {
	static const char	  source[] = R"map({ classname worldspawn }
{ classname NPC_Droid_Protocol NPC_type probe spawnflags 1 }
{ classname NPC_spawner NPC_type protocol }
{ classname NPC_Droid_Remote NPC_type seeker }
{ classname NPC_spawner NPC_type remote_sp }
{ classname NPC_spawner NPC_type seeker }
{ classname NPC_Droid_Mark1 NPC_type mark2 }
{ classname NPC_spawner NPC_type mark2 }
{ classname NPC_Droid_Saber spawnflags 1 }
{ classname NPC_Droid_Saber spawnflags 1 NPC_type saber_droid }
{ classname NPC_Droid_Assassin }
{ classname NPC_spawner NPC_type probe }
{ classname NPC_Droid_Protocol spawnflags -1 }
{ classname NPC_spawner NPC_type interrogator }
{ classname NPC_spawner NPC_type sentry }
{ classname NPC_Droid_R2D2 NPC_type protocol spawnflags 1 }
{ classname NPC_Droid_R5D2 spawnflags 2 }
{ classname NPC_spawner NPC_type r5d2_imp }
{ classname NPC_Droid_R2D2 }
{ classname NPC_spawner NPC_type gonk }
{ classname NPC_spawner NPC_type mouse }
{ classname NPC_Droid_Protocol NPC_type probe spawnflags 2 }
{ classname NPC_spawner NPC_type protocol_imp }
{ classname NPC_Droid_Seeker NPC_type remote_sp }
)map";
	idList<unsigned char> data	   = EntityFixture( source, sizeof( source ) );
	bspView_t			  bsp;
	entityView_t		  actors;
	Check( bsp.Open( data.Ptr( ), data.Num( ) ) && actors.Open( bsp ), "droid profile source" );

	static const struct droidCase_t {
		const char *outcast;
		const char *campaign;
		const char *arena;
	} expected[] = { { "protocol_imp", "protocol_imp", "protocol_imp" },
					 { "protocol", "protocol", "protocol" },
					 { "remote", "remote_sp", "remote" },
					 { NULL, "remote_sp", "remote_sp" },
					 { "outcast_seeker_npc", "seeker_npc", "seeker" },
					 { "mark1", NULL, NULL },
					 { "mark2", NULL, NULL },
					 { NULL, "saber_droid_training", NULL },
					 { NULL, "saber_droid", NULL },
					 { NULL, "assassin_droid", NULL },
					 { "probe", "probe", "probe" },
					 { NULL, NULL, NULL },
					 { "interrogator", "interrogator", "interrogator" },
					 { "sentry", "sentry", "sentry" },
					 { "r2d2_imp", "r2d2_imp", "r2d2_imp" },
					 { "r5d2", "r5d2", "r5d2" },
					 { "r5d2_imp", "r5d2_imp", "r5d2_imp" },
					 { "r2d2", "r2d2", "r2d2" },
					 { "gonk", "gonk", "gonk" },
					 { "mouse_droid", "mouse", "mouse" },
					 { "protocol", "protocol", "protocol" },
					 { "protocol_imp", "protocol_imp", "protocol_imp" },
					 { "outcast_seeker_npc", "seeker_npc", "seeker" } };

	int i = 0;
	for ( const droidCase_t &row : expected ) {
		const entityString_t &type = *actors.Find( ++i, "classname" );
		const outcastDroid_t *jo   = OutcastDroid( actors, i, type );
		const char			 *sp   = AcademySpecialist( actors, i, type, false ).role;
		const char			 *mp   = ArenaNPCRole( actors, i ).role;
		Check( jo ? row.outcast && ArenaDroidMatches( jo->actor, row.outcast ) : !row.outcast,
			   "Outcast droid profile" );
		Check( sp ? row.campaign && ArenaDroidMatches( sp, row.campaign ) : !row.campaign,
			   "Academy campaign droid profile" );
		Check( mp ? row.arena && ArenaDroidMatches( mp, row.arena ) : !row.arena, "Academy arena droid profile" );
	}
}
