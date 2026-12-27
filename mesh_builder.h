#pragma once
#include <filesystem>
#include <fstream>
#include <vector>
#include <stdexcept>
#include <string>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <algorithm>
namespace wfsmesh {
using namespace std;
using Bytes=vector<uint8_t>;
inline void require(bool ok){if(!ok)throw runtime_error("unsupported or damaged flight resource");}
template<class T>T get(const Bytes& b,size_t i){
 require(i<=b.size()&&sizeof(T)<=b.size()-i);T n;memcpy(&n,b.data()+i,sizeof n);return n;
}
struct Buffer:Bytes{
 template<class T>void add(T n){auto p=reinterpret_cast<const uint8_t*>(&n);insert(end(),p,p+sizeof n);}
 void u(uint32_t n){add(n);}
 void h(unsigned n){add(uint16_t(n));}
 void str(string s){u(uint32_t(s.size()));insert(end(),s.begin(),s.end());}
 void copy(const Bytes& b,size_t p,size_t n){require(p<=b.size()&&n<=b.size()-p);insert(end(),b.begin()+p,b.begin()+p+n);}
};
// Bounded RFC 1951 reader for one pinned Fallout4 - Meshes.ba2 record.
struct Stream{
 const Bytes& in;size_t bit=16;
 unsigned read(unsigned n){
  require(bit+n<=in.size()*8);unsigned v=0;
  for(unsigned i=0;i<n;i++,bit++)v|=unsigned((in[bit/8]>>(bit%8))&1)<<i;
  return v;
 }
 struct Tree{
  unsigned count[16]{},start[16]{},index[16]{};
  vector<unsigned> symbols;
  explicit Tree(const vector<unsigned>& lengths){
   for(unsigned n:lengths){require(n<=15);if(n)count[n]++;}
   for(unsigned i=1;i<=15;++i){
    start[i]=(start[i-1]+count[i-1])*2;index[i]=unsigned(symbols.size());
    require(start[i]+count[i]<=(1u<<i));
    for(unsigned j=0;j<lengths.size();j++)if(lengths[j]==i)symbols.push_back(j);
   }
  }
  unsigned next(Stream& s){
   unsigned x=0;
   for(unsigned i=1;i<=15;i++){
    x=x*2+s.read(1);
    if(x-start[i]<count[i])return symbols.at(index[i]+x-start[i]);
   }
   throw runtime_error("invalid mesh code");
  }
 };
 Bytes unpack(){
  Bytes b;b.reserve(845734);
  bool last=false;
  while(!last){
   last=read(1)!=0;unsigned type=read(2);require(type!=3);
   if(!type){
    bit=(bit+7)&~size_t(7);unsigned n=read(16);require((n^read(16))==65535&&b.size()+n<=845734);
    while(n--)b.push_back(uint8_t(read(8)));continue;
   }
   vector<unsigned> lens;unsigned n=288,m=32;
   if(type==1){
    for(unsigned i=0;i<n;i++)lens.push_back(i<144?8:i<256?9:i<280?7:8);
    lens.resize(n+m,5);
   }else{
    n=257+read(5);m=1+read(5);unsigned k=4+read(4);
    constexpr unsigned order[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
    vector<unsigned> codes(19);
    for(unsigned i=0;i<k;i++)codes[order[i]]=read(3);
    Tree tree(codes);
    while(lens.size()<n+m){
     unsigned c=tree.next(*this);
     if(c<16)lens.push_back(c);
     else{
      require(c!=16||!lens.empty());unsigned value=c==16?lens.back():0;
      unsigned repeats=c==16?3+read(2):c==17?3+read(3):11+read(7);
      lens.insert(lens.end(),repeats,value);
     }
    }
   }
   require(lens.size()==n+m);
   Tree lit({lens.begin(),lens.begin()+n}),distance({lens.begin()+n,lens.end()});
   for(;;){
    unsigned code=lit.next(*this);
    if(code==256)break;
    require(code<=285&&b.size()<845734);
    if(code<256){b.push_back(uint8_t(code));continue;}
    constexpr unsigned len[]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
    unsigned j=code-257,amount=len[j]+read(j<8||j==28?0:j/4-1);
    unsigned d=distance.next(*this);require(d<30);
    unsigned extra=d<4?0:d/2-1;
    unsigned back=d<4?d+1:1+((2+(d&1))<<extra)+read(extra);
    require(back<=b.size()&&b.size()+amount<=845734);
    while(amount--)b.push_back(b[b.size()-back]);
   }
  }
  require(b.size()==845734);return b;
 }
};
inline uint32_t crc(const Bytes& b){
 uint32_t c=~0u;for(auto a:b){c^=a;for(int i=0;i<8;i++)c=(c>>1)^((c&1)?0xedb88320u:0u);}return ~c;
}
inline Bytes source(const filesystem::path& archive){
 ifstream f(archive,ios::binary);if(!f)throw runtime_error("Fallout4 - Meshes.ba2 unavailable");
 auto block=[&](size_t pos,size_t n){
  Bytes b(n);f.seekg(pos);require(bool(f.read(reinterpret_cast<char*>(b.data()),n)));return b;
 };
 auto entry=block(24+27466*36,36);
 require(get<uint32_t>(entry,0)==1067612633&&get<uint32_t>(entry,24)==485151&&get<uint32_t>(entry,28)==845734);
 auto compressed=block(get<uint64_t>(entry,16),485151);
 auto mesh=Stream{compressed}.unpack();
 require(crc(mesh)==0x0cc38038);return mesh;
}
inline Bytes build(const Bytes& b){
 require(b.size()==845734&&crc(b)==0x0cc38038);
 // Keep the original local vertices. A negative child translation cancels each pivot at rest.
 constexpr size_t body=684727,vertices=body+118,faces=vertices+6008*20,shader=body+160622;
 Buffer out;
 out.copy(b,0,48);out.u(37);out.copy(b,52,63);out.h(10);out.copy(b,117,131);
 for(auto name:{"NiTransformController","NiTransformInterpolator","NiTransformData"})out.str(name);
 out.copy(b,248,46);
 for(int side:{1,-1}){(void)side;for(unsigned x:{0,7,8,9,2,3,4})out.h(x);}
 out.u(116);out.copy(b,298,76);
 out.u(160622-1442*20-1512*6);out.u(146);out.u(231);
 for(int i=0;i<2;i++)for(unsigned size:{80,30,36,276,118+721*20+756*6,146,231})out.u(size);
 out.u(22);out.copy(b,390,588);
 for(auto name:{"WFSRotor1","WFSBlade1","WFSRotor-1","WFSBlade-1"})out.str(name);
 out.u(0);out.copy(b,982,76);out.u(9);out.copy(b,1062,28);out.u(23);out.u(30);
 out.copy(b,1090,4);out.u(0x83);out.copy(b,1098,body-1098);
 auto part=[&](int side,unsigned id){
  int lo=side>0?3710:4431;
  unsigned count=side?721:4566,triangles=side?756:5212;
  out.u(side?id+1:16);out.copy(b,body+4,12);
  if(side){
   out.add(271.f);out.add(-490.f*side);out.add(-450.f);
  }else out.copy(b,body+16,12);
  out.copy(b,body+28,64);out.u(side?(side>0?28:35):21);out.copy(b,body+96,12);
  out.u(triangles);out.h(count);out.u(count*20+triangles*6);
  if(side)out.copy(b,vertices+20*lo,721*20);
  else{out.copy(b,vertices,3710*20);out.copy(b,vertices+5152*20,856*20);}
  auto select=[&](int v){return side?(v>=lo&&v<lo+721):(v<3710||v>=5152);};
  unsigned used=0;
  for(size_t p=faces;p<shader;p+=6){
   if(!select(get<uint16_t>(b,p)))continue;
   for(int j=0;j<3;j++){
    int v=get<uint16_t>(b,p+2*j);require(select(v)&&v<6008);
    out.h(side?v-lo:v<3710?v:v-1442);
   }
   ++used;
  }
  require(used==triangles);
  out.copy(b,shader,40);out.u(side?(side>0?29:36):22);out.copy(b,shader+44,333);
 };
 part(0,0);
 for(int side:{1,-1}){
  unsigned idx=side>0?23:30,name=side>0?18:20;
  out.u(name);out.u(0);out.u(idx+1);out.u(14);out.add(-271.f);out.add(490.f*side);out.add(450.f);
  out.copy(b,body+28,44);out.u(1);out.u(idx+4);
  out.u(~0u);out.h(0x48);out.add(3.f);out.add(side>0?0.f:.07f);out.add(0.f);out.add(1.f);out.u(idx);out.u(idx+2);
  for(int j=0;j<8;j++)out.u(0xff7fffff);
  out.u(idx+3);out.u(13);out.u(1);
  for(int k=0;k<=12;k++){
   float q=3.14159265f*k/12;out.add(k/12.f);out.add(cosf(q));out.add(side*sinf(q));out.u(0);out.u(0);
  }
  out.u(0);out.u(0);part(side,name);
 }
 out.u(1);out.u(0);return out;
}
}
