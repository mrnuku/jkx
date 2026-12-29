// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../gamesys/Timer.h"
#include "../combat/LedgeDive.h"
#include "../sp/KnockbackPolicy.h"
#include "../sp/NPCFire.h"
#include "../sp/script/Invincibility.h"
#include "../sp/NPCCharge.h"
#include "../gamesys/Idle.h"
#include "../sp/weapon/Trigger.h"
#include "../sp/NPCInventory.h"
#include "../sp/ai/Companion.h"
#include "../sp/ai/Marksman.h"
#include "../sp/WeaponData.h"
#include "../sp/vehicle/Emplaced.h"
#include "../sp/weapon/ThermalDrop.h"
#include "../sp/weapon/Melee.h"
#include "../sp/script/ScriptAnimation.h"
#include "../sp/script/Equipment.h"
#include "../sp/DeathDrops.h"
#include "../weapon/Blaster.h"
#include "../force/Powers.h"
#include "../../Projectile.h"
#include "../../ai/AI_Manager.h"
#include "../weapon/DeployedCharge.h"
#include "NPC.h"
#include "../sp/ai/GalakMech.h"
#include "../jk3mp/ai/Perception.h"
#include "Attack.h"
#include "Jedi.h"
#include "Stormtrooper.h"
#include "../weapon/WeaponSaber.h"
#include "../jk3/weapon/SaberEquipment.h"
#include "../jk3sp/weapon/Combat.h"
#include "../jk3sp/ai/Infantry.h"
#include "../jk3sp/ai/RocketTrooper.h"
#include "../weapon/WeaponMelee.h"
#include "../OutcastRandom.h"
#include "Squad.h"
#include "SquadTactics.h"
#include "StormtrooperTactics.h"
extern const idEventDef AI_WeaponChargeFire( "<weaponChargeFire>", "ssd" );
extern const idEventDef AI_MeleeContact( "<campaignMeleeContact>", "s" );
extern const idEventDef AI_CombatE11Shot( "<jkxCombatE11Shot>", "sd" );
extern const idEventDef AI_ScriptedE11Shot( "<jkxScriptedE11Shot>", "s" );

// Outcast FRAMETIME between ordinary NPC behavior decisions.
static const int npcDecisionMsec = 100;

// G_SetEnemy sets initial aim on first acquisition, including for an allied infantry actor.
#include "EnemyContact.inl"

void jkxNPC::OnEnemyChange( idEntity *oldEnemy ) {
	idAI::OnEnemyChange( oldEnemy );
	if ( !enemy.ent || GetGameTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	if ( gameLocal.isMultiplayer ) {
		// G_SetEnemy rates replacements too. Only the first contact draws
		// the saber and runs the anger behavior in EnemyAcquired.
		if ( gameLocal.isServer && GetGameTitle( ) == jkx::GAME_JK3 &&
			 jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER ) {
			RateNewEnemyJK3MP( *enemy.ent.GetEntity( ) );
		}
		return;
	}
	if ( IsType( jkxJedi::Type ) && jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER ) {
		static_cast<jkxJedi *>( this )->SaberEnemyChanged( *enemy.ent.GetEntity( ), !oldEnemy );
	}
	if ( !oldEnemy && AcademyBehavior( ) && IsType( jkxStormtrooper::Type ) &&
		 !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "saboteur" ) ) {
		static_cast<jkxStormtrooper *>( this )->BeginAmbush( );
	}
}

void jkx::AdjustAimSP( idDict &args, int change ) {
	if ( jkx::TimerDone( args, "aimDebounce", gameLocal.time ) ) {
		// Raven NPC_AimAdjust starts the first timer without improving aim.
		// Subsequent updates cannot exceed the actor's authored accuracy.
		if ( args.FindKey( "aimDebounce" ) ) {
			args.SetInt( "currentAim",
						 idMath::ClampInt( -30, args.GetInt( "aim", "3" ), args.GetInt( "currentAim" ) + change ) );
		}
		const int debounce = 500 + ( 3 - g_skill.GetInteger( ) ) * 100;
		args.SetInt( "aimDebounce", gameLocal.time + debounce + jk2::RandomInteger( gameLocal.random, 1001 ) );
	}
}

#include "FollowerAim.inl"

// NPC_BSFollowLeader calls NPC_AimWiggle and NPC_UpdateFiringAngles once per behavior decision.
void jkxNPC::UpdateFollowerAim( ) {
	idEntity *target = enemy.ent.GetEntity( );
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	if ( !FollowingLeader( ) ||
		 ( AcademyBehavior( ) && ( FollowLeaderBlocked( ) || spawnArgs.GetBool( "heal_rosh" ) ) ) || !target ||
		 !target->IsType( idActor::Type ) || target->health <= 0 || aifl.dead || aifl.scripted ||
		 CinematicOwnsBehavior( ) || IsFrozenSolid( ) || spawnArgs.GetBool( "force_fire" ) ||
		 spawnArgs.GetBool( "force_fire_action" ) || weapon == jkx::weapon_t::WP_NONE ||
		 weapon == jkx::weapon_t::WP_SABER || weapon == jkx::weapon_t::WP_STUN_BATON ) {
		if ( spawnArgs.FindKey( "followAimEnemy" ) ) {
			spawnArgs.Delete( "followAimEnemy" );
		}
		return;
	}
	const int  targetId = gameLocal.GetSpawnId( target );
	const bool tracking = spawnArgs.GetInt( "followAimEnemy" ) == targetId;
	if ( tracking && gameLocal.time < spawnArgs.GetInt( "followAimNext" ) ) {
		return;
	}
	const idVec3 muzzle = InfantryMuzzle( jkxWeaponFire::AttackName( weapon ) );
	idAngles   aim	 = tracking ? spawnArgs.GetAngles( "followAimAngles" ) : viewAxis[ 0 ].ToAngles( );
	const bool inFov = jk2::ActorInFOV( *this, *static_cast<idActor *>( target ), aim.ToForward( ),
										0.5f * spawnArgs.GetFloat( "fov", "180" ),
										0.5f * spawnArgs.GetFloat( "vfov", "120" ), DebugActions( ) );
	spawnArgs.SetBool( "followEnemyInFov", inFov );
	const bool canShoot = inFov && CanShootAt( *static_cast<idActor *>( target ), muzzle );
	spawnArgs.SetBool( "followEnemyShootable", canShoot );
	idVec3		   offsets;
	idVec3		   errors;
	const idAngles desired =
		jkx::FollowerAimPoint( spawnArgs, *static_cast<idActor *>( target ), muzzle, offsets, errors );
	jkx::AdjustAimSP( spawnArgs, canShoot ? 2 : 1 );
	// ClientThink_real records lastAngles before applying this move's view command.
	spawnArgs.SetAngles( "previousFollowAim", aim );
	spawnArgs.SetInt( "followAimChanged", gameLocal.time );
	jkx::TurnFollowerAim( aim, desired, errors );
	spawnArgs.SetAngles( "followAimAngles", aim );
	spawnArgs.SetInt( "followAimEnemy", targetId );
	const int previousDeadline = spawnArgs.GetInt( "followAimNext" );
	const int nextDecision	   = tracking && previousDeadline + npcDecisionMsec > gameLocal.time
									 ? previousDeadline + npcDecisionMsec
									 : gameLocal.time + npcDecisionMsec;
	spawnArgs.SetInt( "followAimNext", nextDecision );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "FOLLOW_ACTION t=%d actor=%s busy=%d torso=%s burstReady=%d\n", gameLocal.time, GetName( ),
						  int( aifl.action ), animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimName( ),
						  spawnArgs.GetInt( "authored_e11_next" ) );
		gameLocal.Printf( "FOLLOW_AIM_SOURCE actor=%s muzzle=(%s) offset=(%s)\n", GetName( ), muzzle.ToString( 4 ),
						  offsets.ToString( 4 ) );
		gameLocal.Printf( "FOLLOW_AIM t=%d actor=%s desired=(%s) aim=(%s) error=(%s) nextError=%d inFov=%d\n",
						  gameLocal.time, GetName( ), desired.ToString( 3 ), aim.ToString( 3 ), errors.ToString( 3 ),
						  spawnArgs.GetInt( "aimErrorDebounceTime" ), int( inFov ) );
	}
}

bool jkxNPC::GetFollowerAim( idVec3 &direction ) const {
	if ( !enemy.ent || !FollowingLeader( ) || aifl.scripted || CinematicOwnsBehavior( ) ||
		 spawnArgs.GetBool( "force_fire" ) || spawnArgs.GetBool( "force_fire_action" ) ||
		 spawnArgs.GetInt( "followAimEnemy" ) != gameLocal.GetSpawnId( enemy.ent.GetEntity( ) ) ) {
		return false;
	}
	direction = spawnArgs.GetAngles( "followAimAngles" ).ToForward( );
	return true;
}

bool jkxNPC::UsesAlternateFire( const char *attackName ) const {
	// Pilot_Steer_Vehicle requests primary fire independently of infantry mode.
	if ( IsInVehicle( ) && spawnArgs.FindKey( "pilotSide" ) && !idStr::Icmp( attackName, "e11" ) ) {
		return false;
	}
	if ( spawnArgs.FindKey( "controlledAlt" ) ) {
		return spawnArgs.GetBool( "controlledAlt" );
	}
	if ( CinematicDirectFire( ) ) {
		return spawnArgs.GetBool( "alt_fire" );
	}
	if ( enemy.ent && AcademyBehavior( ) && !aifl.scripted && !spawnArgs.GetBool( "force_fire" ) &&
		 IsType( jkxStormtrooper::Type ) ) {
		const jkx::weapon_t weapon = jkxWeaponFire::FromAttack( attackName );
		const idPhysics	   *other  = enemy.ent->GetPhysics( );
		const idVec3		delta  = other->GetOrigin( ) - physicsObj.GetOrigin( );
		if ( weapon == jkx::weapon_t::WP_BLASTER && spawnArgs.GetBool( "troopBlaster" ) &&
			 spawnArgs.GetBool( "no_groups" ) ) {
			return true;
		}
		if ( weapon == jkx::weapon_t::WP_CONCUSSION && spawnArgs.GetBool( "rocketConcussionAlt" ) ) {
			return true;
		}
		if ( weapon == jkx::weapon_t::WP_NOGHRI_STICK &&
			 ( spawnArgs.GetInt( "noghriFireDelay" ) || jkx::NoghriMelee( delta.LengthSqr( ) ) ) ) {
			return true;
		}
		if ( weapon == jkx::weapon_t::WP_TUSKEN_STAFF || weapon == jkx::weapon_t::WP_TUSKEN_RIFLE ) {
			const float					boundsMin = physicsObj.GetBounds( )[ 1 ].x + other->GetBounds( )[ 1 ].x;
			const jkx::infantryAttack_t request =
				jkx::TuskenAttack( weapon == jkx::weapon_t::WP_TUSKEN_RIFLE, spawnArgs.GetBool( "alt_fire" ),
								   delta.Length( ), boundsMin, gameLocal.time - enemy.lastVisibleTime );
			return request == jkx::infantryAttack_t::Alternate || request == jkx::infantryAttack_t::Sniper;
		}
	}
	if ( spawnArgs.FindKey( "alt_fire" ) ) {
		return spawnArgs.GetBool( "alt_fire" );
	}
	return spawnArgs.GetBool( va( "attack_%s_altfire", attackName ) );
}

// These are cinematic doubles, not all followers of the player. A script
// setting an explicit weapon clears matchPlayerWeapon for the rest of the map.
void jkx::ScriptWeaponChangeSP( idActor &actor ) {
	const idDict *assets =
		actor.GetGameTitle( ) == GAME_JK2 ? gameLocal.FindEntityDefDict( "force_assets", false ) : NULL;
	const char			*cue   = assets								 ? assets->GetString( "snd_weapon_change" )
								 : actor.GetGameTitle( ) == GAME_JK3 ? "duelist_change"
																	 : "";
	const idSoundShader *sound = *cue ? declManager->FindSound( cue, false ) : NULL;
	if ( sound ) {
		actor.StartSoundShader( sound, SND_CHANNEL_ANY, 0, false, NULL );
	}
}

void jkxNPC::ReplaceLoadoutSP( jkx::weapon_t weapon ) {
	// Both G_SetWeapon and the matching double replace the whole ownership
	// mask, but leave unrelated reserves intact. This is not a pickup.
	ChangeWeaponSP( jkxWeaponFire::AttackName( weapon ) );
	spawnArgs.SetInt( "npc_weapons", jkx::NPCWeaponBit( weapon ) );
	spawnArgs.SetBool( "weapon_none", false );
	spawnArgs.SetBool( "owns_thermal", weapon == jkx::weapon_t::WP_THERMAL );
	spawnArgs.SetBool( "owns_melee", weapon == jkx::weapon_t::WP_MELEE );
	spawnArgs.SetBool( "owns_rocket_launcher", weapon == jkx::weapon_t::WP_ROCKET_LAUNCHER );
	jkx::SetNPCAmmo( spawnArgs, weapon, 999 );
	if ( weapon == jkx::weapon_t::WP_SABER || weapon == jkx::weapon_t::WP_STUN_BATON ) {
		// AMMO_FORCE is independent of the current Force power meter.
		spawnArgs.SetInt( "ammo_force", 999 );
	}
}

bool jkxNPC::SetScriptWeaponSP( int order ) {
	if ( jkx::ScriptSeatTagSP( order ) ) {
		return jkx::GrantSeatWeaponSP( *this, order );
	}
	using W		   = jkx::weapon_t;
	const W weapon = jkx::ScriptWeaponSP( order );
	if ( weapon == W::WP_NONE && order != 0 && order != -1 ) {
		return false;
	}
	if ( order == -1 ) {
		jkx::TossClientItems( *this, NULL, jkx::HL_NONE, "" );
	}
	const bool	had	   = ( spawnArgs.GetInt( "npc_weapons" ) & jkx::NPCWeaponBit( weapon ) ) != 0;
	const char *attack = jkxWeaponFire::AttackName( weapon );
	const bool	pistol = weapon == W::WP_BLASTER_PISTOL && *spawnArgs.GetString( "pistol_attachment" );
	// Validate the replacement before detaching an existing saber.
	if ( pistol || ( weapon == W::WP_BLASTER && *spawnArgs.GetString( "blaster_attachment" ) ) ) {
		if ( !EquipBlaster( pistol ) ) {
			return false;
		}
	} else if ( weapon != W::WP_NONE && weapon != W::WP_SABER && weapon != W::WP_MELEE && weapon != W::WP_BOT_LASER &&
				!EnsureWeaponAttachment( attack ) ) {
		return false;
	}
	if ( weapon != W::WP_SABER && spawnArgs.GetBool( "saber_equipped", IsType( jkxJedi::Type ) ? "1" : "0" ) ) {
		if ( !spawnArgs.FindKey( "pickupNoRanged" ) ) {
			spawnArgs.SetBool( "pickupNoRanged", false );
		}
		ReleasePickupSaber( );
	}
	if ( weapon == W::WP_NONE ) {
		// Neither DROP nor WP_NONE clears STAT_WEAPONS. Disarm would.
		ChangeWeaponSP( NULL );
		spawnArgs.SetBool( "weapon_none", true );
		spawnArgs.Set( "npc_weapon", "wp_none" );
		RemoveGunAttachments( );
		return true;
	}

	ReplaceLoadoutSP( weapon );
	if ( weapon == W::WP_SABER ) {
		RemoveGunAttachments( );
		spawnArgs.SetBool( "saber_equipped", true );
		if ( IsType( jkxJedi::Type ) ) {
			static_cast<jkxJedi *>( this )->RefreshPickupHilts( !had );
		} else {
			ClearPickupHilts( );
			if ( !had ) {
				spawnArgs.SetBool( "saber_active", true );
			}
			idAnimatedEntity *hilt = CreateSaberHilts( );
			if ( hilt ) {
				spawnArgs.SetInt( "pickupHilt", gameLocal.GetSpawnId( hilt ) );
			}
		}
	} else if ( weapon == W::WP_MELEE || weapon == W::WP_BOT_LASER ) {
		RemoveGunAttachments( );
	}
	const idDict *data = jkx::WeaponDataSP( jkx::GameVariant( GetGameTitle( ), false ), weapon );
	if ( data && data->FindKey( "source_weapontype" ) ) {
		spawnArgs.Set( "npc_weapon", data->GetString( "source_weapontype" ) );
	} else {
		spawnArgs.Set( "npc_weapon", va( "wp_%s", attack ) );
	}
	ForceTacticalUpdate( );
	jkx::ScriptWeaponChangeSP( *this );
	return true;
}

