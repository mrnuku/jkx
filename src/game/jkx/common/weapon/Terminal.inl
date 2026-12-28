// Copyright (C) 2026 JKX
#include "../../weapon/Terminal.h"

namespace jkx {
// HitScan owns predicted versus confirmed presentation. Always use its traced
// endpoint, including a hit on an actor where the SDK omits ordinary tracers.
static bool DisruptorLine( const idDict &attack, const idVec3 &start, const idVec3 &end ) {
	const gameVariant_t variant = gameLocal.GameVariant( );
	if ( variant == gameVariant_t::NONE ) {
		return false;
	}
	const char *damage	  = attack.GetString( "def_damage" );
	const bool	alternate = !idStr::Icmp( damage, "disruptor_alt_damage" );
	if ( !alternate && idStr::Icmp( damage, "disruptor_damage" ) ) {
		return false;
	}
	if ( g_perfTest_weaponNoFX.GetBool( ) || start == end ) {
		return true;
	}
	const disruptorLine_t path	  = DisruptorPath( variant, alternate, attack.GetBool( "hide_killed" ) );
	const char *const	  names[] = { "effects/jk2/disruptor_main_sp", "effects/jk2/disruptor_main_mp",
									  "effects/jk2/disruptor_alt", "effects/jk2/disruptor_full" };
	const idDecl		 *effect  = declManager->FindType( DECL_EFFECT, names[ static_cast<int>( path ) ], false );
	if ( !effect ) {
		return false;
	}
	gameLocal.PlayEffect( effect, start, ( end - start ).ToNormal( ).ToMat3( ), false, end );
	return true;
}
}
