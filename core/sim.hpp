#pragma once
#include <cstdint>
#ifdef __CUDACC__
#define HD __host__ __device__
#else
#define HD
#endif
namespace info {
struct Counts {
    unsigned long long blocks, errors, biterrors, erased;
    HD Counts(unsigned long long n=0, unsigned long long e=0, unsigned long long b=0, unsigned long long r=0)
        : blocks(n), errors(e), biterrors(b), erased(r) {}
};
HD inline uint64_t mix(uint64_t x){x+=0x9e3779b97f4a7c15ULL;x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;x=(x^(x>>27))*0x94d049bb133111ebULL;return x^(x>>31);}
HD inline int pop(unsigned x){int n=0;while(x){n+=x&1;x>>=1;}return n;}
HD inline int length(int code){return code==0?4:code==1?7:12;}
// Bit 0 is the first transmitted bit. Hamming parity positions 1,2,4.
HD inline unsigned encode(unsigned d,int code){if(code==0)return d; if(code==2){unsigned x=0;for(int i=0;i<4;i++)if((d>>i)&1)x|=7u<<(3*i);return x;}unsigned a=d&1,b=(d>>1)&1,c=(d>>2)&1,e=(d>>3)&1;return (a^b^e)|((a^c^e)<<1)|(a<<2)|((b^c^e)<<3)|(b<<4)|(c<<5)|(e<<6);}
HD inline int decode(unsigned r,unsigned erased,int code){if(erased){int found=-1;for(int d=0;d<16;d++)if(((encode(d,code)^r)&~erased)==0){if(found!=-1)return -1;found=d;}return found;}if(code==0)return r&15;if(code==2){unsigned d=0;for(int i=0;i<4;i++)if(pop((r>>(3*i))&7)>=2)d|=1u<<i;return d;}int s=0;for(int i=0;i<7;i++)if((r>>i)&1)s^=i+1;if(s)r^=1u<<(s-1);return ((r>>2)&1)|((r>>3)&14);}
HD inline unsigned decoder_input(unsigned r,int code,bool bec,double p,bool aware){return aware&&!bec&&p>0.5?r^((1u<<length(code))-1):r;}
HD inline Counts trial(uint64_t i,uint64_t seed,int code,bool bec,double p,bool aware=false){uint64_t key=mix(seed)^mix(i);unsigned d=(unsigned)(mix(key)&15),r=encode(d,code),e=0;for(int b=0;b<length(code);b++){double u=(mix(key+uint64_t(b+1))>>11)*0x1.0p-53;if(u<p){if(bec)e|=1u<<b;else r^=1u<<b;}}int z=decode(decoder_input(r,code,bec,p,aware),e,code);Counts out;out.blocks=1;out.errors=z!=int(d);out.erased=z<0;out.biterrors=z<0?0:pop(unsigned(z)^d);return out;}
inline Counts add(Counts a,Counts b){return {a.blocks+b.blocks,a.errors+b.errors,a.biterrors+b.biterrors,a.erased+b.erased};}
Counts simulate(uint64_t begin,uint64_t n,uint64_t seed,int code,bool bec,double p,int threads,bool aware=false);
using Runner=Counts(*)(uint64_t,uint64_t,int,bool,double,int,bool);
}
#undef HD
