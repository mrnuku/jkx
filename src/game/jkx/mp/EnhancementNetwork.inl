// Copyright (C) 2026 JKX
// This event slot carries Outcast Seeing or Academy's EF_BODYPUSH
// deadline. Only Academy already sends Seeing in the ordinary snapshot.
// Never overwrite that newer snapshot with an older presentation event.
static jkx::enhancementSampleMP_t EnhancementStateMP( const jkxMultiplayerPlayer   &actor,
													  const jkx::predictionState_t &state ) {
	return { state.life, actor.GetInstance( ), gameLocal.time, state.enhancement,
			 gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP ? state.seeingUntil : 0 };
}

static constexpr int enhancementBytesMP = 46;
static_assert( MAX_EVENT_PARAM_SIZE >= enhancementBytesMP && MAX_INSTANCES <= 256 );

static void WriteEnhancementStateMP( idBitMsg &msg, const jkx::enhancementSampleMP_t &sample ) {
	msg.WriteLong( sample.life );
	msg.WriteByte( sample.arena );
	msg.WriteLong( sample.state.rageUntil );
	msg.WriteLong( sample.state.protectUntil );
	msg.WriteLong( sample.state.absorbUntil );
	msg.WriteLong( sample.state.rageRecovery );
	msg.WriteLong( sample.state.noLightningTime );
	msg.WriteLong( sample.state.rageDrainTime );
	msg.WriteLong( sample.state.protectDrainTime );
	msg.WriteLong( sample.state.absorbDrainTime );
	msg.WriteLong( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ? sample.state.pushEffectTime
																		 : sample.seeingUntil );
	msg.WriteByte( sample.PoseByte( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) );
	msg.WriteLong( sample.state.dodgeUntil );
}

bool jkxMultiplayerPlayer::WriteInitialEnhancementMP( idBitMsg &msg ) const {
	const jkx::enhancementSampleMP_t sample = EnhancementStateMP( *this, predicted );
	if ( !sample.Valid( ) ) {
		return false;
	}
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_ENHANCEMENT );
	msg.WriteLong( sample.time );
	msg.WriteBits( enhancementBytesMP, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	WriteEnhancementStateMP( msg, sample );
	return true;
}

void jkxMultiplayerPlayer::SendEnhancementMP( ) {
	static_assert( EVENT_ENHANCEMENT < 256 );
	if ( !gameLocal.isServer || !gameLocal.isNewFrame ) {
		return;
	}
	const jkx::enhancementSampleMP_t sample = EnhancementStateMP( *this, predicted );
	if ( !sample.Valid( ) || !sample.Changed( enhancementNetwork.current ) ) {
		return;
	}
	enhancementNetwork.current = sample;
	byte	 buffer[ enhancementBytesMP ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	WriteEnhancementStateMP( msg, sample );
	ServerSendInstanceEvent( EVENT_ENHANCEMENT, &msg, false, -1 );
}

void jkxMultiplayerPlayer::ReceiveEnhancementMP( const idBitMsg &msg, int time ) {
	if ( !gameLocal.isClient || msg.GetRemainingReadBits( ) != enhancementBytesMP * 8 ) {
		return;
	}
	jkx::enhancementSampleMP_t sample;
	sample.life					  = msg.ReadLong( );
	sample.arena				  = msg.ReadByte( );
	sample.time					  = time;
	sample.state.rageUntil		  = msg.ReadLong( );
	sample.state.protectUntil	  = msg.ReadLong( );
	sample.state.absorbUntil	  = msg.ReadLong( );
	sample.state.rageRecovery	  = msg.ReadLong( );
	sample.state.noLightningTime  = msg.ReadLong( );
	sample.state.rageDrainTime	  = msg.ReadLong( );
	sample.state.protectDrainTime = msg.ReadLong( );
	sample.state.absorbDrainTime  = msg.ReadLong( );
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		sample.state.pushEffectTime = msg.ReadLong( );
	} else {
		sample.seeingUntil = msg.ReadLong( );
	}
	sample.ReadPoseByte( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP, msg.ReadByte( ) );
	sample.state.dodgeUntil		  = msg.ReadLong( );
	if ( sample.arena >= MAX_INSTANCES || !enhancementNetwork.Queue( sample, predicted.life ) ) {
		return;
	}
	if ( sample.life == predicted.life && time <= gestureSnapshotTime ) {
		RestoreEnhancementMP( gestureSnapshotTime );
	}
}

void jkxMultiplayerPlayer::RestoreEnhancementMP( int snapshotTime ) {
	const jkx::enhancementSampleMP_t sample =
		enhancementNetwork.Restore( predicted.life, GetInstance( ), snapshotTime, health > 0 && !spectating );
	predicted.enhancement = sample.state;
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP ) {
		predicted.seeingUntil = sample.seeingUntil;
	}
}
