// Raven's fake push still makes a living target brace. Hazard troopers
// take their own response before the fake check. Absorb is never charged.
void jkxNPC::ResistFakePush( idActor &caster, idActor &receiver, int rank ) {
	if ( receiver.IsType( jkxStormtrooper::Type ) && jkx::ForceClass( receiver, "hazard_trooper" ) ) {
		static_cast<jkxStormtrooper &>( receiver ).ReceiveForceThrow( caster, false, rank );
	} else if ( receiver.IsType( jkxJedi::Type ) ) {
		static_cast<jkxJedi &>( receiver ).PlayThrowResistance( caster, false, false );
	} else if ( receiver.IsType( idPlayer::Type ) ) {
		jkxJedi::PlayPlayerThrowResistance( caster, static_cast<idPlayer &>( receiver ), false, rank );
	} else if ( receiver.IsType( jkxNPC::Type ) ) {
		jkxNPC &npc = static_cast<jkxNPC &>( receiver );
		npc.PlayAnimation( "BOTH_RESISTPUSH", !npc.GetPhysics( )->HasGroundContacts( ) || npc.move.fl.crouching );
		npc.GetPhysics( )->SetLinearVelocity( vec3_zero );
		npc.spawnArgs.SetInt( "forcePushTime", gameLocal.time + 600 );
		npc.spawnArgs.SetInt( "dodgeMoveUntil", gameLocal.time + 1000 );
	}
}

void jkxNPC::ScriptThrowJK3( bool pull, bool fake ) {
	const int rank = spawnArgs.GetInt( pull ? "force_pull_level" : "force_push_level" );
	const int now  = gameLocal.time;
	if ( health <= 0 || rank <= 0 || rank > 3 || spawnArgs.GetInt( "force_throw_ready" ) > now ||
		 spawnArgs.GetInt( "leanofs" ) ) {
		return;
	}
	const char *clip	  = pull ? "BOTH_FORCEPULL" : "BOTH_FORCEPUSH";
	const bool	upperOnly = physicsObj.GetLinearVelocity( ).LengthSqr( ) > 0.0f || move.fl.crouching;
	if ( !PlayAnimation( clip, upperOnly ) ) {
		return;
	}
	const int duration = animator.AnimLength( GetAnim( ANIMCHANNEL_TORSO, clip ) );
	spawnArgs.SetInt( "forcePushUntil", now + duration + 500 );
	spawnArgs.SetInt( "force_throw_ready", now + jkx::ThrowDebounceSP( true, duration ) );
	jkx::PlayForceCue( *this, pull ? "snd_pull" : "snd_push" );

	const idVec3 eye	 = GetEyePosition( );
	const idVec3 forward = viewAxis[ 0 ];
	const float	 radius	 = jk2::ThrowRadius( rank );
	const float	 cone	 = jkx::ThrowAimConeSP( pull, rank );
	trace_t		 trace;
	gameLocal.TracePoint( this, trace, eye, eye + forward * radius, MASK_SHOT_BOUNDINGBOX | MASK_OPAQUE, this );
	idEntity *aimed = trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
	if ( developer.GetBool( ) || DebugActions( ) ) {
		gameLocal.Printf( "NPC_SCRIPT_THROW actor=%s pull=%d fake=%d rank=%d hit=%s\n", GetName( ), int( pull ),
						  int( fake ), rank, aimed ? aimed->GetName( ) : "none" );
	}

	idList<idEntityPtr<idActor>> receivers;
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( !entity || ( cone >= 1.0f && entity != aimed ) || entity->GetInstance( ) != GetInstance( ) ||
			 !entity->IsType( idActor::Type ) ) {
			continue;
		}
		idActor &target = *static_cast<idActor *>( entity );
		if ( !CanThrowActorSP( *this, target, pull, rank ) ) {
			continue;
		}
		if ( cone < 1.0f ) {
			const idBounds bounds = target.GetPhysics( )->GetAbsBounds( );
			const idVec3   center = bounds.GetCenter( );
			idVec3		   dir	  = center - jkx::OutcastActorOrigin( *this );
			dir.Normalize( );
			if ( bounds.ShortestDistance( jkx::OutcastActorOrigin( *this ) ) >= radius || dir * forward < cone ) {
				continue;
			}
			if ( entity != aimed ) {
				gameLocal.TracePoint( this, trace, eye, center, MASK_OPAQUE | CONTENTS_SOLID, this );
				if ( trace.fraction < 1.0f && gameLocal.GetTraceEntity( trace ) != entity ) {
					continue;
				}
			}
		}
		receivers.Alloc( ) = &target;
	}
	for ( int i = 0; i < receivers.Num( ); ++i ) {
		idActor *target = receivers[ i ].GetEntity( );
		if ( !target ) {
			continue;
		}
		if ( developer.GetBool( ) ) {
			gameLocal.Printf( "SCRIPT_THROW_HIT caster=%s receiver=%s pull=%d fake=%d\n", GetName( ),
							  target->GetName( ), int( pull ), int( fake ) );
		}
		if ( fake ) {
			ResistFakePush( *this, *target, rank );
		} else if ( target->IsType( jkxJedi::Type ) ) {
			static_cast<jkxJedi *>( target )->ReceiveForceThrow( *this, pull, rank );
		} else {
			if ( jkx::ActiveRank( *target, jkx::campaignPower_t::Absorb ) ) {
				jkx::AbsorbConversion( *target, rank, jkx::ThrowAbsorbCostJK3( rank ) );
			}
			ApplyThrowVelocity( *this, *target, pull, rank );
		}
	}
}
