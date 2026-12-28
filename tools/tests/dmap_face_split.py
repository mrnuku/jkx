#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Compile production BSP tree splitting against narrow crossing face fixtures."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[2]
SUPPORT = r"""
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
constexpr float ON_EPSILON=0.1f, CLIP_EPSILON=0.1f;
constexpr int SIDE_FRONT=0,SIDE_BACK=1,SIDE_CROSS=3,PLANENUM_LEAF=-1;
struct idPlane { float operator[](int i)const{return i==0?1.f:0.f;} float Dist()const{return 0.f;} };
namespace idMath { float Fabs(float f){return std::fabs(f);} }
// A convex face's signed-distance interval is sufficient to exercise which
// children retain it. Coplanar routing follows idWinding::Split's front case.
struct idWinding {
 float lo,hi;
 int PlaneSide(const idPlane&,float epsilon=ON_EPSILON)const{
  if(lo < -epsilon && hi > epsilon)return SIDE_CROSS;
  return hi>epsilon?SIDE_FRONT:SIDE_BACK;
 }
 void Split(const idPlane&,float epsilon,idWinding** front,idWinding** back)const{
  *front=*back=nullptr;
  if(lo>=-epsilon){*front=new idWinding(*this);return;}
  if(hi<=epsilon){*back=new idWinding(*this);return;}
  *front=new idWinding{0,hi};*back=new idWinding{lo,0};
 }
};
struct bspface_t { bool portal=false; int planenum=0; idWinding* w=nullptr; bspface_t* next=nullptr; };
struct node_t { int planenum=-1;node_t* parent=nullptr;node_t* children[2]={};std::array<std::array<float,3>,2> bounds{}; };
struct {std::array<idPlane,4> mapPlanes;} dmapGlobals;
int c_faceLeafs=0;
int SelectSplitPlaneNum(node_t*,bspface_t* list){return list?list->planenum:-1;}
void FreeBspFace(bspface_t* f){delete f->w;delete f;}
bspface_t* AllocBspFace(){return new bspface_t;}
node_t* AllocNode(){return new node_t;}
void Release(node_t* n){if(!n)return;Release(n->children[0]);Release(n->children[1]);delete n;}
"""
MAIN = r"""
int main(){try{
 for(const std::array<float,2>& range: {std::array<float,2>{-.15f,.15f},{-.125f,2.f},{-2.f,.125f},{-2.f,2.f}}){
  node_t* root=AllocNode();
  bspface_t* cut=AllocBspFace();cut->planenum=0;cut->w=new idWinding{-10,10};
  bspface_t* crossing=AllocBspFace();crossing->planenum=2;crossing->w=new idWinding{range[0],range[1]};cut->next=crossing;
  BuildFaceTree_r(root,cut);
  bool retained=root->children[0]->planenum==2&&root->children[1]->planenum==2;
  Release(root);
  if(!retained)throw std::runtime_error("crossing boundary was lost from one BSP child");
 }
 std::cout<<"BSP narrow crossing fixtures passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
"""

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--compiler')
    args=parser.parse_args()
    compiler=args.compiler or next((p for n in ('clang++','g++','c++','cl') if (p:=shutil.which(n))),None)
    if not compiler:raise RuntimeError('A native C++ compiler is required')
    production=(ROOT/'src/tools/compilers/dmap/facebsp.cpp').read_text(encoding='utf-8')
    start=production.index('void\tBuildFaceTree_r(')
    end=production.index('\n}\n',start)+2
    body=production[start:end]
    old=body.replace('Split( plane, ON_EPSILON,','Split( plane, CLIP_EPSILON * 2,')
    if old==body:raise RuntimeError('Missing old-tolerance mutation')
    out=ROOT/'.tmp/jkx/test-profiles/dmap-face-split'
    out.mkdir(parents=True,exist_ok=True)
    env=dict(os.environ,PATH=str(Path(compiler).parent)+os.pathsep+os.environ.get('PATH',''))
    for name,code in [('fixed',body),('old-tolerance',old)]:
        source=out/(name+'.cpp');binary=out/(name+('.exe' if os.name=='nt' else ''))
        source.write_text(SUPPORT+code+MAIN,encoding='utf-8')
        if Path(compiler).stem.lower() in ('cl','clang-cl'):
            command=[compiler,'/nologo','/std:c++17','/EHsc',str(source),'/Fe:'+str(binary),'/Fo:'+str(out)+os.sep]
        else:command=[compiler,'-std=c++17',str(source),'-o',str(binary)]
        built=subprocess.run(command,cwd=out,env=env,capture_output=True,text=True,timeout=90)
        (out/(name+'-compile.log')).write_text(built.stdout+built.stderr,encoding='utf-8')
        if built.returncode:raise RuntimeError(name+': compilation failed')
        result=subprocess.run([str(binary)],cwd=out,env=env,capture_output=True,text=True,timeout=15)
        (out/(name+'-run.log')).write_text(result.stdout+result.stderr,encoding='utf-8')
        if (result.returncode==0)!=(name=='fixed'):raise RuntimeError(name+': unexpected result '+result.stdout+result.stderr)
    print('dmap_face_split: passed; old split-tolerance mutation rejected')

if __name__=='__main__':main()
