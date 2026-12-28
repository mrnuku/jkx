// Copyright (C) 2026 JKX
#include "../../ai/JediMotion.h"

void jkxNPC::JediCheckEnemyMovementJK3MP( idEntity &target, float distance ) {
	// codemp requires enemy->enemy. A human looking at this NPC does not
	// acquire a reciprocal AI target just by aiming or dealing damage.
	if ( !target.IsType( idAI::Type ) || static_cast<idAI &>( target ).GetEnemy( ) != this ||
		 jkx::ForceClass( *this, "tavion" ) || jkx::ForceClass( *this, "desann" ) || jkx::ForceClass( *this, "luke" ) ||
		 !idStr::Icmp( spawnArgs.GetString( "npc_type" ), "Yoda" ) ) {
		return;
	}
	idActor					&actor	= static_cast<idActor &>( target );
	const char				*clip	= actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	const jkx::jediOpening_t attack = jkx::JediOpening( clip, false );
	if ( attack == jkx::jediOpening_t::None ) {
		return;
	}
	const idVec3 origin		 = jkx::OutcastActorOrigin( *this );
	const idVec3 enemyOrigin = jkx::OutcastActorOrigin( actor );
	const float	 front		 = ( origin - enemyOrigin ).ToVec2( ) * actor.viewAxis[ 0 ].ToVec2( );
	if ( !jkx::JediOpeningPossible( attack, distance, actor.GetPhysics( )->HasGroundContacts( ), front ) ||
		 !jkx::JediYieldToAttack( attack, JediRandomJK3MP( spawnArgs.GetInt( "rank" ) + 1 ) ) ) {
		return;
	}
	jediForwardJK3MP = 0;
	jediRightJK3MP	 = 0;
	jediUpJK3MP		 = 0;
	jediChargeJK3MP	 = 0;
	idVec3 dest;
	if ( jkx::JediOpeningGoal( spawnArgs, attack, origin, enemyOrigin, actor, gameLocal.time,
							   g_npcspskill.GetInteger( ), JediRandomJK3MP, dest ) ) {
		// G_UcmdMoveForDir flattens the selected direction and clamps before flooring.
		idVec3 dir = dest - origin;
		dir.z	   = 0;
		dir.Normalize( );
		const idMat3 axis = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
		jediForwardJK3MP  = jkx::MoveCommandByte( axis[ 0 ] * dir );
		jediRightJK3MP	  = jkx::MoveCommandByte( -( axis[ 1 ] * dir ) );
	}
}
