#pragma once
#include "circuits.hpp"
#include <bgfx/bgfx.h>
#include <bx/math.h>
#include <vector>
#include <cstdint>
namespace of {
struct Vertex { float x,y,z; uint32_t color; };
struct Mesh {
 bgfx::VertexBufferHandle vb=BGFX_INVALID_HANDLE;
 bgfx::IndexBufferHandle ib=BGFX_INVALID_HANDLE;
 void create(const std::vector<Vertex>& v,const std::vector<uint32_t>& i) {
  bgfx::VertexLayout layout; layout.begin().add(bgfx::Attrib::Position,3,bgfx::AttribType::Float).add(bgfx::Attrib::Color0,4,bgfx::AttribType::Uint8,true).end();
  vb=bgfx::createVertexBuffer(bgfx::copy(v.data(),uint32_t(v.size()*sizeof(Vertex))),layout);
  ib=bgfx::createIndexBuffer(bgfx::copy(i.data(),uint32_t(i.size()*sizeof(uint32_t))),BGFX_BUFFER_INDEX32);
 }
 void draw(bgfx::ProgramHandle program) const {
  if(!bgfx::isValid(vb)||!bgfx::isValid(ib)||!bgfx::isValid(program)) return;
  bgfx::setVertexBuffer(0,vb); bgfx::setIndexBuffer(ib);
  bgfx::setState(BGFX_STATE_WRITE_RGB|BGFX_STATE_WRITE_A|BGFX_STATE_WRITE_Z|BGFX_STATE_DEPTH_TEST_LESS|BGFX_STATE_MSAA);
  bgfx::submit(0,program);
 }
 void destroy(){if(bgfx::isValid(vb))bgfx::destroy(vb);if(bgfx::isValid(ib))bgfx::destroy(ib);vb=BGFX_INVALID_HANDLE;ib=BGFX_INVALID_HANDLE;}
};
inline void road(Mesh& mesh,const Circuit& c) {
 std::vector<Vertex> v; std::vector<uint32_t> idx;
 for(const auto& p:c.points) for(float side:{-1.f,1.f}) v.push_back({p.x+p.rx*c.halfWidth*side,p.y,p.z+p.rz*c.halfWidth*side,0xff555555});
 for(uint32_t i=0;i<c.points.size();++i){uint32_t a=i*2,b=((i+1)%c.points.size())*2;idx.insert(idx.end(),{a,b,a+1,a+1,b,b+1});}
 mesh.create(v,idx);
}
inline void car(Mesh& mesh,const TrackPoint& p){
 std::vector<Vertex> v;std::vector<uint32_t> idx;
 auto box=[&](float x,float y,float z,float w,float h,float l,uint32_t color){
 uint32_t a=uint32_t(v.size());
 for(int k=0;k<8;++k)v.push_back({p.x+x+((k&1)?w:-w)/2,p.y+y+((k&2)?h:-h)/2,p.z+z+((k&4)?l:-l)/2,color});
 for(uint32_t k:{0,1,3,0,3,2,4,6,7,4,7,5,0,4,5,0,5,1,2,3,7,2,7,6,0,2,6,0,6,4,1,5,7,1,7,3})idx.push_back(a+k);
 };
 box(0,.45f,0,1.1f,.55f,4.2f,0xff2525e8);box(0,.3f,2,1.9f,.12f,.45f,0xff202020);box(0,.85f,-1.8f,1.8f,.2f,.4f,0xff202020);
 for(float x:{-.8f,.8f})for(float z:{-1.4f,1.4f})box(x,.35f,z,.35f,.7f,.7f,0xff151515);
 mesh.create(v,idx);
}
inline void camera(const TrackPoint& p,int w,int h){
 float view[16],proj[16];bx::mtxLookAt(view,bx::Vec3{p.x+18,p.y+22,p.z-28},bx::Vec3{p.x,p.y,p.z});
 bx::mtxProj(proj,60.f,float(w)/float(h>0?h:1),.1f,12000.f,bgfx::getCaps()->homogeneousDepth);
 bgfx::setViewTransform(0,view,proj);
}
}
