#ifndef __Q3_CONVERTER_SCRIPT_REGISTRY_H__
#define __Q3_CONVERTER_SCRIPT_REGISTRY_H__

#include "Q3Icarus.h"

namespace q3converter {

// ICARUS_RegisterScript shares the program buffer, never the sequencer.
// One conversion owns a fixed archive set. Keep only the winning entries
// and let each runner interrogate them for its own callbacks and ROFFs.
class scriptRegistry_t {
public:
	struct program_t {
		int					  archive;
		int					  entry;
		uint64_t			  work;
		idList<unsigned char> bytes;
	};

	const program_t *Find( int archive, int entry ) const {
		for ( int i = 0; i < programs.Num( ); ++i ) {
			if ( programs[ i ].archive == archive && programs[ i ].entry == entry ) {
				return &programs[ i ];
			}
		}
		return NULL;
	}

	void Register( int archive, int entry, uint64_t work, const idList<unsigned char> &bytes ) {
		// Exhaustion only ends caching. The normal bounded archive read
		// remains available to maps with more than one script budget.
		if ( programs.Num( ) >= 512 || bytes.Num( ) <= 0 || bytes.Num( ) > icarusView_t::MAX_BYTES - used ||
			 Find( archive, entry ) ) {
			return;
		}
		program_t &program = programs.Alloc( );
		program.archive	   = archive;
		program.entry	   = entry;
		program.work	   = work;
		program.bytes	   = bytes;
		used += bytes.Num( );
	}

private:
	idList<program_t> programs;
	int				  used = 0;
};

} // namespace q3converter
#endif
