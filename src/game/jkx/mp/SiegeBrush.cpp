// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Projectile.h"
#include "../common/entity/BreakableCallbacks.h"
#include "../jk3mp/BrushDamage.h"
#include "../script/Association.h"
#include "../script/Motion.h"
#include "Breakable.h"
#include "BrushExplosion.h"
#include "SiegeBrush.h"

static const idEventDef EV_SiegeBrushDie( "<siegeBrushDie>", "E" );

CLASS_DECLARATION( idEntity, jkxSiegeBrush )
EVENT( EV_Activate, jkxSiegeBrush::Event_Use )
EVENT( EV_StartNamedRoff, jkxSiegeBrush::Event_StartPropRoff )
EVENT( EV_SiegeBrushDie, jkxSiegeBrush::Event_DieGo )
END_CLASS

void jkxSiegeBrush::Spawn( ) {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const int  flags   = spawnArgs.GetInt( "q3_spawnflags" );
	health			   = spawnArgs.GetInt( "health" );
	fl.takedamage	   = jkx::BrushTakesDamage( academy, flags, health );
	fl.usable		   = jkx::BrushPlayerUse( academy, flags );
	if ( jkx::RoffReceiverJK3MP( *this ) ) {
		spawnArgs.SetBool( "roff_named_mp", true );
	}
}

void jkxSiegeBrush::Think( ) {
	if ( gameLocal.isServer && ( thinkFlags & TH_THINK ) && spawnArgs.GetBool( "roff_named_mp" ) ) {
		const int start = spawnArgs.GetInt( "roff_start" );
		if ( spawnArgs.GetBool( "roff_active" ) ) {
			UpdateRoff( );
		}
		const bool playing = spawnArgs.GetBool( "roff_active" );
		const int  token   = spawnArgs.GetInt( "roff_token" );
		const int  restart = spawnArgs.GetInt( "roff_start" );
		const int  interval =
			restart != start
				? gameLocal.world->spawnArgs.GetInt( va( "roff_%d_interval", spawnArgs.GetInt( "roff_clip" ) ) )
				: 0;
		if ( jkx::BrushRoffChangedJK3MP( token, sentRoffToken, playing, start, restart, interval ) ) {
			SendRoffJK3MP( -1 );
			sentRoffToken = token;
		}
		if ( !playing ) {
			BecomeInactive( TH_THINK );
		}
	}
	idEntity::Think( );
}

// Keep the brush's health/hidden snapshot intact. Both peers have the
// converted world tracks. Only the server owns the ICARUS task and token.
static const char *const brushRoffKeys[] = { "roff_base_origin", "roff_base_angles", "roff_initial_origin",
											 "roff_initial_angles" };

