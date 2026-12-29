/*
===========================================================================

Doom 3 GPL Source Code
Copyright (C) 1999-2011 id Software LLC, a ZeniMax Media company. 

This file is part of the Doom 3 GPL Source Code (?Doom 3 Source Code?).  

Doom 3 Source Code is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Doom 3 Source Code is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Doom 3 Source Code.  If not, see <http://www.gnu.org/licenses/>.

In addition, the Doom 3 Source Code is also subject to certain additional terms. You should have received a copy of these additional terms immediately following the terms and conditions of the GNU General Public License which accompanied the Doom 3 Source Code.  If not, please request a copy in writing from id Software at the address below.

If you have questions concerning this license or the applicable additional terms, you may contact in writing id Software LLC, c/o ZeniMax Media Inc., Suite 120, Rockville, Maryland 20850 USA.

===========================================================================
*/




#include "dmap.h"
#include "preciseWinding.h"

int		c_active_brushes;

int		c_nodes;

// if a brush just barely pokes onto the other side,
// let it slide by without chopping
#define	PLANESIDE_EPSILON	0.001
//0.1




/*
================
CountBrushList
================
*/
int	CountBrushList (uBrush_t *brushes)
{
	int	c;

	c = 0;
	for ( ; brushes ; brushes = brushes->next)
		c++;
	return c;
}


int BrushSizeForSides( int numsides ) {
	int		c;

	// allocate a structure with a variable number of sides at the end
//	c = (int)&(((uBrush_t *)0)->sides[numsides]);	// bounds checker complains about this
	c = sizeof( uBrush_t ) + sizeof( side_t ) * (numsides - 6);

	return c;
}

/*
================
AllocBrush
================
*/
uBrush_t *AllocBrush (int numsides)
{
	uBrush_t	*bb;
	int			c;

	c = BrushSizeForSides( numsides );

	bb = (uBrush_t *)Mem_Alloc(c);
	memset (bb, 0, c);
	c_active_brushes++;
	return bb;
}

/*
================
FreeBrush
================
*/
void FreeBrush (uBrush_t *brushes)
{
	int			i;

	for ( i = 0 ; i < brushes->numsides ; i++ ) {
		if ( brushes->sides[i].winding ) {
			delete brushes->sides[i].winding;
		}
		if ( brushes->sides[i].visibleHull ) {
			delete brushes->sides[i].visibleHull;
		}
	}
	Mem_Free (brushes);
	c_active_brushes--;
}


/*
================
FreeBrushList
================
*/
void FreeBrushList (uBrush_t *brushes)
{
	uBrush_t	*next;

	for ( ; brushes ; brushes = next)
	{
		next = brushes->next;

		FreeBrush (brushes);
	}		
}

/*
==================
CopyBrush

Duplicates the brush, the sides, and the windings
==================
*/
uBrush_t *CopyBrush (uBrush_t *brush)
{
	uBrush_t *newbrush;
	int			size;
	int			i;
	
	size = BrushSizeForSides( brush->numsides );

	newbrush = AllocBrush (brush->numsides);
	memcpy (newbrush, brush, size);

	for (i=0 ; i<brush->numsides ; i++)
	{
		if (brush->sides[i].winding)
			newbrush->sides[i].winding = brush->sides[i].winding->Copy();
		if (brush->sides[i].visibleHull)
			newbrush->sides[i].visibleHull = brush->sides[i].visibleHull->Copy();
	}

	return newbrush;
}


/*
================
DrawBrushList
================
*/
void DrawBrushList (uBrush_t *brush)
{
	int		i;
	side_t	*s;

	GLS_BeginScene ();
	for ( ; brush ; brush=brush->next)
	{
		for (i=0 ; i<brush->numsides ; i++)
		{
			s = &brush->sides[i];
			if (!s->winding)
				continue;
			GLS_Winding (s->winding, 0);
		}
	}
	GLS_EndScene ();
}


/*
=============
PrintBrush
=============
*/
void PrintBrush (uBrush_t *brush)
{
	int		i;

	common->Printf( "brush: %p\n", brush );
	for ( i=0;i<brush->numsides ; i++ ) {
		brush->sides[i].winding->Print();
		common->Printf ("\n");
	}
}

