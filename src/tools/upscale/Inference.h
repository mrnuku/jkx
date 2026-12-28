// Copyright (C) 2026 JKX
#pragma once

#include <stddef.h>

namespace ncnn {
class Net;
}

// The Windows SDK uses a different CRT from the engine. Keep all ncnn
// allocations in the DLL. Source and non-Windows builds link statically.
#if defined( _WIN32 ) && defined( JKX_INFERENCE_EXPORTS )
#define JKX_INFERENCE_API __declspec( dllexport )
#elif defined( _WIN32 ) && defined( JKX_INFERENCE_IMPORTS )
#define JKX_INFERENCE_API __declspec( dllimport )
#else
#define JKX_INFERENCE_API
#endif

class JKX_INFERENCE_API jkxInference {
public:
	jkxInference( ) noexcept;
	~jkxInference( );
	jkxInference( const jkxInference & )			= delete;
	jkxInference &operator=( const jkxInference & ) = delete;

	static void Shutdown( ) noexcept;
	static int DefaultGpu( ) noexcept;
	// Device-local budget less current usage, or zero when unknown.
	static int AvailableGpuMiB( int gpu ) noexcept;
	// Borrowed device name, valid while the backend is loaded.
	static const char *GpuName( int gpu ) noexcept;

	// -1 selects CPU. Both input buffers can be released when Load returns.
	bool Load( const void *param, size_t paramSize, const void *weights, size_t weightSize, int scale, int gpu,
			   int threads = 6 ) noexcept;

	// Separate packed RGBA8 buffers. Writes RGB or A into the scaled destination.
	bool Apply( const unsigned char *src, int width, int height, unsigned char *dst, bool alpha = false,
				bool ( *allowTile )( void * ) = nullptr, void *context = nullptr ) const noexcept;

private:
	ncnn::Net *net	 = nullptr;
	int		   scale = 0;
};

#undef JKX_INFERENCE_API
