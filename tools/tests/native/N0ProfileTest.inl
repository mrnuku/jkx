void TestNPCProfile( ) {
	using namespace q3converter;
	idDict profile;
	idStr  out;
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
}