/*
==================
BoundBrush

Sets the mins/maxs based on the windings
returns false if the brush doesn't enclose a valid volume
==================
*/
bool BoundBrush (uBrush_t *brush) {
	int			i, j;
	idWinding	*w;

	brush->bounds.Clear();
	for ( i = 0; i < brush->numsides; i++ ) {
		w = brush->sides[i].winding;
		if (!w)
			continue;
		for ( j = 0; j < w->GetNumPoints(); j++ )
			brush->bounds.AddPoint( (*w)[j].ToVec3() );
	}

	for ( i = 0; i < 3; i++ ) {
		if (brush->bounds[0][i] < MIN_WORLD_COORD || brush->bounds[1][i] > MAX_WORLD_COORD 
			|| brush->bounds[0][i] >= brush->bounds[1][i] ) {
			return false;
		}
	}

	return true;
}

static bool CreatePreciseBrushWindings( uBrush_t *brush ) {
	idList<brushPoint_t> points;
	idList<brushPoint_t> output;
	for ( int i = 0; i < brush->numsides; ++i ) {
		side_t &side = brush->sides[ i ];
		BaseBrushFace( dmapGlobals.mapPlanes[ side.planenum ], points );
		for ( int j = 0; j < brush->numsides && points.Num( ); ++j ) {
			const int clip = brush->sides[ j ].planenum;
			if ( i != j && clip != ( side.planenum ^ 1 ) ) {
				ClipBrushFace( dmapGlobals.mapPlanes[ clip ], points, output );
			}
		}
		delete side.winding;
		side.winding = FinishClippedFace( points );
	}
	return BoundBrush( brush );
}

// A plane offset is amplified by approximately 1 / angle at a shallow
// intersection. Switch the whole brush together above 100x amplification.
// Keep the original winding order and BSP splitter choices elsewhere.
static bool HasShallowIntersection( const uBrush_t *brush ) {
	const float minAngle = 0.01f;
	for ( int i = 1; i < brush->numsides; ++i ) {
		const idVec3 &normal = dmapGlobals.mapPlanes[ brush->sides[ i ].planenum ].Normal( );
		for ( int j = 0; j < i; ++j ) {
			const idVec3 &other = dmapGlobals.mapPlanes[ brush->sides[ j ].planenum ].Normal( );
			if ( ( normal - other ).LengthSqr( ) < minAngle * minAngle ) {
				return true;
			}
		}
	}
	return false;
}

/*
==================
CreateBrushWindings

makes basewindigs for sides and mins / maxs for the brush
returns false if the brush doesn't enclose a valid volume
==================
*/
bool CreateBrushWindings (uBrush_t *brush) {
	if ( HasShallowIntersection( brush ) ) {
		return CreatePreciseBrushWindings( brush );
	}

	int			i, j;
	idWinding	*w;
	idPlane		*plane;
	side_t		*side;

	for ( i = 0; i < brush->numsides; i++ ) {
		side = &brush->sides[i];
		plane = &dmapGlobals.mapPlanes[side->planenum];
		w = new idWinding( *plane );
		for ( j = 0; j < brush->numsides && w; j++ ) {
			if ( i == j ) {
				continue;
			}
			if ( brush->sides[j].planenum == ( brush->sides[i].planenum ^ 1 ) ) {
				continue;		// back side clipaway
			}
			plane = &dmapGlobals.mapPlanes[brush->sides[j].planenum^1];
			w = w->Clip( *plane, 0 );//CLIP_EPSILON);
		}
		if ( side->winding ) {
			delete side->winding;
		}
		side->winding = w;
	}

	return BoundBrush( brush );
}

/*
==================
BrushFromBounds

Creates a new axial brush
==================
*/
uBrush_t	*BrushFromBounds( const idBounds &bounds ) {
	uBrush_t	*b;
	int			i;
	idPlane		plane;

	b = AllocBrush (6);
	b->numsides = 6;
	for (i=0 ; i<3 ; i++) {
		plane[0] = plane[1] = plane[2] = 0;
		plane[i] = 1;
		plane[3] = -bounds[1][i];
		b->sides[i].planenum = FindFloatPlane( plane );

		plane[i] = -1;
		plane[3] = bounds[0][i];
		b->sides[3+i].planenum = FindFloatPlane( plane );
	}

	CreateBrushWindings (b);

	return b;
}

