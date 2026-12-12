#pragma once

// Owner command state. No handles, entity pointers or presentation clocks.
namespace jkx {
struct predictionState_t {
	int	  life			  = 0;
	int	  forcePower	  = 100;
	int	  forceRegenTime  = 0;
	int	  jumpDrainTime	  = 0;
	float jumpStart		  = 0.0f;
	bool  jumping		  = false;
	bool  levitating	  = false;
	int	  impulseSequence = 0;

	void Write( idBitMsgDelta &msg ) const;
	void Read( const idBitMsgDelta &msg );
};
}

class jkxMultiplayerPlayer : public idPlayer {
public:
	CLASS_PROTOTYPE( jkxMultiplayerPlayer );
	void SpawnToPoint( const idVec3 &origin, const idAngles &angles ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	void BeginMove( idPhysics_Player &physics, const usercmd_t &cmd );
	void EndMove( idPhysics_Player &physics, const idVec3 &origin );

private:
	jkx::predictionState_t predicted;
};
