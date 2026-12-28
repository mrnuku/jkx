// Copyright (C) 2026 JKX
// Presentation-only equivalents of EV_SABER_HIT, EV_SABER_BLOCK and
// CG_SaberCompWork. Contact authority stays with the original weapon pass.
static idCVar cg_saberClientVisualCompensation( "cg_saberClientVisualCompensation", "1", CVAR_GAME | CVAR_BOOL,
												"Refresh Academy saber effects against the last confirmed target" );
static idCVar cg_saberContact( "cg_saberContact", "1", CVAR_GAME | CVAR_BOOL, "Enable saber contact presentation" );
static idCVar cg_ghoul2Marks( "cg_ghoul2Marks", "16", CVAR_GAME | CVAR_INTEGER, "Enable saber marks on posed models" );

static void ImpactParticlesMP( idActor &owner, const idVec3 &point, const idVec3 &normal, int tier, int bladeIndex ) {
	const bool	  academy = owner.GetGameTitle( ) == jkx::GAME_JK3;
	const int	  count	  = bladeIndex >= 0 ? 1 : jkx::SaberHitBurstsMP( academy, tier );
	const idDecl *effect  = declManager->FindType( DECL_EFFECT, jkx::SaberContactEffectMP( academy, tier ), false );
	for ( int i = 0; i < count; ++i ) {
		if ( academy && jkx::SaberProfileEffect( owner, Max( bladeIndex, 0 ),
												 tier ? "hitPersonEffect" : "hitOtherEffect", point, normal ) ) {
			continue;
		}
		if ( effect ) {
			gameLocal.PlayEffect( effect, point, normal.ToMat3( ), false, vec3_origin, false, false, EC_IMPACT );
		}
	}
}

static void SaberContactSoundMP( idActor &owner, const idVec3 &point, int tier, int seed ) {
	const bool academy = owner.GetGameTitle( ) == jkx::GAME_JK3;
	const int  count   = jkx::SaberContactSamplesMP( academy, tier );
	if ( !count ) {
		return;
	}
	const bool			 block = tier == -1;
	const idSoundShader *custom =
		academy ? jkx::SaberProfileSound( owner, 0, block ? "blockSound" : "hitSound" ) : NULL;
	const char *sample = custom ? custom->GetName( ) : NULL;
	if ( !sample ) {
		idRandom  random( seed ^ owner.entityNumber );
		const int cue = 1 + random.RandomInt( count );
		if ( block ) {
			sample = va( academy ? "sound/jk3/sab_block%d" : "sound/jk2/weapons/saber/saberblock%d.wav", cue );
		} else {
			sample = academy ? va( "sound/jk3/sab_hit%d", cue ) : "sound/jk2/weapons/saber/saberhit.wav";
		}
	}
	// The trap plays at the contact position on CHAN_AUTO.
	const soundShaderParms_t parameters = jkx::SaberSoundRangeMP( academy );
	jkx::PlayHiltSound( owner, point, sample, &parameters );
}

void jkx::PresentSaberClashMP( idActor &owner, const idVec3 &point, const idVec3 &normal, int now ) {
	const idDict *primary = SaberMediaProfile( owner, 0 );
	if ( !primary || !primary->GetBool( "noClashFlare" ) ) {
		jkx::BladeClashEffect( point );
	}
	if ( !jkx::SaberProfileEffect( owner, 0, "blockEffect", point, normal ) ) {
		const bool	  academy = owner.GetGameTitle( ) == jkx::GAME_JK3;
		const idDecl *fx	  = declManager->FindType( DECL_EFFECT, jkx::SaberContactEffectMP( academy, -1 ), false );
		if ( fx ) {
			gameLocal.PlayEffect( fx, point, normal.ToMat3( ), false, vec3_origin, false, false, EC_IMPACT );
		}
	}
	SaberContactSoundMP( owner, point, -1, now );
}