/*
==================
BrushVolume

==================
*/
float BrushVolume (uBrush_t *brush) {
	int			i;
	idWinding	*w;
	idVec3		corner;
	float		d, area, volume;
	idPlane		*plane;

	if (!brush)
		return 0;

	// grab the first valid point as the corner

	w = NULL;
	for ( i = 0; i < brush->numsides; i++ ) {
		w = brush->sides[i].winding;
		if (w)
			break;
	}
	if (!w) {
		return 0;
	}
	VectorCopy ( (*w)[0], corner);

	// make tetrahedrons to all other faces

	volume = 0;
	for ( ; i < brush->numsides; i++ )
	{
		w = brush->sides[i].winding;
		if (!w)
			continue;
		plane = &dmapGlobals.mapPlanes[brush->sides[i].planenum];
		d = -plane->Distance( corner );
		area = w->GetArea();
		volume += d * area;
	}

	volume /= 3;
	return volume;
}


/*
==================
WriteBspBrushMap

FIXME: use new brush format
==================
*/
void WriteBspBrushMap( const char *name, uBrush_t *list ) {
	idFile *	f;
	side_t *	s;
	int			i;
	idWinding *	w;

	common->Printf ("writing %s\n", name);
	f = fileSystem->OpenFileWrite( name );

	if ( !f ) {
		common->Error( "Can't write %s\b", name);
	}

	f->Printf( "{\n\"classname\" \"worldspawn\"\n" );

	for ( ; list ; list=list->next )
	{
		f->Printf( "{\n" );
		for (i=0,s=list->sides ; i<list->numsides ; i++,s++)
		{
			w = new idWinding( dmapGlobals.mapPlanes[s->planenum] );

			f->Printf ("( %i %i %i ) ", (int)(*w)[0][0], (int)(*w)[0][1], (int)(*w)[0][2]);
			f->Printf ("( %i %i %i ) ", (int)(*w)[1][0], (int)(*w)[1][1], (int)(*w)[1][2]);
			f->Printf ("( %i %i %i ) ", (int)(*w)[2][0], (int)(*w)[2][1], (int)(*w)[2][2]);

			f->Printf ("notexture 0 0 0 1 1\n" );
			delete w;
		}
		f->Printf ("}\n");
	}
	f->Printf ("}\n");

	fileSystem->CloseFile(f);

}


//=====================================================================================

/*
====================
FilterBrushIntoTree_r

====================
*/
int FilterBrushIntoTree_r( uBrush_t *b, node_t *node ) {
	uBrush_t		*front, *back;
	int				c;

	if ( !b ) {
		return 0;
	}

	// add it to the leaf list
	if ( node->planenum == PLANENUM_LEAF ) {
		b->next = node->brushlist;
		node->brushlist = b;

		// classify the leaf by the structural brush
		if ( b->opaque ) {
			node->opaque = true;
		}

		return 1;
	}

	// split it by the node plane
	SplitBrush ( b, node->planenum, &front, &back );
	FreeBrush( b );

	c = 0;
	c += FilterBrushIntoTree_r( front, node->children[0] );
	c += FilterBrushIntoTree_r( back, node->children[1] );

	return c;
}

