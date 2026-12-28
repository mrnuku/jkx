// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/ai/BeastContact.h"
#include <string_view>

static_assert( std::string_view( jkx::RancorGaitJK3SP( false, false ) ) == "idle" );
static_assert( std::string_view( jkx::RancorGaitJK3SP( true, false ) ) == "BOTH_WALK1" );
static_assert( std::string_view( jkx::RancorGaitJK3SP( false, true ) ) == "BOTH_WALKBACK1" );
static_assert( std::string_view( jkx::RancorGaitJK3SP( true, true ) ) == "BOTH_WALKBACK1" );

struct beastPainArgs_t {
	bool scripted;

	constexpr bool GetBool( const char *key ) const {
		return scripted && std::string_view( key ) == "ignore_pain";
	}
};

static_assert( jkx::BeastIgnorePainJK3SP( false, beastPainArgs_t{ true }, false ) );
static_assert( jkx::BeastIgnorePainJK3SP( false, beastPainArgs_t{ false }, true ) );
static_assert( !jkx::BeastIgnorePainJK3SP( false, beastPainArgs_t{ false }, false ) );
static_assert( !jkx::BeastIgnorePainJK3SP( true, beastPainArgs_t{ true }, false ) );

static_assert( jkx::RancorProbeJK3SP( true, 0, true ) == jkx::rancorProbe_t::ABANDON );
static_assert( jkx::RancorProbeJK3SP( true, 1, false ) == jkx::rancorProbe_t::ABANDON );
static_assert( jkx::RancorProbeJK3SP( false, 0, true ) == jkx::rancorProbe_t::STRIKE );
static_assert( jkx::RancorProbeJK3SP( false, 0.5f, false ) == jkx::rancorProbe_t::SEEK );
static_assert( jkx::RancorProbeJK3SP( false, 1, true ) == jkx::rancorProbe_t::SEEK );
static_assert( jkx::RancorObstacleJK3SP( true, false, false, true ) == jkx::rancorObstacle_t::START );
static_assert( jkx::RancorObstacleJK3SP( true, false, true, false ) == jkx::rancorObstacle_t::TRACK );
static_assert( jkx::RancorObstacleJK3SP( true, false, true, true ) == jkx::rancorObstacle_t::EXPIRE );
static_assert( jkx::RancorObstacleJK3SP( false, false, true, true ) == jkx::rancorObstacle_t::CLEAR );
static_assert( jkx::RancorObstacleJK3SP( true, true, false, true ) == jkx::rancorObstacle_t::CLEAR );

static_assert( !jkx::BeastFullCutJK3SP( false, 2 ) && jkx::BeastFullCutJK3SP( false, 3 ) );
static_assert( !jkx::BeastFullCutJK3SP( true, 3 ) && jkx::BeastFullCutJK3SP( true, 4 ) );
static_assert( jkx::RancorSwallowCutJK3SP( true, 0 ) && jkx::RancorSwallowCutJK3SP( false, 1 ) );
static_assert( !jkx::RancorSwallowCutJK3SP( false, 0 ) && !jkx::RancorSwallowCutJK3SP( false, -1 ) );
static_assert( jkx::WampaWaitToDropJK3SP( true, false, true, true ) );
static_assert( !jkx::WampaWaitToDropJK3SP( true, true, false, true ) );
static_assert( !jkx::WampaWaitToDropJK3SP( false, false, true, true ) );
static_assert( jkx::WampaWaitToDropJK3SP( false, false, false, true ) );
static_assert( !jkx::BeastSniffActiveJK3SP( 0, 0 ) && jkx::BeastSniffActiveJK3SP( 500, 500 ) );
static_assert( !jkx::BeastSniffActiveJK3SP( 501, 500 ) );
static_assert( jkx::ReplaceSwallowedJK3SP( false, true, false ) );
static_assert( !jkx::ReplaceSwallowedJK3SP( false, true, true ) );
static_assert( !jkx::ReplaceSwallowedJK3SP( false, false, false ) );
static_assert( !jkx::ReplaceSwallowedJK3SP( true, true, false ) );

#include "src/game/jkx/sp/ai/GalakPolicy.h"

static_assert( jk2::GalakCut( true, 0 ) == jk2::galakCut_t::EMBEDDED );
static_assert( jk2::GalakCut( true, 1 ) == jk2::galakCut_t::EMBEDDED );
static_assert( jk2::GalakCut( false, 0 ) == jk2::galakCut_t::HIT );
static_assert( jk2::GalakCut( false, 0.5f ) == jk2::galakCut_t::HIT );
static_assert( jk2::GalakCut( false, 1 ) == jk2::galakCut_t::MISS );

static_assert( jk2::GalakBeamRange( true ) == 1024 && jk2::GalakBeamRange( false ) == 2048 );
static_assert( jk2::GalakSpark( true, false, 1 ) && !jk2::GalakSpark( true, false, 0 ) );
static_assert( !jk2::GalakSpark( true, true, 1 ) && !jk2::GalakSpark( false, false, 1 ) );

struct beastAttackArgs_t {
	bool active;
	int	 end;

	constexpr bool GetInt( const char *key, const char *, int &value ) const {
		value = end;
		return active && std::string_view( key ) == "attacking";
	}

	constexpr void Delete( const char *key ) {
		if ( std::string_view( key ) == "attacking" ) {
			active = false;
		}
	}
};

static_assert( [] {
	beastAttackArgs_t attack{ true, 250 };
	return !jkx::BeastAttackReadyJK3SP( attack, 250 ) && attack.active && !jkx::BeastAttackReadyJK3SP( attack, 251 ) &&
		   !attack.active && jkx::BeastAttackReadyJK3SP( attack, 351 );
}( ) );
static_assert( jkx::BeastResetSniffOnPainJK3SP( false, true ) );
static_assert( !jkx::BeastResetSniffOnPainJK3SP( true, true ) && !jkx::BeastResetSniffOnPainJK3SP( false, false ) );
static_assert( jkx::BeastSecondPainJK3SP( true, false, 0 ) && !jkx::BeastSecondPainJK3SP( true, false, 1 ) );
static_assert( jkx::BeastSecondPainJK3SP( false, true, 1 ) && !jkx::BeastSecondPainJK3SP( false, false, 0 ) );
