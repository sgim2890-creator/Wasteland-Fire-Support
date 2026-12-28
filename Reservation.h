#pragma once
inline void committed501();
namespace ticket {
inline uint64_t token{},flags{};
inline U kind{};
inline bool started{};
inline void refresh(){
 flags=standalone::local?8u|standalone::bank.mask(now()):0u;
}
inline bool localSelector(){return (flags&8)!=0;}
inline bool has(int i){return !localSelector()||(i>=0&&i<3&&(flags&(1ULL<<i)));}
inline void close(bool=false){
 if(token)standalone::provider(3,kind,token);
 token=0;started=false;
}
inline bool valid(){
 return !localSelector()||(token&&token==standalone::bank.token&&kind==standalone::bank.kind&&kind<3);
}
inline bool reserve(int i){
 if(!localSelector())return true;
 if(token)return kind==U(i)&&valid();
 if(!has(i))return false;
 kind=U(i);token=standalone::provider(1,kind,0);return token!=0;
}
inline bool begin(){
 if(!localSelector())return true;
 if(!valid())return false;
 if(started)return true;
 if(!standalone::provider(2,kind,token))return false;
 started=true;committed501();flags&=~(1ULL<<kind);return true;
}
}