void jkxNPC::MatchPlayerWeaponSP( bool initial ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	if ( initial ) {
		const char *role = spawnArgs.GetString( "npc_type" );
		if ( jkx::MatchPlayerWeaponSP( variant, !idStr::Icmp( role, "kyle" ), !idStr::Icmp( role, "player" ) ) ) {
			spawnArgs.SetBool( "matchPlayerWeapon", true );
		}
	}
	// NPC_ParseParms also handles a "player" model under another name
	// once, without enabling subsequent weapon changes.
	const bool academy = variant == jkx::gameVariant_t::JK3SP;
	if ( !spawnArgs.GetBool( "matchPlayerWeapon" ) &&
		 !( initial && academy && !idStr::Icmp( spawnArgs.GetString( "playerModel" ), "player" ) ) ) {
		return;
	}
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player ) {
		return;
	}
	const rvVehicle	   *mount = player->GetVehicleController( ).GetVehicle( );
	const jkx::weapon_t weapon =
		jkx::MatchedWeaponSP( variant, jkxWeaponFire::Equipped( *player ), initial, gameLocal.inCinematic,
							  mount && mount->IsType( jkxEmplaced::Type ) );
	if ( weapon == jkx::weapon_t::WP_NONE || weapon == jkxWeaponFire::Equipped( *this ) ) {
		return;
	}

	const bool	saber  = weapon == jkx::weapon_t::WP_SABER;
	jkxJedi	   *jedi   = IsType( jkxJedi::Type ) ? static_cast<jkxJedi *>( this ) : NULL;
	const char *attack = jkxWeaponFire::AttackName( weapon );
	ReplaceLoadoutSP( weapon );
	if ( !saber ) {
		if ( !initial && spawnArgs.GetBool( "saber_equipped" ) && !spawnArgs.FindKey( "pickupNoRanged" ) ) {
			spawnArgs.SetBool( "pickupNoRanged", false );
		}
		ReleasePickupSaber( );
		spawnArgs.SetBool( "saber_equipped", false );
		spawnArgs.SetBool( "saber_active", false );
		if ( !EnsureWeaponAttachment( attack ) ) {
			RemoveGunAttachments( );
			gameLocal.Warning( "Missing matched weapon %s on %s", attack, GetName( ) );
		}
	} else {
		RemoveGunAttachments( );
		spawnArgs.SetBool( "pickupNoRanged", spawnArgs.GetBool( "no_ranged_fire" ) );
		spawnArgs.SetBool( "no_ranged_fire", true );
		spawnArgs.SetBool( "saber_equipped", true );
		const jkxWeaponSaber *held	 = player->weapon && player->weapon->IsType( jkxWeaponSaber::Type )
										   ? static_cast<const jkxWeaponSaber *>( player->weapon )
										   : NULL;
		const int			  style	 = held ? held->MoveStyle( ) : player->spawnArgs.GetInt( "sab_style", "2" );
		bool				  active = player->spawnArgs.GetBool( "saber_active", "1" );
		float				  length = held ? held->CurrentBladeLength( ) : 0.0f;
		if ( academy ) {
			spawnArgs.SetInt( "saberStylesKnown", player->spawnArgs.GetInt( "sab_stylesKnown" ) |
													  player->spawnArgs.GetInt( "saberStylesKnown" ) );
			// Raven writes every iteration into blade zero. A staff double
			// therefore takes the player's last corresponding blade sample.
			const idDict *profile = jkx::SaberDefinition( spawnArgs.GetString( "saber", "reborn" ) );
			const int	  blade	  = profile ? idMath::ClampInt( 1, 8, profile->GetInt( "numBlades", "1" ) ) : 1;
			active				  = active && ( player->spawnArgs.GetInt( "sab_mask1", "1" ) & ( 1 << ( blade - 1 ) ) );
			if ( blade > 1 ) {
				const idDict *primary = jkx::SaberDefinition( player->spawnArgs.GetString( "sab_primary" ) );
				const int	  finish  = player->spawnArgs.GetInt( va( "sab_finish1_%d", blade ) );
				const float	  maximum = primary ? primary->GetFloat( va( "saberLength%d", blade ),
																	 primary->GetString( "saberLength", "32" ) )
												: 0.0f;
				length				  = maximum * jkx::BladeProgressSP( finish, gameLocal.time ) / 1000.0f;
			}
		}
		spawnArgs.SetBool( "saber_active", active );
		spawnArgs.SetBool( "bladeExtending", active );
		spawnArgs.SetInt( "bladeTravelStart", gameLocal.time );
		spawnArgs.SetFloat( "bladeTravelLength", length );
		if ( jedi && initial ) {
			spawnArgs.SetInt( "matchedOpeningStyle", style );
		} else if ( jedi ) {
			jedi->RefreshPickupHilts( false );
			jedi->SetMatchedSaberStyleSP( style );
		} else {
			spawnArgs.SetInt( "saberAnimLevel", style );
			ClearPickupHilts( );
			idAnimatedEntity *hilt = CreateSaberHilts( );
			if ( hilt ) {
				spawnArgs.SetInt( "pickupHilt", gameLocal.GetSpawnId( hilt ) );
			}
		}
	}
	const idDict *data = jkx::WeaponDataSP( variant, weapon );
	if ( data && data->FindKey( "source_weapontype" ) ) {
		spawnArgs.Set( "npc_weapon", data->GetString( "source_weapontype" ) );
	} else if ( saber ) {
		spawnArgs.Set( "npc_weapon", "wp_saber" );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "NPC_MATCH_WEAPON actor=%s attack=%s initial=%d\n", GetName( ), attack, int( initial ) );
	}
}

int jkxNPC::ShotSpacingSP( ) const {
	if ( spawnArgs.FindKey( "burstSpacing" ) ) {
		return spawnArgs.GetInt( "burstSpacing" );
	}
	// ChangeWeapon restores the weapon-specific spacing. Keep the script
	// getter on the same defaults as ShootThink without enabling an override.
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	return jkx::ShotSpacingSP( weapon, AcademyBehavior( ), spawnArgs.GetBool( "alt_fire" ),
							   idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ),
							   !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "saboteur" ), HasOffhandPistolJK3( ) );
}

void jkxNPC::SetAlternateFire( bool enabled ) {
	spawnArgs.SetBool( "alt_fire", enabled );
	ChangeWeaponSP( NULL );
}

static const char *const staffMoves[] = { "", "BOTH_TUSKENATTACK1", "BOTH_TUSKENATTACK2", "BOTH_TUSKENATTACK3",
										  "BOTH_TUSKENLUNGE1" };

void jkxNPC::Event_AnimFirePrimary( ) {
	AnimationMuzzleJK3SP( false );
}

void jkxNPC::Event_AnimFireAlternate( ) {
	AnimationMuzzleJK3SP( true );
}

// AEV_FIRE goes through CG_FireWeapon and CG_Player. Only the effect at
// the held weapon is requested. Fired would also interrupt charge and play
// the weapon's attack sound, and WeaponThink would consume a round.
void jkxNPC::AnimationMuzzleJK3SP( bool alternate ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 || IsHidden( ) ||
		 g_perfTest_weaponNoFX.GetBool( ) ||
		 ( IsInVehicle( ) && vehicleController.GetVehicle( )->IsType( jkxEmplaced::Type ) ) ) {
		return;
	}
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	if ( weapon == jkx::weapon_t::WP_TUSKEN_RIFLE ) {
		const char *pose = animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
		for ( const char *move : staffMoves ) {
			if ( *move && !idStr::Icmp( pose, move ) ) {
				return;
			}
		}
	}
	const idDict *definition = weapon == jkx::weapon_t::WP_NONE ? NULL : jkxWeaponFire::Definition( weapon );
	if ( !definition ) {
		return;
	}
	const char *effect = jkx::AnimationFlashJK3SP( alternate, definition->GetString( "fx_muzzleflash" ),
												   definition->GetString( "fx_altmuzzleflash" ) );
	idVec3		origin;
	idMat3		axis;
	if ( effect[ 0 ] && GetAttachedMuzzle( jkxWeaponFire::AttackName( weapon ), origin, axis ) ) {
		gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT, effect, false ), origin, axis );
	}
}

bool jkxNPC::StartStaffAttack( const char *attackName, bool lunge ) {
	if ( health <= 0 || spawnArgs.GetBool( "weapon_none" ) || spawnArgs.FindKey( "staff_move" ) ) {
		return false;
	}
	const int	index = lunge ? 4 : 1 + gameLocal.random.RandomInt( 3 );
	const char *clip  = staffMoves[ index ];
	if ( !animator.GetAnim( clip ) || !EnsureWeaponAttachment( attackName ) ) {
		gameLocal.Warning( "Missing %s or its contact binding on %s", clip, GetName( ) );
		return false;
	}
	spawnArgs.SetInt( "staff_move", index );
	spawnArgs.Set( "staff_weapon", attackName );
	spawnArgs.SetInt( "staff_next", gameLocal.time );
	SetAnimState( ANIMCHANNEL_TORSO, "StaffAnim", 0 );
	PlayAnim( ANIMCHANNEL_TORSO, clip, 0 );
	if ( !move.fl.crouching && GetPhysics( )->GetLinearVelocity( ).LengthSqr( ) < 1.0f ) {
		SetAnimState( ANIMCHANNEL_LEGS, "StaffAnim", 0 );
		PlayAnim( ANIMCHANNEL_LEGS, clip, 0 );
	}
	// CG_FireWeapon suppresses rifle fire during these melee poses. Only
	// ATTACK1..3 have a swing cue. TUSKENLUNGE1 has two foot contacts.
	return true;
}

// AI_Tusken.cpp and AI_Stormtrooper.cpp share three posed samples per decision.
// G_Knockdown. Staff contacts use strength 300. Explosion callers pass
// the post-impulse speed and must not apply a second impulse here.
void jkxNPC::StaffKnockdown( idActor &victim, const idVec3 &direction, bool force, float strength,
							 idEntity *attacker ) {
	idAnimator		  &rig	= *victim.GetAnimator( );
	const idAnimBlend &legs = *rig.CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *pose = legs.AnimFullName( );
	const bool		   academy = jkx::CampaignTitle( victim.GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::GAME_JK3;
	if ( victim.health <= 0 ||
		 ( academy && !idStr::Icmp( victim.spawnArgs.GetString( "npc_class" ), "rockettrooper" ) ) ) {
		return;
	}
	// Academy G_Knockdown checks for the special leg poses before it
	// breaks a saber lock. WP_ForceKnockdown checks even before Boba's evasion.
	const bool locked = academy && jkx::LockedAnimationJK3( pose );
	if ( force && locked ) {
		return;
	}
	if ( victim.IsType( jkxStormtrooper::Type ) &&
		 static_cast<jkxStormtrooper &>( victim ).BobaStopKnockdown( direction, force ) ) {
		return;
	}
	if ( academy && !force && victim.IsType( jkxJedi::Type ) &&
		 static_cast<jkxJedi &>( victim ).StopKnockdownJK3( direction ) ) {
		return;
	}
	if ( locked || ( academy && victim.spawnArgs.GetBool( "darkRosh" ) &&
					 ( victim.spawnArgs.GetBool( "waitingForTwins" ) ||
					   jkx::ForceInvincibleSP( victim.spawnArgs, gameLocal.time ) ) ) ) {
		return;
	}
	if ( !force ) {
		// G_Knockdown breaks locks and emits pain before testing whether
		// the current legs pose permits a fall. The player gets a percentage
		// here, unlike PlayerPain's raw remaining health.
		if ( victim.IsType( idPlayer::Type ) ) {
			idPlayer &player = static_cast<idPlayer &>( victim );
			if ( player.weapon && player.weapon->IsType( jkxWeaponSaber::Type ) ) {
				jkxSaberMoveController &moves = static_cast<jkxWeaponSaber *>( player.weapon )->HeldMoves( );
				if ( moves.Paired( ) ) {
					player.StopSaberAttackPose( rig.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) );
					moves.UpdateSaberLock( player, true );
				}
			}
			const int percent = int( float( player.health ) / Max( 1, player.inventory.maxHealth ) * 100.0f );
			jkxWeaponSaber::PlayerPainEvent( player, percent );
		} else if ( attacker ) {
			if ( victim.IsType( jkxJedi::Type ) ) {
				jkxSaberMoveController &moves = static_cast<jkxJedi &>( victim ).HeldMoves( );
				if ( moves.Paired( ) ) {
					moves.UpdateSaberLock( victim, true );
				}
			}
			victim.Pain( attacker, attacker, 0, direction, INVALID_JOINT );
		}
		jkx::KnockdownLedgeDive( victim, direction );
	}
	if ( jk2::InKnockdown( legs, gameLocal.time ) || jkx::SpinFlipOrRollPose( pose ) ||
		 ( victim.IsType( idPlayer::Type ) && ( strength < 300 || ( !academy && !g_skill.GetInteger( ) ) ) ) ) {
		return;
	}
	const idVec3 forward = idAngles( 0, victim.viewAxis[ 0 ].ToYaw( ), 0 ).ToForward( );
	const int	 fall	 = jkx::KnockdownAnim( jk2::CrouchPose( pose ), forward * direction, strength );
	PlayFallPose( victim, fall );
}

void jkxNPC::PlayFallPose( idActor &victim, int fall ) {
	idAnimator	&rig	 = *victim.GetAnimator( );
	const char	*clip	 = va( "BOTH_KNOCKDOWN%d", fall );
	const int	 anim	 = rig.GetAnim( clip );
	if ( !anim || !rig.GetAnim( va( "BOTH_GETUP%d", fall ) ) ) {
		return;
	}
	if ( victim.IsType( idPlayer::Type ) ) {
		idPlayer &player = static_cast<idPlayer &>( victim );
		if ( player.IsInVehicle( ) || gameLocal.inCinematic ) {
			return;
		}
		if ( player.weapon && player.weapon->IsType( jkxWeaponSaber::Type ) ) {
			if ( !static_cast<jkxWeaponSaber *>( player.weapon )->PlayThrowReaction( clip ) ) {
				return;
			}
		} else {
			if ( !player.StartSaberAttackPose( anim, 0, true ) ) {
				return;
			}
			player.spawnArgs.SetInt( "parryFallPose", anim );
		}
		player.spawnArgs.SetInt( "staffFallPose", anim );
	} else if ( victim.IsType( jkxJedi::Type ) ) {
		if ( !static_cast<jkxJedi &>( victim ).PlayStaffKnockdown( fall ) ) {
			return;
		}
	} else if ( victim.IsType( jkxNPC::Type ) ) {
		if ( !static_cast<jkxNPC &>( victim ).BeginFall( fall, false ) ) {
			return;
		}
	} else {
		return;
	}
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "STAFF_FALL actor=%s fall=%d t=%d\n", victim.GetName( ), fall, gameLocal.time );
	}
}

bool jkxNPC::BeginFall( int fall, bool thrown ) {
	const int anim = animator.GetAnim( va( "BOTH_KNOCKDOWN%d", fall ) );
	if ( !anim || !animator.GetAnim( va( "BOTH_GETUP%d", fall ) ) || aifl.scripted || CinematicOwnsBehavior( ) ) {
		return false;
	}
	StopMove( MOVE_STATUS_DONE );
	SetAnimState( ANIMCHANNEL_TORSO, "StaffFall", 0 );
	SetAnimState( ANIMCHANNEL_LEGS, "StaffFall", 0 );
	animator.PlayAnim( ANIMCHANNEL_TORSO, anim, gameLocal.time, 0 );
	animator.PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, 0 );
	spawnArgs.SetInt( "staffFall", fall );
	// WP_ForceKnockdown lets Boba recover early and uses a wider range
	// than Academy's ordinary G_Knockdown for the other NPCs.
	const bool academy	  = AcademyBehavior( );
	const bool boba		  = academy && thrown && jkx::ForceClass( *this, "bobafett" );
	const int  low		  = boba ? -500 : academy && !thrown ? -200 : -300;
	const int  high		  = boba ? 0 : !academy ? 1000 : thrown ? 300 : 200;
	const int  adjustment = jk2::RandomInteger( gameLocal.random, high - low + 1 ) + low;
	spawnArgs.SetInt( "staffRiseTime", animator.CurrentAnim( ANIMCHANNEL_LEGS )->GetEndTime( ) + adjustment );
	return true;
}

bool jkxNPC::UpdateStaffFall( ) {
	const int  fall	 = spawnArgs.GetInt( "staffFall" );
	const bool torso = torsoAnim.GetStateThread( ).CurrentStateIs( "StaffFall" );
	const bool legs	 = legsAnim.GetStateThread( ).CurrentStateIs( "StaffFall" );
	if ( health > 0 && !aifl.scripted && torso && legs ) {
		if ( gameLocal.time < spawnArgs.GetInt( "staffRiseTime" ) ) {
			return true;
		}
		if ( fall > 0 ) {
			const int anim = animator.GetAnim( va( "BOTH_GETUP%d", fall ) );
			if ( anim ) {
				animator.PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, 0 );
				animator.PlayAnim( ANIMCHANNEL_TORSO, anim, gameLocal.time, 0 );
				spawnArgs.SetInt( "staffFall", 0 );
				spawnArgs.SetInt( "staffRiseTime", animator.CurrentAnim( ANIMCHANNEL_LEGS )->GetEndTime( ) );
				if ( g_debugWeapon.GetBool( ) ) {
					gameLocal.Printf( "STAFF_RISE actor=%s fall=%d t=%d\n", GetName( ), fall, gameLocal.time );
				}
				return true;
			}
		}
	}
	spawnArgs.Delete( "staffFall" );
	spawnArgs.Delete( "staffRiseTime" );
	if ( health > 0 && torso ) {
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 3 );
	}
	if ( health > 0 && legs ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 3 );
	}
	return false;
}

