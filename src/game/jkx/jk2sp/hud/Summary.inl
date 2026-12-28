// Copyright (C) 2026 JKX
#include "../../sp/hud/Result.h"
#include "../../sp/ItemData.h"

namespace jkx {
static void CaptureMissionSummaryJK2( const idPlayer &player, idDict &info ) {
	if ( gameLocal.CampaignTitle( ) != GAME_JK2 || !gameLocal.world || player.health <= 0 ||
		 !jkxClassicHud::ClassicHudActive( ) || !cvarSystem->GetCVarBool( "cg_missionstatusscreen" ) ) {
		return;
	}
	// Capture outgoing values before the world is released. These are
	// loading-screen rows, not mission counters to inherit on the next map.
	const idDict &args	= player.spawnArgs;
	const int	  shots = args.GetInt( "missionStatsShotsFired" );
	const int	  hits	= args.GetInt( "missionStatsHits" );
	info.Set( "jk2Summary4",
			  va( "%d %s %d", player.inventory.secretAreasDiscovered, common->GetLocalizedString( "#str_90067105" ),
				  gameLocal.world->spawnArgs.GetInt( "newTotalSecrets" ) ) );
	info.SetInt( "jk2Summary6", args.GetInt( "enemiesKilled" ) );
	int scores[ 20 ];
	for ( int i = 0; i < 20; ++i ) {
		scores[ i ] = args.GetInt( va( "missionStatsWeaponUsed%d", i ) );
	}
	const int	  best		   = FavoriteWeaponJK2( scores, 20 );
	const idDict *presentation = gameLocal.FindEntityDefDict( "jk2_presentation", false );
	if ( best && presentation ) {
		const idDict *item =
			best == 18 || best == 19
				? FindItemSP( gameVariant_t::JK2SP, best == 18 ? "weapon_atst_main" : "weapon_atst_side" )
			: best <= int( weapon_t::WP_STUN_BATON ) ? FindItemForWeaponSP( gameVariant_t::JK2SP, weapon_t( best ) )
													 : NULL;
		if ( item ) {
			const char *label = presentation->GetString( va( "pickup_%s", item->GetString( "source_classname" ) ) );
			if ( *label ) {
				info.Set( "jk2Summary7", common->GetLocalizedString( label ) );
			}
		}
	}
	info.SetInt( "jk2Summary8", shots );
	info.SetInt( "jk2Summary9", hits );
	info.Set( "jk2Summary10", va( "%.2f%%", MissionAccuracyJK2( shots, hits ) ) );
	// CG_MissionCompletion omits both lower columns before saber acquisition.
	if ( scores[ 1 ] <= 0 ) {
		return;
	}
	const char *const powers[] = { "heal", "speed", "pull", "push", "mindtrick", "grip", "lightning" };
	for ( int i = 0; i < 7; ++i ) {
		info.SetInt( va( "jk2Summary%d", 12 + i ), args.GetInt( va( "forceUsed_%s", powers[ i ] ) ) );
	}
	const char *const saber[] = { "saberThrownCnt", "saberBlocksCnt",  "legAttacksCnt",
								  "armAttacksCnt",	"torsoAttacksCnt", "otherAttacksCnt" };
	for ( int i = 0; i < 6; ++i ) {
		info.SetInt( va( "jk2Summary%d", 20 + i ), args.GetInt( saber[ i ] ) );
	}
}
} // namespace jkx
