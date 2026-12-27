#include "../../Game_local.h"
#include "../../Projectile.h"
#include "../jk3mp/BrushDamage.h"
#include "Breakable.h"
#include "BrushExplosion.h"
#include "SiegeBrush.h"

static const idEventDef EV_SiegeBrushDie( "<siegeBrushDie>", "E" );

CLASS_DECLARATION( idEntity, jkxSiegeBrush )
EVENT( EV_Activate, jkxSiegeBrush::Event_Use )
EVENT( EV_SiegeBrushDie, jkxSiegeBrush::Event_DieGo )
END_CLASS

void jkxSiegeBrush::Spawn( ) {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const int  flags   = spawnArgs.GetInt( "q3_spawnflags" );
	health			   = spawnArgs.GetInt( "health" );
	fl.takedamage	   = jkx::BrushTakesDamage( academy, flags, health );
	fl.usable		   = jkx::BrushPlayerUse( academy, flags );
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