void jkxNPC::StaffTrace( ) {
	const int		   index	  = spawnArgs.GetInt( "staff_move" );
	const idAnimBlend *pose		  = animator.CurrentAnim( ANIMCHANNEL_TORSO );
	const int		   now		  = gameLocal.time;
	const char		  *attackName = spawnArgs.GetString( "staff_weapon" );
	if ( health <= 0 || index < 1 || index > 4 || pose->GetEndTime( ) <= now ||
		 pose->AnimNum( ) != animator.GetAnim( staffMoves[ index ] ) || spawnArgs.GetBool( "weapon_none" ) ||
		 !torsoAnim.GetStateThread( ).CurrentStateIs( "StaffAnim" ) ||
		 idStr::Icmp( attackName, spawnArgs.GetString( "weapon_attack", attackName ) ) ) {
		spawnArgs.Delete( "staff_move" );
		spawnArgs.Delete( "staff_next" );
		spawnArgs.Delete( "staff_weapon" );
		if ( torsoAnim.GetStateThread( ).CurrentStateIs( "StaffAnim" ) ) {
			SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 3 );
		}
		if ( legsAnim.GetStateThread( ).CurrentStateIs( "StaffAnim" ) ) {
			SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 3 );
		}
		return;
	}
	if ( now < spawnArgs.GetInt( "staff_next" ) ) {
		return;
	}
	spawnArgs.SetInt( "staff_next", now + npcDecisionMsec );
	if ( !jkx::TuskenAttackAnimDamage( index, now - pose->GetStartTime( ),
									   pose->GetEndTime( ) - pose->GetStartTime( ) ) ) {
		return;
	}
	const bool noghri = jkxWeaponFire::FromAttack( attackName ) == jkx::weapon_t::WP_NOGHRI_STICK;
	for ( int i = 0; i < attachments.Num( ); ++i ) {
		idEntity *held = attachments[ i ].ent.GetEntity( );
		if ( !held || held->IsHidden( ) || held->GetBindMaster( ) != this || held->GetBindJoint( ) == INVALID_JOINT ||
			 idStr::Icmp( held->spawnArgs.GetString( "muzzle_attack" ), attackName ) ||
			 !held->spawnArgs.FindKey( "contact_axis" ) ) {
			continue;
		}
		for ( int sample = -25; sample <= 25; sample += 25 ) {
			idVec3 origin;
			idMat3 axis;
			if ( !GetJointWorldTransform( held->GetBindJoint( ), now + sample, origin, axis ) ) {
				continue;
			}
			const idMat3 mount	   = held->spawnArgs.GetAngles( "angles" ).ToMat3( ) * axis;
			const idVec3 direction = held->spawnArgs.GetVector( "contact_axis" ) * mount * ( noghri ? 1.0f : -1.0f );
			const idVec3 base =
				origin + held->spawnArgs.GetVector( "contact_origin" ) * mount - direction * ( noghri ? 0.0f : 20.0f );
			const idVec3 tip = base + direction * ( noghri ? 48.0f : 78.0f );
			trace_t		 trace;
			gameLocal.TraceBounds( this, trace, base, tip, idBounds( vec3_origin ).Expand( 2.0f ),
								   MASK_SHOT_BOUNDINGBOX, this );
			idEntity *hit = trace.fraction < 1 ? gameLocal.GetTraceEntity( trace ) : NULL;
			if ( g_debugWeapon.GetBool( ) ) {
				gameLocal.Printf( "STAFF_TRACE weapon=%s move=%d sample=%d base=%s tip=%s hit=%d\n", attackName, index,
								  sample, base.ToString( 1 ), tip.ToString( 1 ), hit ? hit->entityNumber : -1 );
			}
			const char *npcClass = spawnArgs.GetString( "npc_class" );
			if ( !hit || !hit->fl.takedamage ||
				 ( hit != GetEnemy( ) && hit->IsType( idActor::Type ) && npcClass[ 0 ] &&
				   !idStr::Icmp( npcClass, hit->spawnArgs.GetString( "npc_class" ) ) ) ) {
				continue;
			}
			const int damage =
				jkx::StaffDamage( noghri, g_skill.GetInteger( ), gameLocal.random.RandomInt( noghri ? 9 : 6 ) );
			hit->StartSoundShader(
				declManager->FindSound( va( "sound/jk3/academy_stickhit%d.wav", 1 + gameLocal.random.RandomInt( 4 ) ) ),
				SND_CHANNEL_BODY, 0, false, NULL );
			const int before = hit->health;
			hit->Damage( this, this, vec3_origin, "academy_melee_damage", float( damage ), INVALID_JOINT );
			if ( hit->health > 0 && hit->IsType( idActor::Type ) ) {
				const bool jawaChance = !noghri && !idStr::Icmp( hit->spawnArgs.GetString( "npc_class" ), "jawa" ) &&
										gameLocal.random.RandomInt( 2 ) == 0;
				if ( jkx::StaffKnockdown( noghri, damage, jawaChance ) ) {
					StaffKnockdown( *static_cast<idActor *>( hit ), direction, false, 300.0f, this );
				}
			}
			if ( g_debugWeapon.GetBool( ) ) {
				gameLocal.Printf( "STAFF_DAMAGE weapon=%s amount=%d before=%d after=%d\n", attackName, damage, before,
								  hit->health );
			}
			return;
		}
		return;
	}
}

// NPC_ExecuteBState clears both attack buttons after dispatch in both SP games.
// Recheck on the animation event because protection can begin during windup.
bool jkxNPC::ProtectedOpponent( const idEntity *target ) const {
	if ( !target ) {
		return false;
	}
	if ( FollowerHoldsFire( ) || target->spawnArgs.GetBool( "no_npc_shots" ) ) {
		return true;
	}
	if ( !target->IsType( jkxNPC::Type ) || ( target->spawnArgs.GetInt( "surrenderTime" ) <= gameLocal.time &&
											  !target->spawnArgs.GetBool( "forced_march" ) ) ) {
		return false;
	}
	if ( gameLocal.isMultiplayer ) {
		return team == AITEAM_MARINE;
	}
	const int  side	  = ActorSideSP( *this );
	const bool tusken = side == -1 && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "tusken" );
	return jkx::SparePrisonerSP( AcademyBehavior( ), side == AITEAM_STROGG, side == -1, tusken,
								 spawnArgs.GetInt( "tuskenMercy" ) );
}

void jkxNPC::Event_MeleeContact( const char *attackName ) {
	if ( health <= 0 || IsHidden( ) || ai_disableAttacks.GetBool( ) || spawnArgs.GetBool( "weapon_none" ) ||
		 spawnArgs.GetBool( "no_ranged_fire" ) || ProtectedOpponent( enemy.ent ) ||
		 jkxWeaponFire::Equipped( *this ) != jkxWeaponFire::FromAttack( attackName ) ) {
		return;
	}
	const bool rifle = jkxWeaponFire::FromAttack( attackName ) == jkx::weapon_t::WP_TUSKEN_RIFLE;
	// FireWeapon resamples the actor's current aim at contact.
	jkxWeaponMelee::Melee( *this, rifle ? InfantryMuzzle( attackName ) : GetEyePosition( ), viewAxis[ 0 ], false );
}

bool jkxNPC::StartMeleeSP( const char *attackName, bool rifle ) {
	const char *deadline = rifle ? "weapon_next_tusken_rifle" : "weapon_next_melee";
	if ( health <= 0 || gameLocal.time < spawnArgs.GetInt( deadline ) ||
		 jkx::TimedLockedChannelJK3( *this, ANIMCHANNEL_TORSO ) ) {
		return false;
	}
	if ( CinematicDirectFire( ) ) {
		return jkxWeaponMelee::Melee( *this, rifle ? InfantryMuzzle( attackName ) : GetEyePosition( ), viewAxis[ 0 ],
									  false );
	}
	const bool droid = !rifle && jkx::DroidMeleeSP( *this );
	int		   pose	 = 0;
	if ( rifle ) {
		for ( int i = 0; i < 1000 && !pose; ++i ) {
			pose = animator.GetAnim( staffMoves[ 1 + gameLocal.random.RandomInt( 3 ) ] );
		}
	} else {
		pose = jkx::PickMeleeAnimSP( *this, false, droid );
	}
	if ( pose ) {
		torsoAnim.PlayAnim( pose );
		if ( droid || ( !move.fl.crouching && GetPhysics( )->GetLinearVelocity( ) == vec3_zero ) ) {
			legsAnim.PlayAnim( pose );
		}
	}
	// PM_Weapon reuses the remaining torso time at contact. Its expiry
	// is relative to the swing start, not an extra delay after impact.
	const int delay = jkx::MeleeDelaySP( droid, gameLocal.time, spawnArgs.GetInt( "attackDebounceTime" ) );
	const int hold	= pose ? jkx::MeleeDurationSP( *this, pose ) : 0;
	spawnArgs.SetInt( deadline, gameLocal.time + Max( delay, hold ) );
	if ( delay ) {
		PostEventMS( &AI_MeleeContact, delay, attackName );
		return true;
	}
	return jkxWeaponMelee::Melee( *this, rifle ? InfantryMuzzle( attackName ) : GetEyePosition( ), viewAxis[ 0 ],
								  false );
}

bool jkxNPC::Attack( const char *attackName, jointHandle_t joint, idEntity *target, const idVec3 &pushVelocity ) {
	if ( ProtectedOpponent( target ) ) {
		return false;
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "%d %s: attack %s from %s at %s\n", gameLocal.time, name.c_str( ), attackName,
						  joint != INVALID_JOINT ? animator.GetJointName( joint ) : "-",
						  target ? target->GetName( ) : "-" );
	}

	const bool			jk2	   = gameLocal.world != NULL && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET;
	const jkx::weapon_t weapon = jk2 ? jkxWeaponFire::FromAttack( attackName ) : jkx::weapon_t::WP_NONE;
	if ( jkx::AcademySpecialistWeapon( weapon ) ) {
		if ( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::gameVariant_t::JK3SP ) {
			return false;
		}
		const jkx::npcAttack_t request = jkx::NpcAttackJK3( weapon, UsesAlternateFire( attackName ) );
		if ( request == jkx::npcAttack_t::Animation ) {
			if ( weapon == jkx::weapon_t::WP_NOGHRI_STICK ) {
				spawnArgs.Delete( "noghriFireDelay" );
				spawnArgs.Delete( "noghriTarget" );
			}
			return StartStaffAttack( attackName,
									 weapon == jkx::weapon_t::WP_TUSKEN_STAFF && UsesAlternateFire( attackName ) );
		}
		if ( request == jkx::npcAttack_t::Melee ) {
			return StartMeleeSP( attackName, true );
		}
	}
	if ( weapon == jkx::weapon_t::WP_MELEE ) {
		return StartMeleeSP( attackName, false );
	}
	const idDict *attackDict =
		gameLocal.FindEntityDefDict( spawnArgs.GetString( va( "def_attack_%s", attackName ) ), false );
	if ( attackDict == NULL && weapon != jkx::weapon_t::WP_NONE ) {
		const idDict *definition = jkxWeaponFire::Definition( weapon );
		if ( definition != NULL ) {
			const bool alternate =
				jkx::AcademySpecialistWeapon( weapon )
					? jkx::NpcAttackJK3( weapon, UsesAlternateFire( attackName ) ) == jkx::npcAttack_t::Secondary
					: weapon != jkx::weapon_t::WP_BOT_LASER && UsesAlternateFire( attackName );
			const char *key		  = definition->GetString( alternate ? "def_altprojectile" : "def_projectile" );
			if ( key[ 0 ] == '\0' ) {
				key = definition->GetString( alternate ? "def_althitscan" : "def_hitscan" );
			}
			attackDict = gameLocal.FindEntityDefDict( key, false );
		}
	}
	if ( weapon == jkx::weapon_t::WP_STUN_BATON ) {
		if ( gameLocal.time < spawnArgs.GetInt( "weapon_next_baton" ) ) {
			return false;
		}
		EnsureWeaponAttachment( attackName );
		const bool hit = jkxWeaponFire::FireStunBaton( *this, InfantryMuzzle( attackName ), viewAxis[ 0 ] );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "NPC_BATON_SWING actor=%s hit=%d\n", GetName( ), int( hit ) );
		}
		const idDict *definition = jkxWeaponFire::Definition( weapon );
		if ( definition != NULL ) {
			weaponPresentation.Fired( *this, *definition, false, GetEyePosition( ), viewAxis );
		}
		spawnArgs.SetInt( "weapon_next_baton",
						  gameLocal.time + jkxWeaponFire::Profile( *this, weapon, false ).fireTime );
		return hit;
	}
	if ( attackDict == NULL ) {
		gameLocal.Error( "could not find attack definition for '%s' on AI entity %s", attackName, GetName( ) );
		return false;
	}

	// Melee Attack?
	if ( spawnArgs.GetBool( va( "attack_%s_melee", attackName ), "0" ) ) {
		return AttackMelee( attackName, attackDict );
	}

	const int	  previousShots = spawnArgs.GetInt( "weapon_shots" );
	idProjectile *result		= AttackRanged( attackName, attackDict, joint, target, pushVelocity );
	const bool	  fired =
		weapon != jkx::weapon_t::WP_NONE ? spawnArgs.GetInt( "weapon_shots" ) > previousShots : result != NULL;
	if ( fired && !gameLocal.isMultiplayer && !CinematicDirectFire( ) && !aifl.scripted &&
		 ( AcademyBehavior( ) || ( weapon == jkx::weapon_t::WP_DISRUPTOR && IsType( jkxStormtrooper::Type ) ) ) &&
		 !spawnArgs.GetBool( "force_fire" ) &&
		 ( weapon == jkx::weapon_t::WP_DISRUPTOR || weapon == jkx::weapon_t::WP_TUSKEN_RIFLE ) &&
		 spawnArgs.GetBool( "alt_fire" ) && !( spawnArgs.GetInt( "spawnflags" ) & 2 ) && DecisionDelay( 0, 1 ) == 0 ) {
		const int duckUntil = gameLocal.time + DecisionDelay( 2000, 5000 );
		spawnArgs.SetInt( "duck", duckUntil );
		spawnArgs.SetInt( "watch", gameLocal.time + 500 );
		spawnArgs.SetInt( "attackDelay", duckUntil + DecisionDelay( 500, 2000 ) );
	}
	return fired;
}

// Both campaigns, Sniper_FaceEnemy. Sample deliberate misses only at a ready
// shot. The Raven hull origin is above the floor, unlike the SDK origin.
static idVec3 SniperFaceEnemyJK3( jkxNPC &actor, idEntity &target, const idVec3 &muzzle ) {
	const int	 aim   = idMath::ClampInt( 0, 5, actor.spawnArgs.GetInt( "aim" ) );
	const int	 count = actor.spawnArgs.GetInt( "sniperCount" );
	const idVec3 delta = target.GetPhysics( )->GetOrigin( ) - actor.GetPhysics( )->GetOrigin( );
	if ( !jkx::SniperMiss( aim, count, delta.LengthSqr( ) ) ) {
		if ( aim < 5 && delta.LengthSqr( ) > 256 * 256 ) {
			return actor.spawnArgs.GetVector( "sniperAim" );
		}
		const idBounds &bounds = target.GetPhysics( )->GetAbsBounds( );
		idVec3			spot   = bounds.GetCenter( );
		spot.z += gameLocal.random.RandomFloat( ) * ( bounds[ 1 ].z - spot.z );
		return spot;
	}
	const idBounds &bounds	= target.GetPhysics( )->GetAbsBounds( );
	idVec3			spot	= bounds.GetCenter( );
	const float		extent	= bounds[ 1 ].z - spot.z;
	idVec3			forward = spot - muzzle;
	forward.Normalize( );
	const idMat3 basis	  = forward.ToMat3( );
	bool		 aimError = false;
	for ( int i = 0; i < 10; ++i ) {
		if ( !jk2::RandomInteger( gameLocal.random, 2 ) ) {
			aimError		 = true;
			const float side = jk2::RandomInteger( gameLocal.random, 2 ) ? extent : -extent;
			spot += basis[ 1 ] * ( side * ( 1.5f + gameLocal.random.RandomFloat( ) * 2.5f ) );
		}
		if ( !aimError || !jk2::RandomInteger( gameLocal.random, 2 ) ) {
			const float up = jk2::RandomInteger( gameLocal.random, 2 ) ? -extent : extent;
			spot += basis[ 2 ] * ( up * ( 1.5f + gameLocal.random.RandomFloat( ) * 2.5f ) );
		}
		trace_t trace;
		gameLocal.TracePoint( &actor, trace, muzzle, spot, MASK_SHOT_BOUNDINGBOX, &actor );
		idEntity *hit = gameLocal.GetTraceEntity( trace );
		const bool hostile = hit && hit->IsType( idActor::Type ) && target.IsType( idActor::Type ) &&
							 static_cast<idActor *>( hit )->team == static_cast<idActor &>( target ).team;
		if ( !hit || !jkx::SpecialistShot( hit == &target, hostile, hit->spawnArgs.GetBool( "breakable_glass" ),
										   hit->CanTakeDamage( ), hit->health, true ) ) {
			break;
		}
	}
	actor.spawnArgs.SetInt( "sniperCount", count + 1 );
	if ( jkx::LogEnabled( d_ai, 3 ) ) {
		gameLocal.Printf( "JK3_SNIPER actor=%s aim=%d miss=%d spot=%s\n", actor.GetName( ), aim, count + 1,
						  spot.ToString( ) );
	}
	return spot;
}

static int NPCShotAmmo( jkxNPC &actor, jkx::weapon_t weapon, bool mounted, bool scripted ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( ( variant != jkx::gameVariant_t::JK2SP && variant != jkx::gameVariant_t::JK3SP ) ||
		 weapon == jkx::weapon_t::WP_NONE || weapon != jkxWeaponFire::Equipped( actor ) ) {
		return -1;
	}
	idDict	 &args = actor.spawnArgs;
	const int ammo = jkx::NPCAmmoCount( args, weapon );
	if ( ammo < 0 ||
		 !jkx::NPCWeaponThink( args.GetBool( "playerControlled" ), mounted, scripted, args.GetBool( "force_fire" ) ) ) {
		return ammo;
	}
	const bool academy	 = variant == jkx::gameVariant_t::JK3SP;
	const int  primary	 = academy ? jkxWeaponFire::Profile( actor, weapon, false ).energyPerShot : 0;
	const int  secondary = academy ? jkxWeaponFire::Profile( actor, weapon, true ).energyPerShot : 0;
	const jkx::npcAmmo_t pool	   = jkx::NPCAmmo( weapon );
	const int			 maximum   = jkxWeaponFire::AmmoMaximumSP( actor, pool.key, pool.maximum );
	const int			 refill	   = jkx::NPCRefillAmmo( variant, ammo, maximum, primary, secondary );
	if ( refill != ammo ) {
		jkx::SetNPCAmmo( args, weapon, refill );
	}
	return refill;
}

