// Copyright (C) 2026 JKX
// One append-only PK4. The caller owns the output and any independent reader
// used between members. No uncompressed or compressed payload is retained.
class packWriter_t {
public:
	packWriter_t( )									= default;
	packWriter_t( const packWriter_t & )			= delete;
	packWriter_t &operator=( const packWriter_t & ) = delete;

	bool Begin( idFile &file ) {
		error.Clear( );
		if ( sink || file.Tell( ) != 0 || file.Length( ) != 0 ) {
			return Fail( "expected a fresh archive" );
		}
		members.Clear( );
		position	   = 0;
		directoryBytes = 0;
		sink		   = &file;
		return true;
	}

	bool Add( const char *normalizedPath, const byte *data, int length, bool compress ) {
		error.Clear( );
		if ( !sink ) {
			return Fail( "no archive open" );
		}
		char name[ 512 ];
		if ( !archiveView_t::Normalize( normalizedPath, name ) || strcmp( normalizedPath, name ) ) {
			return Fail( "expected a normalized member path" );
		}
		if ( members.Num( ) && strcmp( members[ members.Num( ) - 1 ].name, name ) >= 0 ) {
			return Fail( "duplicate or out-of-order member", name );
		}
		if ( length < 0 || length > maxMemberBytes || ( length && !data ) || members.Num( ) >= 65534 ) {
			return Fail( "invalid member or archive limit exceeded", name );
		}
		member_t member;
		member.name			= name;
		member.offset		= position;
		member.length		= length;
		member.deflated		= compress;
		member.packed		= compress ? 0 : length;
		const int directory = directoryBytes + 46 + member.name.Length( );
		const int local		= 30 + member.name.Length( );
		if ( uint64_t( position ) + local + member.packed + directory + 22 > maxArchiveBytes ) {
			return Fail( "archive size limit exceeded", name );
		}
		member.crc = zng_crc32_z( 0, data, size_t( length ) );
		byte header[ 46 ];
		Header( member, false, header );
		if ( !Write( header, 30 ) || !Write( name, member.name.Length( ) ) ) {
			return false;
		}
		if ( compress ) {
			const int start = position;
			if ( !Deflate( data, length ) ) {
				return false;
			}
			member.packed = position - start;
			Descriptor( member, header );
			if ( !Write( header, 16 ) ) {
				return false;
			}
		} else if ( length && !Write( data, length ) ) {
			return false;
		}
		if ( uint64_t( position ) + directory + 22 > maxArchiveBytes ) {
			sink = NULL;
			return Fail( "archive directory would exceed size limit", name );
		}
		members.Append( member );
		directoryBytes = directory;
		return true;
	}

	bool Read( idFile &freshReader, const char *path, idList<byte> &bytes ) {
		bytes.Clear( );
		error.Clear( );
		if ( !path || &freshReader == sink ) {
			return Fail( "expected a member and an independent reader" );
		}
		int first = 0;
		int end	  = members.Num( );
		while ( first < end ) {
			const int mid = first + ( end - first ) / 2;
			if ( strcmp( members[ mid ].name, path ) < 0 ) {
				first = mid + 1;
			} else {
				end = mid;
			}
		}
		if ( first == members.Num( ) || strcmp( members[ first ].name, path ) ) {
			return Fail( "member not written", path );
		}
		const member_t &member	  = members[ first ];
		const int		nameBytes = member.name.Length( );
		const int		required  = member.offset + 30 + nameBytes + member.packed + ( member.deflated ? 16 : 0 );
		byte			expected[ 46 ];
		byte			actual[ 512 ];
		Header( member, false, expected );
		if ( freshReader.Length( ) < required || freshReader.Seek( member.offset, FS_SEEK_SET ) != 0 ||
			 freshReader.Read( actual, 30 ) != 30 || memcmp( expected, actual, 30 ) ||
			 freshReader.Read( actual, nameBytes ) != nameBytes || memcmp( member.name.c_str( ), actual, nameBytes ) ) {
			return Fail( "truncated archive or incorrect local header", path );
		}
		idList<byte> result;
		result.SetNum( member.length );
		if ( member.deflated ) {
			Descriptor( member, expected );
			if ( !Inflate( freshReader, member.packed, result ) || freshReader.Read( actual, 16 ) != 16 ||
				 memcmp( expected, actual, 16 ) ) {
				return Fail( "invalid deflate stream or descriptor", path );
			}
		} else if ( member.length && freshReader.Read( result.Ptr( ), member.length ) != member.length ) {
			return Fail( "short member read", path );
		}
		if ( zng_crc32_z( 0, result.Ptr( ), size_t( member.length ) ) != member.crc ) {
			return Fail( "member CRC mismatch", path );
		}
		bytes.Swap( result );
		return true;
	}

