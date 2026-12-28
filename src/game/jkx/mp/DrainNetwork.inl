// Copyright (C) 2026 JKX
// The native entity envelope already carries the actor spawn ID and time.
// Transmit the life and instance too, since neither requires a new actor.
static void WriteDrainStateMP( idBitMsg &msg, const jkx::drainSampleMP_t &sample ) {
	msg.WriteLong( sample.life );
	msg.WriteByte( sample.arena );
	msg.WriteLong( sample.until );
	msg.WriteLong( sample.hand );
	msg.WriteLong( sample.ready );
	msg.WriteByte( sample.pass );
	msg.WriteByte( sample.renewable );
}

static constexpr int drainBytesMP = 19;
static_assert( MAX_EVENT_PARAM_SIZE >= drainBytesMP && MAX_INSTANCES <= 256 );

static jkx::drainSampleMP_t DrainStateMP( const jkxMultiplayerPlayer &actor, const jkx::predictionState_t &state ) {
	return { state.life,		   actor.GetInstance( ),
			 gameLocal.time,	   state.drainUntil,
			 state.drainHandUntil, state.drainReady,
			 state.drainPass,	   state.drainUntil && actor.ForceRank( "force_drain_level" ) > 1 };
}

bool jkxMultiplayerPlayer::WriteInitialDrainMP( idBitMsg &msg ) const {
	const jkx::drainSampleMP_t sample = DrainStateMP( *this, predicted );
	// A viewer returning to this instance may have missed the stop event.
	// Send even an idle baseline to invalidate that previous channel.
	if ( !sample.Valid( ) ) {
		return false;
	}
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_DRAIN );
	msg.WriteLong( sample.time );
	msg.WriteBits( drainBytesMP, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	WriteDrainStateMP( msg, sample );
	return true;
}

void jkxMultiplayerPlayer::SendDrainMP( ) {
	static_assert( EVENT_DRAIN < 256 );
	if ( !gameLocal.isServer || !gameLocal.isNewFrame ) {
		return;
	}
	const jkx::drainSampleMP_t sample = DrainStateMP( *this, predicted );
	if ( !sample.Valid( ) ) {
		return;
	}
	const bool send		 = sample.Changed( drainNetwork.current );
	drainNetwork.current = sample;
	if ( !send ) {
		return;
	}
	byte	 buffer[ drainBytesMP ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	WriteDrainStateMP( msg, sample );
	ServerSendInstanceEvent( EVENT_DRAIN, &msg, false, -1 );
}

void jkxMultiplayerPlayer::ReceiveDrainMP( const idBitMsg &msg, int time ) {
	if ( !gameLocal.isClient || msg.GetRemainingReadBits( ) != drainBytesMP * 8 ) {
		return;
	}
	jkx::drainSampleMP_t sample;
	sample.life			= msg.ReadLong( );
	sample.arena		= msg.ReadByte( );
	sample.time			= time;
	sample.until		= msg.ReadLong( );
	sample.hand			= msg.ReadLong( );
	sample.ready		= msg.ReadLong( );
	sample.pass			= msg.ReadByte( );
	const int renewable = msg.ReadByte( );
	sample.renewable	= renewable == 1;
	if ( renewable > 1 || sample.arena >= MAX_INSTANCES || !drainNetwork.Queue( sample, predicted.life ) ) {
		return;
	}
	if ( sample.life == predicted.life && time <= gestureSnapshotTime ) {
		RestoreDrainMP( gestureSnapshotTime );
	}
}

void jkxMultiplayerPlayer::RestoreDrainMP( int snapshotTime ) {
	// Always replace the replay baseline. In particular, a denied start
	// has no reliable event, and a missed ray may have no paid pass yet.
	const jkx::drainSampleMP_t sample =
		drainNetwork.Restore( predicted.life, GetInstance( ), snapshotTime, health > 0 && !spectating );
	predicted.drainUntil	 = sample.until;
	predicted.drainHandUntil = sample.hand;
	predicted.drainReady	 = sample.ready;
	predicted.drainPass		 = sample.pass;
}
