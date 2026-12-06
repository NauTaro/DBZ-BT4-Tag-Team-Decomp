/* Reliable, bounded recipe transfer over an already established lobby peer's
   existing UDP socket. No listening socket, relay or matchmaking HTTP request. */
#include "zw_transfer.h"
#include "../../third_party/monocypher/monocypher.h"
#include <stdlib.h>
#include <string.h>

#define MAGIC 0x4e335442u
enum { OPEN=ZWT_FIRST, ACCEPT, DATA, ACK, DONE, REJECT };
enum { MAX_CHUNKS=(ZWR_MAX_BYTES+ZWT_CHUNK-1)/ZWT_CHUNK, OPEN_RETRY=500, DATA_RETRY=180, TIMEOUT=120000 };
struct ZwTransfer{
    ZwtSend send;void *context;
    uint8_t *tx,*rx;
    uint32_t txSize,rxSize,txChunks,rxChunks,txAcked,rxHave,txFirst;
    uint64_t txNonce,rxNonce,lastProgress,lastOpen;
    uint8_t txHash[32],rxHash[32];
    uint8_t acknowledged[MAX_CHUNKS],received[MAX_CHUNKS];
    uint64_t sentAt[MAX_CHUNKS];
    int accepted,sent,ready,failed,borrowed;
};
static void hash(uint8_t out[32],const uint8_t *b,uint32_t n){crypto_blake2b(out,32,b,n);}
static uint64_t nonce(const uint8_t *p){return (uint64_t)ZwRecipe_Get(p)|(uint64_t)ZwRecipe_Get(p+4)<<32;}
static void head(uint8_t *b,uint32_t type,uint64_t id){
    ZwRecipe_Put(b,MAGIC);ZwRecipe_Put(b+4,type);ZwRecipe_Put(b+8,(uint32_t)id);ZwRecipe_Put(b+12,(uint32_t)(id>>32));
}
static void simple(ZwTransfer *t,unsigned type,uint64_t id){uint8_t b[16];head(b,type,id);t->send(t->context,b,sizeof(b));}
static void done(ZwTransfer *t){uint8_t b[48];head(b,DONE,t->rxNonce);memcpy(b+16,t->rxHash,32);t->send(t->context,b,sizeof(b));}
static void ack(ZwTransfer *t,uint32_t chunk){
    uint8_t b[24];uint32_t base=(chunk/32)*32,mask=0,i;
    for(i=0;i<32 && base+i<t->rxChunks;++i)if(t->received[base+i])mask|=1u<<i;
    head(b,ACK,t->rxNonce);ZwRecipe_Put(b+16,base);ZwRecipe_Put(b+20,mask);t->send(t->context,b,sizeof(b));
}
ZwTransfer *Zwt_New(ZwtSend send,void *context){
    ZwTransfer *t;if(!send)return NULL;t=calloc(1,sizeof(*t));if(t){t->send=send;t->context=context;}return t;
}
void Zwt_Free(ZwTransfer *t){if(t){if(!t->borrowed)free(t->tx);free(t->rx);free(t);}}
int Zwt_Start(ZwTransfer *t,const uint8_t *b,uint32_t n,uint64_t id,uint64_t now){
    if(!t || !b || !id || n<12 || n>ZWR_MAX_BYTES || t->tx)return 0;
    t->tx=malloc(n);if(!t->tx)return 0;
    memcpy(t->tx,b,n);t->txSize=n;t->txChunks=(n+ZWT_CHUNK-1)/ZWT_CHUNK;
    t->txNonce=id;t->lastProgress=now;t->lastOpen=now>=OPEN_RETRY?now-OPEN_RETRY:0;hash(t->txHash,b,n);return 1;
}
int Zwt_StartBorrowed(ZwTransfer *t,const uint8_t *b,uint32_t n,uint64_t id,uint64_t now){
    if(!t || !b || !id || n<12 || n>ZWR_MAX_BYTES || t->tx)return 0;
    t->tx=(uint8_t *)b;t->borrowed=1;t->txSize=n;t->txChunks=(n+ZWT_CHUNK-1)/ZWT_CHUNK;
    t->txNonce=id;t->lastProgress=now;t->lastOpen=now>=OPEN_RETRY?now-OPEN_RETRY:0;hash(t->txHash,b,n);return 1;
}
int Zwt_Receive(ZwTransfer *t,const uint8_t *b,int n,uint64_t now){
    uint32_t type;uint64_t id;(void)now;
    if(!t || !b || n<16 || ZwRecipe_Get(b)!=MAGIC)return 0;
    type=ZwRecipe_Get(b+4);id=nonce(b+8);
    if(type<ZWT_FIRST || type>ZWT_LAST)return 0;
    if(t->failed)return 1;
    if(type==OPEN){
        uint32_t size;
        if(n!=56 || !id || ZwRecipe_Get(b+16)!=ZWR_VERSION || (size=ZwRecipe_Get(b+20))<12 || size>ZWR_MAX_BYTES){
            simple(t,REJECT,id);return 1;
        }
        if(t->rx){
            if(id!=t->rxNonce || size!=t->rxSize || memcmp(b+24,t->rxHash,32))return 1;
        }else{
            t->rx=malloc(size);if(!t->rx){t->failed=1;simple(t,REJECT,id);return 1;}
            t->rxNonce=id;t->rxSize=size;t->rxChunks=(size+ZWT_CHUNK-1)/ZWT_CHUNK;memcpy(t->rxHash,b+24,32);
        }
        if(t->ready)done(t);else simple(t,ACCEPT,id);
    }else if(type==ACCEPT){
        if(n==16 && t->tx && id==t->txNonce && !t->accepted){t->accepted=1;t->lastProgress=now;}
    }else if(type==DATA){
        uint32_t at,chunk,expected;
        if(n<21 || n>20+ZWT_CHUNK || !t->rx || id!=t->rxNonce)return 1;
        at=ZwRecipe_Get(b+16);
        if(at%ZWT_CHUNK || at>=t->rxSize)return 1;
        chunk=at/ZWT_CHUNK;expected=t->rxSize-at;if(expected>ZWT_CHUNK)expected=ZWT_CHUNK;
        if((unsigned)(n-20)!=expected)return 1;
        if(!t->received[chunk]){memcpy(t->rx+at,b+20,expected);t->received[chunk]=1;t->rxHave++;}
        if(t->rxHave==t->rxChunks && !t->ready){
            uint8_t digest[32];hash(digest,t->rx,t->rxSize);
            if(memcmp(digest,t->rxHash,32)){t->failed=1;simple(t,REJECT,id);return 1;}
            t->ready=1;
        }
        ack(t,chunk);if(t->ready)done(t);
    }else if(type==ACK){
        uint32_t base,mask,i;
        if(n!=24 || !t->tx || id!=t->txNonce)return 1;
        base=ZwRecipe_Get(b+16);mask=ZwRecipe_Get(b+20);
        if(base%32 || base>=t->txChunks)return 1;
        for(i=0;i<32 && base+i<t->txChunks;++i)if((mask&(1u<<i)) && !t->acknowledged[base+i]){
            t->acknowledged[base+i]=1;t->txAcked++;t->lastProgress=now;
        }
        while(t->txFirst<t->txChunks && t->acknowledged[t->txFirst])t->txFirst++;
    }else if(type==DONE){
        if(n==48 && t->tx && id==t->txNonce && !memcmp(b+16,t->txHash,32))t->sent=1;
    }else if(type==REJECT){if(n==16 && id==t->txNonce)t->failed=1;}
    return 1;
}
void Zwt_Tick(ZwTransfer *t,uint64_t now){
    uint32_t i,budget=32;
    if(!t || t->failed || !t->tx || t->sent)return;
    if(now>=t->lastProgress && now-t->lastProgress>TIMEOUT){t->failed=1;return;}
    /* OPEN is also a completion probe when the final DONE was dropped. */
    if((!t->accepted || t->txAcked==t->txChunks) && now>=t->lastOpen && now-t->lastOpen>=OPEN_RETRY){
        uint8_t b[56];head(b,OPEN,t->txNonce);ZwRecipe_Put(b+16,ZWR_VERSION);ZwRecipe_Put(b+20,t->txSize);
        memcpy(b+24,t->txHash,32);t->send(t->context,b,sizeof(b));t->lastOpen=now;
    }
    if(!t->accepted)return;
    for(i=t->txFirst;i<t->txChunks && i<t->txFirst+ZWT_WINDOW && budget;i++){
        uint8_t b[20+ZWT_CHUNK];uint32_t at=i*ZWT_CHUNK,size=t->txSize-at;
        if(t->acknowledged[i] || (t->sentAt[i] && now-t->sentAt[i]<DATA_RETRY))continue;
        if(size>ZWT_CHUNK)size=ZWT_CHUNK;
        head(b,DATA,t->txNonce);ZwRecipe_Put(b+16,at);memcpy(b+20,t->tx+at,size);
        t->send(t->context,b,(int)(20+size));t->sentAt[i]=now?now:1;budget--;
    }
}
const uint8_t *Zwt_Incoming(const ZwTransfer *t,uint32_t *size){
    if(size)*size=t && t->ready && !t->failed?t->rxSize:0;
    return t && t->ready && !t->failed?t->rx:NULL;
}
int Zwt_Sent(const ZwTransfer *t){return t && t->sent && !t->failed;}
int Zwt_Failed(const ZwTransfer *t){return !t || t->failed;}
unsigned Zwt_Progress(const ZwTransfer *t){
    if(!t)return 0;
    if(t->rxChunks)return (unsigned)((uint64_t)t->rxHave*100/t->rxChunks);
    return t->txChunks?(unsigned)((uint64_t)t->txAcked*100/t->txChunks):0;
}
