// Copyright (C) 2026 JKX
void TestNPCProfile( ) {
	using namespace q3converter;
	Check( !idStr::Cmp( OutcastInfantryProfile( false, 0, "STOfficer" ), "storm_pair" ) &&
			   !idStr::Cmp( OutcastInfantryProfile( false, 9, "" ), "rockettrooper" ) &&
			   !idStr::Cmp( OutcastInfantryProfile( true, 1, "" ), "swamptrooper2" ) &&
			   !idStr::Cmp( OutcastInfantryProfile( true, 1, "SwampTrooper" ), "swamptrooper" ) &&
			   !OutcastInfantryProfile( true, 0, "saboteur" ),
		   "Outcast infantry alias precedence" );
	for ( const academyInfantry_t &spawner : academyInfantry ) {
		Check( !idStr::Cmp( AcademyInfantryProfile( spawner, 0, "" ), spawner.ordinary ), "default infantry" );
		if ( spawner.authored ) {
			Check( !idStr::Cmp( AcademyInfantryProfile( spawner, 7, "STOfficer" ), "stofficer" ) &&
					   !AcademyInfantryProfile( spawner, 7, "missing" ),
				   "explicit NPC_type wins" );
		}
		if ( !idStr::Cmp( spawner.classname, "NPC_Stormtrooper" ) ) {
			Check( !idStr::Cmp( AcademyInfantryProfile( spawner, 15, "saboteur" ), "rockettrooper" ) &&
					   !idStr::Cmp( AcademyInfantryProfile( spawner, 7, "" ), "stofficeralt" ) &&
					   !idStr::Cmp( AcademyInfantryProfile( spawner, 3, "" ), "stcommander" ),
				   "stormtrooper priority" );
		}
		if ( !idStr::Cmp( spawner.classname, "NPC_HazardTrooper" ) ) {
			Check( !idStr::Cmp( AcademyInfantryProfile( spawner, 3, "" ), "hazardtrooperofficer" ) &&
					   !idStr::Cmp( AcademyInfantryProfile( spawner, 2, "" ), "hazardtrooperconcussion" ),
				   "hazard priority" );
		}
		if ( !idStr::Cmp( spawner.classname, "NPC_Human_Merc" ) ) {
			Check( !idStr::Cmp( AcademyInfantryProfile( spawner, 15, "Noghri", true ), "noghri" ) &&
					   !idStr::Cmp( AcademyInfantryProfile( spawner, 15, "", true ), "human_merc_key" ) &&
					   !idStr::Cmp( AcademyInfantryProfile( spawner, 15, "" ), "human_merc_bow" ) &&
					   !idStr::Cmp( AcademyInfantryProfile( spawner, 14, "" ), "human_merc_rep" ) &&
					   !idStr::Cmp( AcademyInfantryProfile( spawner, 12, "" ), "human_merc_flc" ) &&
					   !idStr::Cmp( AcademyInfantryProfile( spawner, 2056, "" ), "human_merc_cnc" ),
				   "Academy mercenary profile, key and weapon precedence" );
		}
		if ( !idStr::Cmp( spawner.classname, "NPC_Tusken" ) ) {
			Check( !idStr::Cmp( AcademyInfantryProfile( spawner, 3, "" ), "tuskensniper" ) &&
					   !idStr::Cmp( AcademyInfantryProfile( spawner, 2, "" ), "tusken" ),
				   "Academy Tusken sniper flag" );
		}
		if ( !idStr::Cmp( spawner.classname, "NPC_Gran" ) ) {
			Check( !idStr::Cmp( AcademyInfantryProfile( spawner, 3, "" ), "granshooter" ) &&
					   !idStr::Cmp( AcademyInfantryProfile( spawner, 2, "" ), "granboxer" ) &&
					   !idStr::Cmp( AcademyInfantryProfile( spawner, 16, "" ), "gran_pair" ),
				   "Academy Gran shooter priority and spawner draw" );
		}
	}
	Check( !idStr::Cmp( NamedAcademyInfantry( "Human_Merc" ), "human_merc" ) &&
			   !idStr::Cmp( NamedAcademyInfantry( "Weequay4" ), "weequay4" ) && !NamedAcademyInfantry( "gran_pair" ) &&
			   !NamedAcademyInfantry( "weequay_group" ),
		   "Academy NPC_spawner accepts authored types only" );
	idDict profile;
	idStr  out;
	idDict spawner;
	idDict actor;
	jkx::InitSpawnerFullName( spawner );
	Check( !idStr::Cmp( spawner.GetString( "fullName" ), "Humanoid Lifeform" ), "Missing default ICARUS name" );
	spawner.Set( "fullName", "Changed Guard" );
	spawner.Set( "source_targetname", "patrol" );
	jkx::CopySpawnerFullName( actor, spawner, &profile );
	Check( !idStr::Cmp( actor.GetString( "fullName" ), "Changed Guard" ) && !actor.FindKey( "source_targetname" ),
		   "Spawner name must remain separate from target lookup" );
	actor.Clear( );
	profile.Set( "fullName", "Guard One" );
	jkx::CopySpawnerFullName( actor, spawner, &profile );
	actor.SetDefaults( &profile );
	Check( !idStr::Cmp( actor.GetString( "fullName" ), "Guard One" ), "Profile name must override spawner" );
	NPCProfileFields( profile, out, false );
	Check( out.Find( "\"fullName\" \"Guard One\"" ) >= 0, "Outcast profile lost its script name" );
	out.Clear( );
	NPCProfileFields( profile, out );
	Check( out.Find( "fullName" ) < 0, "Academy campaign must ignore fullName" );
	out.Clear( );
	NPCProfileFields( profile, out, false );
	Check( out.Find( "\"npc_rank\" \"civilian\"" ) >= 0 && out.Find( "\"vis_range\" \"1024\"" ) >= 0 &&
			   out.Find( "\"reactions\" \"3\"" ) >= 0 && out.Find( "\"vfov\" \"60\"" ) >= 0 &&
			   out.Find( "\"npc_weapon\"" ) < 0 && out.Find( "\"npc_team\"" ) < 0,
		   "SP NPC defaults" );
	Check( NPCRank( "LTJG" ) == 3 && NPCRank( "ltcomm" ) == 5 && NPCRank( "captain" ) == 7 &&
			   NPCRank( "unlisted" ) == 0,
		   "SP NPC rank translation" );
	Check( NPCStatValid( "visrange", "0" ) && !NPCStatValid( "visRange", "-1" ) && !NPCStatValid( "aim", "6" ) &&
			   NPCStatValid( "reactions", "1" ) && NPCStatValid( "walkSpeed", "0" ) &&
			   !NPCStatValid( "yawSpeed", "0" ) && NPCStatValid( "hfov", "180" ) && !NPCStatValid( "vfov", "361" ),
		   "SP NPC invalid overrides leave earlier values intact" );
	profile.Set( "rank", "crewman" );
	profile.Set( "playerTeam", "team_free" );
	profile.Set( "enemyTeam", "team_enemy" );
	profile.SetInt( "visrange", 0 );
	profile.SetFloat( "shootDistance", 556.5f );
	profile.SetInt( "vfov", 151 );
	NPCWeaponField( profile, "WP_MELEE" );
	NPCWeaponField( profile, "wp_thermal" );
	NPCWeaponField( profile, "wp_melee" );
	NPCWeaponField( profile, "wp_unlisted" );
	out.Clear( );
	NPCProfileFields( profile, out );
	Check( out.Find( "\"shootDistance\" \"556.5\"" ) >= 0, "Academy weapon range override" );
	Check( out.Find( "\"npc_team\" \"team_free\"" ) >= 0 && out.Find( "\"npc_enemy_team\" \"team_enemy\"" ) >= 0 &&
			   out.Find( "\"rank\" \"1\"" ) >= 0 && out.Find( "\"vis_range\" \"0\"" ) >= 0 &&
			   out.Find( "\"vfov\" \"75\"" ) >= 0 && out.Find( "\"npc_weapon\" \"wp_melee\"" ) >= 0 &&
			   out.Find( "\"npc_weapons_list\" \"wp_melee wp_thermal\"" ) >= 0,
		   "Academy weapon grants and active slot" );
	NPCWeaponField( profile, "NULL" );
	Check( !idStr::Icmp( profile.GetString( "weapon" ), "wp_none" ), "Academy empty slot uses team fallback" );
	out.Clear( );
	NPCProfileFields( profile, out, false );
	Check( out.Find( "npc_weapon" ) < 0, "Outcast equipment is assigned by team" );
	Check( out.Find( "\"shootDistance\" \"556.5\"" ) >= 0, "Outcast weapon range override" );
	profile.SetInt( "shootDistance", 0 );
	out.Clear( );
	NPCProfileFields( profile, out );
	Check( out.Find( "shootDistance" ) < 0 && !NPCStatValid( "shootDistance", "-1" ), "Weapon range defaults" );
	// Academy seeker.npc is an independent player-side flier. Keep the
	// asymmetric FOV units of NPC_ParseParms even on a static lower mesh.
	idDict seeker;
	seeker.Set( "playerTeam", "team_player" );
	seeker.Set( "enemyTeam", "team_enemy" );
	seeker.Set( "moveType", "flyswim" );
	seeker.SetInt( "hfov", 160 );
	seeker.SetInt( "vfov", 45 );
	seeker.SetInt( "runSpeed", 500 );
	seeker.SetInt( "aim", 1 );
	NPCWeaponField( seeker, "WP_BOT_LASER" );
	out.Clear( );
	NPCProfileFields( seeker, out );
	Check( out.Find( "\"npc_team\" \"team_player\"" ) >= 0 && out.Find( "\"npc_enemy_team\" \"team_enemy\"" ) >= 0 &&
			   out.Find( "\"npc_move_type\" \"flyswim\"" ) >= 0 && out.Find( "\"run_speed\" \"500\"" ) >= 0 &&
			   out.Find( "\"hfov\" \"160\"" ) >= 0 && out.Find( "\"vfov\" \"22\"" ) >= 0 &&
			   out.Find( "\"aim\" \"1\"" ) >= 0 && out.Find( "\"npc_weapon\" \"wp_bot_laser\"" ) >= 0,
		   "Academy campaign Seeker profile lost a flight, team or sensing field" );
	idDict arena;
	arena.Set( "fullName", "Arena Guard" );
	arena.Set( "playerTeam", "team_enemy" );
	arena.Set( "enemyTeam", "team_player" );
	NPCWeaponField( arena, "WP_TUSKEN_RIFLE", true );
	out.Clear( );
	NPCProfileFields( arena, out, true, true );
	Check( out.Find( "\"fullName\" \"Arena Guard\"" ) >= 0, "Academy arena profile lost its script name" );
	Check( out.Find( "\"npc_team\" \"team_enemy\"" ) >= 0 && out.Find( "\"npc_enemy_team\" \"team_player\"" ) >= 0 &&
			   out.Find( "npc_weapon" ) < 0,
		   "Arena Tusken sniper must use team equipment" );
	NPCWeaponField( arena, "WP_BRYAR_OLD", true );
	NPCWeaponField( arena, "WP_TUSKEN_STAFF", true );
	NPCWeaponField( arena, "WP_NOGHRI_STICK", true );
	Check( !idStr::Cmp( arena.GetString( "weapon" ), "wp_bryar_old" ) &&
			   !idStr::Cmp( arena.GetString( "npc_weapons_list" ), "wp_bryar_old" ),
		   "Arena must ignore unknown campaign weapons without losing an earlier grant" );
	NPCWeaponField( profile, "WP_TUSKEN_RIFLE" );
	NPCWeaponField( profile, "WP_BRYAR_OLD" );
	Check( !idStr::Cmp( profile.GetString( "weapon" ), "wp_tusken_rifle" ), "Campaign weapon table changed" );
}