idProjectile *jkxNPC::AttackRanged( const char *attackName, const idDict *attackDict, jointHandle_t joint,
									idEntity *target, const idVec3 &pushVelocity ) {
	const bool authoredFire = spawnArgs.GetBool( "force_fire" ) || CinematicDirectFire( );
	// A scripted actor can become inactive after an attack animation was selected.
	if ( !authoredFire && aifl.scripted && spawnArgs.GetBool( "navgoal_combat" ) && !AllowNavGoalCombat( ) ) {
		return NULL;
	}
	// A target can become protected after an attack animation was selected.
	if ( ProtectedOpponent( target ) || ( !authoredFire && spawnArgs.GetBool( "no_ranged_fire" ) ) ||
		 spawnArgs.GetBool( "weapon_none" ) ) {
		return NULL;
	}
	const bool					   jk2 = gameLocal.world != NULL && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET;
	const jkx::weapon_t sharedWeapon = jk2 ? jkxWeaponFire::FromAttack( attackName ) : jkx::weapon_t::WP_NONE;
	bool						   alternate	= UsesAlternateFire( attackName );
	const bool					   botLaser		= sharedWeapon == jkx::weapon_t::WP_BOT_LASER;
	if ( botLaser ) {
		alternate = false;
	}
	if ( sharedWeapon == jkx::weapon_t::WP_ROCKET_LAUNCHER && AcademyBehavior( ) &&
		 spawnArgs.GetInt( "rocketFireDelay" ) && target &&
		 spawnArgs.GetInt( "rocketTarget" ) == gameLocal.GetSpawnId( target ) ) {
		if ( gameLocal.time < spawnArgs.GetInt( "rocketFireDelay" ) ) {
			return NULL;
		}
		spawnArgs.Delete( "rocketFireDelay" );
		spawnArgs.SetInt( "nextAttackDelay", gameLocal.time + DecisionDelay( 1000, 3000 ) );
		alternate = true;
	}
	if ( jkx::AcademySpecialistWeapon( sharedWeapon ) ) {
		const jkx::npcAttack_t request = jkx::NpcAttackJK3( sharedWeapon, alternate );
		if ( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::gameVariant_t::JK3SP ||
			 request == jkx::npcAttack_t::Animation || request == jkx::npcAttack_t::Melee ) {
			return NULL;
		}
		alternate = request == jkx::npcAttack_t::Secondary;
	}
	const idDict *weaponDefinition =
		sharedWeapon != jkx::weapon_t::WP_NONE ? jkxWeaponFire::Definition( sharedWeapon ) : NULL;
	if ( sharedWeapon != jkx::weapon_t::WP_NONE &&
		 ( !weaponDefinition || gameLocal.time < spawnArgs.GetInt( va( "weapon_next_%s", attackName ) ) ) ) {
		return NULL;
	}
	const bool				 direct = CinematicDirectFire( ) && joint == INVALID_JOINT && !target;
	const int				 ammo	= direct ? -1 : NPCShotAmmo( *this, sharedWeapon, IsInVehicle( ), aifl.scripted );
	const int				 held	= spawnArgs.GetInt( "weapon_charge_duration" );
	jkx::weaponFireProfile_t profile =
		jkxWeaponFire::Profile( *this, sharedWeapon, alternate, held, held > 0 && ammo > 0 ? ammo : -1 );
	if ( ammo >= 0 && held > 0 && alternate && jkx::PistolAim( sharedWeapon ) && profile.charge > 1 ) {
		const int unit = profile.energyPerShot / profile.charge;
		if ( unit > 0 && ammo < profile.energyPerShot ) {
			profile = jkxWeaponFire::Profile( *this, sharedWeapon, true, Max( 1, ammo / unit ) * 200 );
		}
	}
	if ( sharedWeapon == jkx::weapon_t::WP_CONCUSSION ) {
		const int skill		  = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
		const int primary[]	  = { 15, 30, 50 };
		const int secondary[] = { 10, 20, 30 };
		profile.power		  = alternate ? secondary[ skill ] / 225.0f : primary[ skill ] / 150.0f;
	}
	if ( sharedWeapon == jkx::weapon_t::WP_DISRUPTOR ) {
		const int skill				= idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
		const int sniperDamage[ 3 ] = { 15, 25, 30 };
		profile.charge				= alternate ? 10 : 1;
		profile.power				= alternate ? sniperDamage[ skill ] / 12.0f : ( 5 + 5 * skill ) / 14.0f;
	}
	idDict sharedAttack;
	bool   sharedHitscan = false;
	if ( sharedWeapon != jkx::weapon_t::WP_NONE ) {
		if ( sharedWeapon == jkx::weapon_t::WP_DET_PACK && alternate ) {
			jkxDeployedCharge::DetonateDetPacks( this );
			weaponPresentation.Fired( *this, *weaponDefinition, true, GetEyePosition( ), viewAxis );
			spawnArgs.SetInt( va( "weapon_next_%s", attackName ), gameLocal.time + profile.fireTime );
			spawnArgs.SetInt( "weapon_shots", spawnArgs.GetInt( "weapon_shots" ) + 1 );
			return NULL;
		}
		// Resolve the firing mode in the same order as rvWeapon. A stock parent
		// may provide a hitscan alongside the converted weapon's projectile.
		const char *name = weaponDefinition->GetString( alternate ? "def_npcaltprojectile" : "def_npcprojectile" );
		if ( !name[ 0 ] ) {
			name = weaponDefinition->GetString( alternate ? "def_altprojectile" : "def_projectile" );
		}
		if ( !name[ 0 ] ) {
			name		  = weaponDefinition->GetString( alternate ? "def_althitscan" : "def_hitscan" );
			sharedHitscan = name[ 0 ] != '\0';
		}
		const idDict *definition = gameLocal.FindEntityDefDict( name, false );
		if ( definition == NULL ) {
			gameLocal.Warning( "No native weapon attack '%s' for %s", name, attackName );
			return NULL;
		}
		sharedAttack = *definition;
		jkxWeaponFire::PrepareHitscan( sharedAttack, sharedWeapon, alternate, profile.charge );
		attackDict = &sharedAttack;
	}
	float  attack_accuracy;
	float  attack_cone;
	float  attack_spread;
	int	   attack_count;
	bool   attack_hitscan;
	float  attack_predict;
	float  attack_pullback;
	int	   i;
	idVec3 muzzleOrigin;
	idMat3 muzzleAxis;
	idVec3 dir;

	idMat3		  axis;
	idProjectile *lastProjectile;

	lastProjectile = NULL;

	// Generic attack properties
	attack_accuracy = spawnArgs.GetFloat( va( "attack_%s_accuracy", attackName ), "7" );
	if ( spawnArgs.FindKey( "attack_accuracy" ) != NULL ) {
		attack_accuracy = spawnArgs.GetFloat( "attack_accuracy" );
	}
	if ( ( AcademyBehavior( ) &&
		   ( sharedWeapon == jkx::weapon_t::WP_REPEATER || sharedWeapon == jkx::weapon_t::WP_ROCKET_LAUNCHER ) ) ||
		 sharedWeapon == jkx::weapon_t::WP_BLASTER || jkx::PistolAim( sharedWeapon ) ||
		 sharedWeapon == jkx::weapon_t::WP_NOGHRI_STICK || sharedWeapon == jkx::weapon_t::WP_CONCUSSION ||
		 sharedWeapon == jkx::weapon_t::WP_SCEPTER || sharedWeapon == jkx::weapon_t::WP_BOWCASTER ) {
		// Apply retail pitch and yaw errors once, after aiming.
		attack_accuracy = 0.0f;
	}
	attack_cone		= spawnArgs.GetFloat( va( "attack_%s_cone", attackName ), "75" );
	attack_spread	= DEG2RAD( spawnArgs.GetFloat( va( "attack_%s_spread", attackName ), "0" ) );
	attack_count	= spawnArgs.GetInt( va( "attack_%s_count", attackName ), "1" );
	attack_hitscan	= spawnArgs.GetBool( va( "attack_%s_hitscan", attackName ), "0" );
	attack_predict	= spawnArgs.GetFloat( va( "attack_%s_predict", attackName ), "0" );
	attack_pullback = spawnArgs.GetFloat( va( "attack_%s_pullback", attackName ), "0" );

	if ( weaponDefinition != NULL ) {
		attack_spread  = DEG2RAD( profile.spread );
		attack_count   = profile.numProjectiles;
		attack_hitscan = sharedHitscan;
	}
	if ( spawnArgs.GetBool( "crouch_weapon_spine" ) || spawnArgs.GetBool( "weapon_spine_applied" ) ) {
		UpdateAimSpine( );
	}

	// Get the muzzle origin and axis from the given launch joint
	const bool mech =
		sharedWeapon == jkx::weapon_t::WP_REPEATER && IsType( jkxGalakMech::Type ) && !gameLocal.isMultiplayer;
	if ( weaponDefinition != NULL && !mech ) {
		EnsureWeaponAttachment( attackName );
	}
	if ( mech ) {
		static_cast<jkxGalakMech *>( this )->Muzzle( alternate ? "flashb" : "flasha", muzzleOrigin, muzzleAxis );
	} else if ( !GetAttachedMuzzle( attackName, muzzleOrigin, muzzleAxis ) ) {
		if ( botLaser && joint == INVALID_JOINT ) {
			// CalcMuzzlePoint uses the droid origin, not its view height.
			muzzleOrigin = GetPhysics( )->GetOrigin( );
			muzzleOrigin.z -= 16.0f;
			muzzleAxis = viewAxis;
		} else {
			GetMuzzle( joint, muzzleOrigin, muzzleAxis );
		}
	}
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2 ) {
		muzzleOrigin -= viewAxis[ 1 ] * spawnArgs.GetInt( "leanofs" );
	}
	if ( attack_pullback ) {
		muzzleOrigin -= muzzleAxis[ 0 ] * attack_pullback;
	}

	idVec3	   coverPoint;
	const bool coverFire = !spawnArgs.GetBool( "playerControlled" ) && !authoredFire &&
						   spawnArgs.GetVector( "coverFirePoint", NULL, coverPoint );
	if ( coverFire ) {
		const int sightAge = gameLocal.time - spawnArgs.GetInt( "coverFireSightTime" );
		if ( sightAge >= 10000 || !target || target != enemy.ent.GetEntity( ) ||
			 spawnArgs.GetInt( "coverFireEnemy" ) != gameLocal.GetSpawnId( target ) ) {
			return NULL;
		}
		// Recheck the actual muzzle lane after the windup. A squadmate may have crossed it.
		dir = coverPoint - muzzleOrigin;
		if ( dir.Normalize( ) == 0.0f ) {
			return NULL;
		}
		trace_t trace;
		gameLocal.TracePoint( this, trace, muzzleOrigin, muzzleOrigin + dir * 8192.0f, MASK_SHOT_BOUNDINGBOX, this );
		idEntity *hit = gameLocal.GetTraceEntity( trace );
		const float muzzleSquared = ( trace.endpos - muzzleOrigin ).LengthSqr( );
		const float lastSquared	  = ( trace.endpos - coverPoint ).LengthSqr( );
		const bool	safe =
			AcademyBehavior( ) && spawnArgs.GetInt( "jetPackTime" ) &&
					!idStr::Icmp( spawnArgs.GetString( "npc_class" ), "rockettrooper" )
				? jkx::RocketCoverImpactJK3( sharedWeapon, alternate, sightAge, muzzleSquared, lastSquared )
				: jk2::CoverFireImpact( sharedWeapon, alternate, sightAge, muzzleSquared, lastSquared );
		if ( !safe || ( hit && hit->IsType( idActor::Type ) && static_cast<idActor *>( hit )->team == team ) ) {
			return NULL;
		}
	} else if ( !authoredFire && target != NULL && target->IsType( idActor::Type ) &&
				spawnArgs.GetBool( "crouch_weapon_spine" ) && idStr::Icmp( attackName, "e11" ) == 0 &&
				!( FollowingLeader( ) ? CanShootAt( *static_cast<idActor *>( target ), muzzleOrigin )
									  : HasRifleShot( *static_cast<idActor *>( target ), muzzleOrigin ) ) ) {
		return NULL;
	}

	// set aiming direction

	if ( authoredFire ) {
		idVec3 aimPoint;
		if ( spawnArgs.GetVector( "view_aim_point", NULL, aimPoint ) &&
			 ( aimPoint - muzzleOrigin ).LengthSqr( ) > 0.0f ) {
			dir = aimPoint - muzzleOrigin;
		} else {
			const float pitch = spawnArgs.GetFloat( "view_pitch" );
			dir				  = idAngles( -pitch, move.current_yaw, 0.0f ).ToForward( ) * physicsObj.GetGravityAxis( );
		}
	}
	const bool followerShot = !authoredFire && !coverFire && target == enemy.ent.GetEntity( ) && weaponDefinition &&
							  sharedWeapon == jkxWeaponFire::Equipped( *this ) && GetFollowerAim( dir );
	const int pilotSide = sharedWeapon == jkx::weapon_t::WP_BLASTER && IsInVehicle( ) && AcademyBehavior( )
							  ? spawnArgs.GetInt( "pilotSide" )
							  : 0;
	if ( botLaser ) {
		// FireWeapon aims WP_BOT_LASER at SPOT_HEAD without infantry spread.
		idEntity *opponent = enemy.ent.GetEntity( );
		dir				   = opponent && opponent->IsType( idActor::Type )
								 ? jk2::ActorHeadSpot( *static_cast<idActor *>( opponent ) ) - muzzleOrigin
							 : opponent ? opponent->GetPhysics( )->GetAbsBounds( ).GetCenter( ) - muzzleOrigin
										: viewAxis[ 0 ];
		axis			   = dir.Normalize( ) ? dir.ToMat3( ) : viewAxis;
	} else if ( pilotSide && target ) {
		// Academy FireWeapon uses rider left/right, with a one-in-six
		// correction toward an aligned target. Infantry cone limits do not apply.
		dir			   = vehicleController.GetVehicle( )->GetAxis( )[ 1 ] * -float( pilotSide );
		idVec3 toEnemy = target->GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( );
		if ( toEnemy.Normalize( ) && dir * toEnemy > 0.75f && !gameLocal.random.RandomInt( 6 ) ) {
			dir = toEnemy;
		} else {
			for ( int component = 0; component < 3; ++component ) {
				dir[ component ] += gameLocal.random.CRandomFloat( ) * 0.1f;
			}
			dir.Normalize( );
		}
		axis = dir.ToMat3( );
	} else if ( spawnArgs.GetBool( "playerControlled" ) ) {
		axis = spawnArgs.GetAngles( "controlledAim" ).ToMat3( );
	} else if ( followerShot ) {
		// FireWeapon uses lastAngles for an NPC sniper. Other weapons use the current view.
		if ( sharedWeapon == jkx::weapon_t::WP_DISRUPTOR && alternate &&
			 spawnArgs.GetInt( "followAimChanged" ) == gameLocal.time ) {
			dir = spawnArgs.GetAngles( "previousFollowAim" ).ToForward( );
		}
		axis = dir.ToMat3( );
	} else if ( !authoredFire && !coverFire && target && !gameLocal.isMultiplayer && alternate &&
				( sharedWeapon == jkx::weapon_t::WP_DISRUPTOR || sharedWeapon == jkx::weapon_t::WP_TUSKEN_RIFLE ) &&
				spawnArgs.GetInt( "sniperTarget", "-1" ) == gameLocal.GetSpawnId( target ) ) {
		// A stationary sniper may fire at the last seen position, without
		// acquiring the enemy's new position through the obstruction.
		dir = ( enemy.fl.visible && !spawnArgs.FindKey( "blockedSight" )
					? SniperFaceEnemyJK3( *this, *target, muzzleOrigin )
					: spawnArgs.GetVector( "sniperLastSpot" ) ) -
			  muzzleOrigin;
		dir.Normalize( );
		axis = dir.ToMat3( );
	} else {
		const bool leading = !authoredFire && !coverFire && target && target->IsType( idActor::Type ) &&
							 IsType( jkxStormtrooper::Type ) &&
							 static_cast<jkxStormtrooper *>( this )->BobaFaceEnemy( *static_cast<idActor *>( target ),
																					sharedWeapon, alternate, dir );
		axis = RangedAttackAxis( attackName, attackDict, joint, target, muzzleOrigin, muzzleAxis, attack_accuracy,
								 attack_predict, attack_cone, authoredFire || coverFire || leading ? &dir : NULL );
	}

	// PM_Weapon pays once for the trigger pull, before issuing the fire
	// event. Individual pellets and callbacks must see the debited reserve.
	if ( ammo >= 0 && attack_count > 0 ) {
		const bool partial = held > 0 && alternate &&
							 ( sharedWeapon == jkx::weapon_t::WP_DEMP2 || sharedWeapon == jkx::weapon_t::WP_DISRUPTOR );
		const int  amount  = jkx::NPCShotCost( ammo, profile.energyPerShot, partial );
		if ( amount > ammo ) {
			spawnArgs.SetInt( va( "weapon_next_%s", attackName ), gameLocal.time + 500 );
			return NULL;
		}
		if ( amount ) {
			jkx::SetNPCAmmo( spawnArgs, sharedWeapon, ammo - amount );
		}
	}
	// Galak's lower barrel consumes the tested WP_LobFire velocity.
	// FinishProjectile still adds the ordinary repeater's upward boost.
	float lobSpeed = 0;
	if ( mech && !authoredFire ) {
		idVec3 aim;
		if ( spawnArgs.GetVector( "galakAim", NULL, aim ) ) {
			const float speed = aim.Normalize( );
			if ( speed > 0 ) {
				axis	 = aim.ToMat3( );
				lobSpeed = alternate ? speed : 0;
			}
		}
	}
	const idVec3 shotOrigin = jkxBoltProjectile::TraceSetStart( *this, muzzleOrigin, sharedWeapon, alternate );
	for ( i = 0; i < attack_count; i++ ) {
		float bowSpeed = 0.0f;
		if ( botLaser ) {
			dir = axis[ 0 ];
		} else if ( sharedWeapon == jkx::weapon_t::WP_BLASTER ) {
			float		spread	 = profile.spread;
			const char *npcClass = spawnArgs.GetString( "npc_class" );
			if ( spread != 0.0f && !alternate &&
				 ( !idStr::Icmp( npcClass, "stormtrooper" ) || !idStr::Icmp( npcClass, "swamptrooper" ) ) ) {
				spread += ( 6 - spawnArgs.GetInt( "currentAim" ) ) * 0.25f;
			}
			dir = jk2::BlasterDirection( axis, spread );
		} else if ( sharedWeapon == jkx::weapon_t::WP_CONCUSSION ) {
			dir = jk2::BlasterDirection( axis, 0.7f + ( 6 - spawnArgs.GetInt( "currentAim" ) ) * 0.25f );
		} else if ( sharedWeapon == jkx::weapon_t::WP_SCEPTER ) {
			dir = axis[ 0 ];
		} else if ( sharedWeapon == jkx::weapon_t::WP_NOGHRI_STICK ) {
			dir = jk2::BlasterDirection( axis, 0.5f + ( 6 - spawnArgs.GetInt( "currentAim" ) ) * 0.25f );
		} else if ( jkx::PistolAim( sharedWeapon ) ) {
			const bool	worker = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "impworker" );
			const float spread = jkx::PistolSpreadSP( spawnArgs.GetInt( "currentAim" ), worker,
													  jkx::ActiveRank( *this, jkx::campaignPower_t::Sight ) );
			dir				   = jk2::BlasterDirection( axis, spread );
		} else if ( sharedWeapon == jkx::weapon_t::WP_BOWCASTER ) {
			const float npcSpread = 0.5f + ( 6 - spawnArgs.GetInt( "currentAim" ) ) * 0.25f;
			dir = jkxWeaponFire::BowcasterShot( *this, axis, alternate, i, attack_count, npcSpread, bowSpeed );
		} else if ( sharedWeapon == jkx::weapon_t::WP_REPEATER ) {
			float		spread	 = profile.spread;
			const char *npcClass = spawnArgs.GetString( "npc_class" );
			if ( !alternate && ( !idStr::Icmp( npcClass, "stormtrooper" ) || !idStr::Icmp( npcClass, "swamptrooper" ) ||
								 !idStr::Icmp( npcClass, "shadowtrooper" ) ) ) {
				spread = 0.7f + ( 6 - spawnArgs.GetInt( "currentAim" ) ) * 0.25f;
			}
			dir = alternate ? axis[ 0 ] : jk2::BlasterDirection( axis, spread );
		} else {
			const float angle = idMath::Sin( attack_spread * gameLocal.random.RandomFloat( ) );
			const float spin  = DEG2RAD( 360.0f ) * gameLocal.random.RandomFloat( );
			dir = axis[ 0 ] + axis[ 2 ] * ( angle * idMath::Sin( spin ) ) - axis[ 1 ] * ( angle * idMath::Cos( spin ) );
			dir.Normalize( );
			if ( weaponDefinition != NULL ) {
				dir = jkxWeaponFire::Direction( axis, profile.spread, sharedWeapon == jkx::weapon_t::WP_FLECHETTE,
												attackDict->GetBool( "flechette_grenade" ), i );
			}
		}


		if ( followerShot && DebugActions( ) ) {
			gameLocal.Printf( "FOLLOW_SHOT t=%d actor=%s weapon=%s currentAim=%d direction=(%s)\n", gameLocal.time,
							  GetName( ), attackName, spawnArgs.GetInt( "currentAim" ), dir.ToString( 5 ) );
			for ( int attachment = 0; attachment < attachments.Num( ); ++attachment ) {
				idEntity *model = attachments[ attachment ].ent.GetEntity( );
				if ( model && !model->IsHidden( ) && model->GetBindMaster( ) == this &&
					 !idStr::Icmp( model->spawnArgs.GetString( "muzzle_attack" ), attackName ) ) {
					const idMat3 &basis = model->GetRenderEntity( )->axis;
					gameLocal.Printf( "FOLLOW_MODEL t=%d actor=%s weapon=%s basis=(%s) bolt=(%s) speed=%.2f\n",
									  gameLocal.time, GetName( ), attackName, basis.ToString( 5 ), dir.ToString( 5 ),
									  physicsObj.GetLinearVelocity( ).ToVec2( ).Length( ) );
					break;
				}
			}
		}
		if ( attack_hitscan ) {
			gameLocal.HitScan( *attackDict, shotOrigin, dir, muzzleOrigin, this, false,
							   weaponDefinition != NULL ? profile.power : combat.aggressiveScale );
		} else {
			// launch the projectile
			if ( !projectile.GetEntity( ) ) {
				CreateProjectile( attackDict, shotOrigin, dir );
			}
			lastProjectile = projectile.GetEntity( );
			if ( weaponDefinition != NULL ) {
				jkxWeaponFire::PrepareProjectile( *lastProjectile, sharedWeapon, profile.impactCharge, alternate );
			}
			if ( bowSpeed > 0.0f ) {
				lastProjectile->spawnArgs.SetFloat( "speed", bowSpeed );
			} else if ( lobSpeed > 0 ) {
				lastProjectile->spawnArgs.SetFloat( "speed", lobSpeed );
			}
			lastProjectile->Launch( shotOrigin, dir, pushVelocity, 0.0f,
									weaponDefinition != NULL ? profile.power : combat.aggressiveScale );
			if ( weaponDefinition != NULL ) {
				jkxWeaponFire::FinishProjectile( *lastProjectile, sharedWeapon, held );
			}
			if ( pilotSide && vehicleController.GetVehicle( )->spawnArgs.GetBool( "trace_vehicle" ) ) {
				gameLocal.Printf( "pilotBolt %d %s velocity=%s\n", gameLocal.time, GetName( ),
								  lastProjectile->GetPhysics( )->GetLinearVelocity( ).ToString( 1 ) );
			}
			if ( sharedWeapon == jkx::weapon_t::WP_BOWCASTER && g_debugWeapon.GetBool( ) ) {
				gameLocal.Printf( "NPC_BOW aim=%d alt=%d bolt=%d count=%d origin=(%s) sight=(%s) velocity=(%s)\n",
								  spawnArgs.GetInt( "currentAim" ), alternate, i, attack_count,
								  muzzleOrigin.ToString( 6 ), axis[ 0 ].ToString( 6 ),
								  lastProjectile->GetPhysics( )->GetLinearVelocity( ).ToString( 6 ) );
			}
			if ( !coverFire && sharedWeapon == jkx::weapon_t::WP_ROCKET_LAUNCHER && alternate && target != NULL ) {
				int lockMsec;
				if ( !spawnArgs.GetInt( "attack_rocket_lock_time", "0", lockMsec ) ) {
					lockMsec = gameLocal.time - ( 600 + gameLocal.random.RandomInt( 601 ) );
				}
				jkxWeaponFire::GuideRocket( *lastProjectile, target, lockMsec );
			}


			if ( DebugActions( ) && idStr::Cmp( attackName, "e11" ) == 0 && alternate ) {
				gameLocal.Printf( "%d %s: E-11 alt bolt from (%s) toward (%s)\n", gameLocal.time, GetName( ),
								  muzzleOrigin.ToString( 3 ), dir.ToString( 5 ) );
			}

			// Let the script manage projectiles if need be
			ExecScriptFunction( funcs.launch_projectile, lastProjectile );

			projectile = NULL;
		}
	}

	if ( lastProjectile != NULL || ( attack_hitscan && attack_count > 0 ) ) {
		if ( weaponDefinition != NULL ) {
			if ( coverFire && DebugActions( ) ) {
				gameLocal.Printf( "ST_COVER_FIRE t=%d actor=%s point=(%s) muzzle=(%s) direction=(%s) visible=%d\n",
								  gameLocal.time, GetName( ), coverPoint.ToString( ), muzzleOrigin.ToString( ),
								  dir.ToString( 5 ), int( enemy.fl.visible ) );
			}
			RecordShotSP( sharedWeapon, alternate );
			const bool	dual	  = sharedWeapon == jkx::weapon_t::WP_BLASTER_PISTOL && HasOffhandPistolJK3( );
			const bool	left	  = dual && spawnArgs.GetBool( "nextPistolLeft" );
			const float diversity = gameLocal.random.CRandomFloat( );
			for ( int attachment = 0; attachment < attachments.Num( ); ++attachment ) {
				idEntity *model = attachments[ attachment ].ent.GetEntity( );
				if ( model != NULL && !model->IsHidden( ) && model->spawnArgs.GetBool( "offhand_pistol" ) == left &&
					 idStr::Cmp( model->spawnArgs.GetString( "muzzle_attack" ), attackName ) == 0 ) {
					jkxWeaponFire::ShotShaderParms( *model, diversity );
				}
			}
			// WP_FireBlasterPistol alternates only on release. Keep the flash
			// on the previous hand until the next round actually fires.
			if ( dual ) {
				spawnArgs.SetBool( "nextPistolLeft", !left );
			}
			weaponPresentation.Fired( *this, *weaponDefinition, alternate, muzzleOrigin, muzzleAxis );
			spawnArgs.Set( "weapon_effect_attack", attackName );
			// ShootThink owns E-11 refire, including the alternate burst follow-ups.
			if ( sharedWeapon != jkx::weapon_t::WP_BLASTER || spawnArgs.GetBool( "playerControlled" ) ) {
				spawnArgs.SetInt( va( "weapon_next_%s", attackName ), gameLocal.time + profile.fireTime );
			}
			spawnArgs.SetInt( "weapon_shots", spawnArgs.GetInt( "weapon_shots" ) + 1 );
			if ( jkx::LogEnabled( d_weapon, 2 ) ) {
				gameLocal.Printf( "WEAPON_SHOT actor=%s weapon=%s alt=%d count=%d charge=%d attack=%s\n", GetName( ),
								  jkxWeaponFire::DefinitionName( sharedWeapon ), int( alternate ),
								  profile.numProjectiles, profile.charge, attackDict->GetString( "classname" ) );
			}
		} else {
			const char *fireSound = attackDict->GetString( "snd_attack" );
			const char *altSound  = attackDict->GetString( "snd_attack_alt" );
			if ( altSound[ 0 ] != '\0' && alternate ) {
				fireSound = altSound;
			}
			if ( fireSound[ 0 ] != '\0' ) {
				StartSoundShader( declManager->FindSound( fireSound, false ), SND_CHANNEL_WEAPON, 0, false, NULL );
			}
		}
	}
	lastAttackTime = gameLocal.time;

	// If shooting at another ai entity then kick off an attack reaction
	if ( enemy.ent && enemy.ent->IsType( idAI::GetClassType( ) ) ) {
		static_cast<idAI *>( enemy.ent.GetEntity( ) )->ReactToShotAt( this, muzzleOrigin, axis[ 0 ] );
	}

	return lastProjectile;
}

