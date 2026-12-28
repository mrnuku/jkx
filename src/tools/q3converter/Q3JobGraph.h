// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {

struct conversionJob_t {
	idStr	  output;
	idStr	  source;
	idStr	  handler;
	idStr	  sourceDigest;
	idStr	  settings;
	idStr	  manifest;
	idStr	  owner;
	int		  tier = 0;
	idStrList dependencies;
};

class jobGraph_t {
public:
	jobGraph_t( ) : outputs( 65536, 65536 ), edges( 65536, 65536 ) {
		outputs.SetGranularity( 16384 );
		edges.SetGranularity( 16384 );
	}

	jobGraph_t( const jobGraph_t & )			= delete;
	jobGraph_t &operator=( const jobGraph_t & ) = delete;

	bool Add( const char *output, const char *source, const char *handler, int tier ) {
		error.Clear( );
		if ( !output || !*output || !source || !*source || !handler || !*handler || tier < 0 || tier > 2 ) {
			return Fail( "invalid conversion job", output );
		}
		const int index = Find( output );
		if ( index >= 0 ) {
			const conversionJob_t &job = jobs[ index ];
			if ( job.output != output || job.source != source || job.handler != handler || job.tier != tier ) {
				error = "conflicting output owner: ";
				error += job.output;
				error += va( " (%s, tier %d) ", job.handler.c_str( ), job.tier );
				error += job.source;
				error += " vs ";
				error += output;
				error += va( " (%s, tier %d) ", handler, tier );
				error += source;
				return false;
			}
			return true;
		}
		if ( jobs.Num( ) >= maxJobs ) {
			return Fail( "conversion job limit exceeded", output );
		}
		// Copy the inputs before growing the list. A producer can use a
		// previous job's output as the next job's source.
		conversionJob_t job;
		job.output		= output;
		job.source		= source;
		job.handler		= handler;
		job.tier		= tier;
		const int added = jobs.Append( job );
		outputs.Add( Key( jobs[ added ].output ), added );
		return true;
	}

	int Find( const char *path ) const {
		if ( !path || !*path ) {
			return -1;
		}
		for ( int i = outputs.First( Key( path ) ); i >= 0; i = outputs.Next( i ) ) {
			if ( !idStr::IcmpPath( jobs[ i ].output, path ) ) {
				return i;
			}
		}
		return -1;
	}

	bool SetInputs( const char *output, const char *digest, const char *settings, const char *manifest,
					const char *owner ) {
		error.Clear( );
		const int index = Find( output );
		if ( index < 0 ) {
			return Fail( "unknown conversion job", output );
		}
		if ( !digest || !settings || !manifest || !owner || !*owner || idStr::Length( digest ) != 64 ) {
			return Fail( "invalid conversion inputs", output );
		}
		for ( int i = 0; i < 64; ++i ) {
			const char c = digest[ i ];
			if ( !( c >= '0' && c <= '9' ) && !( c >= 'a' && c <= 'f' ) ) {
				return Fail( "invalid source digest", output );
			}
		}
		conversionJob_t &job = jobs[ index ];
		job.sourceDigest	 = digest;
		job.settings		 = settings;
		job.manifest		 = manifest;
		job.owner			 = owner;
		return true;
	}

	bool Require( const char *output, const char *dependency ) {
		error.Clear( );
		if ( !output || !*output || !dependency || !*dependency ) {
			return Fail( "invalid job dependency", output );
		}
		const int owner = Find( output );
		if ( owner < 0 ) {
			return Fail( "unknown dependent job", output );
		}
		// A dependency may be declared before its producer. Index the pair
		// so a large fan-in does not rescan the entire dependency list.
		idStrList &names = jobs[ owner ].dependencies;
		const int  key	 = Key( dependency, owner );
		for ( int i = edges.First( key ); i >= 0; i = edges.Next( i ) ) {
			const edge_t &edge = links[ i ];
			if ( edge.owner == owner && !idStr::IcmpPath( names[ edge.offset ], dependency ) ) {
				return true;
			}
		}
		if ( links.Num( ) >= maxEdges ) {
			return Fail( "conversion dependency limit exceeded", output );
		}
		if ( !names.Num( ) ) {
			names.SetGranularity( 1 );
		}
		const edge_t edge = { owner, names.Append( idStr( dependency ) ) };
		edges.Add( key, links.Append( edge ) );
		return true;
	}

	bool Resolve( idList<int> &ordered ) {
		error.Clear( );
		ordered.Clear( );
		idList<int> result;
		result.Resize( jobs.Num( ) );
		idList<byte> state;
		state.AssureSize( jobs.Num( ), 0 );
		idList<frame_t> stack;
		// Process setup, load, then optional roots in insertion order. Each
		// job enters the explicit DFS stack at most once, even in a cycle.
		for ( int tier = 0; tier <= 2; ++tier ) {
			for ( int i = 0; i < jobs.Num( ); ++i ) {
				if ( jobs[ i ].tier != tier || state[ i ] ) {
					continue;
				}
				stack.Append( frame_t{ i, 0 } );
				state[ i ] = visiting;
				while ( stack.Num( ) ) {
					frame_t				  &frame = stack[ stack.Num( ) - 1 ];
					const conversionJob_t &job	 = jobs[ frame.job ];
					if ( frame.next == job.dependencies.Num( ) ) {
						state[ frame.job ] = finished;
						result.Append( frame.job );
						stack.SetNum( stack.Num( ) - 1, false );
						continue;
					}
					const idStr &name	  = job.dependencies[ frame.next++ ];
					const int	 required = Find( name );
					if ( required < 0 ) {
						return Fail( "missing job dependency", job.output, name );
					}
					if ( jobs[ required ].tier > job.tier ) {
						return Fail( "dependency in later tier", job.output, name );
					}
					if ( state[ required ] == visiting ) {
						return Fail( "cyclic job dependency", job.output, name );
					}
					if ( state[ required ] != finished ) {
						state[ required ] = visiting;
						stack.Append( frame_t{ required, 0 } );
					}
				}
			}
		}
		ordered.Swap( result );
		return true;
	}

	int Count( ) const {
		return jobs.Num( );
	}

	const conversionJob_t &Job( int i ) const {
		return jobs[ i ];
	}

	const char *Error( ) const {
		return error.c_str( );
	}

private:
	static constexpr int  maxJobs  = 262144;
	static constexpr int  maxEdges = 1048576;
	static constexpr byte visiting = 1;
	static constexpr byte finished = 2;

	struct edge_t {
		int owner;
		int offset;
	};

	struct frame_t {
		int job;
		int next;
	};

	idList<conversionJob_t> jobs;
	idList<edge_t>			links;
	idHashIndex				outputs;
	idHashIndex				edges;
	idStr					error;

	// Mix sequential filenames across buckets, including the owner for
	// edges to a common dependency. Confirm the full path after hashing.
	static int Key( const char *path, int owner = 0 ) {
		uint32_t hash = 2166136261u ^ uint32_t( owner );
		while ( *path ) {
			const byte c = byte( *path++ );
			hash		 = ( hash ^ byte( c == '\\' ? '/' : idStr::ToLower( c ) ) ) * 16777619u;
		}
		return int( hash & 0x7fffffffu );
	}

	bool Fail( const char *reason, const char *output, const char *dependency = NULL ) {
		error = reason;
		if ( output && *output ) {
			error += ": ";
			error += output;
		}
		if ( dependency ) {
			error += " -> ";
			error += dependency;
		}
		return false;
	}
};

} // namespace q3converter