void jkxMultiplayerPlayer::PlaySaberFeedbackMP( const saberFeedback_t &hit ) {
	const idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( !viewer || viewer->GetInstance( ) != GetInstance( ) ) {
		return;
	}
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const int  now	   = gameLocal.isClient ? gameLocal.realClientTime : gameLocal.time;
	const bool clash   = hit.tier == -1;
	if ( clash ) {
		if ( hit.time <= lastClashTime ) {
			return;
		}
		lastClashTime = hit.time;
		jkx::PresentSaberClashMP( *this, hit.point, hit.normal, now );
		if ( d_predictionLog.GetBool( ) && gameLocal.isClient ) {
			gameLocal.Printf( "JKX_CLASH_RECEIPT contact=%d present=%d\n", hit.time, now );
			gameLocal.Printf( "JKX_CLASH slot=%d life=%d contact=%d point=%s\n", entityNumber, predicted.life, hit.time,
							  hit.point.ToString( 2 ) );
		}
	} else {
		if ( gameLocal.isClient ) {
			// Distinct victims may share one attack timestamp. A per-life
			// sequence discards duplicates without dropping the other hits.
			if ( hit.sequence <= saberHitSequence ) {
				return;
			}
			saberHitSequence = hit.sequence;
		}
		ImpactParticlesMP( *this, hit.point, hit.normal, hit.tier, -1 );
		if ( hit.flare ) {
			jkx::BladeClashEffect( hit.point );
		}
		// Thrown contacts deliberately omit the victim, even for a player.
		if ( academy && hit.victimSpawn ) {
			saberVictimSpawn = hit.victimSpawn;
			saberHitTime	 = now;
			saberFleshHit	 = hit.tier != 0;
		}
	}
	if ( !clash ) {
		SaberContactSoundMP( *this, hit.point, hit.tier, hit.time ^ hit.sequence );
	}
}

void jkxMultiplayerPlayer::QueueSaberFeedbackMP( const saberFeedback_t &hit ) {
	if ( gameLocal.isClient && hit.life > predicted.life ) {
		// A reliable event can arrive before the first snapshot of a life.
		// Filter before eviction so a repeated contact cannot displace another victim.
		if ( !jkx::SaberFeedbackFreshMP( gameLocal.time - hit.time ) ) {
			return;
		}
		for ( int i = 0; i < pendingSaberFeedback.Num( ); ++i ) {
			const saberFeedback_t &pending = pendingSaberFeedback[ i ];
			if ( jkx::SameSaberEventMP( hit.life, hit.sequence, hit.time, pending.life, pending.sequence,
										pending.time ) ) {
				return;
			}
		}
		if ( pendingSaberFeedback.Num( ) == pendingSaberFeedback.Max( ) ) {
			pendingSaberFeedback.RemoveIndex( 0 );
		}
		pendingSaberFeedback.Append( hit );
	} else if ( jkx::SaberFeedbackCurrentMP( hit.life, predicted.life, gameLocal.time - hit.time ) ) {
		FlushSaberFeedbackMP( );
		PlaySaberFeedbackMP( hit );
	}
}

void jkxMultiplayerPlayer::FlushSaberFeedbackMP( ) {
	for ( int i = 0; i < pendingSaberFeedback.Num( ); ) {
		const saberFeedback_t hit = pendingSaberFeedback[ i ];
		const int			  age = gameLocal.time - hit.time;
		if ( hit.life > predicted.life && age <= 400 ) {
			++i;
			continue;
		}
		pendingSaberFeedback.RemoveIndex( i );
		if ( jkx::SaberFeedbackCurrentMP( hit.life, predicted.life, age ) ) {
			PlaySaberFeedbackMP( hit );
		}
	}
}

void jkxMultiplayerPlayer::SaberHitMP( idEntity &victim, const idVec3 &point, const idVec3 &normal, int amount,
									   bool thrown ) {
	if ( !gameLocal.isServer || !gameLocal.isNewFrame || amount <= 0 ) {
		return;
	}
	const bool	  academy  = GetGameTitle( ) == jkx::GAME_JK3;
	const bool	  person   = victim.IsType( idPlayer::Type ) || ( academy && victim.IsType( jkxCorpse::Type ) );
	const bool	  mover	   = victim.IsType( idMover::Type ) || victim.IsType( idMover_Binary::Type ) ||
							 victim.IsType( idMover_Periodic::Type ) || victim.IsType( jkxSiegeBrush::Type );
	const idDict *primary  = jkx::SaberMediaProfile( *this, 0 );
	const bool	  disabled = primary && primary->GetBool( "noClashFlare" );
	if ( thrown && mover && disabled ) {
		return;
	}
	saberFeedback_t hit = { point, normal, predicted.life, gameLocal.time, thrown ? 0 : gameLocal.GetSpawnId( &victim ),
							0,	   0,	   false };
	if ( !hit.normal.Normalize( ) ) {
		hit.normal.Set( 0, 1, 0 );
	}
	hit.tier	 = jkx::SaberHitTierMP( academy, person, thrown, mover, amount );
	hit.flare	 = jkx::SaberHitFlareMP( academy, hit.tier, amount, disabled );
	hit.sequence = ++saberHitSequence;
	byte buffer[ 38 ];
	static_assert( EVENT_SABER_HIT < 256 && MAX_EVENT_PARAM_SIZE >= sizeof( buffer ) );
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteLong( hit.life );
	msg.WriteLong( hit.victimSpawn );
	msg.WriteLong( hit.sequence );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( hit.point[ i ] );
		msg.WriteFloat( hit.normal[ i ] );
	}
	msg.WriteByte( hit.tier );
	msg.WriteByte( hit.flare );
	ServerSendInstanceEvent( EVENT_SABER_HIT, &msg, false, -1 );
	PlaySaberFeedbackMP( hit );
}