void jkxSiegeBrush::SendRoffJK3MP( int clientNum ) const {
	if ( !gameLocal.isServer || !spawnArgs.GetBool( "roff_named_mp" ) || !spawnArgs.GetInt( "roff_token" ) ) {
		return;
	}
	const bool playing = spawnArgs.GetBool( "roff_active" );
	byte	   buffer[ 96 ];
	idBitMsg   msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	if ( clientNum >= 0 ) {
		// First acknowledged PVS entry, including instance transfers.
		msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
		msg.WriteLong( gameLocal.GetSpawnId( this ) );
		msg.WriteByte( EVENT_ROFF );
		msg.WriteLong( gameLocal.time );
		msg.WriteBits( jkx::BrushRoffBytesJK3MP( playing ), idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	}
	if ( playing ) {
		msg.WriteLong( spawnArgs.GetInt( "roff_clip" ) );
		msg.WriteLong( spawnArgs.GetInt( "roff_start" ) );
		msg.WriteLong( spawnArgs.GetInt( "roff_next_note" ) );
		msg.WriteByte( spawnArgs.GetBool( "roff_looped" ) );
		for ( const char *key : brushRoffKeys ) {
			const idVec3 v = spawnArgs.GetVector( key );
			for ( int i = 0; i < 3; ++i ) {
				msg.WriteFloat( v[ i ] );
			}
		}
	} else {
		const idAngles angles = GetPhysics( )->GetAxis( ).ToAngles( );
		for ( int i = 0; i < 3; ++i ) {
			msg.WriteFloat( GetPhysics( )->GetOrigin( )[ i ] );
		}
		for ( int i = 0; i < 3; ++i ) {
			msg.WriteFloat( angles[ i ] );
		}
	}
	if ( clientNum >= 0 ) {
		networkSystem->ServerSendReliableMessage( clientNum, msg );
	} else {
		ServerSendInstanceEvent( EVENT_ROFF, &msg, false, -1 );
	}
}

bool jkxSiegeBrush::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event != EVENT_ROFF ) {
		return idEntity::ClientReceiveEvent( event, time, msg );
	}
	const int  bits	   = msg.GetRemainingReadBits( );
	const bool playing = bits == 8 * jkx::BrushRoffBytesJK3MP( true );
	if ( !gameLocal.isClient || !gameLocal.world || !spawnArgs.GetBool( "roff_named_mp" ) || time < receivedRoffTime ||
		 ( !playing && bits != 8 * jkx::BrushRoffBytesJK3MP( false ) ) ) {
		return true;
	}
	int clip = 0, start = 0, next = 0, looped = 0;
	if ( playing ) {
		clip			   = msg.ReadLong( );
		start			   = msg.ReadLong( );
		next			   = msg.ReadLong( );
		looped			   = msg.ReadByte( );
		const idDict &data = gameLocal.world->spawnArgs;
		if ( clip < 0 || !*data.GetString( va( "roff_%d_name", clip ) ) ||
			 !jkx::BrushRoffTrackJK3MP( data.GetInt( va( "roff_%d_frames", clip ) ),
										data.GetInt( va( "roff_%d_interval", clip ) ), start, time, next, looped ) ) {
			return true;
		}
	}
	idVec3 pose[ 4 ];
	for ( int p = 0; p < ( playing ? 4 : 2 ); ++p ) {
		for ( int i = 0; i < 3; ++i ) {
			pose[ p ][ i ] = msg.ReadFloat( );
			if ( !std::isfinite( pose[ p ][ i ] ) ) {
				return true;
			}
		}
	}
	receivedRoffTime = time;
	spawnArgs.SetBool( "roff_active", playing );
	if ( playing ) {
		spawnArgs.SetInt( "roff_clip", clip );
		spawnArgs.SetInt( "roff_start", start );
		spawnArgs.SetInt( "roff_next_note", next );
		spawnArgs.SetBool( "roff_looped", looped != 0 );
		for ( int i = 0; i < 4; ++i ) {
			spawnArgs.SetVector( brushRoffKeys[ i ], pose[ i ] );
		}
		BecomeActive( TH_THINK );
	} else {
		SetOrigin( pose[ 0 ] );
		SetAngles( idAngles( pose[ 1 ].x, pose[ 1 ].y, pose[ 1 ].z ) );
		BecomeInactive( TH_THINK );
	}
	return true;
}

void jkxSiegeBrush::ClientPredictionThink( ) {
	if ( gameLocal.isNewFrame && !fl.networkStale && ( thinkFlags & TH_THINK ) && spawnArgs.GetBool( "roff_active" ) ) {
		UpdateRoff( );
		if ( !spawnArgs.GetBool( "roff_active" ) ) {
			BecomeInactive( TH_THINK );
		}
	}
	idEntity::ClientPredictionThink( );
}

jkx::netHealthJK3MP_t jkxSiegeBrush::DisplayHealth( ) const {
	// SP_func_breakable publishes its spawn health only for showhealth.
	if ( GetGameTitle( ) != jkx::GAME_JK3 || !spawnArgs.GetInt( "showhealth" ) ) {
		return { 0, 0 };
	}
	return jkx::ScaleNetHealthJK3MP( health, spawnArgs.GetInt( "health" ) );
}

