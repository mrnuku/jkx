// Copyright (C) 2026 JKX
struct optEdge_t;

struct optVertex_t {
	idVec3		 pv;
	optEdge_t	*edges;
	optVertex_t *islandLink;
};

struct optEdge_t {
	optVertex_t *v1, *v2;
	optEdge_t	*islandLink, *v1link, *v2link;
	bool		 created;
};

struct optIsland_t {
	optEdge_t	*edges;
	optVertex_t *verts;
};

static optEdge_t pool[ 4096 ];
static int		 count;

static optEdge_t *AllocEdge( ) {
	if ( count >= 4096 )
		abort( );
	return &pool[ count++ ];
}

static void DrawVerts( optIsland_t * ) {
}

#define Mem_Free free
#define Mem_Alloc malloc

static struct {
	bool verbose;
} dmapGlobals;

static struct Printer {
	void Printf( const char *, ... ) {
	}

	void Error( const char *, ... ) {
		abort( );
	}
} printer, *common = &printer;

// @PRODUCTION@

static optVertex_t grid[ 256 ];

static void Insert( optIsland_t &island, int a, int b ) {
	optEdge_t *e  = AllocEdge( );
	e->v1		  = &grid[ a ];
	e->v2		  = &grid[ b ];
	e->islandLink = island.edges;
	island.edges  = e;
	LinkEdge( e );
}

int main( ) {
	static int expected[ 4096 ][ 2 ];
	for ( int type = 0; type < 4; ++type ) {
		int total = 0;
		for ( int pass = 0; pass < 2; ++pass ) {
			optIsland_t island = { };
			count			   = 0;
			for ( int k = 0; k < 256; ++k ) {
				int i = k % 16, j = k / 16;
				grid[ k ].edges		 = nullptr;
				grid[ k ].islandLink = island.verts;
				island.verts		 = &grid[ k ];
				if ( type == 3 ) {
					// A fan whose center has more neighbors than the search budget.
					grid[ k ].pv = idVec3( k * 1.0f, k ? 32.0f : 0.0f, 0 );
					if ( k )
						Insert( island, 0, k );
					continue;
				}
				grid[ k ].pv = idVec3( i * 16.0f, j * 16.0f + ( type == 2 ? ( k % 3 ) * 0.000122f : 0 ), 0 );
				if ( i && ( type != 1 || i % 2 ) )
					Insert( island, k - 1, k );
				if ( j && ( type != 1 || j % 2 ) )
					Insert( island, k - 16, k );
			}
			if ( pass )
				AddInteriorEdges( &island );
			else
				Exhaustive( &island );
			if ( pass && total != count )
				return 1;
			total = count;
			for ( int i = 0; i < count; ++i ) {
				int a = int( pool[ i ].v1 - grid ), b = int( pool[ i ].v2 - grid );
				if ( pass && ( expected[ i ][ 0 ] != a || expected[ i ][ 1 ] != b ) )
					return 2;
				expected[ i ][ 0 ] = a;
				expected[ i ][ 1 ] = b;
			}
		}
	}
	puts( "dmap edge search matches exhaustive order on grids, disconnected patches, near-collinear edges and a fan" );
}
