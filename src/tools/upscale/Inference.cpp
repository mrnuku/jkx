// Copyright (C) 2026 JKX
#include "Inference.h"

#include <memory>
#include <datareader.h>
#include <net.h>
#if NCNN_VULKAN
#include "Kernels.h"
#endif

namespace {
#if NCNN_VULKAN
bool probed = false;
#endif
// Do not let ncnn retain pointers into the temporary archive member.
class jkxWeightReader final : public ncnn::DataReaderFromMemory {
public:
	jkxWeightReader( const unsigned char *&data, size_t size ) : DataReaderFromMemory( data, size ) {
	}

	size_t reference( size_t, const void ** ) const override {
		return 0;
	}
};

ncnn::Layer *CreateGrid( void * ) {
	return ncnn::create_layer_cpu( "GridSample" );
}

ncnn::Layer *CreateMatMul( void * ) {
	return ncnn::create_layer_cpu( "MatMul" );
}

bool RegisterLayers( ncnn::Net &net, int gpu ) {
#if NCNN_VULKAN
	if ( gpu >= 0 ) {
		net.set_vulkan_device( gpu );
		if ( !net.vulkan_device( ) || !net.vulkan_device( )->is_valid( ) ) {
			return false;
		}
		return net.register_custom_layer( "LabGrid", jkxKernel<true>::make ) == 0 &&
			   net.register_custom_layer( "LabMatMul", jkxKernel<false>::make ) == 0;
	}
#endif
	return net.register_custom_layer( "LabGrid", CreateGrid ) == 0 &&
		   net.register_custom_layer( "LabMatMul", CreateMatMul ) == 0;
}

// ncnn can silently disable Vulkan for a device or individual layers.
// An explicit CPU command is the only mode permitted to run CPU layers.
bool MatchesBackend( const ncnn::Net &net, int gpu ) {
	if ( net.opt.use_vulkan_compute != ( gpu >= 0 ) ) {
		return false;
	}
#if NCNN_VULKAN
	if ( gpu >= 0 ) {
		for ( const ncnn::Layer *layer : net.layers( ) ) {
			if ( !layer || !layer->support_vulkan ) {
				return false;
			}
		}
	}
#endif
	return true;
}

int Wrap( int position, int size ) {
	position %= size;
	return position < 0 ? position + size : position;
}

unsigned char Quantize( float value ) {
	if ( !( value > 0 ) ) {
		return 0;
	}
	return value >= 1 ? 255 : static_cast<unsigned char>( value * 255.f + 0.5f );
}
}

jkxInference::jkxInference( ) noexcept = default;

jkxInference::~jkxInference( ) {
	delete net;
}

// Release the device while the Vulkan loader and driver are still alive.
// Windows DLL detach is too late to join driver threads or unload Vulkan.
void jkxInference::Shutdown( ) noexcept {
#if NCNN_VULKAN
	if ( probed ) {
		ncnn::destroy_gpu_instance( );
		probed = false;
	}
#endif
}

int jkxInference::DefaultGpu( ) noexcept try {
#if NCNN_VULKAN
	probed = true;
	return ncnn::get_default_gpu_index( );
#else
	return -1;
#endif
} catch ( ... ) {
	return -1;
}

const char *jkxInference::GpuName( int gpu ) noexcept try {
#if NCNN_VULKAN
	if ( gpu >= 0 && gpu < ncnn::get_gpu_count( ) ) {
		const ncnn::GpuInfo &info = ncnn::get_gpu_info( gpu );
		if ( info.physicalDeviceProperties( ).deviceType != VK_PHYSICAL_DEVICE_TYPE_CPU ) {
			return info.device_name( );
		}
	}
#endif
	return nullptr;
} catch ( ... ) {
	return nullptr;
}

int jkxInference::AvailableGpuMiB( int gpu ) noexcept {
#if NCNN_VULKAN
	if ( !GpuName( gpu ) || !ncnn::vkGetPhysicalDeviceMemoryProperties2KHR ) {
		return 0;
	}
	const ncnn::GpuInfo &info = ncnn::get_gpu_info( gpu );
	if ( !info.support_VK_EXT_memory_budget( ) ) {
		return 0;
	}
	VkPhysicalDeviceMemoryBudgetPropertiesEXT budget = { };
	budget.sType									 = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT;
	VkPhysicalDeviceMemoryProperties2KHR properties	 = { };
	properties.sType								 = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2_KHR;
	properties.pNext								 = &budget;
	ncnn::vkGetPhysicalDeviceMemoryProperties2KHR( info.physicalDevice( ), &properties );
	// A single allocation cannot span heaps. Use the largest local budget.
	VkDeviceSize available = 0;
	for ( uint32_t i = 0; i < properties.memoryProperties.memoryHeapCount; i++ ) {
		if ( !( properties.memoryProperties.memoryHeaps[ i ].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT ) ||
			 budget.heapBudget[ i ] <= budget.heapUsage[ i ] ) {
			continue;
		}
		const VkDeviceSize freeBytes = budget.heapBudget[ i ] - budget.heapUsage[ i ];
		if ( freeBytes > available ) {
			available = freeBytes;
		}
	}
	return int( available >> 20 );
#else
	return 0;
#endif
}