void jkxSiegeBrush::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
							float damageScale, int location ) {
	if ( gameLocal.isClient || !fl.takedamage || !gameLocal.isMultiplayer ) {
		return;
	}
	const bool	hull  = GetGameTitle( ) == jkx::GAME_JK3 && inflictor && inflictor->IsType( rvVehicle::Type );
	const char *death = hull ? inflictor->spawnArgs.GetString( "def_vehicleExplosion" ) : "";
	const jkx::hullBurstJK3MP_t burst =
		jkx::HullBurstJK3MP( hull, hull && !idStr::Icmp( damageDefName, "damage_fighter_surface" ),
							 *death && !idStr::Icmp( damageDefName, death ) );
	if ( burst == jkx::hullBurstJK3MP_t::DEATH ) {
		// Native kill credit for the destroyed vehicle is independent of
		// the team check and trigger activator for the surrounding brushes.
		attacker = gameLocal.world;
	}
	if ( jkx::ProtectedBrush( *this, attacker ) ) {
		return;
	}
	if ( GetGameTitle( ) == jkx::GAME_JK2 ) {
		idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
		return;
	}
	const char *filter = spawnArgs.GetString( "damage_filter" );
	if ( !idStr::Icmp( filter, "saber" ) && idStr::Icmp( damageDefName, "damage_saber_brush" ) &&
		 idStr::Icmp( damageDefName, "damage_saber_1" ) && idStr::Icmp( damageDefName, "damage_saber_2" ) &&
		 idStr::Icmp( damageDefName, "damage_saber_3" ) ) {
		return;
	}
	const bool heavy = !idStr::Icmp( filter, "heavy" );
	// The two native projectiles share one damageDef between impact and
	// radius. Explode stops the missile before requesting RadiusDamage.
	const bool directOnly =
		!idStr::Icmp( damageDefName, "rocket_damage" ) || !idStr::Icmp( damageDefName, "repeater_alt_damage" );
	const bool detonated = inflictor && inflictor->IsType( idProjectile::Type ) &&
						   !static_cast<const idProjectile *>( inflictor )->IsMovingMissile( );
	if ( !jkx::HeavyBrushHitMP( heavy, directOnly, detonated ) ||
		 ( burst == jkx::hullBurstJK3MP_t::OTHER && !jkx::BrushDamageAllowed( damageDefName, heavy, attacker ) ) ) {
		return;
	}
	idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
}

bool jkxSiegeBrush::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	return GetGameTitle( ) == jkx::GAME_JK3 && jkx::BrushPain( *this, attacker, painDebounceTime );
}

void jkxSiegeBrush::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	Die( attacker, false );
}

void jkxSiegeBrush::Event_Use( idEntity *activator ) {
	if ( gameLocal.isClient || !gameLocal.isMultiplayer || IsHidden( ) || IsUseInactive( ) ) {
		return;
	}
	if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
		idEntityPtr<idEntity> self( this );
		jkx::BreakableBehavior( *this, "function" );
		if ( !self.GetEntity( ) ) {
			return;
		}
	}
	if ( GetGameTitle( ) == jkx::GAME_JK3 && spawnArgs.GetBool( "use_not_break" ) ) {
		const char *target = spawnArgs.GetString( "source_target" );
		if ( target[ 0 ] ) {
			ActivateNamedTargets( target, GetName( ), activator );
		}
		return;
	}
	Die( activator, true );
}

void jkxSiegeBrush::Die( idEntity *attacker, bool used ) {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	// A second use replaces the pending think and the target activator.
	CancelEvents( &EV_SiegeBrushDie );
	// Raven funcBBrushDie stops further damage before scheduling the break.
	// A neighboring blast during the delay must not restart the chain reaction.
	if ( academy || !used ) {
		fl.takedamage = false;
	}
	const int delay =
		jkx::BrushBreakDelay( academy, used, spawnArgs.GetFloat( "wait" ), spawnArgs.GetFloat( "delay" ) );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SIEGE_BREAK entity=%s time=%d delay=%d\n", GetName( ), gameLocal.time, delay );
	}
	if ( delay > 0 || ( !academy && used ) ) {
		PostEventMS( &EV_SiegeBrushDie, Max( 0, delay ), attacker );
	} else {
		Event_DieGo( attacker );
	}
}

