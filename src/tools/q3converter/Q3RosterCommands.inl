// Copyright (C) 2026 JKX
#include "Q3MenuAudit.inl"

static bool DispatchRosterCommand( const idCmdArgs &args ) {
	if ( args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "menu-audit" ) ) {
		if ( !AuditRetailMenus( args.Argv( 2 ) ) ) {
			common->Warning( "jkxQ3Convert: retail menu inventory failed" );
		}
		return true;
	}
	if ( args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "classic-controls" ) ) {
		assetSet_t assets;
		idStrList	fonts;
		const idStr title = outputNamespace.academy ? "jk3" : "jk2";
		if ( OpenSources( args.Argv( 2 ), assets ) && ExportHomeMedia( assets, title, fonts ) ) {
			ExportControlPage( assets, title );
		}
		return true;
	}
	if ( !idStr::Icmp( args.Argv( 1 ), "arena-text" ) &&
		 ( args.Argc( ) == 3 || ( args.Argc( ) == 4 && !idStr::Icmp( args.Argv( 3 ), "--installed-images" ) ) ) ) {
		outputNamespace.installedMenuImages = args.Argc( ) == 4;
		ExportArenaText( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && outputNamespace.academy && !idStr::Icmp( args.Argv( 1 ), "campaign-beasts" ) ) {
		ExportCampaignBeasts( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && outputNamespace.academy && !idStr::Icmp( args.Argv( 1 ), "arena-actors" ) ) {
		ExportArenaCast( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 &&
		 !idStr::Icmp( args.Argv( 1 ), outputNamespace.academy ? "jk3-deployables" : "jk2-deployables" ) ) {
		ExportArenaDeployables( args.Argv( 2 ) );
		return true;
	}
	const bool academy = outputNamespace.academy;
	if ( args.Argc( ) == 3 &&
		 !idStr::Icmp( args.Argv( 1 ), academy ? "jk3-force-labels-stage" : "jk2-force-labels-stage" ) ) {
		outputNamespaceScope_t scope( outputNamespace.assets );
		outputNamespace.stageRoster = true;
		assetSet_t assets;
		idStrList  owned;
		if ( !OpenSources( args.Argv( 2 ), assets ) || !ExportForceLabels( assets, academy, owned ) ) {
			common->Warning( "jkxQ3Convert: Force label export failed" );
			return true;
		}
		common->Printf( "jkxQ3Convert: exported %s Force labels\n", academy ? "Academy" : "Outcast" );
		return true;
	}
	const bool stageRoster =
		!idStr::Icmp( args.Argv( 1 ), outputNamespace.academy ? "jk3-bots-stage" : "jk2-bots-stage" );
	if ( ( args.Argc( ) == 3 || args.Argc( ) == 4 ) &&
		 ( stageRoster || !idStr::Icmp( args.Argv( 1 ), outputNamespace.academy ? "jk3-bots" : "jk2-bots" ) ) ) {
		outputNamespaceScope_t scope( outputNamespace.assets );
		outputNamespace.stageRoster = stageRoster;
		const char *primary			= args.Argv( 3 );
		if ( !ExportBotRoster( args.Argv( 2 ), *primary ? primary : "botfiles/bots.txt" ) ) {
			common->Warning( "jkxQ3Convert: bot roster export failed" );
		}
		return true;
	}
	return false;
}