// A shallow structural tip can survive SplitBrush even when the face
// splitter classified its edge as coplanar. A brush fragment then covers
// only part of its leaf. Complete that partition before flooding so the
// tip cannot turn the air above it into solid space.
static void RefineOpaqueLeaves( node_t *node ) {
	if ( node->planenum != PLANENUM_LEAF ) {
		RefineOpaqueLeaves( node->children[ 0 ] );
		RefineOpaqueLeaves( node->children[ 1 ] );
		return;
	}
	if ( !node->opaque || !node->portals )
		return;
	idList<int> candidates;
	for ( uBrush_t *part = node->brushlist; part; part = part->next ) {
		if ( !part->opaque )
			continue;
		bool covered = true;
		for ( int i = 0; i < part->numsides; i++ ) {
			const side_t &side = part->sides[ i ];
			if ( !side.material || !side.winding )
				continue;
			const idPlane &plane = dmapGlobals.mapPlanes[ side.planenum ];
			if ( node->bounds.PlaneSide( plane, ON_EPSILON ) == SIDE_BACK )
				continue;
			float outside = 0, inside = 0;
			for ( uPortal_t *p = node->portals; p; p = p->next[ p->nodes[ 1 ] == node ] ) {
				const idWinding &w = *p->winding;
				for ( int j = 0; j < w.GetNumPoints( ); ++j ) {
					float d = plane.Distance( w[ j ].ToVec3( ) );
					outside = Max( outside, d );
					inside	= Min( inside, d );
				}
			}
			if ( outside <= ON_EPSILON )
				continue;
			covered = false;
			if ( inside >= -0.001f )
				continue;
			node_t *parent = node->parent;
			while ( parent && ( parent->planenum & ~1 ) != ( side.planenum & ~1 ) )
				parent = parent->parent;
			if ( !parent ) {
				candidates.AddUnique( side.planenum & ~1 );
			}
		}
		// Another solid brush may already fill this entire leaf.
		if ( covered )
			return;
	}
	// Tiny intersections can fail to form a portal. Another side of the
	// same fragment may still partition the leaf cleanly.
	int i = candidates.Num( );
	while ( i > 0 && !SplitLeafPortals( node, candidates[ i - 1 ] ) ) {
		--i;
	}
	if ( !i )
		return;
	node->opaque = false;
	while ( node->brushlist ) {
		uBrush_t *part	= node->brushlist;
		node->brushlist = part->next;
		FilterBrushIntoTree_r( part, node );
	}
	RefineOpaqueLeaves( node->children[ 0 ] );
	RefineOpaqueLeaves( node->children[ 1 ] );
}

/*
=====================
FilterBrushesIntoTree

Mark the leafs as opaque and areaportals and put brush
fragments in each leaf so portal surfaces can be matched
to materials
=====================
*/
void FilterBrushesIntoTree( uEntity_t *e ) {
	primitive_t			*prim;
	uBrush_t			*b, *newb;
	int					r;
	int					c_unique, c_clusters;

	common->Printf( "----- FilterBrushesIntoTree -----\n");

	c_unique = 0;
	c_clusters = 0;
	for ( prim = e->primitives ; prim ; prim = prim->next ) {
		b = prim->brush;
		if ( !b ) {
			continue;
		}
		c_unique++;
		newb = CopyBrush( b );
		r = FilterBrushIntoTree_r( newb, e->tree->headnode );
		c_clusters += r;
	}

	RefineOpaqueLeaves( e->tree->headnode );
	common->Printf( "%5i total brushes\n", c_unique );
	common->Printf( "%5i cluster references\n", c_clusters );
}



/*
================
AllocTree
================
*/
tree_t *AllocTree (void)
{
	tree_t	*tree;

	tree = (tree_t *)Mem_Alloc(sizeof(*tree));
	memset (tree, 0, sizeof(*tree));
	tree->bounds.Clear();

	return tree;
}

/*
================
AllocNode
================
*/
node_t *AllocNode (void)
{
	node_t	*node;

	node = (node_t *)Mem_Alloc(sizeof(*node));
	memset (node, 0, sizeof(*node));

	return node;
}

//============================================================

/*
==================
BrushMostlyOnSide

==================
*/
int BrushMostlyOnSide (uBrush_t *brush, idPlane &plane) {
	int			i, j;
	idWinding	*w;
	float		d, max;
	int			side;

	max = 0;
	side = PSIDE_FRONT;
	for ( i = 0; i < brush->numsides; i++ ) {
		w = brush->sides[i].winding;
		if (!w)
			continue;
		for ( j = 0; j < w->GetNumPoints(); j++ )
		{
			d = plane.Distance( (*w)[j].ToVec3() );
			if (d > max)
			{
				max = d;
				side = PSIDE_FRONT;
			}
			if (-d > max)
			{
				max = -d;
				side = PSIDE_BACK;
			}
		}
	}
	return side;
}

