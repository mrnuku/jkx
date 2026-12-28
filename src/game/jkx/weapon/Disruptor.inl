// Copyright (C) 2026 JKX
#include "Disruptor.h"
#include "../sp/ai/GalakMech.h"
#include "../entity/Glass.h"
#include "../entity/Maglock.h"
#include "../entity/Usable.h"
#include "../mp/SiegeBrush.h"
#include "../sp/entity/BreakableBrush.h"
#include "../sp/entity/BreakableModel.h"
#include "../sp/entity/ThrownModel.h"

namespace jkx {
static disruptorTarget_t DisruptorTarget( const idEntity &target ) {
	if ( target.IsType( jkxGalakMech::Type ) ) {
		return disruptorTarget_t::GALAK_MECH;
	}
	if ( target.IsType( idActor::Type ) ) {
		return disruptorTarget_t::ACTOR;
	}
	// A scripted model may be backed by an SDK mover for ROFF. It still
	// has the misc_model_breakable response, unlike a moving brush.
	if ( target.IsType( jkxBreakableModel::Type ) || target.IsType( jkxThrownModel::Type ) ||
		 !idStr::Icmp( target.spawnArgs.GetString( "source_classname" ), "misc_model_breakable" ) ) {
		return disruptorTarget_t::MODEL;
	}
	if ( target.IsType( idMover::Type ) || target.IsType( idMover_Binary::Type ) ||
		 target.IsType( idMover_Periodic::Type ) || target.IsType( jkxUsable::Type ) ||
		 target.IsType( jkxGlass::Type ) || target.IsType( jkxBreakableBrush::Type ) ||
		 target.IsType( jkxSiegeBrush::Type ) ) {
		return disruptorTarget_t::MOVER;
	}
	return disruptorTarget_t::SOLID;
}
} // namespace jkx