// NPC_Begin grants the second pistol by class and rank. ChangeWeapon
// subsequently looks at the mounted model, never just the profile name.
void jkxNPC::MountPistolsJK3( ) {
	const bool matching = spawnArgs.GetBool( "matchPlayerWeapon" );
	const bool reborn	= !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "reborn" );
	if ( !reborn || animator.GetJointHandle( "lhang_tag_bone" ) == INVALID_JOINT ) {
		return;
	}
	const char *attack		   = jkxWeaponFire::AttackName( jkx::weapon_t::WP_BLASTER_PISTOL );
	const bool	primaryMounted = EnsureWeaponAttachment( attack );
	if ( !jkx::SecondPistolJK3( reborn, spawnArgs.GetInt( "rank" ), matching, primaryMounted ) ||
		 HasOffhandPistolJK3( ) ) {
		return;
	}
	for ( int i = 0; i < attachments.Num( ); ++i ) {
		idEntity *primary = attachments[ i ].ent.GetEntity( );
		if ( !primary || primary->GetBindMaster( ) != this || !primary->spawnArgs.GetBool( "weapon_attachment" ) ||
			 idStr::Cmp( primary->spawnArgs.GetString( "muzzle_attack" ), attack ) ) {
			continue;
		}
		idDict		args;
		const char *keys[] = { "classname",			 "spawnclass",	  "model",		  "angles",
							   "joint_local_offset", "muzzle_offset", "muzzle_attack" };
		for ( const char *key : keys ) {
			args.Set( key, primary->spawnArgs.GetString( key ) );
		}
		args.Set( "joint", "lhang_tag_bone" );
		args.SetBool( "weapon_attachment", true );
		args.SetBool( "offhand_pistol", true );
		args.SetBool( "remove", true );
		args.SetBool( "noclipmodel", true );
		idEntity *left = NULL;
		if ( gameLocal.SpawnEntityDef( args, &left, false ) && left ) {
			Attach( left );
		}
		return;
	}
}

bool jkxNPC::HasOffhandPistolJK3( ) const {
	for ( int i = 0; i < attachments.Num( ); ++i ) {
		const idEntity *held = attachments[ i ].ent.GetEntity( );
		if ( held && held->GetBindMaster( ) == this && !held->IsHidden( ) &&
			 held->spawnArgs.GetBool( "offhand_pistol" ) ) {
			return true;
		}
	}
	return false;
}

// PM_TorsoAnimation and PM_Footsteps read the equipped weapon, including
// scripted changes. A shared humanoid mesh does not identify its weapon.
const char *jkxNPC::WeaponStandJK3SP( bool busy, bool legs ) const {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 || spawnArgs.GetBool( "weaponHolstered" ) ||
		 !spawnArgs.GetBool( "action_rangedAttack" ) ) {
		return NULL;
	}
	using W			   = jkx::weapon_t;
	const W	   weapon  = jkxWeaponFire::Equipped( *this );
	const bool running = move.fl.moving && move.fl.running;
	switch ( weapon ) {
		case W::WP_BRYAR_PISTOL:
		case W::WP_BLASTER_PISTOL:
			if ( legs ) {
				return "BOTH_STAND3";
			}
			if ( weapon == W::WP_BLASTER_PISTOL && HasOffhandPistolJK3( ) ) {
				return busy ? "dual_ready" : NULL;
			}
			return busy ? "TORSO_WEAPONREADY2" : running ? NULL : "TORSO_WEAPONIDLE2";
		case W::WP_DISRUPTOR:
		case W::WP_TUSKEN_RIFLE:
			return legs ? "BOTH_STAND3" : !busy && running ? NULL : "TORSO_WEAPONREADY3";
		case W::WP_THERMAL:
			return legs ? "BOTH_STAND3" : busy && !move.fl.moving ? "TORSO_WEAPONIDLE10" : NULL;
		case W::WP_BLASTER:
		case W::WP_NOGHRI_STICK:
		case W::WP_DEMP2:
			if ( !legs && !busy && running ) {
				return NULL;
			}
			[[fallthrough]];
		case W::WP_BOWCASTER:
		case W::WP_REPEATER:
		case W::WP_FLECHETTE:
		case W::WP_ROCKET_LAUNCHER:
		case W::WP_CONCUSSION:
			return legs ? "BOTH_STAND3" : busy ? "TORSO_WEAPONREADY3" : "TORSO_WEAPONIDLE3";
		default:
			return NULL;
	}
}

bool jkxNPC::EnsureWeaponAttachment( const char *attackName ) {
	const jkx::weapon_t kind = jkxWeaponFire::FromAttack( attackName );
	if ( kind == jkx::weapon_t::WP_NONE || kind == jkx::weapon_t::WP_SABER ) {
		return false;
	}
	idEntity *selected = NULL;
	idEntity *mount	   = NULL;
	for ( int i = 0; i < attachments.Num( ); ++i ) {
		idEntity *item = attachments[ i ].ent.GetEntity( );
		if ( item == NULL || !item->spawnArgs.GetBool( "weapon_attachment" ) ) {
			continue;
		}
		if ( item->spawnArgs.GetBool( "offhand_pistol" ) ) {
			continue;
		}
		if ( mount == NULL ) {
			mount = item;
		}
		if ( idStr::Cmp( item->spawnArgs.GetString( "muzzle_attack" ), attackName ) == 0 &&
			 !( item->IsHidden( ) && item->EventIsPosted( &EV_Remove ) ) ) {
			selected = item;
		}
	}
	if ( !selected && ( kind == jkx::weapon_t::WP_TUSKEN_STAFF || kind == jkx::weapon_t::WP_NOGHRI_STICK ) ) {
		const char	 *def  = kind == jkx::weapon_t::WP_TUSKEN_STAFF ? "academy_tusken_staff" : "academy_noghri_stick";
		const idDict *args = gameLocal.FindEntityDefDict( def, false );
		if ( !args || animator.GetJointHandle( args->GetString( "joint" ) ) == INVALID_JOINT ) {
			return false;
		}
		selected = gameLocal.SpawnEntityDef( def, NULL );
		if ( !selected ) {
			return false;
		}
		selected->spawnArgs.Set( "muzzle_attack", attackName );
		Attach( selected );
	}
	if ( selected == NULL ) {
		const char *mountName =
			spawnArgs.GetString( "blaster_attachment", spawnArgs.GetString( "def_attach_e11", "e11_held" ) );
		if ( kind == jkx::weapon_t::WP_BLASTER_PISTOL && AcademyBehavior( ) ) {
			mountName = "academy_pistol_held";
		}
		const idDict *binding = mount ? &mount->spawnArgs : gameLocal.FindEntityDefDict( mountName, false );
		if ( !binding || animator.GetJointHandle( binding->GetString( "joint" ) ) == INVALID_JOINT ) {
			return false;
		}
		const idDict *definition = jkxWeaponFire::Definition( kind );
		if ( definition == NULL || definition->GetString( "model_world" )[ 0 ] == '\0' ) {
			return false;
		}
		idDict args;
		args.Set( "classname", "held_weapon" );
		args.Set( "spawnclass", "idAnimatedEntity" );
		args.Set( "model", definition->GetString( "model_world" ) );
		args.Set( "joint", binding->GetString( "joint" ) );
		args.Set( "joint_local_offset", binding->GetString( "joint_local_offset", "0 0 0" ) );
		args.Set( "angles", binding->GetString( "angles" ) );
		args.SetBool( "weapon_attachment", true );
		args.SetBool( "remove", true );
		args.SetBool( "noclipmodel", true );
		args.Set( "muzzle_attack", attackName );
		if ( !gameLocal.SpawnEntityDef( args, &selected, false ) || selected == NULL ) {
			return false;
		}
		idAnimatedEntity   *model  = static_cast<idAnimatedEntity *>( selected );
		idVec3				muzzle = vec3_origin;
		idMat3				axis;
		const jointHandle_t joint =
			model->GetAnimator( )->GetJointHandle( definition->GetString( "joint_world_flash", "tag_flash" ) );
		if ( joint == INVALID_JOINT ||
			 !model->GetAnimator( )->GetJointTransform( joint, gameLocal.time, muzzle, axis ) ) {
			const renderEntity_t *render = model->GetRenderEntity( );
			if ( render->hModel == NULL ) {
				selected->PostEventMS( &EV_Remove, 0 );
				return false;
			}
			const idBounds bounds = render->hModel->Bounds( render );
			if ( bounds.IsCleared( ) ) {
				selected->PostEventMS( &EV_Remove, 0 );
				return false;
			}
			muzzle	 = bounds.GetCenter( );
			muzzle.x = bounds[ 1 ].x;
		}
		selected->spawnArgs.SetVector( "muzzle_offset", muzzle );
		Attach( selected );
		if ( DebugActions( ) && selected->GetBindMaster( ) == this ) {
			gameLocal.Printf( "NPC_WEAPON_MOUNT actor=%s attack=%s model=%s joint=%s\n", GetName( ), attackName,
							  selected->spawnArgs.GetString( "model" ), selected->spawnArgs.GetString( "joint" ) );
		}
	}
	if ( selected == NULL ) {
		return false;
	}
	for ( int i = 0; i < attachments.Num( ); ++i ) {
		idEntity *item = attachments[ i ].ent.GetEntity( );
		if ( item != NULL && item->spawnArgs.GetBool( "weapon_attachment" ) ) {
			if ( item == selected ||
				 ( kind == jkx::weapon_t::WP_BLASTER_PISTOL && item->spawnArgs.GetBool( "offhand_pistol" ) &&
				   !item->EventIsPosted( &EV_Remove ) ) ) {
				item->Show( );
			} else {
				item->Hide( );
			}
		}
	}
	return true;
}