/*
================
SplitBrush

Generates two new brushes, leaving the original
unchanged
================
*/
void SplitBrush( uBrush_t *brush, int planenum, uBrush_t **front, uBrush_t **back, idFile *trace ) {
	uBrush_t	*b[2];
	int			i, j;
	idWinding	*w, *cw[2], *midwinding;
	side_t		*s, *cs;
	float		d, d_front, d_back;

	*front = *back = NULL;
	idPlane &plane = dmapGlobals.mapPlanes[planenum];

	// Brush planes face outward. Rounded winding vertices can straddle their
	// own plane, but the brush is entirely behind it by construction.
	for ( i = 0; i < brush->numsides; ++i ) {
		const int sidePlane = brush->sides[i].planenum;
		if ( sidePlane == planenum || sidePlane == ( planenum ^ 1 ) ) {
			const bool behind = sidePlane == planenum;
			if ( trace ) {
				trace->Printf( " boundary %s", behind ? "back-only" : "front-only" );
			}
			*( behind ? back : front ) = CopyBrush( brush );
			return;
		}
	}

	// check all points
	d_front = d_back = 0;
	for ( i = 0; i < brush->numsides; i++ )
	{
		w = brush->sides[i].winding;
		if (!w) {
			continue;
		}
		for ( j = 0; j < w->GetNumPoints(); j++ ) {
			d = plane.Distance( (*w)[j].ToVec3() );
			if (d > 0 && d > d_front)
				d_front = d;
			if (d < 0 && d < d_back)
				d_back = d;
		}
	}
	if ( trace ) {
		trace->Printf( " extent=[%.9f,%.9f]", d_back, d_front );
	}
	// Match portal splitting precision. A thin overlap can be the only
	// structural seal between two nearly parallel brush faces.
	const float splitEpsilon = 0.001f;
	if ( d_front <= splitEpsilon && d_front <= -d_back ) {
		if ( trace ) trace->Printf( " back-only" );
		*back = CopyBrush( brush );
		return;
	}
	if ( d_back >= -splitEpsilon ) {
		if ( trace ) trace->Printf( " front-only" );
		*front = CopyBrush( brush );
		return;
	}

	idList<brushPoint_t> points, output;
	BaseBrushFace( plane, points );
	for ( i = 0; i < brush->numsides && points.Num(); ++i ) {
		ClipBrushFace( dmapGlobals.mapPlanes[brush->sides[i].planenum], points, output );
	}
	w = FinishClippedFace( points );

	if ( !w || w->IsTiny() ) {
		// the brush isn't really split
		int side;

		if ( trace )
			trace->Printf( " %s-midwinding", w ? "tiny" : "missing" );
		delete w;
		side = BrushMostlyOnSide( brush, plane );
		if (side == PSIDE_FRONT)
			*front = CopyBrush (brush);
		if (side == PSIDE_BACK)
			*back = CopyBrush (brush);
		return;
	}

	if ( w->IsHuge() ) {
		common->Printf ("WARNING: huge winding\n");
	}

	midwinding = w;

	// split it for real

	for ( i = 0; i < 2; i++ ) {
		b[i] = AllocBrush (brush->numsides+1);
		memcpy( b[i], brush, sizeof( uBrush_t ) - sizeof( brush->sides ) );
		b[i]->numsides = 0;
		b[i]->next = NULL;
		b[i]->original = brush->original;
	}

	// split all the current windings

	for ( i = 0; i < brush->numsides; i++ ) {
		s = &brush->sides[i];
		w = s->winding;
		if (!w)
			continue;
		w->Split( plane, 0 /*PLANESIDE_EPSILON*/, &cw[0], &cw[1] );
		for ( j = 0; j < 2; j++ ) {
			if ( !cw[j] ) {
				continue;
			}
/*
			if ( cw[j]->IsTiny() )
			{
				delete cw[j];
				continue;
			}
*/
			cs = &b[j]->sides[b[j]->numsides];
			b[j]->numsides++;
			*cs = *s;
			cs->winding = cw[j];
			cs->visibleHull = NULL;
		}
	}


	// Close and validate each clipped half independently. An invalid half
	// must not mark a BSP leaf opaque, and a valid half must stay clipped.
	for ( i = 0; i < 2; i++ ) {
		cs = &b[i]->sides[b[i]->numsides];
		b[i]->numsides++;

		cs->planenum = planenum^i^1;
		cs->material = NULL;
		cs->visibleHull = NULL;
		if ( i == 0 ) {
			cs->winding = midwinding->Copy();
		} else {
			cs->winding = midwinding;
		}

		const bool	bounded = b[ i ]->numsides >= 4 && BoundBrush( b[ i ] );
		const float volume	= bounded ? BrushVolume( b[ i ] ) : 0.0f;
		if ( trace ) {
			trace->Printf( " %s(sides=%d bounded=%d volume=%.9f)", i ? "back" : "front", b[ i ]->numsides, bounded,
						   volume );
		}
		// Rebuild small fragments from their half-spaces. A fixed minimum
		// volume discards valid seals, while rounded slivers can be empty.
		if ( !bounded || ( volume < 1.0f && ( !CreatePreciseBrushWindings( b[i] ) || !( BrushVolume( b[i] ) > 0.0f ) ) ) ) {
			FreeBrush( b[ i ] );
			b[ i ] = NULL;
		}
	}

	*front = b[ 0 ];
	*back  = b[ 1 ];
}

