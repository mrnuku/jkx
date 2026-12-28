// Copyright (C) 2026 JKX
// OpenJK's optional dropped-item exchange is separate from WP_SaberDrop.
// A flying or disarmed saber still belongs to the actor that can recall it.
namespace jkx {
static idCVar g_saberPickuppableDroppedSabers( "g_saberPickuppableDroppedSabers", "0",
											   CVAR_GAME | CVAR_BOOL | CVAR_CHEAT,
											   "Allow Academy saber item drops and exchanges" );

static bool CanExchangeSaberJK3( idPlayer &actor ) {
	if ( actor.health <= 0 || !actor.weapon || !actor.weapon->IsType( jkxWeaponSaber::Type ) ) {
		return false;
	}
	jkxWeaponSaber		   &weapon = *static_cast<jkxWeaponSaber *>( actor.weapon );
	jkxSaberMoveController &moves  = weapon.HeldMoves( );
	return weapon.HeldForLightning( ) && moves.Current( ) <= LS_PUTAWAY &&
		   ( moves.Current( ) <= LS_READY || moves.EndTime( ) <= gameLocal.time );
}

bool DropSaberItemJK3( idActor &actor, int slot, const idVec3 &position, const idVec3 &velocity,
					   const idDict *source ) {
	if ( !g_saberPickuppableDroppedSabers.GetBool( ) || gameLocal.isMultiplayer || actor.GetGameTitle( ) != GAME_JK3 ) {
		return false;
	}
	const bool	  player = actor.IsType( idPlayer::Type );
	const char	 *type	 = actor.spawnArgs.GetString( player ? ( slot == 1 ? "sab_primary" : "sab_secondary" )
															 : ( slot == 1 ? "saber" : "saber2" ) );
	const idDict *hilt	 = SaberDefinition( type );
	if ( !ValidHilt( hilt ) ) {
		return false;
	}
	idDict args;
	args.Set( "classname", "campaign_saber" );
	args.Set( "spawnclass", "idMoveableItem" );
	args.Set( "source_classname", "weapon_saber" );
	args.Set( "title", "jk3" );
	args.Set( "model", hilt->GetString( "hilt" ) );
	args.Set( "saberType", type );
	// The item carries one color, taken from blade zero, even on a staff.
	args.Set( "saberColor",
			  actor.spawnArgs.GetString( va( "sab_color%d_1", slot ), hilt->GetString( "saberColor", "red" ) ) );
	args.SetInt( "count", 1 );
	args.SetBool( "saberDrop", true );
	args.SetBool( "boltToWrist", hilt->GetBool( "boltToWrist" ) );
	args.SetInt( "saberAvailable", gameLocal.time + 500 );
	args.SetBool( "weapon_physics", true );
	args.SetBool( "no_respawn", true );
	args.SetBool( "dropped", true );
	args.SetVector( "origin", position );
	args.SetMatrix( "rotation", actor.viewAxis );
	args.SetVector( "mins", idVec3( -15, -15, -15 ) );
	args.SetVector( "maxs", idVec3( 15, 15, 15 ) );
	args.SetInt( "spawnflags", 128 | 64 );
	if ( source ) {
		args.SetInt( "spawnflags", source->GetInt( "spawnflags", source->GetString( "source_spawnflags", "0" ) ) );
		args.SetFloat( "random", source->GetFloat( "random" ) );
		args.SetInt( "flags", source->GetInt( "flags" ) );
	}
	idEntity *drop = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &drop ) || !drop ) {
		return false;
	}
	drop->GetPhysics( )->SetLinearVelocity( velocity );
	return true;
}

