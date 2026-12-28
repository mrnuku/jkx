// Copyright (C) 2026 JKX
{
	jkx::damageFeedbackMP_t feedback;
	jkx::painEventMP_t		voice;
	feedback.Add( 6, 3, 480, false );
	if ( feedback.Feedback( 480, false, false ) ) {
		return 1;
	}
	jkx::ShiftPainMP( feedback, voice, 1000 );
	// The separate paused view pass has no elapsed simulation interval.
	jkx::ShiftPainMP( feedback, voice, 0 );
	if ( feedback.count != 9 || feedback.debounce != 0 || feedback.Feedback( 1499, false, false ) ||
		 voice.Accept( 1499 ) || !feedback.Feedback( 1500, false, false ) || !voice.Accept( 1500 ) ) {
		return 1;
	}
	jkx::ShiftPainMP( feedback, voice, 800 );
	if ( feedback.debounce != 3000 || feedback.twitch.time != 2300 || !feedback.twitch.direction ||
		 voice.Accept( 2799 ) || !voice.Accept( 2800 ) ) {
		return 1;
	}
	feedback.Add( 10, 0, 3000, false );
	if ( feedback.Feedback( 3000, true, false ) || feedback.count ) {
		return 1;
	}
	feedback.Add( 9, 0, 3001, false );
	if ( feedback.Feedback( 3001, true, false ) ) {
		return 1;
	}
	jkx::ShiftPainMP( feedback, voice, 500 );
	feedback.Add( 0, 1, 3502, false );
	if ( !feedback.Feedback( 3502, true, false ) || feedback.twitch.direction ) {
		return 1;
	}
	feedback.Add( 10, 0, 4300, true );
	jkx::ShiftPainMP( feedback, voice, 1000 );
	if ( feedback.debounce != 5500 || feedback.Feedback( 5499, false, false ) ) {
		return 1;
	}
}
