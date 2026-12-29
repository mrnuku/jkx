// Copyright (C) 2026 JKX
// Offline relief study for opaque material swatches. No production material overrides.
static bool ExportReliefSample( const char *image, const char *profile, const char *name ) {
	const bool wood	  = !idStr::Icmp( profile, "wood" );
	const bool bark	  = !idStr::Icmp( profile, "bark" );
	const bool leaves = !idStr::Icmp( profile, "leaves" );
	const bool blocks = !idStr::Icmp( profile, "blocks" );
	if ( ( !wood && !bark && !leaves && !blocks && idStr::Icmp( profile, "rock" ) ) || !*name || strlen( name ) > 48 ||
		 strspn( name, "abcdefghijklmnopqrstuvwxyz0123456789_" ) != strlen( name ) ||
		 idStr::Icmpn( image, "textures/", 9 ) || !idStr::CheckExtension( image, ".jpg" ) ||
		 strspn( image, "abcdefghijklmnopqrstuvwxyz0123456789_/." ) != strlen( image ) || strstr( image, ".." ) ) {
		return false;
	}
	idFileLocal file( fileSystem->OpenFileRead( image ) );
	if ( !static_cast<idFile *>( file ) || file->Length( ) <= 0 || file->Length( ) > 8388608 ) {
		return false;
	}
	idList<byte> bytes, pixels;
	bytes.SetNum( file->Length( ) );
	imageDecodeSettings_t limits;
	limits.maximumDimension = 2048;
	limits.maximumPixels	= 2048 * 2048;
	imageDecodeDiagnostic_t diagnostic;
	int						w, h;
	if ( file->Read( bytes.Ptr( ), bytes.Num( ) ) != bytes.Num( ) ||
		 !R_DecodeJpegMemory( bytes.Ptr( ), bytes.Num( ), pixels, w, h, limits, diagnostic ) ||
		 pixels.Num( ) != w * h * 4 ) {
		return false;
	}
	const float	  scale = bark ? 0.0045f : wood ? 0.009f : leaves ? 0.0075f : blocks ? 0.016f : 0.024f;
	idList<float> field, temp;
	field.SetNum( w * h );
	temp.SetNum( w * h );
	for ( int i = 0; i < w * h; ++i ) {
		const byte *p	= pixels.Ptr( ) + 4 * i;
		const float lum = ( p[ 0 ] * 0.3f + p[ 1 ] * 0.6f + p[ 2 ] * 0.1f );
		// Dark joints should sit below the planks and masonry. Use chroma
		// to separate leaf clusters from soil under uneven illumination.
		float value = ( lum - 25.0f ) / 130.0f;
		if ( wood )
			value = ( lum - 18.0f ) / 43.0f;
		if ( bark )
			value = ( lum - 8.0f ) / 80.0f;
		if ( blocks )
			value = ( lum - 20.0f ) / 87.0f;
		if ( leaves )
			value = ( lum - 30.0f ) / 190.0f + ( float( p[ 1 ] ) - p[ 0 ] ) * 0.012f;
		field[ i ] = idMath::ClampFloat( 0, 1, value );
	}
	// Periodic separable smoothing keeps the height field and its derivatives tileable.
	const int radius = idMath::ClampInt( 1, 12, w / ( wood || bark ? 512 : leaves ? 384 : 256 ) );
	for ( int pass = 0; pass < 2; ++pass ) {
		for ( int y = 0; y < h; ++y )
			for ( int x = 0; x < w; ++x ) {
				float sum = 0;
				for ( int k = -radius; k <= radius; ++k )
					sum += field[ y * w + ( x + k + w * radius ) % w ];
				temp[ y * w + x ] = sum / ( 2 * radius + 1 );
			}
		for ( int y = 0; y < h; ++y )
			for ( int x = 0; x < w; ++x ) {
				float sum = 0;
				for ( int k = -radius; k <= radius; ++k )
					sum += temp[ ( ( y + k + h * radius ) % h ) * w + x ];
				field[ y * w + x ] = sum / ( 2 * radius + 1 );
			}
	}
	const idStr base = idStr( "textures/relief_lab/" ) + name;
	bytes.SetNum( 18 + 4 * w * h );
	memset( bytes.Ptr( ), 0, 18 );
	bytes[ 2 ]	= 2;
	bytes[ 12 ] = byte( w );
	bytes[ 13 ] = byte( w >> 8 );
	bytes[ 14 ] = byte( h );
	bytes[ 15 ] = byte( h >> 8 );
	bytes[ 16 ] = 32;
	bytes[ 17 ] = 40;
	for ( int layer = 0; layer < 2; ++layer ) {
		for ( int y = 0; y < h; ++y )
			for ( int x = 0; x < w; ++x ) {
				const int i	  = y * w + x;
				byte	 *dst = bytes.Ptr( ) + 18 + 4 * i;
				dst[ 3 ]	  = 255;
				if ( layer == 0 ) {
					dst[ 0 ] = dst[ 1 ] = dst[ 2 ] = byte( field[ i ] * 255 + 0.5f );
				} else {
					idVec3 n( ( field[ y * w + ( x + w - 1 ) % w ] - field[ y * w + ( x + 1 ) % w ] ) * w * scale *
								  0.5f,
							  ( field[ ( ( y + h - 1 ) % h ) * w + x ] - field[ ( ( y + 1 ) % h ) * w + x ] ) * h *
								  scale * 0.5f,
							  1 );
					n.Normalize( );
					for ( int j = 0; j < 3; ++j )
						dst[ 2 - j ] = idMath::ClampByte( int( 128 + 127 * n[ j ] ) );
				}
			}
		if ( !PublishGeneratedFile( base + ( layer ? "_n.tga" : "_h.tga" ), bytes.Ptr( ), bytes.Num( ) ) )
			return false;
	}
	idStr mat;
	mat = va( "%s\n{\n qer_editorimage %s\n bumpmap _flat\n diffusemap %s\n specularmap _black\n pbr {\n workflow "
			  "metallicRoughness\n albedoMap %s\n "
			  "normalMap %s_n.tga\n normalFormat tangentXYZ\n heightMap %s_h.tga\n heightScale %.4f\n heightReference "
			  "%.2f\n metallic 0\n roughness %.2f\n }\n}\n",
			  base.c_str( ), image, image, image, base.c_str( ), base.c_str( ), scale, bark ? 0.5f : 1.0f,
			  leaves ? 0.73f : 0.8f );
	return PublishGeneratedFile( idStr( "materials/relief_lab_" ) + name + ".mtr", mat.c_str( ), mat.Length( ) );
}
