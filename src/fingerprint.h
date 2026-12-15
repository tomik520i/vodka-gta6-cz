/* Windows CNG, supported on Windows 10 and newer. Only original keys are hashed.
   The game owns the input buffer. No pointer to it survives the lookup. */
#pragma once
#include <bcrypt.h>
static BCRYPT_ALG_HANDLE cz_alg;
static BOOL open_hash(void){
    if(cz_alg)return TRUE;
    return BCryptOpenAlgorithmProvider(&cz_alg,BCRYPT_SHA256_ALGORITHM,NULL,0)>=0;
}
static BOOL fingerprint(const char *text,byte out[32]){
    size_t n=strnlen(text,32769);
    return n<=32768&&cz_alg&&BCryptHash(cz_alg,NULL,0,(PUCHAR)text,(ULONG)n,out,32)>=0;
}
