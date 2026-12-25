#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
namespace tr::b158 {
struct TensorIsotope {
 char name[65]{}; uint32_t ggml_type{0}; float gamma{0.0f}, cosine_sim{0.0f}; uint32_t n_weights{0};
 std::vector<uint8_t> packed_trits;
};
inline void bitlinear_matvec(const TensorIsotope& t,const float* x,float* y,uint32_t rows,uint32_t cols){
 static constexpr int8_t kDec[3]={-1,0,1};
 const uint8_t* p=t.packed_trits.data(); const size_t mb=t.packed_trits.size();
 for(uint32_t r=0;r<rows;++r){
  float acc=0.0f; uint32_t base=r*cols;
  for(uint32_t c=0;c<cols;++c){
   uint32_t idx=base+c; if(idx>=t.n_weights) break;
   size_t bi=idx/5; if(bi>=mb) break;
   uint8_t v=p[bi]; for(uint32_t k=0;k<idx%5;++k) v/=3;
   int8_t tr=kDec[v%3]; if(tr==1) acc+=x[c]; else if(tr==-1) acc-=x[c];
  }
  y[r]=acc*t.gamma;
 }
}
inline bool load_trw158(const char* path,std::vector<TensorIsotope>& out){
 FILE* f=std::fopen(path,"rb"); if(!f) return false;
 uint8_t magic[8]{};
 if(std::fread(magic,1,8,f)!=8||std::memcmp(magic,"TRW158\0\2",8)!=0){std::fclose(f);return false;}
 uint32_t nt=0; uint16_t ver=0;
 if(std::fread(&nt,4,1,f)!=1||std::fread(&ver,2,1,f)!=1){std::fclose(f);return false;}
 out.clear(); out.reserve(nt);
 for(uint32_t i=0;i<nt;++i){
  uint8_t nl=0; uint32_t gt=0,nw=0,pl=0; float gm=0,cs=0;
  if(std::fread(&nl,1,1,f)!=1||std::fread(&gt,4,1,f)!=1||std::fread(&gm,4,1,f)!=1||
     std::fread(&cs,4,1,f)!=1||std::fread(&nw,4,1,f)!=1||std::fread(&pl,4,1,f)!=1) break;
  TensorIsotope ti; ti.ggml_type=gt; ti.gamma=gm; ti.cosine_sim=cs; ti.n_weights=nw;
  uint8_t rl=nl>64?64:nl; if(std::fread(ti.name,1,rl,f)!=rl) break;
  if(nl>64) std::fseek(f,nl-64,SEEK_CUR);
  ti.packed_trits.resize(pl); if(std::fread(ti.packed_trits.data(),1,pl,f)!=pl) break;
  out.push_back(std::move(ti));
 }
 std::fclose(f); return !out.empty();
}
}