void jkxNPC::UpdateWeaponPresentation( ) {
	if ( health <= 0 || IsHidden( ) || spawnArgs.GetBool( "weapon_none" ) ||
		 jkx::SuppressChargeSP( spawnArgs.GetBool( "no_ranged_fire" ),
								!gameLocal.isMultiplayer && spawnArgs.GetBool( "force_fire" ) ) ) {
		CancelWeaponCharge( );
		weaponPresentation.Clear( );
		return;
	}
	const char *charging = spawnArgs.GetString( "weapon_charge_attack" );
	if ( *charging &&
		 ( ai_disableAttacks.GetBool( ) || jkxWeaponFire::FromAttack( charging ) != jkxWeaponFire::Equipped( *this ) ||
		   ( !spawnArgs.GetBool( "playerControlled" ) && spawnArgs.FindKey( "weapon_charge_alt" ) &&
			 spawnArgs.GetBool( "weapon_charge_alt" ) != UsesAlternateFire( charging ) ) ) ) {
		CancelWeaponCharge( );
		return;
	}
	const char *attack	 = charging[ 0 ] != '\0' ? charging : spawnArgs.GetString( "weapon_effect_attack" );
	if ( attack[ 0 ] == '\0' ) {
		return;
	}
	idVec3 origin;
	idMat3 axis;
	if ( !GetAttachedMuzzle( attack, origin, axis, !charging[ 0 ] ) ) {
		GetMuzzle( INVALID_JOINT, origin, axis );
	}
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2 ) {
		origin -= viewAxis[ 1 ] * spawnArgs.GetInt( "leanofs" );
	}
	weaponPresentation.UpdateMuzzle( origin );
	if ( charging[ 0 ] != '\0' ) {
		const jkx::weapon_t weapon	   = jkxWeaponFire::FromAttack( charging );
		const idDict	   *definition = jkxWeaponFire::Definition( weapon );
		idPlayer		   *viewer	   = gameLocal.GetLocalPlayer( );
		if ( definition != NULL ) {
			weaponPresentation.PresentCharge( *this, weapon, *definition, origin,
											  viewer != NULL ? viewer->GetRenderView( ) : NULL, 0,
											  spawnArgs.GetInt( "weapon_charge_start" ) );
		}
	} else {
		weaponPresentation.ClearChargePresentation( );
	}
}

bool jkxNPC::HasRifleShot( idActor &target, const idVec3 &attachment, idEntity **obstruction, idVec3 *impact ) {
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	const bool			bolt   = weapon == jkx::weapon_t::WP_BLASTER || weapon == jkx::weapon_t::WP_BRYAR_PISTOL;
	const idVec3 muzzle = bolt ? jkxBoltProjectile::TraceSetStart( *this, attachment, weapon, false ) : attachment;
	trace_t trace;
	// NPC_ShotEntity uses SPOT_CHEST and sweeps a four-unit box for the blaster.
	const idPhysics *body  = target.GetPhysics( );
	idVec3			 chest = jk2::ActorHeadSpot( target );
	if ( idStr::Icmp( target.spawnArgs.GetString( "npc_class" ), "atst" ) ) {
		chest += body->GetGravityNormal( ) * ( Max( 0.0f, body->GetBounds( )[ 1 ].z - 24.0f ) * 0.2f );
	}
	if ( weapon == jkx::weapon_t::WP_BLASTER ) {
		gameLocal.TraceBounds( this, trace, muzzle, chest, idBounds( vec3_origin ).Expand( 2.0f ),
							   MASK_SHOT_BOUNDINGBOX, this );
	} else {
		gameLocal.TracePoint( this, trace, muzzle, chest, MASK_SHOT_BOUNDINGBOX, this );
	}
	if ( DebugActions( ) ) {
		const idEntity *first = gameLocal.GetTraceEntity( trace );
		gameLocal.Printf( "RIFLE_LANE actor=%s target=%s muzzle=(%s) chest=(%s) first=%s fraction=%.3f\n", GetName( ),
						  target.GetName( ), muzzle.ToString( ), chest.ToString( ), first ? first->GetName( ) : "none",
						  trace.fraction );
	}
	if ( impact ) {
		*impact = trace.endpos;
	}
	if ( trace.fraction >= 1.0f ) {
		return true;
	}
	idEntity *hit = gameLocal.GetTraceEntity( trace );
	if ( obstruction ) {
		*obstruction = hit;
	}
	if ( hit == &target ) {
		return true;
	}
	if ( hit == NULL || !hit->CanTakeDamage( ) ) {
		return false;
	}
	if ( hit->IsType( idActor::Type ) ) {
		return static_cast<const idActor *>( hit )->team == target.team;
	}
	// NPC_BSST_Attack checks SVF_GLASS_BRUSH on the hit entity. The collision hull
	// can have a different material from the visible glass surface.
	return hit->health > 0 && ( hit->health < 40 || hit->spawnArgs.GetBool( "breakable_glass" ) );
}

bool jkxNPC::GetAttachedMuzzle( const char *attackName, idVec3 &muzzle, idMat3 &axis, bool lastShot ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		return false;
	}
	const bool left = jkxWeaponFire::FromAttack( attackName ) == jkx::weapon_t::WP_BLASTER_PISTOL &&
					  HasOffhandPistolJK3( ) && ( spawnArgs.GetBool( "nextPistolLeft" ) != lastShot );
	for ( int i = 0; i < attachments.Num( ); ++i ) {
		idEntity *weapon = attachments[ i ].ent.GetEntity( );
		if ( weapon == NULL || weapon->IsHidden( ) || weapon->GetBindMaster( ) != this ||
			 weapon->GetBindJoint( ) == INVALID_JOINT || weapon->spawnArgs.GetBool( "offhand_pistol" ) != left ||
			 idStr::Cmp( weapon->spawnArgs.GetString( "muzzle_attack" ), attackName ) != 0 ) {
			continue;
		}
		idVec3 muzzleOffset;
		idVec3 jointOffset;
		idVec3 jointOrigin;
		idMat3 jointAxis;
		if ( !weapon->spawnArgs.GetVector( "muzzle_offset", NULL, muzzleOffset ) ||
			 !weapon->spawnArgs.GetVector( "joint_local_offset", NULL, jointOffset ) ||
			 !weapon->GetMasterPosition( jointOrigin, jointAxis ) ) {
			return false;
		}
		// Recompose from the current hand rather than using the attached
		// entity's cached physics transform from an earlier animation tick.
		const idMat3 weaponAxis = weapon->spawnArgs.GetAngles( "angles" ).ToMat3( ) * jointAxis;
		muzzle = jointOrigin + jointOffset * jointAxis + weapon->spawnArgs.GetVector( "origin" ) * renderEntity.axis +
				 muzzleOffset * weaponAxis;
		axis   = viewAxis * physicsObj.GetGravityAxis( );
		return true;
	}
	return false;
}

bool jkxNPC::WeaponPausedSP( ) {
	if ( jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ) {
		return false;
	}
	const int now = gameLocal.time;
	if ( jkx::DrainBlocksTriggerSP( AcademyBehavior( ), now, spawnArgs.GetInt( "force_drain_grabbed" ),
									spawnArgs.GetInt( "force_drain_until" ),
									spawnArgs.GetInt( "force_drain_target" ) != 0 ) ) {
		return true;
	}
	const idAnimBlend &legs = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	if ( jk2::InKnockdown( legs, now ) ) {
		return true;
	}
	const char *clip = legs.AnimFullName( );
	const bool	held = !idStr::Icmp( spawnArgs.GetString( "anim_hold_legs_clip" ), clip ) &&
					   jkx::AnimationHoldActive( now, jkx::ReadAnimationHold( spawnArgs ).lower );
	return ( held || legs.GetEndTime( ) > now ) &&
		   ( !idStr::Icmp( clip, "BOTH_ROLL_F" ) || !idStr::Icmp( clip, "BOTH_ROLL_B" ) ||
			 !idStr::Icmp( clip, "BOTH_ROLL_L" ) || !idStr::Icmp( clip, "BOTH_ROLL_R" ) );
}

bool jkxNPC::BeginWeaponCharge( const char *attackName, bool alternate ) {
	const jkx::weapon_t weapon = jkxWeaponFire::FromAttack( attackName );
	if ( health <= 0 || IsHidden( ) || ai_disableAttacks.GetBool( ) || spawnArgs.GetBool( "weapon_none" ) ||
		 jkx::SuppressChargeSP( spawnArgs.GetBool( "no_ranged_fire" ), spawnArgs.GetBool( "force_fire" ) ) ||
		 spawnArgs.FindKey( "weapon_charge_attack" ) ||
		 gameLocal.time < spawnArgs.GetInt( va( "weapon_next_%s", attackName ) ) ) {
		return false;
	}
	if ( NPCShotAmmo( *this, weapon, IsInVehicle( ), aifl.scripted ) == 0 ) {
		spawnArgs.SetInt( va( "weapon_next_%s", attackName ), gameLocal.time + 500 );
		return false;
	}
	if ( weapon == jkx::weapon_t::WP_THERMAL && !spawnArgs.GetBool( "playerControlled" ) ) {
		// The NPC fire delay starts with an interruptible throwing pose.
		const int clip = animator.GetAnim( "BOTH_ATTACK10" );
		if ( !clip || jkx::TimedLockedChannelJK3( *this, ANIMCHANNEL_TORSO ) ) {
			return false;
		}
		torsoAnim.PlayAnim( clip );
	}
	EnsureWeaponAttachment( attackName );
	spawnArgs.Set( "weapon_charge_attack", attackName );
	spawnArgs.SetInt( "weapon_charge_start", gameLocal.time );
	spawnArgs.SetBool( "weapon_charge_alt", alternate );
	spawnArgs.SetBool( "weapon_charge_forced", spawnArgs.GetBool( "force_fire" ) );
	const idDict *definition = jkxWeaponFire::Definition( weapon );
	if ( definition && jkx::NPCChargeSound( alternate ) ) {
		const char *cue = definition->GetString( "snd_charge" );
		if ( *cue ) {
			StartSoundShader( declManager->FindSound( cue, false ), SND_CHANNEL_WEAPON, 0, false, NULL );
			spawnArgs.SetBool( "weapon_charge_sound", true );
		}
	}
	return true;
}

void jkxNPC::ControlWeapon( const idAngles &angles, const usercmd_t &cmd ) {
	const jkx::weapon_t weapon	 = jkxWeaponFire::Equipped( *this );
	const bool			charging = spawnArgs.FindKey( "weapon_charge_attack" ) != NULL;
	if ( health <= 0 || IsHidden( ) || ai_disableAttacks.GetBool( ) || spawnArgs.GetBool( "no_ranged_fire" ) ||
		 weapon == jkx::weapon_t::WP_NONE ||
		 ( charging && jkxWeaponFire::FromAttack( spawnArgs.GetString( "weapon_charge_attack" ) ) != weapon ) ) {
		CancelWeaponCharge( );
		return;
	}
	const bool firing = ( cmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ) ) != 0;
	if ( !firing && !charging ) {
		return;
	}
	spawnArgs.SetAngles( "controlledAim", angles );
	const char *attackName = jkxWeaponFire::AttackName( weapon );
	const bool	alt		   = ( cmd.buttons & BUTTON_ZOOM ) != 0;
	const bool	hold	   = firing && jkx::ControlChargesSP( weapon, alt, jkxWeaponFire::Charges( weapon, alt ) );
	if ( charging ) {
		const bool previousAlt = spawnArgs.GetBool( "weapon_charge_alt" );
		const bool throwing	   = spawnArgs.FindKey( "controlledThrowTime" ) != NULL;
		if ( !throwing && hold ) {
			if ( previousAlt != alt ) {
				CancelWeaponCharge( );
				BeginWeaponCharge( attackName, alt );
			}
			return;
		}
		const int delay = jkx::ControlledThrowDelaySP( AcademyBehavior( ), weapon );
		if ( delay && !throwing ) {
			const int clip = animator.GetAnim( "BOTH_THERMAL_THROW" );
			if ( clip ) {
				const char *stance = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
				if ( jkx::StandingAnim( stance, true ) || !idStr::Icmp( stance, "BOTH_THERMAL_READY" ) ) {
					animator.PlayAnim( ANIMCHANNEL_LEGS, clip, gameLocal.time, 0 );
				}
				torsoAnim.PlayAnim( clip );
			}
			spawnArgs.SetInt( "controlledThrowTime", gameLocal.time + delay );
			return;
		}
		if ( throwing && spawnArgs.GetInt( "controlledThrowTime" ) > gameLocal.time ) {
			return;
		}
		const int duration = gameLocal.time - spawnArgs.GetInt( "weapon_charge_start" );
		CancelWeaponCharge( );
		spawnArgs.SetInt( "weapon_charge_duration", duration );
		spawnArgs.SetBool( "controlledAlt", previousAlt );
	} else if ( hold ) {
		BeginWeaponCharge( attackName, alt );
		return;
	} else {
		spawnArgs.SetBool( "controlledAlt", alt );
	}
	Attack( attackName, INVALID_JOINT, NULL, vec3_origin );
	spawnArgs.Delete( "controlledAlt" );
	spawnArgs.Delete( "weapon_charge_duration" );
}

void jkxNPC::Event_Attack( const char *attackName, const char *jointName ) {
	if ( spawnArgs.GetBool( "playerControlled" ) ) {
		return;
	}
	if ( gameLocal.world != NULL && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET ) {
		if ( idStr::Cmp( attackName, "weapon" ) == 0 ) {
			attackName = spawnArgs.GetString( "weapon_attack" );
			if ( attackName[ 0 ] == '\0' ) {
				attackName = spawnArgs.GetString( "def_attack_bryar" )[ 0 ] != '\0' ? "bryar" : "e11";
			}
		} else if ( jkxWeaponFire::FromAttack( attackName ) != jkx::weapon_t::WP_NONE ) {
			if ( idStr::Cmp( spawnArgs.GetString( "weapon_attack" ), attackName ) != 0 ) {
				ChangeWeaponSP( attackName );
			} else if ( spawnArgs.GetString( "weapon_charge_attack" )[ 0 ] != '\0' &&
						idStr::Cmp( spawnArgs.GetString( "weapon_charge_attack" ), attackName ) != 0 ) {
				CancelWeaponCharge( );
			}
		}
	}
	// WeaponThink cannot request another shot through a raised shield.
	if ( ( AcademyBehavior( ) && spawnArgs.GetBool( "bubbleShield" ) ) ||
		 ( spawnArgs.GetBool( "force_fire_action" ) && !spawnArgs.GetBool( "force_fire" ) ) ) {
		return;
	}
	const jkx::weapon_t weapon	   = gameLocal.world != NULL && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET
										 ? jkxWeaponFire::FromAttack( attackName )
										 : jkx::weapon_t::WP_NONE;
	const bool			releasing  = spawnArgs.GetBool( "weapon_charge_releasing" );
	if ( weapon != jkx::weapon_t::WP_NONE &&
		 ( WeaponPausedSP( ) || ( !releasing && gameLocal.time < spawnArgs.GetInt( "shotTime" ) ) ) ) {
		return;
	}
	const bool alternate  = UsesAlternateFire( attackName );
	int					chargeTime = spawnArgs.GetInt( va( "attack_%s_charge_time", attackName ) );
	const bool			thermal	   = weapon == jkx::weapon_t::WP_THERMAL;
	if ( thermal ) {
		chargeTime = jkx::ThermalDelaySP( gameLocal.time, spawnArgs.GetInt( "attackDebounceTime" ), chargeTime );
	}
	const bool botLaser = weapon == jkx::weapon_t::WP_BOT_LASER;
	if ( botLaser ) {
		// Apply the windup to an ordinary weapon command only. The probe's
		// own FireBlaster and direct cinematic FireWeapon bypass ShootThink.
		chargeTime = gameLocal.time >= spawnArgs.GetInt( "attackDebounceTime" ) ? 500 : 0;
	}
	if ( ( botLaser || jkxWeaponFire::Charges( weapon, alternate ) ) && chargeTime > 0 && !releasing ) {
		if ( !BeginWeaponCharge( attackName, alternate ) ) {
			return;
		}
		PostEventMS( &AI_WeaponChargeFire, idMath::ClampInt( 1, 5000, chargeTime ), attackName, jointName,
					 enemy.ent != NULL ? gameLocal.GetSpawnId( enemy.ent.GetEntity( ) ) : -1 );
		return;
	}
	const bool authoredFire = spawnArgs.GetBool( "force_fire" );
	const bool altE11		= alternate && idStr::Cmp( attackName, "e11" ) == 0;
	idEntity  *target		= authoredFire && altE11 ? NULL : enemy.ent.GetEntity( );
	if ( authoredFire && altE11 && ProtectedOpponent( enemy.ent ) ) {
		return;
	}
	if ( altE11 && ( gameLocal.time < spawnArgs.GetInt( "authored_e11_next" ) ||
					 ( !authoredFire && ( target == NULL || target->health <= 0 ) ) ) ) {
		return;
	}
	if ( !Attack( attackName, animator.GetJointHandle( jointName ), target ) || !altE11 ||
		 spawnArgs.FindKey( "burstSpacing" ) ) {
		return;
	}

	// JK2 ShootThink starts a three-count burst on the opening attack.
	static const int followUpShots = 3;
	// A canceled burst can leave fewer than three pending shots. This new
	// animation owns an entire burst and its own recovery deadline.
	spawnArgs.SetInt( "burstCount", followUpShots );
	spawnArgs.SetInt( "shotTime", gameLocal.time );
	const int		 shotSpacing   = npcDecisionMsec;
	static const int recovery[]	   = { 1500, 1000, 500 };
	const int		 skill		   = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	for ( int shot = 1; shot <= followUpShots; ++shot ) {
		if ( authoredFire ) {
			PostEventMS( &AI_ScriptedE11Shot, shot * shotSpacing, jointName );
		} else {
			PostEventMS( &AI_CombatE11Shot, shot * shotSpacing, jointName, gameLocal.GetSpawnId( target ) );
		}
	}
	spawnArgs.SetInt( "authored_e11_next", gameLocal.time + followUpShots * shotSpacing + recovery[ skill ] );
}