bool jkxInference::Load( const void *param, size_t paramSize, const void *weights, size_t weightSize, int factor,
						 int gpu, int threads ) noexcept try {
	if ( !param || !paramSize || !weights || !weightSize || ( factor != 4 && factor != 1 ) || threads < 1 || gpu < -1 ||
		 ( gpu >= 0 && !GpuName( gpu ) ) ) {
		return false;
	}
	std::unique_ptr<ncnn::Net> model( new ncnn::Net );
	model->opt.num_threads			= threads;
	model->opt.use_fp16_storage		= false;
	model->opt.use_fp16_packed		= false;
	model->opt.use_fp16_arithmetic	= false;
	model->opt.use_bf16_storage		= false;
	model->opt.use_vulkan_compute	= gpu >= 0;
	const unsigned char		  *text = static_cast<const unsigned char *>( param );
	ncnn::DataReaderFromMemory parameters( text, paramSize );
	const unsigned char		  *data = static_cast<const unsigned char *>( weights );
	jkxWeightReader			   reader( data, weightSize );
	if ( !RegisterLayers( *model, gpu ) || model->load_param( parameters ) || !MatchesBackend( *model, gpu ) ||
		 model->load_model( reader ) || !MatchesBackend( *model, gpu ) ||
		 data != static_cast<const unsigned char *>( weights ) + weightSize ) {
		return false;
	}
	delete net;
	net	  = model.release( );
	scale = factor;
	return true;
} catch ( ... ) {
	return false;
}

bool jkxInference::Apply( const unsigned char *src, int width, int height, unsigned char *dst, bool alpha,
						  bool ( *allowTile )( void * ), void *context ) const noexcept try {
	if ( !net || !src || !dst || src == dst || width <= 0 || height <= 0 || width > 65536 || height > 65536 ) {
		return false;
	}
	// The 4x exports use a fixed 160-square input. Wrap even partial edge
	// tiles through the source texture and discard the context after inference.
	const int tile = scale == 4 ? 128 : 256;
	const int pad  = scale == 4 ? 16 : 32;
	for ( int y = 0; y < height; y += tile ) {
		for ( int x = 0; x < width; x += tile ) {
			if ( allowTile && !allowTile( context ) ) {
				return false;
			}
			const int w = width - x < tile ? width - x : tile;
			const int h = height - y < tile ? height - y : tile;
			ncnn::Mat input( scale == 4 ? 160 : w + 2 * pad, scale == 4 ? 160 : h + 2 * pad, 3 );
			if ( input.empty( ) ) {
				return false;
			}
			for ( int c = 0; c < 3; c++ ) {
				for ( int j = 0; j < input.h; j++ ) {
					float		*row	= input.channel( c ).row( j );
					const size_t offset = size_t( Wrap( y + j - pad, height ) ) * width;
					for ( int i = 0; i < input.w; i++ ) {
						row[ i ] = src[ ( offset + Wrap( x + i - pad, width ) ) * 4 + ( alpha ? 3 : c ) ] / 255.f;
					}
				}
			}
			ncnn::Extractor extractor = net->create_extractor( );
			ncnn::Mat		result;
			if ( extractor.input( "in0", input ) || extractor.extract( "out0", result ) ||
				 result.w != input.w * scale || result.h != input.h * scale || result.c != 3 || result.elemsize != 4 ||
				 result.elempack != 1 ) {
				return false;
			}
			for ( int c = 0; c < ( alpha ? 1 : 3 ); c++ ) {
				for ( int j = 0; j < h * scale; j++ ) {
					const float *row	= result.channel( c ).row( j + pad * scale );
					const size_t offset = size_t( y * scale + j ) * width * scale + x * scale;
					for ( int i = 0; i < w * scale; i++ ) {
						dst[ ( offset + i ) * 4 + ( alpha ? 3 : c ) ] = Quantize( row[ i + pad * scale ] );
					}
				}
			}
		}
	}
	return true;
} catch ( ... ) {
	return false;
}
