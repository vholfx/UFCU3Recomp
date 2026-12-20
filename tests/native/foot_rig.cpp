#include "native/ufc_foot_draw.h"
#include "native/ufc_foot_rig.h"
#include <cassert>
using namespace bd::gpu;
static unsigned reads;
bool bd::gpu::JointPosition(const FootActor& actor,unsigned joint,float out[3]) {
  ++reads;
  if(!actor.instance) return false;
  out[0]=float(actor.id);
  out[1]=float(joint);
  out[2]=float(reads);
  return true;
}
int main() {
  DrawPose pose[2]{};
  FootActor blue{12,1},red{34,2};
  assert(pose[0].Get(1,blue,3)[2]==1);
  assert(pose[0].Get(1,blue,3)[2]==1);
  assert(pose[0].Get(1,blue,4)[1]==4);
  assert(pose[1].Get(1,red,3)[0]==34 && reads==3);
  assert(pose[0].Get(2,blue,3)[2]==4);
  pose[0]={};
  assert(!pose[0].Get(2,{},3));
  assert(pose[0].Get(2,red,3)[0]==34 && reads==6);
  float a[]={5,400}, b[]={300,4}, close[]={5,12}, missing[]={500,700};
  assert(FootOwner(a)==0);
  assert(FootOwner(b)==1);
  assert(FootOwner(close)==-1);
  assert(FootOwner(missing)==-1);
  assert(AnkleAddress(0x10000,14,14)==0x10000+13*64+48);
  assert(AnkleAddress(0x11000,14,14)==0x11000+13*64+48);
  assert(!AnkleAddress(0x10000,13,14));
  assert(!AnkleAddress(0x10000,512,0));
  assert(!AnkleAddress(0xfffffffc,512,1));
  assert(!CreatedSlot(1200,0));
  assert(!CreatedSlot(1200,2));
  assert(CreatedSlot(1201,2));
}