void jkxMultiplayerPlayer::CompensateSaberHitMP( int bladeIndex, const idVec3 &start, const idVec3 &end ) {
	const int now = gameLocal.isClient ? gameLocal.realClientTime : gameLocal.time;
	if ( GetGameTitle( ) != jkx::GAME_JK3 || !cg_saberContact.GetBool( ) ||
		 !cg_saberClientVisualCompensation.GetBool( ) || !saberVictimSpawn || bladeIndex < 0 || bladeIndex >= 16 ||
		 now <= saberCompTime[ bladeIndex ] || now <= saberHitTime || now - saberHitTime > 400 ) {
		return;
	}
	saberCompTime[ bladeIndex ] = now + 5;
	trace_t wall;
	gameLocal.TracePoint( this, wall, start, end, MASK_SOLID, this );
	const idVec3 tip = wall.fraction < 1 ? wall.endpos + ( end - start ).ToNormal( ) * 0.1f : end;
	trace_t		 contact;
	gameLocal.TracePoint( this, contact, start, tip, MASK_PLAYERSOLID, this );
	if ( contact.fraction == 1 || contact.c.entityNum < 0 || contact.c.entityNum >= ENTITYNUM_WORLD ) {
		return;
	}
	idEntity *target = gameLocal.entities[ contact.c.entityNum ];
	if ( !target || target->GetInstance( ) != GetInstance( ) ||
		 !jkx::SaberCompensateMP( now - saberHitTime, saberVictimSpawn, gameLocal.GetSpawnId( target ) ) ) {
		return;
	}
	idVec3 point  = contact.endpos;
	idVec3 normal = contact.c.normal;
	if ( target->GetRenderEntity( )->hModel && target->GetRenderEntity( )->hModel->IsDynamicModel( ) == DM_CACHED ) {
		modelTrace_t posed;
		if ( target->GetModelDefHandle( ) < 0 ||
			 !gameRenderWorld->ModelTrace( posed, target->GetModelDefHandle( ), start, tip, 0 ) ) {
			return;
		}
		point  = posed.point;
		normal = posed.normal;
		if ( g_decals.GetBool( ) && cg_ghoul2Marks.GetInteger( ) && posed.material &&
			 posed.material->AllowOverlays( ) ) {
			const idDict *def	 = jkx::SaberMediaProfile( *this, bladeIndex );
			const bool	  second = def && jkx::SecondBladeStyleJK3( bladeIndex % 8, def->GetInt( "bladeStyle2Start" ) );
			const char	 *shader = def ? def->GetString( second ? "g2MarksShader2" : "g2MarksShader" ) : "";
			if ( !*shader ) {
				shader = "gfx/damage/saberglowmark";
			}
			idRandom		  random( now ^ bladeIndex );
			const idVec3	  direction = ( tip - start ).ToNormal( );
			const idMaterial *mark		= declManager->FindMaterial( shader, false );
			if ( mark && !mark->TestMaterialFlag( MF_DEFAULTED ) ) {
				target->ProjectOverlay( point, direction, 3.0f + random.RandomFloat( ), shader );
			}
			const char *splash = def ? def->GetString( second ? "g2WeaponMarkShader2" : "g2WeaponMarkShader" ) : "";
			if ( *splash && weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
				idAnimatedEntity *hilt = static_cast<jkxWeaponSaber *>( weapon )->SaberMarkHilt( bladeIndex );
				const idMaterial *back = declManager->FindMaterial( splash, false );
				if ( hilt && hilt->GetRenderEntity( )->hModel && back && !back->TestMaterialFlag( MF_DEFAULTED ) ) {
					hilt->ProjectOverlay( point, -direction, 0.5f + 1.5f * random.RandomFloat( ), splash );
				}
			}
		}
	}
	if ( !normal.Normalize( ) ) {
		normal.Set( 0, 1, 0 );
	}
	ImpactParticlesMP( *this, point, normal, saberFleshHit, bladeIndex );
}
