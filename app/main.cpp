#include "core.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <chrono>
#include <cstdlib>
#include <algorithm>
#include <cctype>
#include <csignal>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
using Sock=SOCKET;const Sock bad=INVALID_SOCKET;static void closeSock(Sock s){closesocket(s);}
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
using Sock=int;const Sock bad=-1;static void closeSock(Sock s){close(s);}
#endif
#ifdef INFO_MPI
#include <mpi.h>
static int rank=0,size=1;
static info::Counts collective(unsigned long long* args,double p){auto n=args[0];auto start=n*rank/size,end=n*(rank+1)/size;auto x=info::simulate(start,end-start,args[1],int(args[2]),bool(args[3]),p,int(args[4]),bool(args[5]));unsigned long long local[]={x.blocks,x.errors,x.biterrors,x.erased},out[4]={};MPI_Reduce(local,out,4,MPI_UNSIGNED_LONG_LONG,MPI_SUM,0,MPI_COMM_WORLD);return {out[0],out[1],out[2],out[3]};}
static info::Counts mpi_run(uint64_t n,uint64_t seed,int code,bool bec,double p,int threads,bool aware){unsigned long long a[]={n,seed,(unsigned long long)code,(unsigned long long)bec,(unsigned long long)threads,(unsigned long long)aware};int cmd=1;MPI_Bcast(&cmd,1,MPI_INT,0,MPI_COMM_WORLD);MPI_Bcast(a,6,MPI_UNSIGNED_LONG_LONG,0,MPI_COMM_WORLD);MPI_Bcast(&p,1,MPI_DOUBLE,0,MPI_COMM_WORLD);return collective(a,p);}
static void worker(){while(true){int cmd=0;MPI_Bcast(&cmd,1,MPI_INT,0,MPI_COMM_WORLD);if(!cmd)break;unsigned long long a[6];double p;MPI_Bcast(a,6,MPI_UNSIGNED_LONG_LONG,0,MPI_COMM_WORLD);MPI_Bcast(&p,1,MPI_DOUBLE,0,MPI_COMM_WORLD);collective(a,p);}}
#endif
#ifdef INFO_CUDA
bool gpu_available();info::Counts gpu_run(uint64_t,uint64_t,int,bool,double,int,bool);
#endif
static info::Runner mpi=nullptr,gpu=nullptr;
static std::string run(const std::string&q){return info::request(q,mpi,gpu);}
static bool sendall(Sock fd,const std::string&s){size_t i=0;while(i<s.size()){int n=send(fd,s.data()+i,int(std::min<size_t>(s.size()-i,65536)),0);if(n<=0)return false;i+=n;}return true;}
static void reply(Sock fd,int status,const std::string&type,const std::string&body){std::string reason=status==200?"OK":status==404?"Not Found":"Bad Request";sendall(fd,"HTTP/1.1 "+std::to_string(status)+" "+reason+"\r\nContent-Type: "+type+"\r\nContent-Length: "+std::to_string(body.size())+"\r\nConnection: close\r\nX-Content-Type-Options: nosniff\r\nCache-Control: no-store\r\n\r\n"+body);}
static void client(Sock fd,const std::string&root){std::string req;char buf[8192];size_t end;while((end=req.find("\r\n\r\n"))==std::string::npos){int n=recv(fd,buf,sizeof(buf),0);if(n<=0)return;req.append(buf,n);if(req.size()>65536){reply(fd,400,"text/plain","Header too large");return;}}std::istringstream in(req.substr(0,end));std::string method,path,version,line;in>>method>>path>>version;std::getline(in,line);size_t len=0;bool hasLen=false;std::string origin,host,ctype;while(std::getline(in,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();auto i=line.find(':');if(i==std::string::npos)continue;std::string k=line.substr(0,i),v=line.substr(i+1);std::transform(k.begin(),k.end(),k.begin(),[](unsigned char c){return std::tolower(c);});while(!v.empty()&&v.front()==' ')v.erase(0,1);if(k=="content-length"){if(hasLen||v.empty()||v.find_first_not_of("0123456789")!=std::string::npos)throw std::runtime_error("Bad length");len=std::stoull(v);hasLen=true;}if(k=="origin")origin=v;if(k=="host")host=v;if(k=="content-type")ctype=v;if(k=="transfer-encoding")throw std::runtime_error("Unsupported transfer encoding");}
// Only loopback and same-origin clients. No CORS; no public server exposure.
if(host!="localhost"&&host!="127.0.0.1"&&host.rfind("localhost:",0)!=0&&host.rfind("127.0.0.1:",0)!=0){reply(fd,400,"text/plain","Loopback Host required");return;}if(!origin.empty()&&origin!="http://"+host){reply(fd,400,"text/plain","Cross-origin request denied");return;}
if(method=="POST"&&path=="/api"){if(!hasLen||len>65536||ctype.rfind("application/x-www-form-urlencoded",0)!=0){reply(fd,400,"text/plain","Invalid request");return;}while(req.size()<end+4+len){int n=recv(fd,buf,sizeof(buf),0);if(n<=0)return;req.append(buf,n);}reply(fd,200,"application/json",run(req.substr(end+4,len)));return;}
if(method=="GET"||method=="HEAD"){if(path=="/")path="/index.html";std::string type;if(path=="/index.html")type="text/html; charset=utf-8";else if(path=="/app.js")type="text/javascript; charset=utf-8";else if(path=="/style.css")type="text/css; charset=utf-8";else if(path=="/engine.js")type="text/javascript";else if(path=="/engine.wasm")type="application/wasm";else if(path=="/native.json")type="application/json";else {reply(fd,404,"text/plain","Not found");return;}if(path=="/native.json"){reply(fd,200,type,run("op=capabilities"));return;}std::ifstream f(root+path,std::ios::binary);if(!f){reply(fd,404,"text/plain","Not found");return;}std::ostringstream out;out<<f.rdbuf();if(method=="HEAD")reply(fd,200,type,"");else reply(fd,200,type,out.str());return;}reply(fd,400,"text/plain","Unsupported request");}
static int server(int port,const std::string&root){
#ifdef _WIN32
WSADATA data;if(WSAStartup(MAKEWORD(2,2),&data))throw std::runtime_error("WSAStartup failed");
#else
signal(SIGPIPE,SIG_IGN);
#endif
Sock fd=socket(AF_INET,SOCK_STREAM,0);if(fd==bad)throw std::runtime_error("socket failed");int yes=1;setsockopt(fd,SOL_SOCKET,SO_REUSEADDR,(const char*)&yes,sizeof(yes));sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_port=htons(port);addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);if(bind(fd,(sockaddr*)&addr,sizeof(addr))||listen(fd,16)){closeSock(fd);throw std::runtime_error("bind/listen failed");}std::cerr<<"InfoComm Lab: http://localhost:"<<port<<" (loopback only)\n";for(;;){Sock c=accept(fd,nullptr,nullptr);if(c==bad)break;
#ifdef _WIN32
DWORD timeout=10000;setsockopt(c,SOL_SOCKET,SO_RCVTIMEO,(const char*)&timeout,sizeof(timeout));
#else
timeval timeout{10,0};setsockopt(c,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout));
#endif
try{client(c,root);}catch(const std::exception&e){reply(c,400,"text/plain",e.what());}closeSock(c);}closeSock(fd);return 0;}
int main(int argc,char**argv){
#ifdef INFO_MPI
int provided;MPI_Init_thread(&argc,&argv,MPI_THREAD_FUNNELED,&provided);MPI_Comm_rank(MPI_COMM_WORLD,&rank);MPI_Comm_size(MPI_COMM_WORLD,&size);mpi=mpi_run;if(rank!=0){worker();MPI_Finalize();return 0;}
#endif
#ifdef INFO_CUDA
if(gpu_available())gpu=gpu_run;
#endif
int rc=0;try{if(argc>=3&&std::string(argv[1])=="--query"){auto a=std::chrono::steady_clock::now();auto r=run(argv[2]);std::cout<<r<<'\n';std::cerr<<"Elapsed seconds: "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count()<<'\n';if(r.rfind("{\"error\":",0)==0)rc=1;}else if(argc>=2&&std::string(argv[1])=="--serve"){int port=argc>2?std::stoi(argv[2]):8080;if(port<1||port>65535)throw std::runtime_error("Invalid port");rc=server(port,argc>3?argv[3]:"web");}else{std::cerr<<"Usage: infocomm --serve [port] [web-directory] OR --query 'op=...'\n";rc=1;}}catch(const std::exception&e){std::cerr<<e.what()<<'\n';rc=1;}
#ifdef INFO_MPI
int cmd=0;MPI_Bcast(&cmd,1,MPI_INT,0,MPI_COMM_WORLD);MPI_Finalize();
#endif
return rc;}