	bool Finish( ) {
		error.Clear( );
		if ( !sink ) {
			return Fail( "no archive open" );
		}
		const int start = position;
		for ( int i = 0; i < members.Num( ); ++i ) {
			const member_t &member = members[ i ];
			byte			header[ 46 ];
			Header( member, true, header );
			if ( !Write( header, sizeof( header ) ) || !Write( member.name, member.name.Length( ) ) ) {
				return false;
			}
		}
		byte end[ 22 ] = { };
		Put32( end, 0x06054b50 );
		Put16( end + 8, members.Num( ) );
		Put16( end + 10, members.Num( ) );
		Put32( end + 12, directoryBytes );
		Put32( end + 16, start );
		if ( !Write( end, sizeof( end ) ) ) {
			return false;
		}
		sink = NULL;
		return true;
	}

	const char *Error( ) const {
		return error.c_str( );
	}

private:
	// Match archiveView_t's classic entry count and idFile's signed lengths.
	// The normalized name limit also bounds retained directory storage.
	static constexpr int	  maxMemberBytes  = 512 * 1024 * 1024;
	static constexpr uint64_t maxArchiveBytes = 0x7fffffffu;

	struct member_t {
		idStr	 name;
		int		 offset;
		int		 length;
		int		 packed;
		uint32_t crc;
		bool	 deflated;
	};

	idFile			*sink = NULL;
	idList<member_t> members;
	int				 position		= 0;
	int				 directoryBytes = 0;
	idStr			 error;

	static void Put16( byte *out, uint32_t value ) {
		out[ 0 ] = byte( value );
		out[ 1 ] = byte( value >> 8 );
	}

	static void Put32( byte *out, uint32_t value ) {
		Put16( out, value );
		Put16( out + 2, value >> 16 );
	}

	static void Header( const member_t &member, bool central, byte header[ 46 ] ) {
		memset( header, 0, 46 );
		Put32( header, central ? 0x02014b50 : 0x04034b50 );
		if ( central ) {
			Put16( header + 4, 20 );
			Put32( header + 42, member.offset );
		}
		byte *fields = header + ( central ? 6 : 4 );
		Put16( fields, 20 );
		// Bit 3 defers CRC and sizes to the descriptor. This keeps deflate
		// sequential without buffering a second full copy of the input.
		Put16( fields + 2, member.deflated ? 8 : 0 );
		Put16( fields + 4, member.deflated ? 8 : 0 );
		Put16( fields + 8, 0x21 ); // DOS 1980-01-01, midnight
		if ( central || !member.deflated ) {
			Put32( fields + 10, member.crc );
			Put32( fields + 14, member.packed );
			Put32( fields + 18, member.length );
		}
		Put16( fields + 22, member.name.Length( ) );
	}

	static void Descriptor( const member_t &member, byte *bytes ) {
		Put32( bytes, 0x08074b50 );
		Put32( bytes + 4, member.crc );
		Put32( bytes + 8, member.packed );
		Put32( bytes + 12, member.length );
	}

	bool Fail( const char *reason, const char *path = NULL ) {
		error = reason;
		if ( path ) {
			error += ": ";
			error += path;
		}
		return false;
	}

	bool Write( const void *data, int length ) {
		if ( uint64_t( position ) + length > maxArchiveBytes || sink->Write( data, length ) != length ) {
			sink = NULL;
			return Fail( "archive write failed or exceeded size limit" );
		}
		position += length;
		return true;
	}

	bool Deflate( const byte *data, int length ) {
		zng_stream stream = { };
		if ( zng_deflateInit2( &stream, 6, Z_DEFLATED, -MAX_WBITS, 8, Z_DEFAULT_STRATEGY ) != Z_OK ) {
			sink = NULL;
			return Fail( "cannot initialize deflate" );
		}
		stream.next_in	= data;
		stream.avail_in = length;
		byte buffer[ 65536 ];
		int	 status;
		do {
			stream.next_out	   = buffer;
			stream.avail_out   = sizeof( buffer );
			status			   = zng_deflate( &stream, Z_FINISH );
			const int produced = int( sizeof( buffer ) - stream.avail_out );
			if ( produced && !Write( buffer, produced ) ) {
				zng_deflateEnd( &stream );
				return false;
			}
		} while ( status == Z_OK );
		if ( zng_deflateEnd( &stream ) != Z_OK || status != Z_STREAM_END ) {
			sink = NULL;
			return Fail( "deflate failed" );
		}
		return true;
	}

	static bool Inflate( idFile &reader, int remaining, idList<byte> &result ) {
		zng_stream stream = { };
		if ( zng_inflateInit2( &stream, -MAX_WBITS ) != Z_OK ) {
			return false;
		}
		byte input[ 65536 ];
		byte overflow;
		stream.next_out	 = result.Ptr( );
		stream.avail_out = result.Num( );
		int status		 = Z_OK;
		while ( status == Z_OK ) {
			if ( !stream.avail_in && remaining ) {
				const int chunk = Min( remaining, int( sizeof( input ) ) );
				if ( reader.Read( input, chunk ) != chunk ) {
					break;
				}
				stream.next_in	= input;
				stream.avail_in = chunk;
				remaining -= chunk;
			}
			// A full output buffer can still leave an end marker unread.
			if ( !stream.avail_out ) {
				stream.next_out	 = &overflow;
				stream.avail_out = 1;
			}
			status = zng_inflate( &stream, Z_NO_FLUSH );
			if ( stream.total_out > uint64_t( result.Num( ) ) ) {
				break;
			}
		}
		const bool valid =
			status == Z_STREAM_END && !remaining && !stream.avail_in && stream.total_out == uint64_t( result.Num( ) );
		return zng_inflateEnd( &stream ) == Z_OK && valid;
	}
};

