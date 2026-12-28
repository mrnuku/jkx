// Copyright (C) 2026 JKX
// Academy ItemUse_Seeker can replace the orbiting drone with a team-owned remote in Siege.
static idCVar d_siegeSeekerNPC( "d_siegeSeekerNPC", "0", CVAR_GAME | CVAR_BOOL | CVAR_CHEAT,
								"Deploy an NPC instead of the orbiting Seeker in Siege" );

static void SpawnSeekerJK3MP( idPlayer &player ) {
	// NPC_SpawnType projects along the full view vector, then probes down.
	// Its final +24 cancels the converter's translation to native NPC feet.
	const idVec3 start = player.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	trace_t		 ahead;
	gameLocal.TracePoint( &player, ahead, start, start + 64.0f * player.viewAngles.ToForward( ), MASK_SOLID, &player );
	trace_t floor;
	gameLocal.TracePoint( &player, floor, ahead.endpos, ahead.endpos - idVec3( 0, 0, 24 ), MASK_SOLID, &player );

	idDict args;
	args.SetVector( "origin", floor.endpos );
	args.SetFloat( "angle", player.viewAngles.yaw );
	args.SetAngles( "npc_spawn_angles", idAngles( 0, player.viewAngles.yaw, 0 ) );
	args.SetInt( "instance", player.GetInstance( ) );
	args.SetInt( "seekerOwnerId", gameLocal.GetSpawnId( &player ) );
	args.Set( "npc_team", jkx::SeekerSideJK3MP( player.team == TEAM_STROGG, player.team == TEAM_MARINE ) );
	idEntity *npc = gameLocal.SpawnEntityDef( "jk3_arena_npc_remote", &args );
	if ( npc && npc->GetPhysics( )->GetClipModel( ) ) {
		npc->GetPhysics( )->GetClipModel( )->SetOwner( &player );
	}
}
