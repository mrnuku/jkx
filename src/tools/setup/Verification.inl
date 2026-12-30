// Copyright (C) 2026 JKX
// Included by Setup.cpp before the filesystem mounts converter output.
idCVar verifyMembers( "jkx_verify", "0", CVAR_SYSTEM | CVAR_INIT | CVAR_BOOL,
					  "Rehash installed JKX packages and check the CRC of each member" );

int SelectedTitles( const Settings &value ) {
	return ( value.outcast.IsEmpty( ) ? 0 : 1 ) | ( value.academy.IsEmpty( ) ? 0 : 2 );
}

bool ReadRecord( const idStr &path, idStr &record ) {
	SDL_PathInfo info;
	if ( !SDL_GetPathInfo( path, &info ) || info.type != SDL_PATHTYPE_FILE || !info.size || info.size > 32768 ) {
		return false;
	}
	size_t	   size	 = 0;
	char	  *bytes = static_cast<char *>( SDL_LoadFile( path, &size ) );
	const bool valid = bytes && size == info.size && !memchr( bytes, 0, size );
	if ( valid ) {
		record = bytes;
	}
	SDL_free( bytes );
	return valid;
}

bool HexDigest( const idStr &hash ) {
	return hash.Length( ) == 64 && strspn( hash, "0123456789abcdef" ) == 64;
}

bool VerifyMembers( const idStr &path ) {
	unzFile zip = unzOpen( path );
	if ( !zip ) {
		return false;
	}
	int	 status = unzGoToFirstFile( zip );
	bool valid	= status == UNZ_OK;
	while ( status == UNZ_OK ) {
		unz_file_info info;
		char		  member[ 1024 ];
		if ( unzGetCurrentFileInfo( zip, &info, member, sizeof( member ), NULL, 0, NULL, 0 ) != UNZ_OK ||
			 info.size_filename >= sizeof( member ) || unzOpenCurrentFile( zip ) != UNZ_OK ) {
			valid = false;
			break;
		}
		byte	 buffer[ 65536 ];
		uint64_t count = 0;
		int		 n;
		while ( ( n = unzReadCurrentFile( zip, buffer, sizeof( buffer ) ) ) > 0 ) {
			count += n;
		}
		if ( unzCloseCurrentFile( zip ) != UNZ_OK || n < 0 || count != info.uncompressed_size ) {
			common->Warning( "JKX damaged member %s in %s", member, path.c_str( ) );
			valid = false;
		}
		status = unzGoToNextFile( zip );
	}
	unzClose( zip );
	return valid && status == UNZ_END_OF_LIST_OF_FILE;
}

struct Verification {
	int	   titles	= 0;
	int	   affected = 0;
	int	   shared	= 0;
	int	   cached	= 0;
	bool   records	= false;
	idStr  problem;
	idStr  config;
	idStr  checksums;
	idDict packages;
	idDict owners;

	void Report( RepairReason reason, const char *leaf, int mask ) {
		if ( mask == 3 && reason != RepairReason::UPDATE ) {
			shared = mask;
		} else {
			affected |= mask;
		}
		problem += va( "%s  %s\n", RepairMessage( reason ), leaf );
	}

	bool ParseRecords( ) {
		const int flags = LEXFL_ONLYSTRINGS | LEXFL_ALLOWPATHNAMES | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT |
						  LEXFL_NOERRORS | LEXFL_NOWARNINGS;
		idLexer	  cfg( config, config.Length( ), "installation.cfg", flags );
		idLexer	  sums( checksums, checksums.Length( ), "installation.sha256", flags );
		idToken	  row;
		idToken	  name;
		idToken	  hash;
		idToken	  owner;
		idStr	  canonical = "jkxMedia 2\n";
		idStr	  lines;
		if ( !cfg.ExpectTokenString( "jkxMedia" ) || !cfg.ExpectTokenString( "2" ) ) {
			return false;
		}
		idDict expected;
		int	   volumes[ 2 ] = { 0, 0 };
		while ( cfg.ReadToken( &row ) ) {
			if ( !cfg.ReadTokenOnLine( &name ) || !cfg.ReadTokenOnLine( &hash ) || !HexDigest( hash ) ) {
				return false;
			}
			if ( row == "compat" ) {
				const int mask = name == "jk2" ? 1 : name == "jk3" ? 2 : 0;
				if ( !mask || mask <= titles || packages.GetNumKeyVals( ) ) {
					return false;
				}
				titles |= mask;
				canonical += va( "compat \"%s\" \"%s\"\n", name.c_str( ), hash.c_str( ) );
				if ( hash != q3converter::InstallationVersion( name ) ) {
					Report( RepairReason::UPDATE, name, mask );
				}
				for ( int i = 0; i < 4; ++i ) {
					expected.SetInt( va( "assets_%s%d.pk4", name.c_str( ), i ), mask );
				}
				expected.SetInt( "maps_" + name + ".pk4", mask );
				expected.SetInt( "assets_jkx0.pk4", titles );
				expected.SetInt( "assets_jkx3.pk4", titles );
				continue;
			}
			if ( row != "pack" || !titles || packages.FindKey( name ) || !cfg.ReadTokenOnLine( &owner ) ||
				 owner.Length( ) != 1 ||
				 ( packages.GetNumKeyVals( ) &&
				   name.Cmp( packages.GetKeyVal( packages.GetNumKeyVals( ) - 1 )->GetKey( ) ) <= 0 ) ) {
				return false;
			}
			// Only contiguous numbered continuations of a selected audio bank are legal.
			for ( int i = 0; i < 2; ++i ) {
				if ( ( titles & ( 1 << i ) ) && volumes[ i ] < 15 &&
					 name == va( "assets_jk%d2_%02d.pk4", i + 2, volumes[ i ] + 1 ) ) {
					++volumes[ i ];
					expected.SetInt( name, 1 << i );
				}
			}
			if ( !expected.FindKey( name ) || expected.GetInt( name ) != owner[ 0 ] - '0' ) {
				return false;
			}
			canonical += va( "pack \"%s\" \"%s\" \"%s\"\n", name.c_str( ), hash.c_str( ), owner.c_str( ) );
			idToken leaf;
			if ( !sums.ReadToken( &hash ) || !HexDigest( hash ) || !sums.ReadTokenOnLine( &leaf ) || name != leaf ) {
				return false;
			}
			lines += hash + "  " + name + "\n";
			packages.Set( name, hash );
			owners.Set( name, owner );
		}
		return titles && packages.GetNumKeyVals( ) == expected.GetNumKeyVals( ) && !cfg.HadError( ) &&
			   !sums.HadError( ) && config == canonical && checksums == lines;
	}

