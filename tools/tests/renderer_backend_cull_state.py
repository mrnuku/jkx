#!/usr/bin/env python3
# Copyright (C) 2026 JKX
"""Execute production GL_Cull against counted GL state, including invalidated views."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[2]
SUPPORT = r'''
#include <stdexcept>
#include <iostream>
constexpr int CT_FRONT_SIDED=0, CT_BACK_SIDED=1, CT_TWO_SIDED=2;
constexpr int GL_CULL_FACE=10, GL_FRONT=11, GL_BACK=12;
struct View { bool isMirror=false; } view;
struct Backend { struct State { int faceCulling=-1; } glState; View* viewDef=&view; } backEnd;
bool enabled=false; int enables=0,disables=0,face=0,faceCalls=0;
void glEnable(int type){if(type!=GL_CULL_FACE)throw std::runtime_error("capability");enabled=true;++enables;}
void glDisable(int type){if(type!=GL_CULL_FACE)throw std::runtime_error("capability");enabled=false;++disables;}
void glCullFace(int value){face=value;++faceCalls;}
void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
'''
MAIN = r'''
int main(){try{
 backEnd.glState.faceCulling=-1;enabled=false;GL_Cull(CT_FRONT_SIDED);
 require(enabled&&face==GL_FRONT,"unknown post-UI state must enable culling before depth fill");
 int calls=enables+disables+faceCalls;GL_Cull(CT_FRONT_SIDED);
 require(calls==enables+disables+faceCalls,"trusted same-state call stays cached");
 GL_Cull(CT_TWO_SIDED);require(!enabled,"two-sided disables culling");
 GL_Cull(CT_BACK_SIDED);require(enabled&&face==GL_BACK,"two-sided to back-sided restores culling");
 enabled=false;backEnd.glState.faceCulling=-1;GL_Cull(CT_BACK_SIDED);
 require(enabled&&face==GL_BACK,"unknown back-sided state restores culling");
 view.isMirror=true;enabled=false;backEnd.glState.faceCulling=-1;GL_Cull(CT_FRONT_SIDED);
 require(enabled&&face==GL_BACK,"mirrored front-sided view restores reversed culling");
 backEnd.glState.faceCulling=-1;GL_Cull(CT_BACK_SIDED);
 require(enabled&&face==GL_FRONT,"mirrored back-sided view uses front-face culling");
 std::cout<<"renderer backend cull-state checks passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
'''

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--compiler')
    args=parser.parse_args()
    compiler=args.compiler or next((p for n in ('clang++','g++','c++','cl') if (p:=shutil.which(n))),None)
    if not compiler: raise RuntimeError('A native C++ compiler is required')
    text=(ROOT/'src/renderer/tr_backend.cpp').read_text(encoding='utf-8')
    start=text.index('void GL_Cull( int cullType )')
    first=text.index('{',start);end=first+1;depth=1
    while depth:
        depth+=(text[end]=='{')-(text[end]=='}');end+=1
    body=text[start:end]
    regression=body.replace(' || backEnd.glState.faceCulling < 0','')
    if regression==body:raise RuntimeError('Missing unknown-state regression mutation')
    out=ROOT/'.tmp/jkx/test-profiles/renderer-cull-state'
    out.mkdir(parents=True,exist_ok=True)
    env=dict(os.environ,PATH=str(Path(compiler).parent)+os.pathsep+os.environ.get('PATH',''))
    records=[]
    for name,code in [('baseline',body),('old-unknown-state-bug',regression)]:
        unit=out/(name+'.cpp');binary=out/(name+('.exe' if os.name=='nt' else ''))
        unit.write_text(SUPPORT+code+MAIN,encoding='utf-8')
        if Path(compiler).stem.lower() in ('cl','clang-cl'):
            command=[compiler,'/nologo','/std:c++17','/EHsc',str(unit),'/Fe:'+str(binary),'/Fo:'+str(out)+os.sep]
        else:command=[compiler,'-std=c++17',str(unit),'-o',str(binary)]
        compiled=subprocess.run(command,cwd=out,env=env,capture_output=True,text=True,timeout=90)
        (out/(name+'-compile.log')).write_text(compiled.stdout+compiled.stderr,encoding='utf-8')
        if compiled.returncode:raise RuntimeError(name+': compilation failed')
        result=subprocess.run([str(binary)],cwd=out,env=env,capture_output=True,text=True,timeout=15)
        if (result.returncode==0)!=(name=='baseline'):raise RuntimeError(name+': unexpected result '+result.stdout+result.stderr)
        records.append({'case':name,'exit_code':result.returncode,'output':result.stdout+result.stderr})
    (out/'result.json').write_text(json.dumps(records,indent=2)+'\n',encoding='utf-8')
    print('renderer_backend_cull_state: passed; compiled old-behavior mutation rejected')

if __name__=='__main__':main()
