#include "sim.hpp"
#include <cuda_runtime.h>
#include <stdexcept>
#include <string>
using namespace info;
static void check(cudaError_t e){if(e!=cudaSuccess)throw std::runtime_error(std::string("CUDA: ")+cudaGetErrorString(e));}
__global__ void kernel(unsigned long long n,unsigned long long seed,int code,bool bec,double p,bool aware,Counts* out){Counts a;for(unsigned long long i=blockIdx.x*blockDim.x+threadIdx.x;i<n;i+=gridDim.x*blockDim.x){auto c=trial(i,seed,code,bec,p,aware);a.errors+=c.errors;a.biterrors+=c.biterrors;a.erased+=c.erased;}__shared__ unsigned long long e[256],b[256],r[256];int t=threadIdx.x;e[t]=a.errors;b[t]=a.biterrors;r[t]=a.erased;__syncthreads();for(int d=128;d;d/=2){if(t<d){e[t]+=e[t+d];b[t]+=b[t+d];r[t]+=r[t+d];}__syncthreads();}if(t==0){atomicAdd(&out->errors,e[0]);atomicAdd(&out->biterrors,b[0]);atomicAdd(&out->erased,r[0]);}}
bool gpu_available(){int n=0;return cudaGetDeviceCount(&n)==cudaSuccess&&n>0;}
Counts gpu_run(uint64_t n,uint64_t seed,int code,bool bec,double p,int,bool aware){Counts *d=nullptr,x;check(cudaMalloc((void**)&d,sizeof(Counts)));try{check(cudaMemset(d,0,sizeof(Counts)));int blocks=int((n+255)/256);if(blocks>1024)blocks=1024;kernel<<<blocks,256>>>(n,seed,code,bec,p,aware,d);check(cudaGetLastError());check(cudaDeviceSynchronize());check(cudaMemcpy(&x,d,sizeof(Counts),cudaMemcpyDeviceToHost));}catch(...){cudaFree(d);throw;}cudaFree(d);x.blocks=n;return x;}