void jkxSiegeBrush::SetBroken( ) {
	if ( spawnArgs.GetBool( "roff_named_mp" ) ) {
		spawnArgs.Delete( "roff_named_mp" );
		spawnArgs.SetBool( "roff_active", false );
		spawnArgs.Delete( "roff_assignment" );
		BecomeInactive( TH_THINK );
	}
	fl.takedamage = false;
	fl.usable	  = false;
	GetPhysics( )->SetContents( 0 );
	GetPhysics( )->DisableClip( );
	Hide( );
	// funcBBrushDieGo frees the brush after 50 ms. The replicated brush
	// stays as a hidden marker, so retire its constant light explicitly.
	if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
		for ( idEntity *part = GetNextTeamEntity( ); part && part->IsBoundTo( this );
			  part			 = part->GetNextTeamEntity( ) ) {
			if ( part->GetBindMaster( ) == this && part->IsType( idLight::Type ) &&
				 part->spawnArgs.GetBool( "q3_mover_light" ) ) {
				if ( gameLocal.isClient ) {
					// The first snapshot may already show a broken brush.
					static_cast<idLight *>( part )->Off( );
				} else {
					part->PostEventMS( &EV_Hide, 50 );
				}
			}
		}
	}
}

void jkxSiegeBrush::Event_DieGo( idEntity *attacker ) {
	const bool	 academy = GetGameTitle( ) == jkx::GAME_JK3;
	const idVec3 origin	 = GetPhysics( )->GetAbsBounds( ).GetCenter( );
	fl.takedamage		 = false;
	if ( academy ) {
		// Academy clears contents before target activation so debris can escape.
		SetBroken( );
	}
	const char *target = spawnArgs.GetString( "source_target" );
	if ( !academy || ( target[ 0 ] && attacker ) ) {
		idEntityPtr<idEntity> source( this );
		ActivateNamedTargets( target, GetName( ), attacker );
		if ( !source.GetEntity( ) ) {
			return;
		}
	}
	if ( !academy ) {
		CancelEvents( &EV_SiegeBrushDie );
		jkx::BrushDebrisJK2MP( *this );
		SetBroken( );
	}
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SIEGE_OPEN entity=%s time=%d hidden=%d contents=%d\n", GetName( ), gameLocal.time,
						  IsHidden( ), GetPhysics( )->GetContents( ) );
	}
	if ( academy ) {
		jkx::BrushDeathEffects( *this, origin, spawnArgs.GetInt( "q3_spawnflags" ) );
	} else if ( spawnArgs.GetFloat( "splashRadius" ) > 0 && spawnArgs.GetFloat( "splashDamage" ) > 0 ) {
		jkx::BrushSplash( *this, origin );
		StartSound( "snd_explode", SND_CHANNEL_BODY, 0, false, NULL );
	}
	if ( !academy ) {
		StartSound( "snd_break", SND_CHANNEL_WEAPON, 0, false, NULL );
	}
}

void jkxSiegeBrush::ThinkMatchPaused( int deltaMsec ) {
	idEntity::ThinkMatchPaused( deltaMsec );
	if ( painDebounceTime > 0 ) {
		painDebounceTime += deltaMsec;
	}
}

void jkxSiegeBrush::WriteToSnapshot( idBitMsgDelta &msg ) const {
	msg.WriteBits( Max( health, 0 ), 16 );
	msg.WriteBits( IsHidden( ), 1 );
}

void jkxSiegeBrush::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	health = msg.ReadBits( 16 );
	if ( msg.ReadBits( 1 ) && !IsHidden( ) ) {
		SetBroken( );
	}
}
