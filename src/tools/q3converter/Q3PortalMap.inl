// Mirror planes remain on the world. Targeted surfaces need their own
// native render entity because remoteRenderMap reads its remoteRenderView.
static bool WritePortal( mapWriter_t &out, const mapSettings_t &settings, int i, bool camera ) {
	const entityView_t	 &entities = *settings.entities;
	const entityString_t *target   = entities.Find( i, "target" );
	const mapPortal_t	 *binding  = NULL;
	if ( !camera ) {
		if ( !target || !target->length ) {
			return true;
		}
		if ( settings.portals ) {
			for ( int portalIndex = 0; portalIndex < ( *settings.portals ).Num( ); ++portalIndex ) {
				const mapPortal_t &portal = ( *settings.portals )[ portalIndex ];
				if ( portal.entity == i ) {
					binding = &portal;
					break;
				}
			}
		}
		if ( !binding || !settings.assetNamespace || !settings.campaignModelStem ) {
			return false;
		}
	}
	float origin[ 3 ] = { };
	float angles[ 3 ] = { };
	bool  found;
	int	  flags;
	if ( !entities.Vector( i, "origin", origin, found ) || !found || !SourceAngles( entities, i, angles ) ||
		 !ShooterFlags( entities, i, flags ) ) {
		return false;
	}
	const char *type = camera ? "portal_camera" : "portal_surface";
	out.Text( "{\n\"classname\" \"" );
	out.Text( type );
	out.Text( "\"\n\"name\" \"q3_" );
	out.Text( type );
	out.Text( "_" );
	out.Integer( i );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( i );
	out.Text( "\"\n\"spawnflags\" \"" );
	out.Integer( flags );
	out.Text( "\"\n" );
	out.VectorKey( "origin", origin );
	out.VectorKey( "source_angles", angles );
	if ( binding ) {
		out.VectorKey( "portal_normal", binding->normal );
		out.Text( "\"portal_dist\" \"" );
		out.Scalar( binding->distance );
		out.Text( "\"\n" );
		char suffix[ 40 ];
		idStr::snPrintf( suffix, sizeof( suffix ), "%d.lwo", i );
		TurretKey( out, settings, "model", "models/", "_portal_", suffix );
		idStr::snPrintf( suffix, sizeof( suffix ), "%d/material_mirror", binding->shader );
		TurretKey( out, settings, "mtr_portal_mirror", "textures/", "_m", suffix );
	}
	return WriteTargetString( out, entities, i, "classname", "source_classname" ) &&
		   WriteTargetString( out, entities, i, "targetname", "source_targetname" ) &&
		   WriteTargetString( out, entities, i, "target", "source_target" ) &&
		   WriteTargetString( out, entities, i, "wait", "wait" ) &&
		   WriteTargetString( out, entities, i, "roll", "roll" ) &&
		   ( settings.multiplayerArena || out.SkillExclusions( flags >> 8 ) ) && out.Text( "}\n" );
}