static bool TestPackWriter( ) {
	const byte	 stored[] = { 0x11, 0x22, 0x33 };
	idList<byte> payload;
	payload.SetNum( 150000 );
	uint32_t value = 17;
	for ( int i = 0; i < payload.Num( ); ++i ) {
		// Incompressible data forces both stream loops across block boundaries.
		value		 = 1664525u * value + 1013904223u;
		payload[ i ] = byte( value >> 24 );
	}
	idFile_Memory archive;
	packWriter_t  writer;
	idList<byte>  bytes;
	if ( writer.Finish( ) || !writer.Begin( archive ) || writer.Begin( archive ) ||
		 writer.Add( "a/../x", stored, 3, false ) || writer.Add( "A.bin", stored, 3, false ) ||
		 writer.Add( "a\\b.bin", stored, 3, false ) || writer.Add( "a.bin", NULL, 3, false ) ||
		 writer.Add( "a.bin", stored, -1, false ) || writer.Add( "a.bin", stored, 0x20000001, true ) ||
		 !writer.Add( "a.bin", stored, 3, false ) || writer.Add( "a.bin", stored, 3, false ) ||
		 writer.Add( "0.bin", stored, 3, false ) || !*writer.Error( ) ||
		 !writer.Add( "b.bin", payload.Ptr( ), payload.Num( ), true ) || !writer.Add( "c.bin", NULL, 0, true ) ) {
		return false;
	}
	{
		idFile_Memory pending( "pending.pk4", archive.GetDataPtr( ), archive.Length( ) );
		if ( !writer.Read( pending, "b.bin", bytes ) || bytes.Num( ) != payload.Num( ) ||
			 memcmp( bytes.Ptr( ), payload.Ptr( ), payload.Num( ) ) || writer.Read( pending, "missing", bytes ) ||
			 bytes.Num( ) || !writer.Read( pending, "c.bin", bytes ) || bytes.Num( ) ) {
			return false;
		}
	}
	if ( !writer.Add( "d.bin", NULL, 0, false ) || !writer.Finish( ) || writer.Finish( ) ||
		 writer.Add( "e.bin", stored, 3, false ) || writer.Begin( archive ) ) {
		return false;
	}
	idFile_Memory finished( "complete.pk4", archive.GetDataPtr( ), archive.Length( ) );
	if ( !writer.Read( finished, "a.bin", bytes ) || bytes.Num( ) != 3 || memcmp( bytes.Ptr( ), stored, 3 ) ||
		 !writer.Read( finished, "d.bin", bytes ) || bytes.Num( ) ) {
		return false;
	}
	// Verify the directory and end record separately from pending-member reads.
	const byte *data	  = reinterpret_cast<const byte *>( archive.GetDataPtr( ) );
	const int	end		  = archive.Length( ) - 22;
	const int	directory = end - 4 * ( 46 + 5 );
	if ( directory < 38 || memcmp( data, "PK\x03\x04", 4 ) || data[ 12 ] != 0x21 ||
		 memcmp( data + directory, "PK\x01\x02", 4 ) || memcmp( data + directory + 46, "a.bin", 5 ) ||
		 memcmp( data + directory + 51 + 46, "b.bin", 5 ) || data[ directory + 51 + 10 ] != 8 ||
		 memcmp( data + end, "PK\x05\x06", 4 ) || data[ end + 10 ] != 4 || data[ end + 12 ] != 204 ||
		 data[ end + 16 ] != byte( directory ) || data[ end + 17 ] != byte( directory >> 8 ) ||
		 data[ end + 18 ] != byte( directory >> 16 ) ) {
		return false;
	}
	idList<byte> damaged;
	damaged.SetNum( archive.Length( ) );
	memcpy( damaged.Ptr( ), data, damaged.Num( ) );
	damaged[ 35 ] ^= 1;
	damaged[ directory - 36 ] ^= 1;
	idFile_Memory corrupt( "bad.pk4", reinterpret_cast<const char *>( damaged.Ptr( ) ), damaged.Num( ) );
	idFile_Memory truncated( "short.pk4", archive.GetDataPtr( ), 37 );
	if ( writer.Read( corrupt, "a.bin", bytes ) || bytes.Num( ) || !*writer.Error( ) ||
		 writer.Read( corrupt, "c.bin", bytes ) || writer.Read( truncated, "a.bin", bytes ) ) {
		return false;
	}
	idFile_Memory repeat;
	return writer.Begin( repeat ) && writer.Add( "a.bin", stored, 3, false ) &&
		   writer.Add( "b.bin", payload.Ptr( ), payload.Num( ), true ) && writer.Add( "c.bin", NULL, 0, true ) &&
		   writer.Add( "d.bin", NULL, 0, false ) && writer.Finish( ) && archive.Length( ) == repeat.Length( ) &&
		   !memcmp( data, repeat.GetDataPtr( ), repeat.Length( ) );
}
