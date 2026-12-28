// Copyright (C) 2026 JKX
#include "Enhancement.h"
#include "RenderModuleAPI.h"

namespace {
// The front end publishes one name, never a pointer into frame allocations.
// Decl indices are stable for the lifetime of the manager. The scheduler
// resets both its level walk and the processed set on a map change.
idStr		 nearestMaterial;
idList<byte> processedMaterials;
int			 loadedCursor = 0;

const idMaterial *ParsedMaterial( const char *name ) {
	if ( !declManager || !R_EnhancementPath( name ) ) {
		return nullptr;
	}
	const idDecl *decl = declManager->FindDeclWithoutParsing( DECL_MATERIAL, name, false );
	return decl && decl->GetState( ) == DS_PARSED ? static_cast<const idMaterial *>( decl ) : nullptr;
}

const char *EnhancementImage( const idMaterial *material, const float *registers ) {
	if ( !material || material->GetState( ) != DS_PARSED || material->HasPBR( ) ||
		 material->Coverage( ) != MC_OPAQUE ) {
		return nullptr;
	}
	const int index = material->Index( );
	if ( index < 0 || ( index < processedMaterials.Num( ) && processedMaterials[ index ] ) ||
		 !R_EnhancementPath( material->GetName( ) ) ) {
		return nullptr;
	}
	for ( int i = 0; i < material->GetNumStages( ); ++i ) {
		const shaderStage_t *stage = material->GetStage( i );
		if ( stage->lighting != SL_DIFFUSE || ( registers && !registers[ stage->conditionRegister ] ) ) {
			continue;
		}
		const idImage *image = stage->texture.image;
		if ( image && !image->IsDefaulted( ) && image->IsReloadReferenced( ) &&
			 R_EnhancementPath( image->GetName( ) ) && material->CanApplyGeneratedPBR( image->GetName( ) ) ) {
			return image->GetName( );
		}
	}
	return nullptr;
}

void TrackEnhancements( const viewDef_t &view ) {
	if ( view.isSubview || ( view.renderFlags & RF_INDEPENDENT_VIEW ) ) {
		return;
	}
	nearestMaterial.Empty( );
	if ( !cvarSystem->GetCVarBool( "jkx_trackEnhancement" ) ) {
		return;
	}
	float nearest = idMath::INFINITY;
	for ( int i = 0; i < view.numDrawSurfs; ++i ) {
		const drawSurf_t *surf = view.drawSurfs[ i ];
		if ( !surf || !surf->geo || !surf->material || surf->scissorRect.IsEmpty( ) ||
			 ( surf->dsFlags & ( DSF_IN_WORLD_GUI | DSF_OUTLINE_ONLY ) ) ) {
			continue;
		}
		// Distance to the bounds accounts for nearby walls and floors whose
		// centers may be well outside the player's field of view.
		idVec3 eye = view.renderView.vieworg;
		if ( surf->space ) {
			R_GlobalPointToLocal( surf->space->modelMatrix, view.renderView.vieworg, eye );
		}
		const float distance = surf->geo->bounds.ShortestDistance( eye );
		if ( distance < nearest && EnhancementImage( surf->material, surf->shaderRegisters ) ) {
			nearestMaterial = surf->material->GetName( );
			nearest			= distance;
			if ( nearest == 0.0f ) {
				break;
			}
		}
	}
}

bool CopyEnhancement( const idMaterial *candidate, char *material, int size, char *image, int imageSize ) {
	const char *source = EnhancementImage( candidate, nullptr );
	if ( !source || !material || !image || idStr::Length( candidate->GetName( ) ) >= size ||
		 idStr::Length( source ) >= imageSize ) {
		return false;
	}
	idStr::Copynz( material, candidate->GetName( ), size );
	idStr::Copynz( image, source, imageSize );
	return true;
}

bool NextEnhancement( char *material, int size, char *image, int imageSize ) {
	return cvarSystem->GetCVarBool( "jkx_trackEnhancement" ) &&
		   CopyEnhancement( ParsedMaterial( nearestMaterial.c_str( ) ), material, size, image, imageSize );
}

bool NextLoadedEnhancement( char *material, int size, char *image, int imageSize ) {
	const int count = declManager ? declManager->GetNumDecls( DECL_MATERIAL ) : 0;
	while ( loadedCursor < count ) {
		// MaterialByIndex adds a level-load reference even with forceParse
		// disabled. Enumeration must not change which images are resident.
		const idMaterial *candidate =
			static_cast<const idMaterial *>( declManager->DeclByIndex( DECL_MATERIAL, loadedCursor++, false ) );
		if ( CopyEnhancement( candidate, material, size, image, imageSize ) ) {
			return true;
		}
	}
	return false;
}

void SkipEnhancement( const char *name ) {
	const idMaterial *material = ParsedMaterial( name );
	if ( material && material->Index( ) >= 0 ) {
		if ( material->Index( ) >= processedMaterials.Num( ) ) {
			processedMaterials.AssureSize( material->Index( ) + 1, 0 );
		}
		processedMaterials[ material->Index( ) ] = 1;
	}
}

void ClearEnhancements( ) {
	nearestMaterial.Clear( );
	processedMaterials.Clear( );
	loadedCursor = 0;
}

bool ApplyEnhancement( const char *name, const char *image, const char *base, float weight ) {
	const idMaterial *material = ParsedMaterial( name );
	return material && material->ApplyGeneratedPBR( image, base, weight );
}
} // namespace

const renderEnhancementAPI_t &R_EnhancementAPI( ) {
	static const renderEnhancementAPI_t api = { NextEnhancement, NextLoadedEnhancement, ClearEnhancements,
												SkipEnhancement, ApplyEnhancement };
	return api;
}
