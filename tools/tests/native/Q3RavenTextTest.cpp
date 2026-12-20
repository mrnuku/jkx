#include "src/idlib/precompiled.h"
#include "src/game/anim/Anim_Library.h"
#include "src/game/jkx/jk3sp/ai/Spawn.h"
#include "src/tools/q3converter/Q3Skeletal.h"
#include "src/tools/q3converter/Q3Arena.h"
#include "src/tools/q3converter/Q3Score.h"

idCommon	 *common	 = NULL;
idCVarSystem *cvarSystem = NULL;
idSys		 *sys		 = NULL;

void TestRavenDoorSoundSets( );

namespace {

using namespace q3converter;

void Check( bool condition, const char *message ) {
	if ( !condition ) {
		fprintf( stderr, "%s\n", message );
		exit( 1 );
	}
}

static_assert( jkx::InitialVisrangeJK3( -1, 0 ) == 1024 );
static_assert( jkx::InitialVisrangeJK3( 0, 1000 ) == 0 );
static_assert( jkx::InitialVisrangeJK3( 2000, 1001 ) == 700 );
static_assert( jkx::InitialVisrangeJK3( 100, 1000 ) == 100 );
static_assert( jkx::InitialVisrangeJK3( 1280, 1 ) == 1280 );

void TestClassSetDontFlee( ) {
	idDict args;
	args.Set( "npc_class", "StormTrooper" );
	jkx::ClassSetDontFleeJK3( args, false );
	Check( !args.FindKey( "no_flee" ), "Ordinary infantry acquired a flee restriction" );
	args.Set( "npc_class", "Seeker" );
	jkx::ClassSetDontFleeJK3( args, true );
	Check( !args.FindKey( "no_flee" ), "Player seeker reached the final class dispatch" );
	jkx::ClassSetDontFleeJK3( args, false );
	Check( args.GetBool( "no_flee" ), "Enemy seeker missed class defaults" );
	args.SetBool( "no_flee", false );
	jkx::ClassSetDontFleeJK3( args, false );
	Check( !args.GetBool( "no_flee" ), "Cleared flee restriction was reapplied" );
	const char *const classes[] = { "REBORN", "assassin_droid", "Jan", "shadowtrooper", "BOBAFETT" };
	for ( const char *npcClass : classes ) {
		args.Clear( );
		args.Set( "npc_class", npcClass );
		jkx::ClassSetDontFleeJK3( args, false );
		Check( args.GetBool( "no_flee" ), npcClass );
	}
	const char *const roles[] = { "boss_character", "subboss_character", "rosh_dark", "heal_rosh" };
	for ( const char *role : roles ) {
		args.Clear( );
		args.SetBool( role, true );
		jkx::ClassSetDontFleeJK3( args, false );
		Check( args.GetBool( "no_flee" ), role );
	}
	const char *const types[] = { "Rax", "cultist_destroyer", "rosh_dark", "DKothos", "VKothos" };
	for ( const char *type : types ) {
		args.Clear( );
		args.Set( "npc_type", type );
		jkx::ClassSetDontFleeJK3( args, false );
		Check( args.GetBool( "no_flee" ), type );
	}
}

void TestScoreProfiles( ) {
	const char source[] =
		"levelmusic { first { uses second } second { uses base } "
		"base { explore Quiet action Fight boss local useboss donor } donor { boss Finale } "
		"empty { explore placeholder action placeholder } cycle { uses firstcycle } firstcycle { uses cycle } "
		"missing { uses nowhere } unsafe { explore ../bad action ok } "
		"badboss { explore quiet action fight useboss first } duplicate { explore a explore b action c } "
		"malformed { explore a action } }";
	idList<unsigned char> bytes;
	bytes.SetNum( sizeof( source ) );
	memcpy( bytes.Ptr( ), source, sizeof( source ) );
	scoreProfile_t profile;
	Check( HasScoreMap( bytes, "FIRST" ) && !HasScoreMap( bytes, "nowhere" ) &&
			   ReadScoreMap( bytes, "FIRST", profile ) && profile.folder == "base" && profile.tracks[ 0 ] == "quiet" &&
			   profile.tracks[ 1 ] == "fight" && profile.bossFolder == "donor" && profile.boss == "finale",
		   "score alias changed the main folder or borrowed more than the boss track" );
	const char *invalid[] = { "empty", "cycle", "missing", "unsafe", "badboss", "duplicate", "malformed" };
	for ( const char *map : invalid ) {
		Check( HasScoreMap( bytes, map ) && !ReadScoreMap( bytes, map, profile ) && profile.folder == "base",
			   "invalid score profile accepted or partially published" );
	}
	bytes.SetNum( bytes.Num( ) - 1 );
	Check( !ReadScoreMap( bytes, "base", profile ), "unterminated score metadata" );
}

void TestRetailScore( const char *path, bool academy ) {
	FILE *file = fopen( path, "rb" );
	Check( file != NULL, path );
	idList<unsigned char> bytes;
	bytes.SetNum( 65537 );
	const size_t length	  = fread( bytes.Ptr( ), 1, bytes.Num( ), file );
	const bool	 complete = !ferror( file ) && length && length <= 65536;
	fclose( file );
	Check( complete, "invalid dms.dat size or read error" );
	bytes.SetNum( int( length ) + 1 );
	bytes[ int( length ) ] = 0;
	idLexer lexer;
	Check( OpenScoreMetadata( lexer, bytes ) && ReadScoreGroup( lexer, "levelmusic" ), "no levelmusic table" );
	int		profiles = 0;
	int		aliases	 = 0;
	int		bosses	 = 0;
	idToken level;
	while ( lexer.ReadToken( &level ) && level != "}" ) {
		Check( lexer.ExpectTokenString( "{" ) && lexer.SkipBracedSection( false ) && HasScoreMap( bytes, level ),
			   "invalid levelmusic record" );
		scoreProfile_t profile;
		if ( !academy && !level.Icmp( "yavin_temple" ) ) {
			Check( !ReadScoreMap( bytes, level, profile ), "placeholder tracks exported" );
			continue;
		}
		Check( ReadScoreMap( bytes, level, profile ), level.c_str( ) );
		++profiles;
		scoreTrack_t parsed[ 2 ];
		for ( int i = 0; i < 2; ++i ) {
			Check( ReadScoreTrack( bytes, profile.tracks[ i ], parsed[ i ] ), profile.tracks[ i ].c_str( ) );
			for ( int j = 0; j < parsed[ i ].exits.Num( ); ++j ) {
				const scoreExit_t &exit = parsed[ i ].exits[ j ];
				Check( exit.marker.IsEmpty( ) || ( i == 1 && parsed[ 0 ].entries.FindKey( exit.marker ) ),
					   exit.cue.c_str( ) );
			}
		}
		if ( profile.folder.Icmp( level ) ) {
			++aliases;
		}
		if ( !profile.boss.IsEmpty( ) ) {
			++bosses;
		}
		const idStr *tracks[] = { &profile.tracks[ 0 ], &profile.tracks[ 1 ], &profile.boss };
		for ( const idStr *track : tracks ) {
			if ( !track->IsEmpty( ) ) {
				idLexer music;
				Check( OpenScoreMetadata( music, bytes ) && ReadScoreGroup( music, "musicfiles" ) &&
						   ReadScoreGroup( music, *track ),
					   track->c_str( ) );
			}
		}
		if ( !academy && !level.Icmp( "doom_shields" ) ) {
			Check( profile.folder == "artus_detention" && profile.bossFolder == "bespin_platform" &&
					   profile.boss == "besplat_boss",
				   "Outcast nested useboss lookup" );
		}
		if ( academy && !level.Icmp( "t3_hevil" ) ) {
			Check( profile.folder == "t2_wedge" && profile.bossFolder == "t2_wedge" && profile.boss == "besplat_boss",
				   "Academy inherited boss folder" );
		}
	}
	Check( level == "}" && !lexer.HadError( ) && profiles == ( academy ? 24 : 26 ) && aliases == ( academy ? 9 : 11 ) &&
			   bosses == ( academy ? 4 : 5 ),
		   "retail profile coverage" );
	printf( "%s: %d profiles, %d aliases, %d bosses\n", academy ? "JK3SP" : "JK2SP", profiles, aliases, bosses );
}

void TestArena( ) {
	const char info[] =
		"{ map other type duel }\n{ map \"ffa_test\" longname \"A: B\" type \"ffa jedimaster duel team\" }";
	arena_t arena;
	Check( ReadArena( info, sizeof( info ) - 1, "ffa_test", arena ) && arena.longName == "A: B" && arena.deathmatch &&
			   arena.duel && arena.team,
		   "arena metadata" );
	Check( arena.MapNames( ) == "\"name\" \"A: B\"\n", "absent world message keeps the arena name" );
	arena.loadingName = "BSP Title";
	Check( arena.MapNames( ) == "\"name\" \"A: B\"\n\"loading_name\" \"BSP Title\"\n",
		   "loading title must not replace the browser name" );
	Check( !ReadArena( info, sizeof( info ) - 1, "ffa_test", arena ), "duplicate arena accepted" );
	const char siege[] = "{ map \"mp/test\" longname \"Valley\" type \"siege\" }";
	arena_t	   scenario;
	Check( ReadArena( siege, sizeof( siege ) - 1, "mp/test", scenario ) && scenario.siege && !scenario.ctf &&
			   !scenario.team && !scenario.deathmatch && !scenario.duel,
		   "Siege mode registration" );
	const char mission[] =
		"@Attack { UseTeam \"A\" Timed 1800 RequiredObjectives 6 Objective1 { final -1 target \"start\" } "
		"Objective6 { final 1 } roundover_target end }\n"
		"Teams { team1 @Attack team2 @Defense }\n@Defense { UseTeam B Objective1 { final 0 } }";
	Check( ReadSiege( mission, sizeof( mission ) - 1, scenario ) && scenario.sides[ 0 ].theme == "A" &&
			   scenario.sides[ 0 ].timed == 1800 && scenario.sides[ 0 ].required == 6 &&
			   scenario.sides[ 0 ].objectives[ 0 ].final == -1 &&
			   scenario.sides[ 0 ].objectives[ 0 ].target == "start" &&
			   scenario.sides[ 0 ].objectives[ 5 ].final == 1 && scenario.sides[ 0 ].roundTarget == "end" &&
			   scenario.sides[ 1 ].theme == "B" && scenario.sides[ 1 ].objectives[ 0 ].final == 0,
		   "Siege objective groups" );
	Check( !ReadSiege( mission, sizeof( mission ) - 2, scenario ) &&
			   !ReadSiege( mission, sizeof( mission ) - 1, arena ),
		   "truncated or non-Siege definition" );
	const char ctf[] = "{ map \"mp/ctf1\" longname \"Drop Zone\" type \"ctf cty\" }";
	arena_t	   flags;
	Check( ReadArena( ctf, sizeof( ctf ) - 1, "mp/ctf1", flags ) && flags.ctf && !flags.team && !flags.deathmatch &&
			   !arena.ctf,
		   "CTF mode registration" );
	const char route[] = "levelflags 3\r\n0 0 0.000000 (10 -12 24.125) { 2-1 } 50.000000\r\n"
						 "1 16384 0 (60 -12 24.125) { } 10\r\n2 65536 8 (70 -12 24.125) { 0 } 0\r\n";
	Check( ReadBotRoute( route, sizeof( route ) - 1, arena ) && arena.levelFlags == 3 && arena.pointCount == 3 &&
			   arena.entities.Find( "\"target\" \"wp_1\"\n\"target1\" \"wp_2\"\n\"forceJump1\" \"1\"" ) >= 0 &&
			   arena.entities.Find( "\"target\" \"wp_3\"" ) < 0 &&
			   arena.entities.Find( "\"origin\" \"10 -12 24.125\"" ) >= 0 &&
			   arena.entities.Find( "\"flags\" \"65536\"\n\"weight\" \"8\"" ) >= 0,
		   "route links or coordinates changed" );
	const char *invalid[] = { "", "0 0 0 (0 0 0) { 1 } 0", "1 0 0 (0 0 0) { } 0", "0 0 0 (1 2 3) { 0- } 0",
							  "0 0 0 (1 2 3) { 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 } 0" };
	for ( const char *bad : invalid ) {
		arena_t rejected;
		Check( !ReadBotRoute( bad, int( strlen( bad ) ), rejected ) && rejected.entities.IsEmpty( ),
			   "invalid trail accepted" );
	}
}

void TestRavenSkin( ) {
	const char skin[] = "// authored skin\r\n BODY , models/body_red.tga // variant\r\nbody,*off\ncap,[nomaterial]";
	idList<ravenSkinEntry_t> entries;
	Check( ReadRavenSkin( reinterpret_cast<const unsigned char *>( skin ), sizeof( skin ) - 1, entries ) &&
			   entries.Num( ) == 3 && strcmp( entries[ 0 ].surface, "BODY" ) == 0 &&
			   strcmp( entries[ 0 ].shader, "models/body_red.tga" ) == 0 &&
			   strcmp( entries[ 1 ].shader, "*off" ) == 0 && strcmp( entries[ 2 ].shader, "[nomaterial]" ) == 0,
		   "Raven skin lost a path or an authored surface override" );
	const char malformed[] = "head,models/head\nbody,models/body stray";
	Check( !ReadRavenSkin( reinterpret_cast<const unsigned char *>( malformed ), sizeof( malformed ) - 1, entries ) &&
			   entries.Num( ) == 0,
		   "Malformed skin left a partially populated output" );
	const char embeddedNull[] = "body,models/body\0red";
	Check(
		!ReadRavenSkin( reinterpret_cast<const unsigned char *>( embeddedNull ), sizeof( embeddedNull ) - 1, entries ),
		"Raven skin accepted an embedded NUL" );
}

void TestRavenClip( ) {
	Check( jkx::BindLibraryTiming( 1, "idle", "idle", -1 ) && jkx::BindLibraryTiming( 1, "run", "run", 0 ) &&
			   jkx::BindLibraryTiming( 1, "run", "run", 4 ) && !jkx::BindLibraryTiming( 1, "run", "run", -2 ) &&
			   !jkx::BindLibraryTiming( 1, "replacement", "idle", -1 ) && !jkx::BindLibraryTiming( 2, "run", "run", 0 ),
		   "Explicit clips must retain library timing without changing replacements or synced blends" );
	Check( jkx::ValidLibraryRange( 10, 12, 4, -40 ) && !jkx::ValidLibraryRange( 10, 12, 13, 30 ) &&
			   !jkx::ValidLibraryRange( 10, 12, -2, 30 ) && !jkx::ValidLibraryRange( 0, 0, 0, 30 ) &&
			   !jkx::ValidLibraryRange( 2147483640, 12, 0, 30 ) && !jkx::ValidLibraryRange( 0, 12, 0, 1001 ) &&
			   !jkx::ValidLibraryRange( 0, 2147484, 0, -1 ) && !jkx::ValidLibraryRange( 0, 12, 0, 0 ) &&
			   jkx::MatchesLibraryClip( 12, -40, 12, 40 ) && !jkx::MatchesLibraryClip( 12, 40, 11, 40 ) &&
			   !jkx::MatchesLibraryClip( 12, 40, 12, 20 ),
		   "Animation declarations must match the converted span and absolute playback rate" );
	Check( jkx::NominalLibraryLength( 12, 30 ) == 408 && jkx::NominalLibraryLength( 12, -30 ) == 408 &&
			   jkx::NominalLibraryLength( 1, 60 ) == 17 && !jkx::NominalLibraryLength( 0, 60 ) &&
			   !jkx::NominalLibraryLength( 1, 0 ) && !jkx::NominalLibraryLength( 2147484, 1 ),
		   "Nominal animation queries count every interval and reject empty or overflowing clips" );
	Check( jkx::NominalLibraryLength( 37, 20 ) == 1850 && jkx::NominalLibraryLength( 21, 30 ) == 714 &&
			   jkx::NominalLibraryLength( 16, 20 ) == 800 && jkx::NominalLibraryLength( 15, 20 ) == 750,
		   "Wall run, dismount, stop and backflip queries use the nominal clip span" );

	struct sample_t {
		int	  cycleCount;
		int	  frame1;
		int	  frame2;
		float frontlerp;
		float backlerp;
	};

	sample_t sample;
	// Either the torso or the legs can be the source of a full-body sync.
	// The disabled copy must only contribute its own part's sound.
	for ( bool fromLegs : { false, true } ) {
		const jkx::frameCommandOwner_t upper = jkx::FrameCommandOwner( !fromLegs, true, true, false );
		const jkx::frameCommandOwner_t lower = jkx::FrameCommandOwner( fromLegs, true, false, true );
		Check( upper.Accepts( true, false ) && !upper.Accepts( false, true ) && lower.Accepts( false, true ) &&
				   !lower.Accepts( true, false ) && upper.Accepts( false, false ) != lower.Accepts( false, false ),
			   "Synchronized body commands lost a part cue or duplicated a normal event" );
	}
	// A synchronized lower channel may have ordinary commands disabled.
	// A torso-only copy, replay and both kinds of fade-out own no step.
	const jkx::frameCommandOwner_t legs	 = jkx::FrameCommandOwner( false, true, false, true, true );
	const jkx::frameCommandOwner_t torso = jkx::FrameCommandOwner( true, true, true, false, true );
	Check( legs.Accepts( false, false, true ) && !legs.Accepts( false, false ) &&
			   !torso.Accepts( false, false, true ) && torso.Accepts( false, false ) &&
			   jkx::FrameCommandOwner( true, true, true, true, true ).Accepts( false, false, true ) &&
			   !jkx::FrameCommandOwner( true, false, false, true, true ).Accepts( false, false, true ) &&
			   !jkx::FrameCommandOwner( true, true, false, true, true, true ).Accepts( false, false, true ) &&
			   jkx::FrameCommandOwner( true, false, false, true ).Accepts( false, false, true ),
		   "Multiplayer foot contacts need the active lower pose without changing native step commands" );
	const jkx::frameCommandOwner_t fullBody = jkx::FrameCommandOwner( true, true, true, true );
	const jkx::frameCommandOwner_t replay	= jkx::FrameCommandOwner( true, false, true, true );
	Check( fullBody.Accepts( true, false ) && fullBody.Accepts( false, true ) && !replay.Accepts( true, false ) &&
			   !replay.Accepts( false, true ) && replay.Accepts( false, false ),
		   "Full-body cues must skip prediction replay and outgoing blends without filtering native commands" );
	Check(
		jkx::OutcastFrameSoundEnabled( true, false, false ) && !jkx::OutcastFrameSoundEnabled( false, false, false ) &&
			!jkx::OutcastFrameSoundEnabled( true, true, false ) && !jkx::OutcastFrameSoundEnabled( true, false, true ),
		"Outcast campaign model sounds leaked to another title, mode or first-person body" );
	const idStr pain		= "snd_jk3frame_0_pain75";
	const idStr death		= "snd_jk3frame_30_death";
	const idStr nativeSound = "snd_pain";
	Check( jkx::AnimationVoiceChance( NULL ) == -1 && jkx::AnimationVoiceChance( &nativeSound ) == -1 &&
			   jkx::AnimationVoiceChance( &pain ) == 0 && jkx::AnimationVoiceChance( &death ) == 30 &&
			   jkx::AnimationVoiceAdmitted( 0, 99 ) && jkx::AnimationVoiceAdmitted( 30, 29 ) &&
			   !jkx::AnimationVoiceAdmitted( 30, 30 ),
		   "Academy actor voice commands lost their probability boundary" );
	Check( jkx::TerminalFootstepCandidate( "models/jk3/anims/human/miss.md5anim", 1, 14 ) &&
			   !jkx::TerminalFootstepCandidate( "models/characters/miss.md5anim", 1, 14 ) &&
			   !jkx::TerminalFootstepCandidate( "models/jk3/anims/human/miss.md5anim", 2, 14 ) &&
			   !jkx::TerminalFootstepCandidate( "models/jk3/anims/human/hold.md5anim", 1, 1 ) &&
			   jkx::ValidTerminalCommands( 1, -1 ) && !jkx::ValidTerminalCommands( 1, -2 ) &&
			   jkx::ValidTerminalCommands( 1, 0 ) && jkx::ValidTerminalCommands( 1, 4 ) &&
			   jkx::ValidTerminalCommands( 0, -2 ),
		   "Only a bound Raven clip may carry a final foot contact" );
	// Outcast MP BOTH_RUNBACK1 crosses the second step on sample 10 of 10.
	jkx::SampleLibraryAnim( 450, 10, 20, 0, -1, sample );
	Check( sample.frame1 == 9 && sample.frame2 == 0, "Backward running lost its final contact" );
	jkx::SampleLibraryAnim( 500, 10, 20, 0, -1, sample );
	Check( sample.frame1 == 0, "Backward running repeated its final contact" );
	// BOTH_KYLE_MISS has a left foot contact on its fourteenth and final sample.
	jkx::SampleLibraryAnim( 640, 14, 20, -1, 1, sample );
	Check( sample.frame1 == 12, "Terminal foot contact began early" );
	jkx::SampleLibraryAnim( 656, 14, 20, -1, 1, sample );
	Check( sample.frame1 == 13, "Frame interval crossing the last sample lost its foot contact" );
	jkx::SampleLibraryAnim( 704, 14, 20, -1, 1, sample );
	Check( sample.frame1 == 13, "Held terminal sample wrapped to the first frame" );
	jkx::SampleLibraryAnim( 575, 12, 20, 4, -1, sample );
	Check( sample.frame1 == 11 && sample.frame2 == 0 && sample.backlerp == 0.5f && sample.frontlerp == 0.5f,
		   "Ghoul2 positive loops interpolate the complete span" );
	jkx::SampleLibraryAnim( 1200, 12, 20, 4, -1, sample );
	Check( sample.frame1 == 0 && sample.frame2 == 1 && sample.cycleCount == 0, "Positive loop skipped the start" );
	jkx::SampleLibraryAnim( 650, 26, 40, 0, -1, sample );
	Check( sample.frame1 == 0 && sample.frame2 == 1 && sample.backlerp == 0, "Gait cycle lost a frame" );
	jkx::SampleLibraryAnim( 33, 12, 30, -1, 1, sample );
	Check( sample.frame1 == 0 && sample.frame2 == 1, "Thirty FPS advanced before the 34 ms deadline" );
	jkx::SampleLibraryAnim( 34, 12, 60, -1, 1, sample );
	Check( sample.frame1 == 2 && sample.backlerp == 0, "Sixty FPS must sample at 17 ms intervals" );
	jkx::SampleLibraryAnim( 374, 12, 30, -1, 1, sample );
	Check( sample.frame1 == 11 && sample.frame2 == 11 && sample.frontlerp == 1, "One-shot lost the final pose" );
	jkx::SampleLibraryAnim( 650, 26, 40, 0, 1, sample );
	Check( sample.frame1 == 25 && sample.frame2 == 25, "Explicit single playback wrapped a cycle" );
	jkx::SampleLibraryAnim( 50, 1, 20, 0, -1, sample );
	Check( sample.frame1 == 0 && sample.frame2 == 0, "Single-frame pose advanced outside its span" );
	const char			 config[] = "// animation ranges\r\n IDLE 2 +08 -1 20\r\nRUN 10 12 4 -40 // reverse\n";
	const unsigned char *data	  = reinterpret_cast<const unsigned char *>( config );
	ravenClip_t			 clip;
	Check( ReadRavenClip( data, sizeof( config ) - 1, "run", 22, clip ) && clip.first == 10 && clip.count == 12 &&
			   clip.loopFrames == 4 && clip.frameRate == -40,
		   "Authored clip lost range, loop or reverse rate" );
	Check( !ReadRavenClip( data, sizeof( config ) - 1, "RUN", 21, clip ) &&
			   !ReadRavenClip( data, sizeof( config ) - 1, "missing", 22, clip ) && clip.frameRate == -40,
		   "Out-of-bank or absent clip was accepted or changed the output" );
	Check( ReadRavenClip( data, sizeof( config ) - 1, "idle", 22, clip ) && clip.count == 8 && clip.loopFrames == -1,
		   "Signed decimal clip fields did not preserve decimal interpretation" );
	const char duplicate[] = "RUN 0 1 -1 10\nrun 1 1 -1 10";
	Check( !ReadRavenClip( reinterpret_cast<const unsigned char *>( duplicate ), sizeof( duplicate ) - 1, "run", 22,
						   clip ),
		   "Duplicate animation name was accepted" );
	const char split[] = "RUN 0 1 -1\n10";
	Check( !ReadRavenClip( reinterpret_cast<const unsigned char *>( split ), sizeof( split ) - 1, "RUN", 22, clip ),
		   "An incomplete animation row borrowed a field from the next row" );
	const char				 full[] = "IDLE 2 8 -1 20\nRUN 10 12 4 -40\nUNUSED 0 0 -1 0\n";
	idList<ravenNamedClip_t> clips;
	idStr					 invalid;
	Check( ReadRavenAnimationTable( reinterpret_cast<const unsigned char *>( full ), sizeof( full ) - 1, 22, clips,
									invalid ) &&
			   clips.Num( ) == 3 && clips[ 1 ].name == "RUN" && clips[ 1 ].clip.loopFrames == 4 &&
			   clips[ 1 ].clip.frameRate == -40 && clips[ 2 ].clip.count == 0,
		   "Full animation table lost a source slot, loop range, or reverse playback" );
	const char repeated[] = "RUN 0 1 -1 10\nRUN 0 1 -1 10";
	Check( ReadRavenAnimationTable( reinterpret_cast<const unsigned char *>( repeated ), sizeof( repeated ) - 1, 22,
									clips, invalid ) &&
			   clips.Num( ) == 1,
		   "Repeated identical animation must retain one binding" );
	Check( !ReadRavenAnimationTable( reinterpret_cast<const unsigned char *>( duplicate ), sizeof( duplicate ) - 1, 22,
									 clips, invalid ) &&
			   clips.Num( ) == 0 && invalid == "run",
		   "Full animation table accepted a duplicate or published partial output" );
}

} // namespace

int main( int argc, char **argv ) {
	Mem_Init( );
	idStr::InitMemory( );
	idDict::Init( );
	Check( argc == 1 || ( argc == 4 && !strcmp( argv[ 1 ], "--score" ) ), "--score <jk2 dms.dat> <jk3 dms.dat>" );
	TestScoreProfiles( );
	if ( argc == 4 ) {
		TestRetailScore( argv[ 2 ], false );
		TestRetailScore( argv[ 3 ], true );
	}
	TestClassSetDontFlee( );
	TestArena( );
	TestRavenSkin( );
	TestRavenClip( );
	TestRavenDoorSoundSets( );
	idDict::Shutdown( );
	idStr::ShutdownMemory( );
	Mem_Shutdown( );
	return 0;
}
