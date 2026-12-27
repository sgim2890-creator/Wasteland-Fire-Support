#pragma once
// WCB_SupportV1 uses only fixed-width integers. Never pass engine pointers.
namespace ticket {
using Fn=uint64_t(*)(U,U,uint64_t);
inline Fn api{};
inline uint64_t token{},flags{};
inline U kind{};
inline bool started{},handshake{};
#ifdef WFS_TEST
inline Fn testProvider95{};
#endif
inline void refresh(){
 if(standalone::local){api=standalone::provider;flags=api(0,0,0);return;}
#ifdef WFS_TEST
 if(testProvider95){api=testProvider95;flags=handshake?api(0,0,0):0;return;}
#endif
 auto dll=GetModuleHandleW(L"WCB.dll");
 api=dll?reinterpret_cast<Fn>(GetProcAddress(dll,"WCB_SupportV1")):nullptr;
 flags=api&&handshake?api(0,0,0):0;
}
inline bool linked(){return flags&8;}
inline bool has(int i){return !linked()||(i>=0&&i<3&&(flags&(1ULL<<i)));}
inline void close(bool failed=false){
 if(token&&api){
  if(failed&&!started)api(12,kind,token);
  api(9,kind,token);
  api(3,kind,token);
 }
 token=0;started=false;
}
inline bool reserve(int i){
 if(!linked())return true;
 if(!api||!has(i))return false;
 if(token&&kind==U(i))return true;
 close();kind=U(i);
 token=api(1,kind,0);return token!=0;
}
inline bool valid(){return !linked()||(token&&api&&api(6,kind,token));}
inline bool begin(){
 if(!linked()||started)return true;
 if(!token||!api||!api(2,kind,token))return false;
 started=true;flags&=~(1ULL<<kind);return true;
}
struct Impact {
 explicit Impact(U i){if(api)api(4,i,0);}
 ~Impact(){if(api)api(5,0,0);}
};
}
