// Copyright (C) 2026 JKX
static void ConvertBspCommand( const idCmdArgs &args ) {
	const bool inspectionMesh =
		args.Argc( ) == 6 && !idStr::Icmp( args.Argv( 1 ), "model" ) && !idStr::Icmp( args.Argv( 5 ), "--bsp-mesh" );
	const bool modelOnly	= idStr::Icmp( args.Argv( 1 ), "model" ) == 0;
	const bool collision	= idStr::Icmp( args.Argv( 1 ), "collision" ) == 0;
	const bool captionsOnly = idStr::Icmp( args.Argv( 1 ), "scene-captions" ) == 0;
	const bool castOnly		= idStr::Icmp( args.Argv( 1 ), "scene-cast" ) == 0;
	if ( castOnly && ( !outputNamespace.academy || args.Argc( ) != 6 ) ) {
		common->Warning( "jkxQ3Convert: scene-cast requires Academy world scene inputs" );
		return;
	}
	const bool scriptOnly	  = castOnly || idStr::Icmp( args.Argv( 1 ), "scene-script" ) == 0;
	const bool scene		  = scriptOnly || captionsOnly || idStr::Icmp( args.Argv( 1 ), "scene" ) == 0;
	const bool extract		  = idStr::Icmp( args.Argv( 1 ), "extract" ) == 0;
	const bool fogInfo		  = idStr::Icmp( args.Argv( 1 ), "fog-info" ) == 0;
	const bool lightsInfo	  = idStr::Icmp( args.Argv( 1 ), "lights-info" ) == 0;
	const bool arenaDef		  = idStr::Icmp( args.Argv( 1 ), "arena-def" ) == 0;
	const bool arenaItems	  = idStr::Icmp( args.Argv( 1 ), "arena-items" ) == 0;
	const bool waypoints	  = idStr::Icmp( args.Argv( 1 ), "waypoints" ) == 0;
	const bool sightGrid	  = idStr::Icmp( args.Argv( 1 ), "sight-grid" ) == 0;
	const bool gridInfo		  = idStr::Icmp( args.Argv( 1 ), "grid-info" ) == 0;
	const bool gridWrite	  = idStr::Icmp( args.Argv( 1 ), "grid-write" ) == 0;
	const bool lightRefresh	  = idStr::Icmp( args.Argv( 1 ), "light-refresh" ) == 0;
	const bool layoutCheck	  = idStr::Icmp( args.Argv( 1 ), "light-layout-check" ) == 0;
	const bool recipeCheck	  = idStr::Icmp( args.Argv( 1 ), "light-layout-recipe-check" ) == 0;
	const bool recipeRefresh  = idStr::Icmp( args.Argv( 1 ), "light-layout-recipe-refresh" ) == 0;
	const bool layoutRefresh  = idStr::Icmp( args.Argv( 1 ), "light-layout-refresh" ) == 0;
	const bool surfaceRefresh = idStr::Icmp( args.Argv( 1 ), "surface-refresh" ) == 0;
	const bool fixtureRefresh = idStr::Icmp( args.Argv( 1 ), "fixture-refresh" ) == 0;
	const bool localAmbience  = idStr::Icmp( args.Argv( 1 ), "jk2-local-ambience" ) == 0;
	const int  argc			  = args.Argc( );
	const bool surfaceRefreshMovers =
		surfaceRefresh && argc > 6 && idStr::Icmp( args.Argv( argc - 1 ), "refresh-movers" ) == 0;
	const int  surfaceRefreshStaticEnd = argc - int( surfaceRefreshMovers );
	const bool surfaceRefreshStaticModels =
		surfaceRefresh && surfaceRefreshStaticEnd > 6 &&
		idStr::Icmp( args.Argv( surfaceRefreshStaticEnd - 1 ), "trim-static-models" ) == 0;
	const int  surfaceRefreshTriangleEnd = surfaceRefreshStaticEnd - int( surfaceRefreshStaticModels );
	const bool surfaceRefreshTriangles =
		surfaceRefresh && surfaceRefreshTriangleEnd > 6 &&
		idStr::Icmp( args.Argv( surfaceRefreshTriangleEnd - 1 ), "trim-world-triangles" ) == 0;
	const int  surfaceRefreshAreaEnd  = surfaceRefreshTriangleEnd - int( surfaceRefreshTriangles );
	const bool surfaceRefreshAreas	  = surfaceRefresh && surfaceRefreshAreaEnd > 6 &&
										idStr::Icmp( args.Argv( surfaceRefreshAreaEnd - 1 ), "trim-area-sides" ) == 0;
	const int  surfaceRefreshDepthEnd = surfaceRefreshAreaEnd - int( surfaceRefreshAreas );
	const bool surfaceRefreshDepth =
		surfaceRefresh && surfaceRefreshDepthEnd == 9 && idStr::Icmp( args.Argv( 6 ), "trim-depth" ) == 0;
	const bool refreshStaticModels =
		lightRefresh && argc > 5 && idStr::Icmp( args.Argv( argc - 1 ), "trim-static-models" ) == 0;
	const int  refreshTriangleEnd = argc - int( refreshStaticModels );
	const bool refreshTriangles	  = lightRefresh && refreshTriangleEnd > 6 &&
									idStr::Icmp( args.Argv( refreshTriangleEnd - 2 ), "trim-world-triangles" ) == 0;
	const int  refreshBakeEnd	  = refreshTriangleEnd - ( refreshTriangles ? 2 : 0 );
	const bool refreshBake =
		lightRefresh && refreshBakeEnd > 5 && idStr::Icmp( args.Argv( refreshBakeEnd - 1 ), "bake-only-points" ) == 0;
	const int  refreshGroupEnd = refreshBakeEnd - int( refreshBake );
	const bool refreshGroup =
		lightRefresh && refreshGroupEnd > 5 && idStr::Icmp( args.Argv( refreshGroupEnd - 1 ), "group-points" ) == 0;
	const int  refreshTrimEnd = refreshGroupEnd - int( refreshGroup );
	const bool refreshTrim = lightRefresh && refreshTrimEnd == 8 && idStr::Icmp( args.Argv( 5 ), "trim-lights" ) == 0;
	const bool skipProvisionalRamps =
		scene && argc >= 8 && idStr::Icmp( args.Argv( argc - 1 ), "skip-provisional-ramps" ) == 0;
	const int  sceneEnd = argc - int( skipProvisionalRamps );
	const bool sceneStaticModels =
		scene && sceneEnd >= 9 && idStr::Icmp( args.Argv( sceneEnd - 2 ), "trim-static-models" ) == 0;
	const int  staticArgc = sceneEnd - ( sceneStaticModels ? 2 : 0 );
	const bool trimWorldTriangles =
		scene && staticArgc >= 7 && idStr::Icmp( args.Argv( staticArgc - 1 ), "trim-world-triangles" ) == 0;
	const int  triangleArgc = trimWorldTriangles ? staticArgc - 1 : staticArgc;
	const bool baseExit =
		scene && triangleArgc >= 8 && idStr::Icmp( args.Argv( triangleArgc - 2 ), "jk2-next-base" ) == 0;
	const int	playerArgc		 = baseExit ? triangleArgc - 2 : triangleArgc;
	const char *playerDefinition = NULL;
	if ( scene && playerArgc >= 8 ) {
		const char *option = args.Argv( playerArgc - 1 );
		if ( idStr::Icmp( option, "jk2-player-kyle" ) == 0 ) {
			playerDefinition = "player_kyle";
		} else if ( idStr::Icmp( option, "jk2-player-e11" ) == 0 ) {
			playerDefinition = "player_bryar_e11";
		} else if ( idStr::Icmp( option, "jk2-player-bryar" ) == 0 ) {
			playerDefinition = "player_bryar";
		}
	}
	const int  optionArgc = playerArgc - int( playerDefinition != NULL );
	const bool areaTrim =
		scene && optionArgc >= 9 && idStr::Icmp( args.Argv( optionArgc - 3 ), "trim-area-sides" ) == 0;
	const int  areaArgc		  = areaTrim ? optionArgc - 3 : optionArgc;
	const bool explicitBrush  = scene && areaArgc >= 7 && idStr::Icmp( args.Argv( areaArgc - 1 ), "brush-world" ) == 0;
	const bool explicitInline = scene && areaArgc >= 7 && idStr::Icmp( args.Argv( areaArgc - 1 ), "inline-world" ) == 0;
	const bool explicitStatic = scene && areaArgc >= 7 && idStr::Icmp( args.Argv( areaArgc - 1 ), "static-world" ) == 0;
	const int  worldArgc	  = areaArgc - int( explicitInline || explicitStatic || explicitBrush );
	const bool emitRunners = scene && worldArgc >= 7 && idStr::Icmp( args.Argv( worldArgc - 1 ), "jk2-runners" ) == 0;
	const bool brushWorld  = explicitBrush || ( emitRunners && !explicitStatic && !explicitInline );
	const bool inlineWorld = brushWorld || explicitInline || ( emitRunners && !explicitStatic );
	const int  runnerArgc  = worldArgc - int( emitRunners );
	const bool bakeOnlyPoints =
		scene && runnerArgc >= 7 && idStr::Icmp( args.Argv( runnerArgc - 1 ), "bake-only-points" ) == 0;
	const int  bakeArgc		= bakeOnlyPoints ? runnerArgc - 1 : runnerArgc;
	const bool groupPoints	= scene && bakeArgc >= 7 && idStr::Icmp( args.Argv( bakeArgc - 1 ), "group-points" ) == 0;
	const int  sceneArgc	= groupPoints ? bakeArgc - 1 : bakeArgc;
	const bool emitSurfaces = scene && ( sceneArgc == 7 || sceneArgc == 10 ) &&
							  idStr::Icmp( args.Argv( sceneArgc - 1 ), "surface-lights" ) == 0;
	const bool trimOption	= scene && ( sceneArgc == 9 || ( sceneArgc == 10 && emitSurfaces ) );
	const bool trimBoth		= trimOption && idStr::Icmp( args.Argv( 6 ), "trim-lights" ) == 0;
	const bool trimPoints	= trimBoth || ( trimOption && idStr::Icmp( args.Argv( 6 ), "trim-points" ) == 0 );
	const bool trimSpots	= trimBoth || ( trimOption && idStr::Icmp( args.Argv( 6 ), "trim-spots" ) == 0 );
	const bool validArgs =
		( ( !baseExit && playerDefinition == NULL ) || emitRunners ) && ( !sceneStaticModels || trimWorldTriangles ) &&
		( !skipProvisionalRamps || emitSurfaces ) && ( !trimWorldTriangles || trimPoints || trimSpots || areaTrim ) &&
		( inspectionMesh || trimPoints || trimSpots ||
		  ( ( modelOnly || collision || scene || extract || localAmbience ) && argc == 5 ) ||
		  ( scene && ( sceneArgc == 6 || ( sceneArgc == 7 && emitSurfaces ) ) ) || ( lightsInfo && argc == 3 ) ||
		  ( fogInfo && argc == 4 ) || ( sightGrid && ( argc == 4 || ( argc == 5 && args.Argv( 2 )[ 0 ] == '@' ) ) ) ||
		  ( ( waypoints || arenaItems || arenaDef ) && argc == 5 ) || ( gridInfo && argc == 6 ) ||
		  ( gridWrite && argc == 5 ) || ( layoutCheck && argc == 4 ) || ( recipeCheck && ( argc == 4 || argc == 5 ) ) ||
		  ( ( layoutRefresh || recipeRefresh || fixtureRefresh ) && argc == 6 ) ||
		  ( lightRefresh && ( refreshTrimEnd == 5 || refreshTrim ) &&
			( !( refreshStaticModels || refreshTriangles ) || refreshTrim ) ) ||
		  ( surfaceRefresh && ( surfaceRefreshDepthEnd == 6 || surfaceRefreshDepth ) &&
			( !surfaceRefreshTriangles || surfaceRefreshDepth || surfaceRefreshAreas ) &&
			( !surfaceRefreshStaticModels || ( surfaceRefreshTriangles && surfaceRefreshAreas ) ) ) );
	if ( !validArgs ) {
		common->Printf( "jkxQ3Convert --title jk2|jk3 [--mod <archive.pk3> ...] plan <retail base directory> "
						"[<title/map> <mode> [developer]]\n" );
		common->Printf( "jkxQ3Convert --title jk2|jk3 [--mod <archive.pk3> ...] inventory <retail base directory>\n" );
		common->Printf( "jkxQ3Convert --title jk2|jk3 pack|loose <retail base directory>\n" );
#ifdef JKX_SETUP
		common->Printf( "jkxQ3Convert --title jk2|jk3 pack-campaign <retail base directory> (catalog worker)\n" );
		common->Printf(
			"jkxQ3Convert --title jk2|jk3 pack-install <retail base directory> (media and campaign worker)\n" );
#endif
		common->Printf( "jkxQ3Convert --title jk2|jk3 pack-scene <title/map> <retail base directory> (worker)\n" );
		common->Printf(
			"jkxQ3Convert --title jk2|jk3 pack-recipe <title/map> <retail base directory> (catalog worker)\n" );
		common->Printf( "jkxQ3Convert --title jk2|jk3 remove\n" );
		common->Printf( "Use @title/map as the scene BSP to read a playable map from the retail base.\n" );
		common->Printf( "jkxQ3Convert [--title jk2|jk3] [--namespace jk2|jk3|jkx] model|collision|scene <OS BSP path> "
						"<model index> "
						"<output stem>\n" );
		common->Printf(
			"jkxQ3Convert scene <OS BSP path> <model index> <output stem> <retail base directory> "
			"[trim-points|trim-spots|trim-lights <spacing> <reference depth>] [surface-lights] "
			"[group-points] [bake-only-points] [jk2-runners] [inline-world|static-world|brush-world] [trim-area-sides "
			"<OS PROC "
			"path> <map geometry CRC>] [jk2-player-bryar|jk2-player-e11|jk2-player-kyle] [jk2-next-base <converted "
			"Base stem>] "
			"[trim-world-triangles "
			"[trim-static-models <reference map stem>]] [skip-provisional-ramps]\n" );
		common->Printf(
			"JK2 campaign scenes default to inline-world; static-world preserves the separate world model.\n" );
		common->Printf( "skip-provisional-ramps creates a topology pass for surface-refresh, not a final scene.\n" );
		common->Printf(
			"jkxQ3Convert model <OS BSP path> <model index|all> <output stem> --bsp-mesh (inspection OBJ and MTL)\n" );
		common->Printf( "jkxQ3Convert extract <OS PK3 path> <logical member> <output stem>\n" );
		common->Printf( "jkxQ3Convert md3-model <retail base directory> <logical MD3 member> [output stem]\n" );
		common->Printf( "jkxQ3Convert shader-info <OS shader source path>\n" );
		common->Printf( "jkxQ3Convert sound <retail base directory> <logical sample> <output stem>\n" );
		common->Printf( "jkxQ3Convert jk2-local-ambience <OS BSP path> <retail base directory> <output stem>\n" );
		common->Printf( "jkxQ3Convert roq <retail base directory> <video member> <output stem>\n" );
		common->Printf( "jkxQ3Convert --title jk3 campaign-assets <retail base> "
						"environment|equipment|presentation|hud-holdables|saber-menu|moves|captions|link|cast-plan|"
						"students-plan|cast|"
						"students|voice|movies|"
						"jaden|academy_reborn|rosh_penin [arguments]\n" );
		common->Printf( "jkxQ3Convert jk2-force-puff <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-hud-holdables <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-crawl <retail base directory> [--batch]\n" );
		common->Printf( "jkxQ3Convert jk2-objectives <retail base directory> [--batch]\n" );
		common->Printf(
			"jkxQ3Convert --title jk3 --namespace jk3 scene-script|scene-cast <OS BSP path> 0 <scene stem> <retail "
			"base directory>\n" );
		common->Printf( "jkxQ3Convert scene-script <OS BSP path> 0 <scene stem> <retail base directory> jk2-runners "
						"[scene options]\n" );
		common->Printf( "jkxQ3Convert scene-captions <OS BSP path> 0 <scene stem> <retail base directory> jk2-runners "
						"[scene options]\n" );
		common->Printf( "jkxQ3Convert jk2-cinematic-hand-props <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-cinematic3-actors <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-cinematic2-actors <retail base directory>\n" );
		common->Printf( "jkxQ3Convert --title jk3 campaign-beasts <retail base directory>\n" );
		common->Printf( "jkxQ3Convert --title jk3 arena-actors <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-bridge-actors <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-facial-poses <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-shuttle-guards <retail base directory> [--definition-only]\n" );
		common->Printf( "jkxQ3Convert jk2-anatomical-stormtrooper <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-lab-miners <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-security <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-e11-view <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-bryar-view <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-bryar <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-e11 <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-baton <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-baton-view <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-bowcaster <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-disruptor-view <retail base directory>\n" );
		common->Printf( "jkxQ3Convert impact-media <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-disruptor <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-deployable-definitions\n" );
		common->Printf( "jkxQ3Convert jk2-player-tripmine <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-detpack <retail base directory>\n" );
		common->Printf( "jkxQ3Convert [--title jk2|jk3] hit-feedback|body-effects <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-arsenal-data <retail base directory> [--batch]\n" );
		common->Printf( "jkxQ3Convert jk2-arsenal-pickups <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-repeater-view <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-repeater <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-flechette-view <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-flechette <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-rocket-view <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-rocket <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-demp2 <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-thermal <retail base directory> [--definition-only]\n" );
		common->Printf( "jkxQ3Convert jk2-e11-effects <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-turret-effects <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-kyle-presentation <retail base directory> [--mesh-only]\n" );
		common->Printf( "jkxQ3Convert jk2-jedi-hilts <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-player-saber <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-<duelist> <retail base directory> [--definition-only|--mesh-only]\n"
						"  duelists: luke, tavion, desann, reborn, rebornacrobat, rebornforceuser, rebornfencer, "
						"rebornboss, shadowtrooper, shadowtrooper2, jedi, jedi2, jeditrainer\n" );
		common->Printf( "jkxQ3Convert --title jk2 outcast-gameplay-sounds <retail base directory>\n" );
		common->Printf( "jkxQ3Convert outcast-saber-sounds <retail base directory>\n" );
		common->Printf( "jkxQ3Convert saber-bounce <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-saber-contacts <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-saber-directions <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-saber-styles <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-default-imperial <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-post-booth\n" );
		common->Printf( "jkxQ3Convert jk2-base-mouse <retail base directory> [--actor-only]\n" );
		common->Printf( "jkxQ3Convert jk2-base-crystal <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-generator <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-bridge-crate <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-crystal-break <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-cutter-machine <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-cinematic-crystal <retail base directory>\n" );
		common->Printf( "jkxQ3Convert fixed-beam-assets <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-force-lightning <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-ceiling-turret <retail base directory> [--definition-only]\n" );
		common->Printf( "jkxQ3Convert jk2-sentry-model <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-interrogator-media <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-mark-media <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-mine-media <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-remote-media <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-probe-media <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-turret-impact-images <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-probe-debris <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-gonk <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-security-cameras <retail base directory>\n" );
		common->Printf( "jkxQ3Convert level-score <level name> <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-humanoid-af <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-force-audio <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-sentry-sounds <retail base directory>\n" );
		for ( const npcVoiceBundle_t &bundle : npcVoiceBundles ) {
			common->Printf( "jkxQ3Convert %s <retail base directory> [refresh]\n", bundle.command );
		}
		common->Printf( "jkxQ3Convert jk2-npc-footsteps <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-mp-splashes <retail base directory>\n" );
		common->Printf( "jkxQ3Convert --title <jk2|jk3> menu-audit <retail base directory>\n" );
		common->Printf( "jkxQ3Convert --title <jk2|jk3> arena-text <retail base directory> [--installed-images]\n" );
		common->Printf( "jkxQ3Convert --title jk2 jk2-force-labels-stage <retail base directory>\n" );
		common->Printf( "jkxQ3Convert --title jk3 jk3-force-labels-stage <retail base directory>\n" );
		common->Printf( "jkxQ3Convert --title <jk2|jk3> <jk2-deployables|jk3-deployables> <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-anim-sounds <retail base directory>\njkxQ3Convert jk2-victory <retail base "
						"directory>\n" );
		common->Printf( "jkxQ3Convert jk2-bacta <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-reticles <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-shield-pickups <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-cargo-assets <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-force-crystal <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-rack-items <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-floor-stations <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-base-tripmine <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-post-hall-trail <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-jan-crouch <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-jan-lift <retail base directory>\n" );
		common->Printf( "jkxQ3Convert jk2-jan-gameplay <retail base directory>\n" );
		common->Printf(
			"jkxQ3Convert jk2-npc-animations <retail base directory> <GLM> <GLA> <native mesh stem> [anatomical]\n" );
		common->Printf( "jkxQ3Convert jk2-jan-armed <retail base directory>\n" );
		common->Printf( "jkxQ3Convert script-clips <map|*> <retail base directory> [actor]\n" );
		common->Printf(
			"jkxQ3Convert skeletal-clip <retail base directory> <GLM member> <GLA member> <output stem> <clip "
			"name> [root units/sec] [anatomical]\n" );
		common->Printf( "jkxQ3Convert skeletal-anim <retail base directory> <GLM member> <GLA member> <output stem> "
						"<first frame> <count> <fps>\n" );
		common->Printf( "jkxQ3Convert skeletal-skin <retail base directory> <GLM member> <GLA member|*default> <skin "
						"member|-> <output stem> [actor-fill|actor-slots|portrait|contact-tag]\n" );
		common->Printf(
			"jkxQ3Convert skeletal-markers <retail base directory> <GLM member> <GLA member> <actor stem>\n" );
		common->Printf( "jkxQ3Convert skeletal-tags <retail base directory> <GLM member> <GLA member|*default>\n" );
		common->Printf(
			"jkxQ3Convert skeletal-mesh <retail base directory> <GLM member> <GLA member|*default> <output stem>\n" );
		common->Printf( "jkxQ3Convert icarus-audit <retail base directory>\n" );
		common->Printf( "jkxQ3Convert icarus-library <retail base directory>\n" );
		common->Printf( "jkxQ3Convert icarus-map-info <retail base directory> <logical BSP member>\n" );
		common->Printf( "jkxQ3Convert icarus-info <retail base directory> <logical IBI member>\n" );
		common->Printf( "jkxQ3Convert icarus-translate <retail base directory> <logical IBI member> <output stem> "
						"[actor-spawn]\n" );
		common->Printf( "jkxQ3Convert lights-info <OS BSP path>\n" );
		common->Printf( "jkxQ3Convert light-layout-check <retail JK2 ffa_bespin BSP path> <JSON profile path>\n" );
		common->Printf(
			"jkxQ3Convert light-overlap <fixture map stem> <output stem> <0-25> <on|off> <1|1/3|1/2|2/3>\n" );
		common->Printf( "jkxQ3Convert light-layout-recipe-check <retail JK2 ffa_bespin BSP path> <JSON recipe path> "
						"[receiver count]\n" );
		common->Printf( "jkxQ3Convert light-layout-refresh <retail JK2 ffa_bespin BSP path> <JSON profile path> <input "
						"stem> <output stem>\n" );
		common->Printf( "jkxQ3Convert light-layout-recipe-refresh <retail JK2 ffa_bespin BSP path> <JSON recipe path> "
						"<input stem> <output stem>\n" );
		common->Printf(
			"jkxQ3Convert fixture-refresh <OS BSP path> <input stem> <output stem> <retail base directory>\n" );
		common->Printf( "jkxQ3Convert surface-refresh <OS BSP path> <input stem> <output stem> <retail base directory> "
						"[trim-depth <spacing> <reference depth>] [trim-area-sides] [trim-world-triangles] "
						"[trim-static-models] [refresh-movers]\n" );
		common->Printf( "jkxQ3Convert light-refresh <OS BSP path> <input stem> <output stem> "
						"[trim-lights <spacing> <reference depth>] [group-points] [bake-only-points] "
						"[trim-world-triangles <retail base directory>] [trim-static-models]\n" );
		common->Printf(
			"jkxQ3Convert --title jk2|jk3 arena-def <OS BSP path> <output stem> <retail base directory>\n" );
		common->Printf( "jkxQ3Convert arena-items <OS BSP path> <output stem> <retail base directory>\n" );
		common->Printf( "jkxQ3Convert waypoints <OS BSP path> <output stem> <retail base directory>\n" );
		common->Printf( "jkxQ3Convert sight-grid <OS BSP path> <output stem>\n" );
		common->Printf( "jkxQ3Convert grid-info <OS BSP path> <x> <y> <z>\n" );
		common->Printf( "jkxQ3Convert grid-sample <x> <y> <z> <nx> <ny> <nz> [neighbors]\n" );
		common->Printf(
			"jkxQ3Convert grid-write <OS BSP path> <maps/q3convert/... without extension> <probe budget>\n" );
		common->Printf( "jkxQ3Convert proc-area <OS PROC path> <native map geometry CRC> <x> <y> <z> [bounds]\n" );
		common->Printf( "jkxQ3Convert fog-info <OS BSP path> <fog index>\n" );
		common->Printf(
			"jkxQ3Convert material <retail base directory> <shader member or -> <shader name> <output stem>\n" );
		common->Printf(
			"Writes converted assets under fs_savepath; source materials and gameplay require conversion.\n" );
		return;
	}
	if ( !lightsInfo && !fogInfo && !sightGrid && !waypoints && !arenaItems && !arenaDef && !gridInfo && !gridWrite &&
		 !layoutCheck && !recipeCheck && !layoutRefresh && !recipeRefresh &&
		 !idGameDirPolicy::IsPortableSegment( args.Argv( 4 ) ) ) {
		common->Warning( "jkxQ3Convert: output stem must be one portable filename segment" );
		return;
	}
	if ( extract ) {
		ExtractArchive( args );
		return;
	}
	lwoSettings_t settings;
	settings.geometry.limits = ConversionContext( ).limits;
	idList<unsigned char> bytes;
	const char			 *sourceBsp = args.Argv( 2 );
	if ( ( scene || waypoints || sightGrid ) && sourceBsp[ 0 ] == '@' ) {
		const mapEntry_t *map	= FindMap( sourceBsp + 1, "sp", false );
		const char		 *title = outputNamespace.academy ? "jk3" : "jk2";
		assetSet_t		  assets;
		assetReference_t  ref;
		const int		  stemIndex = scene ? 4 : 3;
		const int		  baseIndex = stemIndex + 1;
		if ( !map || map->derived || argc <= baseIndex || idStr::Cmpn( map->id, title, 3 ) ||
			 idStr::Cmp( map->id + 4, args.Argv( stemIndex ) ) || ( scene && idStr::Cmp( args.Argv( 3 ), "0" ) ) ||
			 !OpenSources( args.Argv( baseIndex ), assets, settings.geometry.limits ) ||
			 !assets.Find( map->source, ref ) || !assets.Read( ref, bytes ) || bytes.Num( ) < 152 ||
			 uint64_t( bytes.Num( ) ) + 65536 > settings.geometry.limits.memoryLimit ) {
			common->Warning( "jkxQ3Convert: unavailable or invalid playable scene %s for %s", sourceBsp, title );
			return;
		}
		sourceBsp = map->source;
		char hash[ 65 ];
		HashSourceBytes( bytes, hash );
		common->Printf( "jkxQ3Convert: scene input %s %d %s\n", sourceBsp, bytes.Num( ), hash );
	} else {
		idFileLocal input( fileSystem->OpenExplicitFileRead( args.Argv( 2 ) ) );
		if ( static_cast<idFile *>( input ) == NULL ) {
			common->Warning( "jkxQ3Convert: cannot open source BSP '%s'", args.Argv( 2 ) );
			return;
		}
		const int length = input->Length( );
		if ( length < 152 || uint64_t( length ) + 65536 > settings.geometry.limits.memoryLimit ) {
			common->Warning( "jkxQ3Convert: source length is invalid or exceeds the working-memory budget" );
			return;
		}
		bytes.SetNum( length );
		int read = 0;
		while ( read < length ) {
			const int remaining = length - read;
			const int wanted	= remaining < 1048576 ? remaining : 1048576;
			const int received	= input->Read( bytes.Ptr( ) + read, wanted );
			if ( received <= 0 || received > wanted ) {
				common->Warning( "jkxQ3Convert: incomplete source BSP read" );
				return;
			}
			read += received;
		}
	}
	outputNamespace.ruleStem[ 0 ] = 0;
	// A fitted output has a different name, but must use the source BSP's
	// emission rules to replace the same projectors as the initial scene.
	if ( scene || surfaceRefresh ) {
		idStr path = sourceBsp;
		path.BackSlashesToSlashes( );
		idStr sourceName;
		path.ExtractFileBase( sourceName );
		sourceName.ToLower( );
		if ( sourceName.Length( ) >= int( sizeof( outputNamespace.ruleStem ) ) ) {
			return;
		}
		idStr::Copynz( outputNamespace.ruleStem, sourceName, sizeof( outputNamespace.ruleStem ) );
	}
	bspView_t bsp;
	if ( !bsp.Open( bytes.Ptr( ), bytes.Num( ), settings.geometry.limits ) ) {
		common->Warning( "jkxQ3Convert: %s (lump %d, record %d)", bspView_t::ErrorText( bsp.Diagnostic( ).error ),
						 bsp.Diagnostic( ).lump, bsp.Diagnostic( ).record );
		return;
	}
	if ( localAmbience ) {
		const char *stem   = args.Argv( 4 );
		const idStr output = idStr( "maps/q3convert/" ) + stem + ".ambience";
		if ( strlen( stem ) > 80 || fileSystem->ReadFile( output, NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: invalid or existing local ambience output '%s'", output.c_str( ) );
			return;
		}
		assetSet_t assets;
		idStr	   entitiesText;
		idStrList  owned;
		uint64_t   outputBudget = 32u * 1024u * 1024u;
		uint64_t   work			= settings.geometry.limits.maximumReferences;
		if ( !OpenSources( args.Argv( 3 ), assets ) ||
			 !ExportLocalAmbience( bsp, assets, stem, false, entitiesText, outputBudget, work, owned ) ||
			 uint64_t( entitiesText.Length( ) ) > outputBudget ||
			 !PublishGeneratedFile( output, entitiesText.c_str( ), entitiesText.Length( ) ) ) {
			for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
				fileSystem->RemoveFileChecked( owned[ i ] );
			}
			common->Warning( "jkxQ3Convert: local ambience export failed for '%s'", stem );
		}
		return;
	}
	if ( fixtureRefresh ) {
		RefreshFixtureLighting( args, bsp, bytes );
		return;
	}
	if ( surfaceRefresh ) {
		RefreshSurfaceLighting( args, bsp, bytes, surfaceRefreshDepth, surfaceRefreshAreas, surfaceRefreshTriangles,
								surfaceRefreshStaticModels, surfaceRefreshMovers );
		return;
	}
	if ( layoutCheck || recipeCheck || layoutRefresh || recipeRefresh ) {
		int receiverCount = recipeRefresh ? 4096 : 0;
		if ( recipeCheck && argc == 5 &&
			 ( !ModelIndex( args.Argv( 4 ), 8193, receiverCount ) || receiverCount == 0 ) ) {
			common->Warning( "jkxQ3Convert: Bespin receiver count must be between 1 and 8192" );
			return;
		}
		const bool publish = layoutRefresh || recipeRefresh;
		CheckBespinLightLayout( args.Argv( 3 ), bsp, bytes, settings.geometry.limits, publish ? args.Argv( 4 ) : NULL,
								publish ? args.Argv( 5 ) : NULL, recipeCheck || recipeRefresh, receiverCount );
		return;
	}
	if ( lightRefresh ) {
		RefreshRetainedLighting( args, bsp, bytes, refreshGroup, refreshBake, refreshTrim, refreshStaticModels,
								 refreshTriangles ? args.Argv( refreshTriangleEnd - 1 ) : NULL );
		return;
	}
	if ( arenaDef ) {
		const char *stem = args.Argv( 3 );
		idStr		mapName;
		idStr( sourceBsp ).ExtractFileBase( mapName );
		assetSet_t				   assets;
		arena_t					   arena;
		idFile_Memory			   waypointsData;
		idList<icarusSoundEntry_t> objectiveSounds;
		idStrList				   owned;
		if ( !idGameDirPolicy::IsPortableSegment( stem ) || strlen( stem ) > 80 || mapName.Icmp( stem ) ||
			 !OpenSources( args.Argv( 4 ), assets, settings.geometry.limits ) ||
			 !ReadMultiplayerArena( assets, bsp, bytes.Ptr( ), args.Argv( 2 ), arena, waypointsData ) ||
			 arena.longName.IsEmpty( ) || !arena.Playable( ) ||
			 ( ( arena.saga || arena.siege ) && !BindObjectiveSounds( assets, stem, arena, objectiveSounds ) ) ||
			 !PublishMultiplayerArena( arena, stem, owned, true ) ) {
			common->Warning( "jkxQ3Convert: failed arena declaration audit for %s", stem );
		}
		return;
	}
	if ( arenaItems ) {
		const char *stem = args.Argv( 3 );
		idStr		mapName;
		idStr( sourceBsp ).ExtractFileBase( mapName );
		idStrList owned;
		idStr	  items;
		if ( !idGameDirPolicy::IsPortableSegment( stem ) || mapName.Icmp( stem ) ||
			 !ExportArenaItems( bsp, args.Argv( 4 ), stem, items, owned ) || items.IsEmpty( ) ||
			 !PublishGeneratedFile( outputNamespace.Map( stem ) + ".items", items.c_str( ), items.Length( ) ) ) {
			for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
				fileSystem->RemoveFileChecked( owned[ i ] );
			}
			common->Warning( "jkxQ3Convert: failed arena item export for %s", stem );
			return;
		}
		common->Printf( "jkxQ3Convert: wrote arena items for %s\n", stem );
		return;
	}
	if ( waypoints ) {
		const char *stem = args.Argv( 3 );
		idStr		mapName;
		idStr( sourceBsp ).ExtractFileBase( mapName );
		assetSet_t		 assets;
		assetReference_t reference;
		idList<byte>	 graph;
		idFile_Memory	 compact;
		if ( !idGameDirPolicy::IsPortableSegment( stem ) || !idGameDirPolicy::IsPortableSegment( mapName ) ||
			 !OpenSources( args.Argv( 4 ), assets ) || !assets.Find( "maps/" + mapName + ".nav", reference ) ||
			 !assets.Read( reference, graph, 64u * 1024u * 1024u ) ||
			 !WriteWaypoints( graph.Ptr( ), graph.Num( ), MD4_BlockChecksum( bytes.Ptr( ), bytes.Num( ) ), compact ) ||
			 !PublishGeneratedFile( outputNamespace.Map( stem ) + ".waypoints", compact.GetDataPtr( ),
									compact.Length( ) ) ) {
			common->Warning( "jkxQ3Convert: failed waypoint export for %s", stem );
			return;
		}
		common->Printf( "jkxQ3Convert: wrote retail waypoint graph for %s\n", stem );
		return;
	}
	if ( sightGrid ) {
		if ( !WriteSightGrid( bsp, settings.geometry.limits, args.Argv( 3 ) ) ) {
			common->Warning( "jkxQ3Convert: sight grid export failed" );
		} else {
			common->Printf( "jkxQ3Convert: wrote directed sight grid for %s\n", args.Argv( 3 ) );
		}
		return;
	}
	if ( gridWrite ) {
		WriteSourceAmbientGrid( args, bsp, bytes.Ptr( ), bytes.Num( ), settings.geometry.limits );
		return;
	}
	if ( gridInfo ) {
		double point[ 3 ];
		for ( int axis = 0; axis < 3; ++axis ) {
			const char *coordinate = args.Argv( axis + 3 );
			char	   *end;
			point[ axis ] = strtod( coordinate, &end );
			if ( end == coordinate || *end != '\0' ) {
				common->Warning( "jkxQ3Convert: expected finite source grid coordinates" );
				return;
			}
		}
		entityView_t	   entities;
		sourceGridView_t   grid;
		sourceGridSample_t sample;
		uint64_t		   remainingWork = settings.geometry.limits.maximumReferences;
		if ( !entities.Open( bsp ) || !grid.Open( bsp, entities, settings.geometry.limits, remainingWork ) ) {
			common->Warning( "jkxQ3Convert: source grid decode failed (entity error %d, grid error %d)",
							 int( entities.Diagnostic( ).error ), int( grid.Error( ) ) );
			return;
		}
		if ( !grid.Sample( point, sample ) ) {
			common->Warning( "jkxQ3Convert: cannot sample source grid at the supplied coordinates" );
			return;
		}
		const sourceGridLayout_t &layout = grid.Layout( );
		common->Printf( "jkxQ3Convert: source grid %d %d %d origin (%g %g %g) spacing (%g %g %g)\n",
						layout.dimensions[ 0 ], layout.dimensions[ 1 ], layout.dimensions[ 2 ], layout.origin[ 0 ],
						layout.origin[ 1 ], layout.origin[ 2 ], double( layout.spacing[ 0 ] ),
						double( layout.spacing[ 1 ] ), double( layout.spacing[ 2 ] ) );
		common->Printf( "jkxQ3Convert: source grid raw ambient (%.9f %.9f %.9f) direct (%.9f %.9f %.9f) weight %.9f\n",
						sample.ambient[ 0 ], sample.ambient[ 1 ], sample.ambient[ 2 ], sample.direct[ 0 ],
						sample.direct[ 1 ], sample.direct[ 2 ], sample.validWeight );
		return;
	}
	if ( fogInfo ) {
		int			index;
		fogVolume_t volume;
		if ( !ModelIndex( args.Argv( 3 ), bsp.RecordCount( LUMP_FOGS ), index ) ||
			 !DecodeFogVolume( bsp, index, volume ) ) {
			common->Warning( "jkxQ3Convert: invalid fog index or unsupported source fog brush layout" );
			return;
		}
		common->Printf( "jkxQ3Convert: fog %d shader '%s' brush %d visible side %d\n", index, volume.source.shader,
						volume.source.brush, volume.source.visibleSide );
		if ( volume.global ) {
			common->Printf( "jkxQ3Convert: global fog\n" );
		} else {
			common->Printf( "jkxQ3Convert: fog bounds (%g %g %g) (%g %g %g)\n", double( volume.bounds[ 0 ][ 0 ] ),
							double( volume.bounds[ 0 ][ 1 ] ), double( volume.bounds[ 0 ][ 2 ] ),
							double( volume.bounds[ 1 ][ 0 ] ), double( volume.bounds[ 1 ][ 1 ] ),
							double( volume.bounds[ 1 ][ 2 ] ) );
		}
		if ( volume.hasEntryPlane ) {
			common->Printf( "jkxQ3Convert: outward fog entry plane (%g %g %g) distance %g\n",
							double( volume.entryPlane.normal[ 0 ] ), double( volume.entryPlane.normal[ 1 ] ),
							double( volume.entryPlane.normal[ 2 ] ), double( volume.entryPlane.distance ) );
		}
		return;
	}
	if ( lightsInfo ) {
		entityView_t	   entities;
		retainedLightSet_t lights;
		if ( !entities.Open( bsp ) || !lights.Open( entities, uint64_t( bytes.Num( ) ) ) ) {
			common->Warning(
				"jkxQ3Convert: retained light decode failed (entity error %d, light error %d, source %d, target %d)",
				int( entities.Diagnostic( ).error ), int( lights.Diagnostic( ).error ),
				lights.Diagnostic( ).sourceEntity, lights.Diagnostic( ).targetEntity );
			return;
		}
		int spots		= 0;
		int zero		= 0;
		int startOff	= 0;
		int subtractive = 0;
		for ( int i = 0; i < lights.Count( ); ++i ) {
			spots += lights.Light( i )->targetEntity != -1 ? 1 : 0;
			zero += lights.Light( i )->zeroContribution ? 1 : 0;
			startOff += lights.Light( i )->startOff ? 1 : 0;
			subtractive += lights.Light( i )->subtractive ? 1 : 0;
		}
		common->Printf( "jkxQ3Convert: %d retained lights, %d targeted, %d zero-contribution, %d start-off, %d "
						"subtractive; no lights omitted or generated\n",
						lights.Count( ), spots, zero, startOff, subtractive );
		return;
	}
	int model;
	if ( inspectionMesh && !idStr::Icmp( args.Argv( 3 ), "all" ) ) {
		model = -1;
	} else if ( !ModelIndex( args.Argv( 3 ), bsp.RecordCount( LUMP_MODELS ), model ) ) {
		common->Warning( "jkxQ3Convert: invalid source model index" );
		return;
	}
	if ( inspectionMesh ) {
		ExportInspectionMesh( bsp, model, args.Argv( 4 ), settings );
		return;
	}
	if ( !modelOnly ) {
		if ( scene && argc >= 6 ) {
			lightRaySettings_t trim;
			if ( scriptOnly && outputNamespace.academy && ( model != 0 || emitRunners ) ) {
				common->Warning( "jkxQ3Convert: Academy scene-script requires world model 0 without jk2-runners" );
				return;
			}
			if ( ( captionsOnly || ( scriptOnly && !outputNamespace.academy ) ) && !emitRunners ) {
				common->Warning(
					"jkxQ3Convert: script and caption refresh require the original scene's jk2-runners options" );
				return;
			}
			if ( ( emitSurfaces || groupPoints || bakeOnlyPoints || emitRunners ) && model != 0 ) {
				common->Warning( "jkxQ3Convert: surface-lights, group-points and jk2-runners require world model 0" );
				return;
			}
			if ( trimPoints || trimSpots ) {
				char *spacingEnd;
				char *depthEnd;
				trim.spacing		= strtod( args.Argv( 7 ), &spacingEnd );
				trim.referenceDepth = strtod( args.Argv( 8 ), &depthEnd );
				if ( model != 0 || *spacingEnd != '\0' || *depthEnd != '\0' || PointTrimSegments( trim ) == 0 ) {
					common->Warning( "jkxQ3Convert: light trimming requires model 0 and a positive grid of at most 51 "
									 "segments per face" );
					return;
				}
			}
			if ( inlineWorld && model != 0 ) {
				common->Warning( "jkxQ3Convert: inline-world requires model 0" );
				return;
			}
			uint32_t projectorMapCRC = 0;
			if ( areaTrim ) {
				const char				*crc = args.Argv( optionArgc - 1 );
				char					*end;
				const unsigned long long parsed = strtoull( crc, &end, 10 );
				if ( model != 0 || *crc < '0' || *crc > '9' || *end != '\0' || parsed > UINT32_MAX ) {
					common->Warning(
						"jkxQ3Convert: area side fitting requires model 0 and an unsigned map geometry CRC" );
					return;
				}
				projectorMapCRC = uint32_t( parsed );
			}
			if ( trimWorldTriangles && model != 0 ) {
				common->Warning( "jkxQ3Convert: world triangle trimming requires model 0" );
				return;
			}
			idMapFile staticMap;
			uint64_t  staticMapBytes = 0;
			if ( sceneStaticModels &&
				 !ReadSceneStaticOccluders( args.Argv( sceneEnd - 1 ), bytes, staticMap, staticMapBytes ) ) {
				return;
			}
			int siblings = 0;
			for ( int index = 0; index < submap::COUNT; ++index ) {
				if ( index && !( siblings & ( 1 << index ) ) ) {
					continue;
				}
				const submap::variant_t variant	   = submap::variant_t( index );
				const idStr				output	   = idStr( args.Argv( 4 ) ) + submap::Suffix( variant );
				int						additional = -1;
				ExportLitScene( bsp, bytes.Ptr( ), model, output, args.Argv( 5 ), trimPoints ? &trim : NULL,
								trimSpots ? &trim : NULL, emitSurfaces, groupPoints, emitRunners,
								areaTrim ? args.Argv( optionArgc - 2 ) : NULL, projectorMapCRC, inlineWorld,
								bakeOnlyPoints, baseExit ? args.Argv( triangleArgc - 1 ) : NULL, trimWorldTriangles,
								NULL, false, NULL, sceneStaticModels ? &staticMap : NULL, staticMapBytes, NULL,
								playerDefinition, skipProvisionalRamps, sourceBsp, captionsOnly, scriptOnly, brushWorld,
								castOnly, variant, &additional );
				if ( additional < 0 || scriptOnly || captionsOnly ) {
					return;
				}
				siblings |= additional;
			}
			if ( siblings ) {
				idFile_Memory manifest;
				manifest.WriteInt( siblings );
				uint64_t  budget = 4;
				idStrList owned;
				if ( !PublishSceneGraph( outputNamespace.Map( args.Argv( 4 ) ) + ".submaps", manifest, budget,
										 owned ) ) {
					common->Warning( "jkxQ3Convert: could not publish submap choices for %s", args.Argv( 4 ) );
				}
			}
			return;
		}
		ExportMap( bsp, bytes.Ptr( ), model, args.Argv( 4 ), scene );
		return;
	}
	idStr output = outputNamespace.Assets( "models" );
	output += args.Argv( 4 );
	output += ".lwo";
	const idStr staged = output + ".pending";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( staged, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: destination or pending output already exists; refusing to overwrite it" );
		return;
	}
	lwoReport_t report;
	bool		success = false;
	{
		idFileLocal destination( fileSystem->OpenFileWrite( staged ) );
		if ( static_cast<idFile *>( destination ) == NULL ) {
			common->Warning( "jkxQ3Convert: cannot create pending model output" );
			return;
		}
		success = WriteLwoModel( bsp, model, *static_cast<idFile *>( destination ), settings, report );
		if ( success ) {
			success = destination->Sync( );
		}
	}
	if ( !success || !fileSystem->PromoteFile( staged, output ) ) {
		fileSystem->RemoveFileChecked( staged );
		common->Warning( "jkxQ3Convert: model export failed (format %d, geometry %d, surface %d)", int( report.error ),
						 int( report.geometry.error ), report.geometry.sourceIndex );
		return;
	}
	common->Printf( "jkxQ3Convert: wrote %s (%u vertices, %u triangles, %d materials)\n", output.c_str( ),
					unsigned( report.vertices ), unsigned( report.triangles ), report.materials );
	common->Printf(
		"jkxQ3Convert: native model export only; materials, scene collision, visibility and campaign remain "
		"unqualified.\n" );
}
