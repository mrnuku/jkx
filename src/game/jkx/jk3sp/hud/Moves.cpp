// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../anim/Anim_Library.h"
#include "Moves.h"

namespace jkx {

enum class moveCue_t {
	Silent,
	Jump,
	Roll,
	Swing
};

struct demonstration_t {
	const char *title;
	const char *animation;
	moveCue_t	cue;
};

// The datapad demonstrates moves even when the actor cannot execute
// them yet. The category selects the demonstration rig, not a new loadout.
static const demonstration_t acrobatics[] = {
	{ "FORCE_JUMP1", "BOTH_FORCEJUMP1", moveCue_t::Jump },
	{ "FORCE_FLIP", "BOTH_FLIP_F", moveCue_t::Jump },
	{ "ROLL", "BOTH_ROLL_F", moveCue_t::Roll },
	{ "BACKFLIP_OFF_WALL", "BOTH_WALL_FLIP_BACK1", moveCue_t::Jump },
	{ "SIDEFLIP_OFF_WALL", "BOTH_WALL_FLIP_RIGHT", moveCue_t::Jump },
	{ "WALL_RUN", "BOTH_WALL_RUN_RIGHT", moveCue_t::Jump },
	{ "LONG_JUMP", "BOTH_FORCELONGLEAP_START", moveCue_t::Jump },
	{ "WALL_GRAB_JUMP", "BOTH_FORCEWALLREBOUND_FORWARD", moveCue_t::Jump },
	{ "RUN_UP_WALL_BACKFLIP", "BOTH_FORCEWALLRUNFLIP_START", moveCue_t::Jump },
	{ "JUMPUP_FROM_KNOCKDOWN", "BOTH_KNOCKDOWN3", moveCue_t::Silent },
	{ "JUMPKICK_FROM_KNOCKDOWN", "BOTH_KNOCKDOWN2", moveCue_t::Silent },
	{ "ROLL_FROM_KNOCKDOWN", "BOTH_KNOCKDOWN1", moveCue_t::Silent } };

static const demonstration_t fast[] = { { "STAB_BACK", "BOTH_A2_STABBACK1", moveCue_t::Swing },
										{ "LUNGE_ATTACK", "BOTH_LUNGE2_B__T_", moveCue_t::Swing },
										{ "FORCE_PULL_IMPALE", "BOTH_PULL_IMPALE_STAB", moveCue_t::Swing },
										{ "FAST_ATTACK_KATA", "BOTH_A1_SPECIAL", moveCue_t::Swing } };

static const demonstration_t medium[] = { { "SLASH_BACK", "BOTH_ATTACK_BACK", moveCue_t::Swing },
										  { "FLIP_ATTACK", "BOTH_JUMPFLIPSLASHDOWN1", moveCue_t::Jump },
										  { "FORCE_PULL_SLASH", "BOTH_PULL_IMPALE_SWING", moveCue_t::Swing },
										  { "MEDIUM_ATTACK_KATA", "BOTH_A2_SPECIAL", moveCue_t::Swing } };

static const demonstration_t strong[] = { { "SLASH_BACK", "BOTH_ATTACK_BACK", moveCue_t::Swing },
										  { "JUMP_ATTACK", "BOTH_FORCELEAP2_T__B_", moveCue_t::Jump },
										  { "FORCE_PULL_SLASH", "BOTH_PULL_IMPALE_SWING", moveCue_t::Swing },
										  { "STRONG_ATTACK_KATA", "BOTH_A3_SPECIAL", moveCue_t::Swing } };

static const demonstration_t singleFinish[] = { { "ATTACK_ENEMYONGROUND", "BOTH_STABDOWN", moveCue_t::Jump },
												{ "CARTWHEEL", "BOTH_ARIAL_RIGHT", moveCue_t::Jump },
												{ "BOTH_ROLL_STAB", "BOTH_ROLL_STAB", moveCue_t::Swing } };

static const demonstration_t dual[] = { { "SLASH_BACK", "BOTH_ATTACK_BACK", moveCue_t::Swing },
										{ "FLIP_FORWARD_ATTACK", "BOTH_JUMPATTACK6", moveCue_t::Jump },
										{ "DUAL_SABERS_TWIRL", "BOTH_SPINATTACK6", moveCue_t::Swing },
										{ "ATTACK_ENEMYONGROUND", "BOTH_STABDOWN_DUAL", moveCue_t::Jump },
										{ "DUAL_SABER_BARRIER", "BOTH_A6_SABERPROTECT", moveCue_t::Swing },
										{ "DUAL_STAB_FRONT_BACK", "BOTH_A6_FB", moveCue_t::Swing },
										{ "DUAL_STAB_LEFT_RIGHT", "BOTH_A6_LR", moveCue_t::Swing },
										{ "CARTWHEEL", "BOTH_ARIAL_RIGHT", moveCue_t::Jump },
										{ "BOTH_ROLL_STAB", "BOTH_ROLL_STAB", moveCue_t::Swing } };

static const demonstration_t staff[] = { { "STAB_BACK", "BOTH_A2_STABBACK1", moveCue_t::Swing },
										 { "BACK_FLIP_ATTACK", "BOTH_JUMPATTACK7", moveCue_t::Jump },
										 { "SABER_STAFF_TWIRL", "BOTH_SPINATTACK7", moveCue_t::Swing },
										 { "ATTACK_ENEMYONGROUND", "BOTH_STABDOWN_STAFF", moveCue_t::Jump },
										 { "SPINNING_KATA", "BOTH_A7_SOULCAL", moveCue_t::Swing },
										 { "KICK1", "BOTH_A7_KICK_F", moveCue_t::Jump },
										 { "JUMP_KICK", "BOTH_A7_KICK_F_AIR", moveCue_t::Jump },
										 { "SPLIT_KICK", "BOTH_A7_KICK_RL", moveCue_t::Jump },
										 { "SPIN_KICK", "BOTH_A7_KICK_S", moveCue_t::Jump },
										 { "FLIP_KICK", "BOTH_A7_KICK_BF", moveCue_t::Jump },
										 { "BUTTERFLY_ATTACK", "BOTH_BUTTERFLY_FR1", moveCue_t::Swing },
										 { "BOTH_ROLL_STAB", "BOTH_ROLL_STAB", moveCue_t::Swing } };

struct moveCategory_t {
	const char			  *title;
	const char			  *stance;
	const demonstration_t *moves;
	int					   count;
};

static const moveCategory_t categories[] = {
	{ "ACROBATICS", "BOTH_RUN1", acrobatics, 12 },		 { "SINGLE_FAST", "BOTH_SABERFAST_STANCE", fast, 7 },
	{ "SINGLE_MEDIUM", "BOTH_STAND2", medium, 7 },		 { "SINGLE_STRONG", "BOTH_SABERSLOW_STANCE", strong, 7 },
	{ "DUAL_SABERS", "BOTH_SABERDUAL_STANCE", dual, 9 }, { "SABER_STAFF", "BOTH_SABERSTAFF_STANCE", staff, 12 } };

static bool ValidMoveCategory( int category ) {
	return category >= 0 && category < MOVE_CATEGORY_COUNT;
}

bool MoveCategoryAvailable( const idPlayer &, int category ) {
	// FEEDER_MOVES_TITLES enumerates the whole list. The known-style
	// mask only preselects styles in character customization.
	return ValidMoveCategory( category );
}

int MoveCount( int category ) {
	return ValidMoveCategory( category ) ? categories[ category ].count : 0;
}

static const demonstration_t *Demonstration( int category, int index ) {
	if ( index < 0 || index >= MoveCount( category ) ) {
		return NULL;
	}
	if ( category >= 1 && category <= 3 && index >= 4 ) {
		return &singleFinish[ index - 4 ];
	}
	return &categories[ category ].moves[ index ];
}

const char *MoveCategoryTitle( int category ) {
	return ValidMoveCategory( category ) ? categories[ category ].title : "";
}

const char *MoveTitle( int category, int index ) {
	const demonstration_t *move = Demonstration( category, index );
	return move ? move->title : "";
}

const char *MoveDescription( int category, int index ) {
	const demonstration_t *move = Demonstration( category, index );
	if ( !move ) {
		return "";
	}
	if ( category != 4 && !idStr::Cmp( move->title, "BOTH_ROLL_STAB" ) ) {
		return "BOTH_ROLL_STAB2_DESC";
	}
	return va( "%s_DESC", move->title );
}

const char *MoveAnimation( int category, int index ) {
	if ( index == -1 && ValidMoveCategory( category ) ) {
		return categories[ category ].stance;
	}
	const demonstration_t *move = Demonstration( category, index );
	return move ? move->animation : "";
}

static void PlayMoveCue( idPlayer &player, moveCue_t cue ) {
	const char *sound = NULL;
	switch ( cue ) {
		case moveCue_t::Silent:
			return;
		case moveCue_t::Jump:
			sound = "jk3/moves_jump";
			break;
		case moveCue_t::Roll:
			sound = "jk3/moves_roll";
			break;
		case moveCue_t::Swing: {
			// A paused menu should not advance the simulation RNG.
			static idRandom random;
			sound = va( "jk3/moves_saber%d", 1 + random.RandomInt( 6 ) );
			break;
		}
	}
	player.StartSoundShader( declManager->FindSound( sound ), SND_CHANNEL_ITEM, 0, false, NULL );
}

static bool PlayMoveClip( idAnimator &rig, const char *name, int now, int &duration ) {
	const int		 number = rig.ModelDef( ) ? rig.ModelDef( )->GetSpecificAnim( name ) : 0;
	const idAnim	*anim	= rig.GetAnim( number );
	const idMD5Anim *clip	= anim ? anim->MD5Anim( 0 ) : NULL;
	if ( !clip || clip->FrameRate( ) <= 0 ) {
		return false;
	}
	if ( anim->UsesAuthoredLoop( ) ) {
		rig.CycleAnim( ANIMCHANNEL_ALL, number, now, 150 );
	} else {
		rig.PlayAnim( ANIMCHANNEL_ALL, number, now, 150 );
	}
	// UI_G2SetAnim transitions two frames before the full sequence length.
	duration = LibraryFrameMsec( clip->FrameRate( ) ) * ( clip->NumFrames( ) - 2 );
	return true;
}

bool movePreview_t::Select( idPlayer &player, idAnimator &rig, int category, int index, int now ) {
	const char *name = MoveAnimation( category, index );
	int			duration;
	if ( !*name || !PlayMoveClip( rig, name, now, duration ) ) {
		return false;
	}
	categoryIndex = category;
	current		  = NULL;
	if ( index >= 0 ) {
		current	 = name;
		deadline = now + duration;
		PlayMoveCue( player, Demonstration( category, index )->cue );
	}
	return true;
}

void movePreview_t::Update( idPlayer &player, idAnimator &rig, int now ) {
	if ( !current || now <= deadline ) {
		return;
	}
	// Item_Model_Paint advances at most one segment per UI frame. The
	// three knockdown demos wait until the get-up for their sound.
	static const demonstration_t continuations[] = {
		{ "BOTH_FORCEJUMP1", "BOTH_FORCEINAIR1", moveCue_t::Silent },
		{ "BOTH_FORCEWALLREBOUND_FORWARD", "BOTH_FORCEINAIR1", moveCue_t::Silent },
		{ "BOTH_FORCEINAIR1", "BOTH_FORCELAND1", moveCue_t::Silent },
		{ "BOTH_FORCEWALLRUNFLIP_START", "BOTH_FORCEWALLRUNFLIP_END", moveCue_t::Silent },
		{ "BOTH_FORCELONGLEAP_START", "BOTH_FORCELONGLEAP_LAND", moveCue_t::Silent },
		{ "BOTH_KNOCKDOWN3", "BOTH_FORCE_GETUP_F1", moveCue_t::Jump },
		{ "BOTH_KNOCKDOWN2", "BOTH_GETUP_BROLL_F", moveCue_t::Jump },
		{ "BOTH_KNOCKDOWN1", "BOTH_GETUP_BROLL_R", moveCue_t::Roll } };
	for ( const demonstration_t &next : continuations ) {
		if ( idStr::Cmp( current, next.title ) ) {
			continue;
		}
		int duration;
		if ( PlayMoveClip( rig, next.animation, now, duration ) ) {
			current = next.animation;
			if ( !duration && !idStr::Cmp( current, "BOTH_FORCEINAIR1" ) ) {
				duration = 500;
			}
			deadline = now + duration;
			PlayMoveCue( player, next.cue );
			return;
		}
		break;
	}
	current = NULL;
	Select( player, rig, categoryIndex, -1, now );
}

} // namespace jkx
