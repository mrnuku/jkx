#pragma once

#include "NPC.h"

class jkxGroundDroid : public jkxNPC {
public:
	CLASS_PROTOTYPE( jkxGroundDroid );

protected:
	bool CheckActions( ) override;
	void ThinkNPC( ) override;
	bool DirectionalTurnToward( const idVec3 &position ) override;
	bool UpdateRunStatus( ) override;
	void ApplyScriptMoveSpeed( idVec3 &delta ) const override;

private:
	bool UsesDroidBehavior( ) const;
};
