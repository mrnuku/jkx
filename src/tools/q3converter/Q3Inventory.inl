// Copyright (C) 2026 JKX
// Included in the converter namespace after OpenSources. Audit the same
// ordered archive set and lookup rule used by actual import jobs.
static bool WriteInventory( idFile &file, const assetSet_t &assets, const idList<idStr> &names,
							const bspSettings_t &limits, int &entries, int &effective ) {
	const char header[] = "archive\tordinal\tpath\tbytes\ttype\tdisposition\treason\twinner_archive\twinner_ordinal\n";
	const int  length	= sizeof( header ) - 1;
	if ( file.Write( header, length ) != length ) {
		return false;
	}
	for ( int i = 0; i < assets.Count( ); ++i ) {
		const archiveView_t *archive = assets.Archive( i );
		for ( int j = 0; j < archive->Count( ); ++j ) {
			if ( uint64_t( entries ) >= limits.maximumReferences ||
				 ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
				return false;
			}
			const archiveEntry_t *member = archive->Entry( j );
			assetReference_t	  winner;
			if ( !assets.Find( member->name, winner ) ) {
				return false;
			}
			const archiveEntry_t *selected = assets.Archive( winner.archive )->Entry( winner.entry );
			const inventoryPlan_t plan	   = InventoryPlan( member->name );
			const bool			  active   = winner.archive == i && winner.entry == j;
			const char			 *reason   = winner.archive == i ? "duplicate_member" : "later_archive";
			idStr				  row;
			sprintf( row, "%s\t%d\t%s\t%u\t%s\t%s\t%s\t%s\t%d\n", names[ i ].c_str( ), member->ordinal, member->name,
					 member->size, plan.type, active ? plan.disposition : "overridden", active ? plan.reason : reason,
					 names[ winner.archive ].c_str( ), selected->ordinal );
			if ( file.Write( row.c_str( ), row.Length( ) ) != row.Length( ) ) {
				return false;
			}
			++entries;
			if ( active ) {
				++effective;
			}
		}
	}
	return true;
}

static bool ExportInventory( const char *title, const char *base ) {
	assetSet_t			assets;
	const conversionContext_t &context = ConversionContext( );
	const idStrList			  &names   = context.index.Names( );
	const bspSettings_t		  &limits  = context.limits;
	if ( !OpenSources( base, assets, limits ) ) {
		return false;
	}
	for ( int i = 0; i < names.Num( ); ++i ) {
		if ( strpbrk( names[ i ].c_str( ), "\t\r\n" ) != NULL ) {
			return false;
		}
	}
	const idStr output	= idStr( "reports/" ) + title + "_inventory.tsv";
	const idStr pending = output + ".pending";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: inventory destination already exists for %s", title );
		return false;
	}
	int	 entries   = 0;
	int	 effective = 0;
	bool success   = false;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			return false;
		}
		success = WriteInventory( *static_cast<idFile *>( file ), assets, names, limits, entries, effective ) &&
				  file->Sync( );
	}
	if ( !success || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	common->Printf( "jkxQ3Convert: inventory %s entries=%d effective=%d overridden=%d\n", title, entries, effective,
					entries - effective );
	return true;
}