	bool Check( const idStr &dir, const idStr &installer, int selected, bool report = false ) {
		if ( !ReadRecord( Join( dir, "installation.cfg" ), config ) ||
			 !ReadRecord( Join( dir, "installation.sha256" ), checksums ) || !ParseRecords( ) ) {
			problem = RepairMessage( RepairReason::RECORDS );
			return false;
		}
		// Do not mount unlisted bank continuations or an obsolete title
		// bank. Unrelated user archives are outside the installer namespace.
		int	   count = 0;
		char **files = SDL_GlobDirectory( dir, "*.pk4", SDL_GLOB_CASEINSENSITIVE, &count );
		if ( !files ) {
			problem = RepairMessage( RepairReason::RECORDS );
			return false;
		}
		for ( int i = 0; i < count; ++i ) {
			const idStr leaf = files[ i ];
			if ( !leaf.Icmpn( "assets_jk", 9 ) || !leaf.Icmpn( "maps_jk", 7 ) ) {
				const idKeyValue *entry = packages.FindKey( leaf );
				if ( !entry || leaf != entry->GetKey( ) ) {
					Report( RepairReason::RECORDS, leaf, 0 );
				}
			}
		}
		SDL_free( files );
		records = true;
		if ( titles != selected ) {
			Report( RepairReason::UPDATE, "setup.cfg", titles ^ selected );
		}
		const bool deep	 = verifyMembers.GetBool( );
		const bool force = deep || !cvarSystem->GetCVarBool( "fs_cacheVerifiedPaks" );
		int		   hits	 = 0;
		for ( int i = 0; i < packages.GetNumKeyVals( ); ++i ) {
			const idKeyValue *entry = packages.GetKeyVal( i );
			const idStr		 &leaf	= entry->GetKey( );
			const idStr		  path	= Join( dir, leaf );
			bool			  hit	= false;
			if ( report && !Progress( i, packages.GetNumKeyVals( ), leaf ) ) {
				return false;
			}
			if ( openq4::DurableStatusExact( path ) == openq4::DurableReadResult::Missing ) {
				Report( RepairReason::MISSING, leaf, owners.GetInt( leaf ) );
				continue;
			}
			const bool intact = FS_VerifyContentPack( path, entry->GetValue( ), installer, hit, force );
			if ( ( deep && !VerifyMembers( path ) ) || !intact ) {
				Report( RepairReason::DAMAGED, leaf, owners.GetInt( leaf ) );
			}
			hits += int( hit );
		}
		if ( !problem.IsEmpty( ) ) {
			return false;
		}
		if ( report && !Progress( packages.GetNumKeyVals( ), packages.GetNumKeyVals( ) ) ) {
			return false;
		}
		cached = hits;
		return true;
	}

	// Only keep copies after all archives matched their recorded SHA-256.
	// Never derive replacement checksum lines from unverified local packages.
	bool Backup( const idStr &installer ) const {
		const idStr data = config + "---\n" + checksums;
		const idStr path = Join( installer, "verified.cfg" );
		idStr		prior;
		return ( ReadRecord( path, prior ) && prior == data ) ||
			   openq4::DurableReplaceExact( path, data, data.Length( ) );
	}
};

bool RestoreRecords( const idStr &dir, const idStr &installer ) {
	idStr text;
	if ( !ReadRecord( Join( installer, "verified.cfg" ), text ) ) {
		return false;
	}
	const int split = text.Find( "---\n" );
	if ( split <= 0 ) {
		return false;
	}
	Verification saved;
	saved.config	= text.Left( split );
	saved.checksums = text.Mid( split + 4, text.Length( ) );
	if ( !saved.ParseRecords( ) ) {
		return false;
	}
	const idStr cfg	 = Join( dir, "installation.cfg" );
	const idStr sums = Join( dir, "installation.sha256" );
	return openq4::DurableReplaceExact( cfg, saved.config, saved.config.Length( ) ) &&
		   openq4::DurableReplaceExact( sums, saved.checksums, saved.checksums.Length( ) );
}
