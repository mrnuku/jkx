// Copyright (C) 2026 JKX
// CG_PlayerAnimEventDo uses the first weapon bolt, not the damage
// sweep. The display gesture is also legal outside an active attack.
static bool BladeEffectBolt( idActor &actor, idVec3 &base, idMat3 &axis ) {
	bool bolted = false;
	if ( actor.IsType( idPlayer::Type ) ) {
		rvWeapon *weapon = static_cast<idPlayer &>( actor ).weapon;
		bolted			 = weapon && weapon->IsType( jkxWeaponSaber::Type ) &&
						   static_cast<jkxWeaponSaber *>( weapon )->ReadBladeSocket( base, axis );
	} else if ( actor.IsType( jkxJedi::Type ) ) {
		bolted = static_cast<jkxJedi &>( actor ).ReadBladeSocket( base, axis );
	} else if ( gameLocal.isMultiplayer && actor.IsType( jkxNPC::Type ) ) {
		idVec3 tip;
		bolted = static_cast<jkxNPC &>( actor ).ArenaBladeJK3MP( 0, base, tip );
	}
	if ( !bolted ) {
		base = actor.GetPhysics( )->GetOrigin( );
	}
	if ( gameLocal.isMultiplayer ) {
		// MP takes the position alone and passes forward (0,1,0) to MakeNormalVectors.
		axis[ 0 ].Set( 0, 1, 0 );
		axis[ 1 ].Set( 0, 0, 1 );
		axis[ 2 ].Set( -1, 0, 0 );
	} else if ( bolted ) {
		// SP FxSystem::GetOriginAxisFromBolt swaps the first two Ghoul2 columns.
		const idVec3 x = axis[ 0 ];
		axis[ 0 ]	   = axis[ 1 ];
		axis[ 1 ]	   = x;
	} else {
		axis[ 0 ].Set( 0, 0, 1 );
		axis[ 1 ].Set( 1, 0, 0 );
		axis[ 2 ].Set( 0, -1, 0 );
	}
	return bolted;
}

static int BladeSample( idRandom &random, const idDict &args, const char *key, bool rounded = true ) {
	const idVec2 span	= args.GetVec2( key );
	const float	 sample = span.x + random.RandomFloat( ) * ( span.y - span.x );
	return idMath::ClampInt( 0, rounded ? 32 : 1000, static_cast<int>( sample + ( rounded ? 0.5f : 0.0f ) ) );
}

static bool BladeParticle( const char *layer, const idVec3 &origin, const idMat3 &axis, int delay = 0 ) {
	const idDecl   *decl   = declManager->FindType( DECL_EFFECT, va( "effects/jk3/saber/clash_%s", layer ), false );
	rvClientEffect *effect = decl ? gameLocal.PlayEffect( decl, origin, axis ) : NULL;
	if ( !effect ) {
		return false;
	}
	// BSE scales the supplied gravity by the authored range. Raven effects
	// use world-unit acceleration regardless of the current map's gravity.
	effect->SetGravity( idVec3( 0, 0, -1 ) );
	effect->GetRenderEffect( )->startTime += MS2SEC( delay );
	return true;
}

static void BladeSmoke( const idDict &args, idRandom &random, const idVec3 &origin, const idMat3 &axis, int delay ) {
	const int count = BladeSample( random, args, "smoke" );
	for ( int i = 0; i < count; ++i ) {
		BladeParticle( "smoke", origin, axis, delay );
	}
}

void idActor::Event_BladeSmoke( int seed ) {
	const idDict *args = gameLocal.FindEntityDefDict( "jk3/animation/blade_clash", false );
	idVec3		  base;
	idMat3		  axis;
	if ( args && BladeEffectBolt( *this, base, axis ) ) {
		idRandom random( seed );
		BladeSmoke( *args, random, base + args->GetVector( "offset" ) * axis, axis, 0 );
	}
}

void idActor::Event_BladeClash( ) {
	if ( gameLocal.localClientNum == -1 || GetGameTitle( ) != jkx::GAME_JK3 || !gameLocal.isNewFrame ) {
		return;
	}
	const idDict *args = gameLocal.FindEntityDefDict( "jk3/animation/blade_clash", false );
	if ( !args ) {
		return;
	}
	idVec3		 base;
	idMat3		 axis;
	const bool	 bolted = BladeEffectBolt( *this, base, axis );
	const idVec3 origin = base + args->GetVector( "offset" ) * axis;
	// Presentation must not advance the authoritative combat random stream.
	idRandom	random( gameLocal.time ^ entityNumber );
	const int	radial = BladeSample( random, *args, "radial" );
	const float radius = args->GetFloat( "radius" );
	const float height = args->GetFloat( "height" );
	int			played = 0;
	for ( int i = 0; i < radial; ++i ) {
		// FxScheduler's sphere is a world-space ellipsoid. Even the height
		// omitted by the original EFX has its own default, distinct from radius.
		const float	 x = random.RandomFloat( ) * idMath::TWO_PI;
		const float	 y = random.RandomFloat( ) * idMath::PI;
		const float	 r = radius * idMath::Sin( y );
		idVec3		 direction( idMath::Sin( x ) * r, idMath::Cos( x ) * r, idMath::Cos( y ) * height );
		const idVec3 start = origin + direction;
		if ( direction.Normalize( ) > 0.0f && BladeParticle( "radial", start, direction.ToMat3( ) ) ) {
			++played;
		}
	}
	const char *const layers[] = { "tail", "puff" };
	for ( const char *layer : layers ) {
		const int count = BladeSample( random, *args, layer );
		for ( int i = 0; i < count; ++i ) {
			if ( BladeParticle( layer, origin, axis ) ) {
				++played;
			}
		}
	}
	const int runners = BladeSample( random, *args, "runners" );
	for ( int i = 0; i < runners; ++i ) {
		const int delay = BladeSample( random, *args, "delay", false );
		if ( bolted && !gameLocal.isMultiplayer && delay > 0 ) {
			// Only the SP runner is still bolted at its deadline. Its own
			// smoke particles retain that position through their later delays.
			PostEventMS( &EV_BladeSmoke, delay, random.RandomInt( ) );
		} else {
			BladeSmoke( *args, random, origin, axis, delay );
		}
	}
	const bool sound = BladeParticle( "sound", base, axis );
	if ( g_showFrameCmds.GetBool( ) ) {
		gameLocal.Printf( "JKX_BLADE_CLASH actor=%s time=%d bolted=%d particles=%d runners=%d sound=%d\n", GetName( ),
						  gameLocal.time, bolted, played, runners, sound );
	}
}
