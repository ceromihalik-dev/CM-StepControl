#pragma once
// Im Test die SHA-256-Schnittstelle mit OpenSSL belegen, auf dem Board BearSSL.
#include <openssl/evp.h>
#include <cassert>
struct br_sha256_context{
 EVP_MD_CTX* state=EVP_MD_CTX_new();
 ~br_sha256_context(){EVP_MD_CTX_free(state);}
};
inline void br_sha256_init(br_sha256_context* p){assert(EVP_DigestInit_ex(p->state,EVP_sha256(),nullptr)==1);}
inline void br_sha256_update(br_sha256_context* p,const void* block,size_t size){assert(EVP_DigestUpdate(p->state,block,size)==1);}
inline void br_sha256_out(br_sha256_context* p,void* out){
 unsigned n=0;assert(EVP_DigestFinal_ex(p->state,static_cast<unsigned char*>(out),&n)==1&&n==32);
}