void jkxNPC::CancelScriptedShots( ) {
	CancelEvents( &AI_ScriptedE11Shot );
}

void jkxNPC::CancelWeaponCharge( ) {
	if ( spawnArgs.GetBool( "weapon_charge_sound" ) ) {
		StopSound( SND_CHANNEL_WEAPON, false );
	} else if ( spawnArgs.FindKey( "weapon_charge_attack" ) && !spawnArgs.FindKey( "weapon_charge_alt" ) ) {
		// Charges already in flight in older saves used the item channel.
		StopSound( SND_CHANNEL_ITEM, false );
	}
	spawnArgs.Delete( "weapon_charge_attack" );
	spawnArgs.Delete( "weapon_charge_sound" );
	spawnArgs.Delete( "weapon_charge_alt" );
	spawnArgs.Delete( "weapon_charge_start" );
	spawnArgs.Delete( "weapon_charge_forced" );
	spawnArgs.Delete( "controlledThrowTime" );
	CancelEvents( &AI_WeaponChargeFire );
	weaponPresentation.ClearChargePresentation( );
}

void jkxNPC::Event_WeaponChargeFire( const char *attackName, const char *jointName, int targetSpawnId ) {
	const bool current = idStr::Cmp( attackName, spawnArgs.GetString( "weapon_charge_attack" ) ) == 0;
	if ( !current ) {
		return;
	}
	idEntity *target = enemy.ent.GetEntity( );
	const bool forced	 = spawnArgs.GetBool( "force_fire" );
	const bool alternate = UsesAlternateFire( attackName );
	if ( health <= 0 || IsHidden( ) || ai_disableAttacks.GetBool( ) || spawnArgs.GetBool( "weapon_none" ) ||
		 jkx::SuppressChargeSP( spawnArgs.GetBool( "no_ranged_fire" ), forced ) ||
		 spawnArgs.GetBool( "playerControlled" ) ||
		 jkxWeaponFire::Equipped( *this ) != jkxWeaponFire::FromAttack( attackName ) ||
		 spawnArgs.GetBool( "weapon_charge_alt", alternate ? "1" : "0" ) != alternate ||
		 !jkx::NPCChargeValid( spawnArgs.GetBool( "weapon_charge_forced", forced ? "1" : "0" ), forced, targetSpawnId,
							   target ? gameLocal.GetSpawnId( target ) : -1, target && target->health > 0 ) ) {
		CancelWeaponCharge( );
		return;
	}
	if ( WeaponPausedSP( ) ) {
		PostEventMS( &AI_WeaponChargeFire, Max( 1, gameLocal.msec ), attackName, jointName, targetSpawnId );
		return;
	}
	// NPC_ApplyWeaponFireDelay winds up the NPC's arm independently of
	// the charge time used for projectile speed.
	const int duration = jkxWeaponFire::FromAttack( attackName ) == jkx::weapon_t::WP_THERMAL
							 ? spawnArgs.GetInt( "attack_thermal_charge_time" )
							 : Max( 0, gameLocal.time - spawnArgs.GetInt( "weapon_charge_start" ) );
	CancelWeaponCharge( );
	// PM_Weapon discards the delayed thermal if another pose took over.
	if ( jkxWeaponFire::FromAttack( attackName ) == jkx::weapon_t::WP_THERMAL &&
		 !jkx::PrimedThermalSP( jkxWeaponFire::Equipped( *this ), animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ),
								animator.GetAnim( "BOTH_ATTACK10" ) ) ) {
		return;
	}
	spawnArgs.SetInt( "weapon_charge_duration", duration );
	spawnArgs.SetBool( "weapon_charge_releasing", true );
	Event_Attack( attackName, jointName );
	spawnArgs.Delete( "weapon_charge_releasing" );
	spawnArgs.Delete( "weapon_charge_duration" );
}

void jkxNPC::Event_ScriptedE11Shot( const char *jointName ) {
	if ( health <= 0 || ( AcademyBehavior( ) && spawnArgs.GetBool( "bubbleShield" ) ) || WeaponPausedSP( ) ||
		 ( spawnArgs.GetString( "weapon_attack" )[ 0 ] != '\0' &&
		   idStr::Cmp( spawnArgs.GetString( "weapon_attack" ), "e11" ) != 0 ) ||
		 ai_disableAttacks.GetBool( ) || !spawnArgs.GetBool( "force_fire" ) || !UsesAlternateFire( "e11" ) ||
		 spawnArgs.GetBool( "weapon_none" ) ) {
		return;
	}
	// Each scheduled follow-up represents another ShootThink command.
	if ( !ProtectedOpponent( enemy.ent ) ) {
		CheckAttackScript( );
		Attack( "e11", animator.GetJointHandle( jointName ), NULL );
	}
}

void jkxNPC::Event_CombatE11Shot( const char *jointName, int targetSpawnId ) {
	if ( spawnArgs.GetBool( "playerControlled" ) ) {
		return;
	}
	idEntity *target = enemy.ent.GetEntity( );
	if ( health <= 0 || ( AcademyBehavior( ) && spawnArgs.GetBool( "bubbleShield" ) ) || WeaponPausedSP( ) ||
		 ( spawnArgs.GetString( "weapon_attack" )[ 0 ] != '\0' &&
		   idStr::Cmp( spawnArgs.GetString( "weapon_attack" ), "e11" ) != 0 ) ||
		 ai_disableAttacks.GetBool( ) || spawnArgs.GetBool( "force_fire" ) || !UsesAlternateFire( "e11" ) ||
		 target == NULL || target->health <= 0 || ( !enemy.fl.visible && !spawnArgs.FindKey( "coverFirePoint" ) ) ||
		 gameLocal.GetSpawnId( target ) != targetSpawnId || spawnArgs.GetBool( "no_ranged_fire" ) ||
		 spawnArgs.GetBool( "weapon_none" ) || ProtectedOpponent( target ) ) {
		CancelEvents( &AI_CombatE11Shot );
		return;
	}
	if ( !AcademyBehavior( ) || idStr::Icmp( spawnArgs.GetString( "npc_class" ), "bobafett" ) ) {
		CheckAttackScript( );
	}
	if ( !Attack( "e11", animator.GetJointHandle( jointName ), target ) ) {
		CancelEvents( &AI_CombatE11Shot );
	}
}

// AI_Default delegates an armed, unescorted fight to NPC_BSST_Attack.
bool jkxNPC::CanAimInfantryWeapon( ) const {
	const idEntity *target = GetEnemy( );
	if ( !target || target->health <= 0 || spawnArgs.GetBool( "weapon_none" ) ||
		 spawnArgs.GetBool( "no_ranged_fire" ) || ProtectedOpponent( target ) ||
		 !jkx::TimerDone( spawnArgs, "attackDelay", gameLocal.time ) ) {
		return false;
	}
	return InInfantryFiringCone( );
}

bool jkxNPC::InInfantryFiringCone( ) const {
	idVec3		direction = enemy.lastKnownPosition - physicsObj.GetOrigin( );
	const float distance  = direction.Normalize( );
	return jk2::InTrooperFiringCone( distance * distance, direction * viewAxis[ 0 ] );
}

// Raven's NPC_BSEmplaced explains the risk here. Even a clear shot can hit the
// other duelist after a saber deflection.
// NPC_BSST_Attack applies the same precaution to mobile infantry.
bool jkxNPC::EnemyInSaberDuel( ) const {
	const idEntity *target = GetEnemy( );
	if ( !target || jkxWeaponFire::Equipped( *target ) != jkx::weapon_t::WP_SABER ) {
		return false;
	}
	const idEntity *opponent = NULL;
	if ( target->IsType( idAI::Type ) ) {
		opponent = static_cast<const idAI *>( target )->GetEnemy( );
	} else if ( target->IsType( idPlayer::Type ) ) {
		opponent = PlayerOpponent( *static_cast<const idPlayer *>( target ) );
	}
	return opponent && jkxWeaponFire::Equipped( *opponent ) == jkx::weapon_t::WP_SABER;
}

idVec3 jkxNPC::InfantryMuzzle( const char *attackName ) {
	idVec3 muzzle;
	idMat3 axis;
	if ( !GetAttachedMuzzle( attackName, muzzle, axis ) ) {
		GetMuzzle( INVALID_JOINT, muzzle, axis );
	}
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2 ) {
		muzzle -= viewAxis[ 1 ] * spawnArgs.GetInt( "leanofs" );
	}
	return muzzle;
}

bool jkxNPC::InfantryShotAvailable( idActor &target ) {
	if ( !CanAimInfantryWeapon( ) ) {
		return false;
	}
	const char *attackName =
		spawnArgs.GetString( "weapon_attack", spawnArgs.FindKey( "def_attack_bryar" ) ? "bryar" : "e11" );
	const idVec3  muzzle  = InfantryMuzzle( attackName );
	idEntity	 *blocker = NULL;
	idVec3		  impact  = vec3_origin;
	const bool	  clear	  = enemy.fl.visible && HasRifleShot( target, muzzle, &blocker, &impact );
	jk2::squad_t *group	  = jk2::CombatSquad( *this );
	if ( clear ) {
		spawnArgs.SetInt( "clearShotEnemy", gameLocal.GetSpawnId( &target ) );
		spawnArgs.SetVector( "clearShotPosition", target.GetPhysics( )->GetOrigin( ) );
	} else if ( group && enemy.fl.visible ) {
		const int				 now	 = gameLocal.time;
		const int				 until	 = Max( spawnArgs.GetInt( "roamTime" ), spawnArgs.GetInt( "stick" ) );
		const bool				 buddy	 = blocker && group->members.FindIndex( gameLocal.GetSpawnId( blocker ) ) >= 0;
		const jk2::blockedShot_t request = jk2::ResolveBlockedShot(
			!jkx::TimerDone( spawnArgs, "duck", now ), !jkx::TimerDone( spawnArgs, "stand", now ), buddy,
			buddy && !jkx::TimerDone( blocker->spawnArgs, "duck", now ),
			buddy && !jkx::TimerDone( blocker->spawnArgs, "stand", now ) );
		// Raven's ST_ResolveBlockedShot keeps the blocker low only while the shooter
		// intends to stay here. Both timers are absolute deadlines.
		if ( request == jk2::blockedShot_t::DUCK_SQUADMATE ) {
			blocker->spawnArgs.SetInt( "duck", until );
		} else if ( request == jk2::blockedShot_t::STAND ) {
			spawnArgs.SetInt( "stand", until );
		} else {
			spawnArgs.Delete( "roamTime" );
			spawnArgs.Delete( "stick" );
			spawnArgs.Delete( "duck" );
		}
	}
	if ( EnemyInSaberDuel( ) ) {
		return false;
	}
	if ( clear || !group ||
		 ( blocker && blocker->IsType( idActor::Type ) && static_cast<idActor *>( blocker )->team == team ) ) {
		return clear;
	}
	return RequestCoverFire( *group, muzzle, attackName, impact );
}

// ST_CheckFireState permits a stationary trooper to cover a moving squadmate.
bool jkxNPC::RequestCoverFire( const jk2::squad_t &group, const idVec3 &muzzle, const char *attackName,
							   idVec3 impact ) {
	const int state		 = spawnArgs.GetInt( "squadState" );
	const int retreat	 = static_cast<int>( jk2::squadState_t::RETREAT );
	const int transition = static_cast<int>( jk2::squadState_t::TRANSITION );
	const int scout		 = static_cast<int>( jk2::squadState_t::SCOUT );
	const int lastSeen	 = Max( enemy.lastVisibleTime, spawnArgs.GetInt( "enemyInPVSTime" ) );
	if ( state == retreat || state == transition || state == scout || physicsObj.GetLinearVelocity( ) != vec3_origin ||
		 !( group.stateCounts[ retreat ] || group.stateCounts[ transition ] || group.stateCounts[ scout ] ) ||
		 spawnArgs.GetInt( "clearShotEnemy" ) != gameLocal.GetSpawnId( enemy.ent.GetEntity( ) ) ||
		 !jk2::CoverFireRecent( gameLocal.time, lastSeen, group.lastSeenEnemyTime ) ||
		 jk2::RandomInteger( gameLocal.random, 11 ) ) {
		return false;
	}
	const idVec3 point = spawnArgs.GetVector( "clearShotPosition" );
	if ( !enemy.fl.visible ) {
		trace_t trace;
		gameLocal.TracePoint( this, trace, muzzle, muzzle + viewAxis[ 0 ] * 8192.0f, MASK_SHOT_BOUNDINGBOX, this );
		idEntity *hit = gameLocal.GetTraceEntity( trace );
		if ( hit && hit->IsType( idActor::Type ) && static_cast<idActor *>( hit )->team == team ) {
			return false;
		}
		impact = trace.endpos;
	}
	const int age = gameLocal.time - Min( lastSeen, group.lastSeenEnemyTime );
	if ( !jk2::CoverFireImpact( jkxWeaponFire::FromAttack( attackName ), UsesAlternateFire( attackName ), age,
								( impact - muzzle ).LengthSqr( ), ( impact - point ).LengthSqr( ) ) ) {
		return false;
	}
	spawnArgs.SetVector( "coverFirePoint", point );
	spawnArgs.SetInt( "coverFireSightTime", gameLocal.time - age );
	spawnArgs.SetInt( "coverFireEnemy", gameLocal.GetSpawnId( enemy.ent.GetEntity( ) ) );
	TurnToward( point );
	return true;
}

bool jkxNPC::CheckAction_RangedAttack( rvAIAction *action, int animNum ) {
	if ( action == &actionRangedAttack && team == AITEAM_MARINE && !aifl.scripted &&
		 !spawnArgs.GetBool( "force_fire" ) && UsesDefaultBehavior( ) && enemy.ent &&
		 enemy.ent->IsType( idActor::Type ) ) {
		idActor *opponent = static_cast<idActor *>( enemy.ent.GetEntity( ) );
		return !ProtectedOpponent( opponent ) && InfantryShotAvailable( *opponent );
	}
	if ( action == &actionRangedAttack && spawnArgs.GetBool( "weapon_none" ) ) {
		return false;
	}
	idVec3	   facing;
	const bool tracking = action == &actionRangedAttack && GetFollowerAim( facing );
	if ( !enemy.ent || !( tracking ? spawnArgs.GetBool( "followEnemyInFov" ) : enemy.fl.inFov ) ||
		 ProtectedOpponent( enemy.ent ) ) {
		return false;
	}

	if ( action == &actionRangedAttack && FollowingLeader( ) ) {
		const idVec3 direction = enemy.ent->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( );
		if ( !tracking ) {
			facing = viewAxis[ 0 ];
		}
		const float yaw = idMath::Fabs( idMath::AngleDelta( facing.ToYaw( ), direction.ToYaw( ) ) );
		// NPC_BSFollowLeader tests yaw against both authored FOV values.
		if ( yaw >= spawnArgs.GetFloat( "fov", "180" ) * 0.2f || yaw >= spawnArgs.GetFloat( "vfov", "120" ) * 0.25f ) {
			return false;
		}
		if ( enemy.ent->IsType( idActor::Type ) && !spawnArgs.GetBool( "force_fire" ) ) {
			if ( tracking ) {
				return spawnArgs.GetBool( "followEnemyShootable" );
			}
			const idVec3 muzzle = InfantryMuzzle( spawnArgs.GetString( "weapon_attack", "e11" ) );
			return CanShootAt( *static_cast<idActor *>( enemy.ent.GetEntity( ) ), muzzle );
		}
	}
	if ( action == &actionRangedAttack && enemy.ent->IsType( idActor::Type ) &&
		 spawnArgs.GetBool( "crouch_weapon_spine" ) && !spawnArgs.GetBool( "force_fire" ) ) {
		const idVec3 muzzle = InfantryMuzzle( "e11" );
		if ( !HasRifleShot( *static_cast<idActor *>( enemy.ent.GetEntity( ) ), muzzle ) ) {
			return false;
		}
	}
	return idAI::CheckAction_RangedAttack( action, animNum );
}

void jkxNPC::ClearWeaponPresentation( ) {
	weaponPresentation.Clear( );
	CancelWeaponCharge( );
}

#include "Attack.inl"

// NPC_MaxDistSquaredForWeapon gives the authored shooting distance priority.
float jkxNPC::RangedWeaponDistance( ) const {
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	float				blade  = 0;
	if ( weapon == jkx::weapon_t::WP_SABER ) {
		if ( gameLocal.isMultiplayer ) {
			blade = spawnArgs.GetFloat( "saberLengthMax" );
		} else if ( IsType( jkxJedi::Type ) ) {
			blade = static_cast<const jkxJedi *>( this )->CurrentBladeLength( );
		}
	}
	const bool alternate =
		weapon == jkx::weapon_t::WP_DISRUPTOR ? UsesAlternateFire( "disruptor" ) : spawnArgs.GetBool( "alt_fire" );
	return jkx::NPCWeaponRange( weapon, AcademyBehavior( ), alternate, spawnArgs.GetFloat( "shootDistance" ), blade,
								physicsObj.GetBounds( )[ 1 ].x );
}

