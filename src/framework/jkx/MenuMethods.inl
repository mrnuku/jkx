// Copyright (C) 2026 JKX
// JKX session hooks. Keep the public idSession interface unchanged.
jkx::menuState_t classicMenu;
bool HandleClassicCapture( const sysEvent_t *event );
bool HandleClassicInput( const sysEvent_t *event );
void PublishClassicLoading( const idDict *mapDef, const char *spawnMapPath, const char *stripped,
							bool isMultiplayerLoad );
void PublishClassicBindings( idUserInterface *gui );
bool HandleClassicControls( idUserInterface *gui, const char *request );
void PlayBindingSelection( );
void OpenClassicArenaPage( const idStr &route );
void OpenClassicPauseSettings( int title );
void HandleJediHome( idUserInterface *gui );
void OpenJediCampaignAction( const char *route, int title );
void OpenJediArenaAction( const char *route, int title );
void OpenClassicCampaignPage( int title, const idStr &route );
void SuggestCampaignSaveName( );
void PrepareClassicNotice( msgBoxType_t type, const char *fire_yes, const char *&title );
bool FinishClassicPassword( msgBoxType_t type, const char *&answer );
bool BeginClassicTransfer( backgroundDownload_t *bgl, bool classic, idStr &package );
void EndClassicTransfer( );
bool HandleClassicAbort( idUserInterface *gui, const char *request );
bool HandleClassicControlsRoute( idUserInterface *gui, const char *request );
bool HandleClassicCampaignRequest( idUserInterface *gui, const char *request );
bool AcceptCampaignSlot( const idStr &slot, ID_TIME_T stamp, int title, idDict &titles );
bool TrackCampaignCheckpoint( bool classic, bool automatic, const idStr &slot, ID_TIME_T stamp, int &resume );
void RestoreCampaignSlotFocus( idUserInterface *gui, int focusIndex );
void PublishCampaignSlotStamp( idUserInterface *gui, int row, int index );
void PublishCampaignSlotDetails( idUserInterface *gui, int title, const idStr &map );
bool HandleClassicLoadRoute( idUserInterface *gui, const char *request );
bool AcceptCampaignLoad( idUserInterface *gui, int title, const idStr &slot );
void SuggestRetainedCampaignSlot( idUserInterface *gui, int select );
void AdvanceRetainedCampaignSlot( idUserInterface *gui, const char *name );
bool HandleClassicMultiplayerRequest( idUserInterface *gui, const char *request );
void UpdateClassicArenaDemo( );
bool HandleClassicSettingsRequest( idUserInterface *gui, const char *request );
void ReturnClassicSettingsPage( idUserInterface *gui );
void BeginClassicSettingsSection( idUserInterface *gui, int destination );
