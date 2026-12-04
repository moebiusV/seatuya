/*********************************************************************
* Filename:   md5.h
* Author:     Brad Conte (brad AT bradconte.com)
* Copyright:
* Disclaimer: This code is presented "as is" without any guarantees.
* Details:    Defines the API for the corresponding MD5 implementation.
*********************************************************************/

#ifndef MD5_H
#define MD5_H

/*************************** HEADER FILES ***************************/
#include <stddef.h>

/****************************** MACROS ******************************/
#define MD5_BLOCK_SIZE 16               // MD5 outputs a 16 byte digest

/**************************** DATA TYPES ****************************/
typedef unsigned char BC_BYTE;             // 8-bit byte
typedef unsigned int  BC_WORD;             // 32-bit word, change to "long" for 16-bit machines

typedef struct {
   BC_BYTE data[64];
   BC_WORD datalen;
   unsigned long long bitlen;
   BC_WORD state[4];
} MD5_CTX;

/*********************** FUNCTION DECLARATIONS **********************/
void md5_init(MD5_CTX *ctx);
void md5_update(MD5_CTX *ctx, const BC_BYTE data[], size_t len);
void md5_final(MD5_CTX *ctx, BC_BYTE hash[]);

#endif   // MD5_H