static void ExchangeSaberJK3( idPlayer &actor, const idDict &item, const idVec3 &position, bool had, bool replace,
							  const idDict &hilt ) {
	idDict		&args	  = actor.spawnArgs;
	const idVec3 delta	  = position - actor.GetPhysics( )->GetOrigin( );
	const bool	 right	  = delta * idAngles( 0, actor.viewAxis[ 0 ].ToYaw( ), 0 ).ToMat3( )[ 1 ] < 0;
	const bool	 dual	  = had && EquippedSaber( &actor, 2 ) != NULL;
	const int	 hand	  = ExchangeHandJK3( had, replace, dual, right );
	const bool	 keepLeft = dual && hand == 1 && !replace;
	const idStr	 first	  = hand == 1 ? item.GetString( "saberType" ) : args.GetString( "sab_primary" );
	const idStr	 second = hand == 2 ? item.GetString( "saberType" ) : keepLeft ? args.GetString( "sab_secondary" ) : "";
	if ( had && ( hand == 1 || dual ) ) {
		DropSaberItemJK3( actor, hand, position, vec3_zero, &item );
		if ( dual && replace ) {
			DropSaberItemJK3( actor, 2, OutcastActorOrigin( actor ), vec3_zero, &item );
		}
	}
	idDict before;
	if ( keepLeft ) {
		before = args;
	}
	if ( SetSaber( actor, first, second, hand == 2 ) ) {
		PickupSaberColorsJK3( args, item, &hilt, hand );
		if ( keepLeft ) {
			args.SetInt( "sab_mask2", before.GetInt( "sab_mask2" ) );
			const idKeyValue *entry = NULL;
			while ( ( entry = before.MatchPrefix( "sab_color2_", entry ) ) != NULL ) {
				args.Set( entry->GetKey( ), entry->GetValue( ) );
			}
		}
	}
}

static void DropSaberCommandJK3( const idCmdArgs &cmd ) {
	idPlayer *actor = gameLocal.GetLocalPlayer( );
	if ( AcademySaber( actor ) ) {
		const int slot = cmd.Argc( ) < 2 ? 2 : atoi( cmd.Argv( 1 ) );
		if ( slot > 1 ) {
			actor->DropSaberJK3( 1 );
			actor->DropSaberJK3( 0 );
		} else if ( slot >= 0 ) {
			actor->DropSaberJK3( slot );
		}
	}
}
}

void idPlayer::DropSaberJK3( int slot ) {
	if ( !jkx::AcademySaber( this ) || !jkx::CanExchangeSaberJK3( *this ) || slot < 0 || slot > 1 ) {
		return;
	}
	const jointHandle_t hand = GetAnimator( )->GetJointHandle( slot ? "lhand" : "rhand" );
	idVec3				point;
	idMat3				axis;
	if ( hand == INVALID_JOINT || !GetJointWorldTransform( hand, gameLocal.time, point, axis ) ||
		 !jkx::DropSaberItemJK3( *this, slot + 1, point, GetPhysics( )->GetLinearVelocity( ), NULL ) ) {
		return;
	}
	const int	keep	  = slot ? 1 : 2;
	const idStr remaining = spawnArgs.GetString( slot ? "sab_primary" : "sab_secondary" );
	if ( !remaining.IsEmpty( ) ) {
		idDict before;
		if ( keep == 2 ) {
			before = spawnArgs;
		}
		jkx::SetSaber( *this, remaining, "", slot == 1 );
		if ( keep == 2 ) {
			for ( int i = 1; i <= 8; ++i ) {
				const idKeyValue *entry = before.FindKey( va( "sab_color2_%d", i ) );
				if ( entry ) {
					spawnArgs.Set( va( "sab_color1_%d", i ), entry->GetValue( ) );
				}
			}
			spawnArgs.SetInt( "sab_mask1", before.GetInt( "sab_mask2" ) );
		}
		return;
	}
	jkx::RemoveHiltStyle( spawnArgs );
	jkxSaberMoveController::InvalidateHeldPose( *this, true, true );
	spawnArgs.Set( "sab_primary", "" );
	spawnArgs.Set( "sab_secondary", "" );
	spawnArgs.SetInt( "sab_mask1", 0 );
	spawnArgs.SetInt( "sab_mask2", 0 );
	spawnArgs.SetInt( "sab_maxChain", 0 );
	spawnArgs.SetBool( "sab_removed", true );
	for ( int i = 1; i <= 8; ++i ) {
		spawnArgs.Delete( va( "sab_color1_%d", i ) );
		spawnArgs.Delete( va( "sab_color2_%d", i ) );
	}
	const int index = SlotForWeapon( "weapon_saber" );
	if ( index >= 0 ) {
		inventory.weapons &= ~( 1u << index );
	}
	idealWeapon = -1;
	SetWeapon( -1 );
}
