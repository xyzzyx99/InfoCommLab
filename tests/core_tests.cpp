#include "core.hpp"
#include <iostream>
#include <cstdlib>
using namespace info;
void check(bool b,const char*s){if(!b){std::cerr<<s<<'\n';std::exit(1);}}
int main(){for(int c=0;c<3;c++)for(unsigned d=0;d<16;d++){auto x=encode(d,c);check(decode(x,0,c)==int(d),"roundtrip");if(c)for(int i=0;i<length(c);i++)check(decode(x^(1u<<i),0,c)==int(d),"single error");for(unsigned e=0;e<(1u<<length(c));e++){int z=decode(x,e,c);check(z==-1||z==int(d),"erasure decoder");}}auto a=simulate(0,100000,42,1,false,.1,1),b=simulate(0,100000,42,1,false,.1,4),c=add(simulate(0,50000,42,1,false,.1,1),simulate(50000,50000,42,1,false,.1,1));check(a.errors==b.errors&&b.errors==c.errors&&a.biterrors==b.biterrors&&b.biterrors==c.biterrors,"reproducible");for(auto method:{"huffman","shannon","fano","sfe","fixed","arithmetic"})for(auto text:{"ABAC","AAAA","ABCDEFG","MISSISSIPPI"}){auto r=request(std::string("op=pipeline&method=")+method+"&text="+text);check(r.find("\"success\":true")!=std::string::npos,"source pipeline");}auto r=request("op=pipeline&text=ABAC&flips=3");check(r.find("\"success\":true")!=std::string::npos&&r.find("\"transmitted\":\"10011000111100\"")!=std::string::npos,"trial");check(request("op=channel&matrix=1,0;0,1").find("\"capacityLower\":1")!=std::string::npos,"capacity");check(request("op=channel&matrix=0.8,0.8").find("\"error\"")!=std::string::npos,"reject matrix");
// Channel-aware decoding must not modify the physical channel output.
for(int code=0;code<3;code++){
 for(unsigned d=0;d<16;d++){
  const unsigned sent=encode(d,code),mask=(1u<<length(code))-1;
  check(decode(decoder_input(sent^mask,code,false,1.0,true),0,code)==int(d),"aware inversion");
  check(decoder_input(sent,code,true,1.0,true)==sent,"BEC not inverted");
  check(decoder_input(sent,code,false,0.5,true)==sent,"p=0.5 unchanged");
 }
 auto x=simulate(0,10000,42,code,false,1,1,true);
 check(x.errors==0&&x.biterrors==0,"aware p=1");
 auto y=simulate(0,10000,42,code,false,.9,1,true), z=simulate(0,10000,42,code,false,.9,4,true);
 check(y.errors==z.errors&&y.biterrors==z.biterrors,"aware parallel reproducibility");
 auto u=simulate(0,10000,42,code,true,1,1,true);
 check(u.errors==10000&&u.erased==10000,"BEC p=1");
}
auto aware=request("op=pipeline&text=ABAC&p=1&decoder=aware");
check(aware.find("\"success\":true")!=std::string::npos&&aware.find("\"received\":\"01100111000011\"")!=std::string::npos&&aware.find("\"decoderInput\":\"10011000111100\"")!=std::string::npos,"raw vs inverted stream");
check(request("op=pipeline&text=ABAC&p=1").find("\"success\":false")!=std::string::npos,"standard p=1 fails");
check(request("op=pipeline&text=ABAC&channel=bec&p=1&decoder=aware").find("\"candidates\":16")!=std::string::npos,"BEC all erased ambiguity");
check(request("op=simulate&noise=1&trials=100&decoder=aware").find("\"theory\":0")!=std::string::npos,"aware theory p=1");
check(request("op=simulate&noise=1&trials=100&channel=bec&decoder=aware").find("\"theory\":1")!=std::string::npos,"BEC theory p=1");
check(request("op=pipeline&p=1.01").find("\"error\"")!=std::string::npos,"invalid probability");
std::cout<<"All core tests passed\n";}
