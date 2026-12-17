#include "../../Game_local.h"
#include "Siege.h"
#include "SiegeBrush.h"

static const idEventDef EV_SiegeBrushDie( "<siegeBrushDie>", "E" );

CLASS_DECLARATION( idEntity, jkxSiegeBrush )
EVENT( EV_Activate, jkxSiegeBrush::Event_Use )
EVENT( EV_SiegeBrushDie, jkxSiegeBrush::Event_DieGo )
END_CLASS

void jkxSiegeBrush::Spawn( ) {
	health		  = spawnArgs.GetInt( "health" );
	fl.takedamage = health > 0;
}

static bool BrushDamageAllowed( const char *name, bool heavy ) {
	const char *const excluded[] = { "damage_bryar_player", "damage_bryar_imperial", "demp2_damage",
									 "demp2_pulse_damage", "damage_arena_punch" };
	for ( const char *damage : excluded ) {
		if ( !idStr::Icmp( name, damage ) ) {
			return false;
		}
	}
	if ( !heavy ) {
		return true;
	}
	const char *const allowed[] = { "damage_saber_brush",	 "damage_saber_1",		"damage_saber_2",
									"damage_saber_3",		 "rocket_damage",		"concussion_damage",
									"concussion_alt_damage", "repeater_alt_damage", "flechette_grenade_damage",
									"thermal_direct",		 "thermal_damage",		"damage_arena_thermal",
									"tripmine_damage",		 "detpack_damage",		"damage_moverCrush",
									"damage_telefrag" };
	for ( const char *damage : allowed ) {
		if ( !idStr::Icmp( name, damage ) ) {
			return true;
		}
	}
	return false;
}

void jkxSiegeBrush::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
							float damageScale, int location ) {
	if ( gameLocal.isClient || !fl.takedamage || !jkx::SiegeJK3MP( ) ) {
		return;
	}
	if ( attacker && attacker->IsType( idPlayer::Type ) ) {
		const int side = static_cast<idPlayer *>( attacker )->team == TEAM_MARINE ? 1 : 2;
		if ( spawnArgs.GetInt( "teamnodmg" ) == side ) {
			return;
		}
	}
	if ( !BrushDamageAllowed( damageDefName, !idStr::Icmp( spawnArgs.GetString( "damage_filter" ), "heavy" ) ) ) {
		return;
	}
	idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
}

bool jkxSiegeBrush::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( painDebounceTime < 0 || painDebounceTime > gameLocal.time || !attacker ||
		 !attacker->IsType( idPlayer::Type ) ) {
		return false;
	}
	const char *target = spawnArgs.GetString( "paintarget" );
	if ( !target[ 0 ] ) {
		return false;
	}
	const int wait	 = spawnArgs.GetInt( "wait" );
	painDebounceTime = wait == -1 ? -1 : gameLocal.time + wait;
	ActivateNamedTargets( target, GetName( ), attacker );
	return true;
}

void jkxSiegeBrush::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	Die( attacker );
}

void jkxSiegeBrush::Event_Use( idEntity *activator ) {
	if ( gameLocal.isClient || !jkx::SiegeJK3MP( ) || dying ) {
		return;
	}
	if ( spawnArgs.GetBool( "use_not_break" ) ) {
		const char *target = spawnArgs.GetString( "source_target" );
		if ( target[ 0 ] ) {
			ActivateNamedTargets( target, GetName( ), activator );
		}
		return;
	}
	Die( activator );
}

void jkxSiegeBrush::Die( idEntity *attacker ) {
	if ( dying ) {
		return;
	}
	// Raven funcBBrushDie stops further damage before scheduling the break.
	// A neighboring blast during the delay must not restart the chain reaction.
	dying			= true;
	fl.takedamage	= false;
	const int delay = SEC2MS( spawnArgs.GetFloat( "delay" ) );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SIEGE_BREAK entity=%s time=%d delay=%d\n", GetName( ), gameLocal.time, delay );
	}
	if ( delay ) {
		PostEventMS( &EV_SiegeBrushDie, delay, attacker );
	} else {
		Event_DieGo( attacker );
	}
}

void jkxSiegeBrush::SetBroken( ) {
	fl.takedamage = false;
	GetPhysics( )->SetContents( 0 );
	GetPhysics( )->DisableClip( );
	Hide( );
}

void jkxSiegeBrush::Event_DieGo( idEntity *attacker ) {
	SetBroken( );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SIEGE_OPEN entity=%s time=%d hidden=%d contents=%d\n", GetName( ), gameLocal.time,
						  IsHidden( ), GetPhysics( )->GetContents( ) );
	}
	const char *target = spawnArgs.GetString( "source_target" );
	if ( target[ 0 ] && attacker ) {
		ActivateNamedTargets( target, GetName( ), attacker );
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
