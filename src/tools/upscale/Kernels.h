// Copyright (C) 2026 JKX
#pragma once
#include <net.h>
#include <gpu.h>
#include <layer.h>
#include <command.h>
#include <pipeline.h>

namespace {
// The two exported attention and sampling layers require unpacked FP32 tensors.
constexpr const char *matmul	 = R"(
#version 450
layout(binding=0) readonly buffer A {float a[];};
layout(binding=1) readonly buffer B {float b[];};
layout(binding=2) writeonly buffer C {float c[];};
layout(push_constant) uniform parameter {int W;int H;int K;int astr;int bstr;int cstr;} p;
shared float row[16][16];
shared float col[16][16];
void main(){
 int x=int(gl_GlobalInvocationID.x),y=int(gl_GlobalInvocationID.y),z=int(gl_GlobalInvocationID.z);
 int i=int(gl_LocalInvocationID.x),j=int(gl_LocalInvocationID.y);
 float sum=0.0;
 for(int k=0;k<p.K;k+=16){
  row[j][i]=y<p.H&&k+i<p.K?a[z*p.astr+y*p.K+k+i]:0.;
  col[j][i]=x<p.W&&k+j<p.K?b[z*p.bstr+(k+j)*p.W+x]:0.;
  barrier();
  for(int t=0;t<16;t++)sum+=row[j][t]*col[t][i];
  barrier();
 }
 if(x<p.W&&y<p.H)c[z*p.cstr+y*p.W+x]=sum;
}
)";
constexpr const char *sampleGrid = R"(
#version 450
layout(binding=0) readonly buffer A {float a[];};
layout(binding=1) readonly buffer B {float b[];};
layout(binding=2) writeonly buffer C {float c[];};
layout(push_constant) uniform parameter {int W;int H;int K;int astr;int bstr;int cstr;} p;
void main(){
 int x=int(gl_GlobalInvocationID.x),y=int(gl_GlobalInvocationID.y),z=int(gl_GlobalInvocationID.z);
 if(x>=p.W||y>=p.H)return;
 int t=y*p.W+x;
 vec2 xy=clamp((vec2(b[t],b[t+p.bstr])+1.)*(0.5*float(p.K))-0.5,vec2(0),vec2(p.K-1));
 ivec2 lo=ivec2(xy),hi=min(lo+1,ivec2(p.K-1));vec2 f=fract(xy);
 int r=z*p.astr+lo.y*p.K,s=z*p.astr+hi.y*p.K;
 c[z*p.cstr+t]=mix(mix(a[r+lo.x],a[r+hi.x],f.x),mix(a[s+lo.x],a[s+hi.x],f.x),f.y);
}
)";

template<bool grid> class jkxKernel : public ncnn::Layer {
	ncnn::Pipeline *pipe = nullptr;

public:
	jkxKernel( ) {
		support_vulkan		   = true;
		one_blob_only		   = false;
		support_inplace		   = false;
		support_vulkan_packing = false;
	}

	int create_pipeline( const ncnn::Option &opt ) override {
		if ( !vkdev ) {
			return -1;
		}
		std::vector<uint32_t> code;
		if ( ncnn::compile_spirv_module( grid ? sampleGrid : matmul, opt, code ) ) {
			return -1;
		}
		pipe = new ncnn::Pipeline( vkdev );
		pipe->set_local_size_xyz( 16, 16, 1 );
		return pipe->create( code.data( ), code.size( ) * 4, { } );
	}

	int destroy_pipeline( const ncnn::Option & ) override {
		delete pipe;
		pipe = nullptr;
		return 0;
	}

	int forward( const std::vector<ncnn::VkMat> &input, std::vector<ncnn::VkMat> &output, ncnn::VkCompute &cmd,
				 const ncnn::Option &opt ) const override {
		if ( input.size( ) != 2 || output.size( ) != 1 ) {
			return -1;
		}
		const ncnn::VkMat &a = input[ 0 ];
		const ncnn::VkMat &b = input[ 1 ];
		ncnn::VkMat		  &c = output[ 0 ];
		if ( a.elempack != 1 || b.elempack != 1 || a.elemsize != 4 || b.elemsize != 4 || a.dims != 3 || b.dims != 3 ) {
			return -1;
		}
		if ( grid ? ( a.w != a.h || b.c != 2 ) : ( a.w != b.h || a.c != b.c ) ) {
			return -1;
		}
		c.create( b.w, grid ? b.h : a.h, a.c, 4u, 1, opt.blob_vkallocator );
		if ( c.empty( ) ) {
			return -100;
		}
		std::vector<ncnn::vk_constant_type> params( 6 );
		params[ 0 ].i = c.w;
		params[ 1 ].i = c.h;
		params[ 2 ].i = a.w;
		params[ 3 ].i = int( a.cstep );
		params[ 4 ].i = int( b.cstep );
		params[ 5 ].i = int( c.cstep );
		cmd.record_pipeline( pipe, { a, b, c }, params, c );
		return 0;
	}

	static ncnn::Layer *make( void * ) {
		return new jkxKernel( );
	}
};
}