// Only replay the branch leading to the flooded leaf. Compare with the
// original filter result so the diagnostic cannot silently invent a loss.
void TraceLeakSegment( idFile &trace, int segment, node_t *leaf, const idVec3 &start, const idVec3 &end ) {
	idList<node_t *> path;
	for ( node_t *child = leaf; child->parent; child = child->parent ) {
		path.Append( child );
	}
	trace.Printf( "segment %d opaque=%d depth=%d from %s to %s\n", segment, leaf->opaque, path.Num( ),
				  start.ToString( 6 ), end.ToString( 6 ) );
	for ( primitive_t *prim = dmapGlobals.uEntities[ 0 ].primitives; prim; prim = prim->next ) {
		uBrush_t *brush = prim->brush;
		if ( !brush )
			continue;
		// Include near misses to show the opposite side of narrow seams.
		float enter = 0, leave = 1;
		bool  nearby = true;
		for ( int i = 0; i < brush->numsides; ++i ) {
			const idPlane &plane = dmapGlobals.mapPlanes[ brush->sides[ i ].planenum ];
			const float	   a = plane.Distance( start ), b = plane.Distance( end );
			if ( a > 0.25f && b > 0.25f ) {
				nearby = false;
				break;
			}
			if ( a > 0 && b > 0 )
				enter = 2;
			else if ( a > 0 )
				enter = Max( enter, a / ( a - b ) );
			else if ( b > 0 )
				leave = Min( leave, a / ( a - b ) );
		}
		if ( !nearby )
			continue;
		bool present = false;
		for ( uBrush_t *b = leaf->brushlist; b; b = b->next ) {
			if ( b->original == brush )
				present = true;
		}
		trace.Printf( " brush %d opaque=%d present=%d crossing=%.9f\n", brush->brushnum, brush->opaque, present,
					  Max( 0.0f, leave - enter ) * ( end - start ).Length( ) );
		uBrush_t *fragment = CopyBrush( brush );
		for ( int i = path.Num( ) - 1; i >= 0 && fragment; --i ) {
			node_t		  *parent = path[ i ]->parent;
			const int	   side	  = parent->children[ 1 ] == path[ i ];
			const idPlane &p	  = dmapGlobals.mapPlanes[ parent->planenum ];
			trace.Printf( "  depth=%d plane=%d (%.9f %.9f %.9f %.9f) distances=%.9f,%.9f want=%s", path.Num( ) - i,
						  parent->planenum, p[ 0 ], p[ 1 ], p[ 2 ], p[ 3 ], p.Distance( start ), p.Distance( end ),
						  side ? "back" : "front" );
			uBrush_t *parts[ 2 ];
			SplitBrush( fragment, parent->planenum, &parts[ 0 ], &parts[ 1 ], &trace );
			FreeBrush( fragment );
			if ( parts[ 1 - side ] )
				FreeBrush( parts[ 1 - side ] );
			fragment = parts[ side ];
			trace.Printf( " %s\n", fragment ? "kept" : "lost" );
		}
		if ( present != ( fragment != NULL ) )
			trace.Printf( "  REPLAY MISMATCH\n" );
		if ( fragment )
			FreeBrush( fragment );
	}
}