// NPC_BSAdvanceFight refreshes the capture destination without issuing a travel command.
void jkxNPC::UpdateAdvanceFight( ) {
	idEntityPtr<idEntity> capture;
	capture.SetSpawnId( spawnArgs.GetInt( "captureGoal" ) );
	if ( capture.GetEntity( ) ) {
		move.moveDest = capture.GetEntity( )->GetPhysics( )->GetOrigin( );
		move.range	  = 16.0f;
		spawnArgs.SetInt( "goalTime", gameLocal.time + 100000 );
	}
	// NPC_BSAdvanceFight has no BSRun call. An empty movement command
	// completes TID_BSTATE even if captureGoal was never assigned.
	spawnArgs.Delete( "advanceFightPending" );
	const bool arena = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK3MP;
	if ( arena ) {
		CheckClassicEnemyJK3MP( );
	} else if ( !enemy.ent ) {
		CheckForEnemy( true, false );
	}
	if ( aifl.action || spawnArgs.GetBool( "weapon_none" ) || spawnArgs.GetBool( "no_ranged_fire" ) ) {
		return;
	}
	idEntity *target = enemy.ent;
	if ( !target || !target->IsType( idActor::Type ) || target->health <= 0 ||
		 ( !arena && ProtectedOpponent( target ) ) ) {
		return;
	}
	idActor		  &opponent = *static_cast<idActor *>( target );
	idVec3		   muzzle;
	idMat3		   axis;
	if ( arena ) {
		muzzle = jkxWeaponFire::CalcMuzzlePointMP( jkxWeaponFire::Equipped( *this ), true, jk2::ActorHeadSpot( *this ),
												   viewAxis );
	} else if ( !GetAttachedMuzzle( spawnArgs.GetString( "weapon_attack", "e11" ), muzzle, axis ) ) {
		muzzle = GetEyePosition( );
	}
	const idBounds &bounds = target->GetPhysics( )->GetAbsBounds( );
	// Both titles measure the standing origin 24 units above the hull bottom.
	idVec3 localMax = target->GetPhysics( )->GetBounds( )[ 1 ];
	localMax.z -= 24.0f;
	const idVec3 center	  = bounds[ 0 ] + localMax * 0.5f;
	const float	 distance = ( center - muzzle ).Length( );
	if ( distance > RangedWeaponDistance( ) ) {
		return;
	}
	TurnToward( center );
	idVec3 aimPoint = center;
	float scale = 1.0f;
	if ( arena ? jk2::ActorInFOV( *this, opponent, viewAxis[ 0 ], spawnArgs.GetFloat( "hfov", "90" ),
								  spawnArgs.GetFloat( "vfov", "60" ) )
			   : enemy.fl.inFov ) {
		const idVec3 head	 = opponent.GetEyePosition( );
		// Raven's NPC_BSAdvanceFight tries the head when cover blocks the center shot.
		// Check the firing lane for allies before considering suppressive fire.
		const idVec3 spots[] = { center, head };
		trace_t		 trace;
		idActor		*hitActor = NULL;
		bool		 deadOn	  = false;
		for ( int i = 0; i < 2; ++i ) {
			gameLocal.TracePoint( this, trace, muzzle, spots[ i ], MASK_SHOT_BOUNDINGBOX, this );
			idEntity *hit = gameLocal.GetTraceEntity( trace );
			hitActor	  = hit && hit->IsType( idActor::Type ) ? static_cast<idActor *>( hit ) : NULL;
			deadOn = hitActor &&
					 ( arena ? hitActor == target || jkx::ArenaNPCSide( *this, true ) == jkx::ArenaNPCSide( *hitActor )
							 : hitActor->team == opponent.team );
			if ( deadOn ) {
				break;
			}
			if ( i == 0 ) {
				scale *= 0.75f;
			}
		}
		aimPoint = trace.endpos;
		if ( !deadOn ) {
			if ( hitActor &&
				 ( arena ? jkx::ArenaNPCSide( *hitActor ) == jkx::ArenaNPCSide( *this ) : hitActor->team == team ) ) {
				return;
			}
			scale *= 0.5f;
			idAngles aim		   = viewAxis[ 0 ].ToAngles( );
			aim.pitch			   = ( trace.endpos - muzzle ).ToAngles( ).pitch;
			const idVec3 projected = muzzle + distance * aim.ToForward( );
			float		 miss	   = ( projected - center ).Length( );
			if ( miss > gameLocal.random.RandomFloat( ) * 64.0f ) {
				scale *= 0.75f;
				miss = ( projected - head ).Length( );
				if ( miss > gameLocal.random.RandomFloat( ) * 64.0f ) {
					return;
				}
			}
			scale *= ( 65.0f - miss ) / 64.0f;
		}
	}
	if ( jkx::NPCCheckAttack( spawnArgs.GetFloat( "aggression", "3" ), scale, gameLocal.random.RandomFloat( ),
							  gameLocal.time, spawnArgs.GetInt( "shotTime" ) ) ) {
		if ( arena ) {
			OrderFireJK3MP( opponent, muzzle, aimPoint );
		} else {
			PerformAction( &actionRangedAttack, NULL, &actionTimerRangedAttack );
		}
	}
}

bool jkxNPC::CinematicDirectFire( ) const {
	return CinematicOrder( ) && AcademyBehavior( ) && spawnArgs.GetBool( "fire_weapon_no_anim" );
}

void jkxNPC::UpdateCinematicFire( ) {
	if ( !aifl.action && spawnArgs.GetBool( "force_fire" ) ) {
		PerformAction( &actionRangedAttack, NULL, &actionTimerRangedAttack );
	}
	// Raven's NPC_BSCinematic checks both flags independently. Arm the timer
	// before firing so a second goal update cannot repeat the shot this tick.
	if ( !CinematicDirectFire( ) || spawnArgs.GetBool( "weapon_none" ) ||
		 !jkx::TimerDone( spawnArgs, "NoAnimFireDelay", gameLocal.time ) ) {
		return;
	}
	const char		   *attackName	 = spawnArgs.GetString( "weapon_attack" );
	const jkx::weapon_t weapon		 = jkxWeaponFire::FromAttack( attackName );
	const int			skill		 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const bool			single		 = spawnArgs.FindKey( "burstSpacing" ) != NULL;
	const int burstSpacing = single
								 ? spawnArgs.GetInt( "burstSpacing" )
								 : jkx::ShotSpacingSP( weapon, true, UsesAlternateFire( attackName ), skill,
													   !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "saboteur" ),
													   HasOffhandPistolJK3( ) );
	if ( single || burstSpacing > 0 ) {
		const int jitter = weapon == jkx::weapon_t::WP_BOT_LASER ? 0 : DecisionDelay( -100, 100 );
		spawnArgs.SetInt( "NoAnimFireDelay",
						  gameLocal.time + jkx::NPCDebounceSP( weapon, true, burstSpacing, skill, jitter ) );
		Attack( attackName, INVALID_JOINT, NULL );
	}
}

void jkxNPC::UpdateNavGoalCombat( ) {
	if ( CinematicOrder( ) || ForcedMarch( ) ) {
		UpdateCinematicFire( );
		return;
	}
	// UpdateGoal releases a completed or removed goal before it can
	// request a new attack. The native task owns movement completion.
	idEntity *goal = move.goalEntity.GetEntity( );
	if ( !jkx::NavGoalFireSP( goal != NULL, move.fl.done, goal && ReachedGoal( *goal ), enemy.ent != NULL,
							  spawnArgs.GetBool( "look_for_enemies", "1" ) ) ) {
		return;
	}
	if ( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK3MP ) {
		NavigationFireJK3MP( );
		return;
	}
	idAI::UpdateNavGoalCombat( );
}

bool jkxNPC::CheckActions( ) {
	if ( !spawnArgs.GetBool( "force_fire" ) ) {
		return idAI::CheckActions( );
	}
	if ( CheckPainActions( ) ) {
		return true;
	}
	return !ProtectedOpponent( enemy.ent ) && PerformAction( &actionRangedAttack, NULL, &actionTimerRangedAttack );
}

bool jkxNPC::PerformAction( rvAIAction *action, checkAction_t condition, rvAIActionTimer *timer ) {
	if ( action == &actionRangedAttack &&
		 ( ProtectedOpponent( enemy.ent ) || ( AcademyBehavior( ) && spawnArgs.GetBool( "bubbleShield" ) ) ) ) {
		return false;
	}
	const bool authoredFire = action == &actionRangedAttack && spawnArgs.GetBool( "force_fire" );
	// Both SP versions of WeaponThink wait for shotTime before requesting
	// fire. Troopers supply their own aim check, so gate the action before
	// TryAction can start a recoil clip whose frame command would be rejected.
	if ( action == &actionRangedAttack && !gameLocal.isMultiplayer && !authoredFire &&
		 gameLocal.time < spawnArgs.GetInt( "shotTime" ) ) {
		return false;
	}
	if ( authoredFire && ( spawnArgs.GetBool( "weapon_none" ) || action->anims.Num( ) == 0 ) ) {
		return false;
	}
	const bool altE11Burst = action == &actionRangedAttack && UsesAlternateFire( "e11" ) &&
							 jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_BLASTER;
	// JK2 keeps updating combat facing while the rifle animation plays.
	const bool trackRangedTarget = action == &actionRangedAttack && !authoredFire && enemy.ent != NULL &&
								   !gameLocal.isMultiplayer && gameLocal.world != NULL &&
								   gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET;
	const int  readyTime		 = altE11Burst ? spawnArgs.GetInt( "authored_e11_next" ) : -1;
	if ( !TryAction( action, condition, timer, authoredFire, readyTime, trackRangedTarget ) ) {
		return false;
	}
	if ( action == &actionRangedAttack && HasOffhandPistolJK3( ) ) {
		const int clip = animator.GetAnim( "BOTH_GUNSIT1" );
		if ( clip ) {
			actionAnimNum = clip;
		}
	} else if ( action == &actionRangedAttack && !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 &&
				actionAnimNum == animator.GetAnim( "ranged_attack" ) ) {
		// Academy PM_Weapon uses BOTH_ATTACK2 for pistols, BOTH_ATTACK3
		// for rifles and BOTH_ATTACK4 for a scoped disruptor shot.
		using W		   = jkx::weapon_t;
		const W weapon = jkxWeaponFire::Equipped( *this );
		if ( weapon == W::WP_BLASTER || weapon == W::WP_DISRUPTOR || weapon == W::WP_BOWCASTER ||
			 weapon == W::WP_REPEATER || weapon == W::WP_DEMP2 || weapon == W::WP_FLECHETTE ||
			 weapon == W::WP_ROCKET_LAUNCHER || weapon == W::WP_CONCUSSION ) {
			const bool scoped = weapon == W::WP_DISRUPTOR && UsesAlternateFire( "disruptor" );
			const int  clip	  = animator.GetAnim( scoped ? "sniper_attack" : "rifle_attack" );
			if ( clip ) {
				actionAnimNum = clip;
			}
		}
	}
	if ( authoredFire ) {
		spawnArgs.SetBool( "force_fire_action", true );
	}
	if ( trackRangedTarget ) {
		spawnArgs.SetBool( "track_ranged_target", true );
	}
	const bool bobaAlt = action == &actionRangedAttack && !authoredFire && AcademyBehavior( ) &&
						 IsType( jkxStormtrooper::Type ) &&
						 static_cast<jkxStormtrooper *>( this )->SelectBobaAlternateJK3( );
	if ( !bobaAlt && !gameLocal.isMultiplayer && ( action == &actionRangedAttack || action == &actionMeleeAttack ) &&
		 gameLocal.time >= spawnArgs.GetInt( "shotTime" ) && !spawnArgs.GetBool( "weapon_none" ) &&
		 ( authoredFire || !spawnArgs.GetBool( "no_ranged_fire" ) ) && !ProtectedOpponent( enemy.ent ) ) {
		// Academy specialists can replace the primary button outright.
		const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
		const bool			altOnly =
			AcademyBehavior( ) && !authoredFire &&
			( ( weapon == jkx::weapon_t::WP_ROCKET_LAUNCHER && spawnArgs.GetInt( "rocketFireDelay" ) ) ||
			  ( weapon == jkx::weapon_t::WP_CONCUSSION && spawnArgs.GetBool( "rocketConcussionAlt" ) ) ||
			  ( weapon == jkx::weapon_t::WP_NOGHRI_STICK && spawnArgs.GetInt( "noghriFireDelay" ) ) );
		if ( !altOnly ) {
			CheckAttackScript( );
		}
	}
	if ( altE11Burst && !authoredFire && FollowingLeader( ) ) {
		// Outcast consumes the follower's attack command on the decision tick.
		// The burst deadline also guards the converted clip's later attack frame.
		Event_Attack( "e11", "rhand" );
	}

	return true;
}

void jkxNPC::OnStopAction( ) {
	spawnArgs.Delete( "rocketConcussionAlt" );
	if ( spawnArgs.FindKey( "coverFirePoint" ) ) {
		CancelEvents( &AI_CombatE11Shot );
		spawnArgs.Delete( "coverFirePoint" );
		spawnArgs.Delete( "coverFireEnemy" );
		spawnArgs.Delete( "coverFireSightTime" );
	}
	spawnArgs.Delete( "force_fire_action" );
	spawnArgs.Delete( "track_ranged_target" );
	idAI::OnStopAction( );
}

void idAI::UpdateAimSpine( ) {
	const bool applied = spawnArgs.GetBool( "weapon_spine_applied" );
	const bool jk2	   = gameLocal.world != NULL && !gameLocal.isMultiplayer && gameLocal.gameTitle != jkx::TITLE_UNSET;
	if ( !applied && !jk2 ) {
		return;
	}

	const idAnimBlend *torso		= animator.CurrentAnim( ANIMCHANNEL_TORSO );
	const int		   torsoClip	= torso->AnimNum( );
	const bool		   scriptedFire = spawnArgs.GetBool( "force_fire_action" ) || spawnArgs.GetBool( "force_fire" );
	const bool		   firing =
		torsoClip > 0 &&
		( torsoClip == animator.GetAnim( "ranged_attack" ) || torsoClip == animator.GetAnim( "BOTH_GUNSIT1" ) ||
		  torsoClip == animator.GetAnim( "rifle_attack" ) || torsoClip == animator.GetAnim( "sniper_attack" ) ) &&
		!torso->IsDone( gameLocal.time );
	const bool ready =
		torsoClip > 0 && ( !aifl.scripted || AllowNavGoalCombat( ) ) &&
		( torsoClip == animator.GetAnim( "TORSO_WEAPONREADY2" ) ||
		  torsoClip == animator.GetAnim( "TORSO_WEAPONREADY3" ) ||
		  torsoClip == animator.GetAnim( "TORSO_WEAPONREADY4" ) || torsoClip == animator.GetAnim( "dual_ready" ) );
	const bool active = jk2 && health > 0 && !aifl.dead && !gameLocal.inCinematic && !cinematic &&
						!( GetGameTitle( ) == jkx::GAME_JK3 && spawnArgs.GetBool( "script_no_angles" ) ) &&
						!spawnArgs.GetBool( "weapon_none" ) && ( firing || ready );
	if ( !active && !applied ) {
		return;
	}

	const char *const names[] = { "lower_lumbar", "upper_lumbar", "thoracic" };
	jointHandle_t	  joints[ 3 ];
	for ( int i = 0; i < 3; ++i ) {
		joints[ i ] = animator.GetJointHandle( names[ i ] );
	}
	const jointHandle_t motion = animator.GetJointHandle( "Motion" );
	if ( !active || motion == INVALID_JOINT || joints[ 0 ] == INVALID_JOINT || joints[ 1 ] == INVALID_JOINT ||
		 joints[ 2 ] == INVALID_JOINT ) {
		if ( applied ) {
			for ( int i = 0; i < 3; ++i ) {
				if ( joints[ i ] != INVALID_JOINT ) {
					animator.SetJointAxis( joints[ i ], JOINTMOD_NONE, mat3_identity );
				}
			}
			spawnArgs.Delete( "weapon_spine_applied" );
		}
		return;
	}

	idAngles aim = ang_zero;
	if ( scriptedFire ) {
		aim.pitch = -0.5f * spawnArgs.GetFloat( "view_pitch" );
	} else if ( enemy.ent != NULL && enemy.fl.visible ) {
		idVec3		 localAim;
		const idMat3 actorAxis = viewAxis * physicsObj.GetGravityAxis( );
		idVec3		 direction;
		if ( !GetFollowerAim( direction ) ) {
			direction = enemy.lastVisibleEyePosition - GetEyePosition( );
		}
		actorAxis.ProjectVector( direction, localAim );
		if ( localAim.LengthSqr( ) > 0.0f ) {
			aim		  = localAim.ToAngles( );
			aim.pitch = 0.5f * idMath::AngleNormalize180( aim.pitch );
			// The native turn controller handles targets behind the actor.
			// The spine only tracks within the forward hemisphere.
			const float yaw		 = idMath::AngleNormalize180( aim.yaw );
			const float tracking = 1.0f - idMath::ClampFloat( 0.0f, 1.0f, ( idMath::Fabs( yaw ) - 45.0f ) / 45.0f );
			aim.yaw				 = idMath::ClampFloat( -45.0f, 45.0f, yaw ) * tracking;
			aim.pitch *= tracking;
		}
	}

	idAngles  correction = aim;
	const int legsClip	 = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( );
	if ( legsClip != torsoClip ) {
		idVec3 motionOrigin;
		idMat3 motionAxis;
		// JK2 compensates the live Motion bone whenever the torso and legs differ,
		// including rifle-ready locomotion, rather than sampling the torso alone.
		if ( animator.GetJointTransform( motion, gameLocal.time, motionOrigin, motionAxis ) ) {
			const idAngles forward = ( -motionAxis[ 1 ] ).ToAngles( );
			const float	   roll	   = -( -motionAxis[ 0 ] ).ToAngles( ).pitch;
			correction.pitch	   = idMath::AngleNormalize180( aim.pitch - forward.pitch );
			correction.yaw		   = idMath::AngleNormalize180( aim.yaw - forward.yaw );
			correction.roll		   = -idMath::AngleNormalize180( roll );
		}
	}
	// Limit clip compensation as well. A model with a turned Motion axis
	// must not fold its upper body over its hips.
	correction.pitch		  = idMath::ClampFloat( -45.0f, 45.0f, correction.pitch );
	correction.yaw			  = idMath::ClampFloat( -60.0f, 60.0f, correction.yaw );
	correction.roll			  = idMath::ClampFloat( -30.0f, 30.0f, correction.roll );
	const float pitchWeight[] = { 0.4f, 0.4f, 0.2f };
	const float turnWeight[]  = { 0.45f, 0.35f, 0.2f };
	for ( int i = 0; i < 3; ++i ) {
		const idAngles angle( correction.pitch * pitchWeight[ i ], correction.yaw * turnWeight[ i ],
							  correction.roll * turnWeight[ i ] );
		animator.SetJointAxis( joints[ i ], JOINTMOD_WORLD, angle.ToMat3( ) );
	}
	spawnArgs.SetBool( "weapon_spine_applied", true );
}
