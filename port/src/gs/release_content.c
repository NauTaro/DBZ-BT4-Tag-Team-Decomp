/* R5 leaves gamedata alone. The signed package carries a separate delivery
   tree. Preflight the entire compiled list, then resume file by file. */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>
#include "update_sign.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#endif
#define DELIVERY "bt4-content-100/"
static const struct { const char *name, *sha; } content[]={
#include "release_files.inc"
};
static int kind(const char *p){
#ifdef _WIN32
    wchar_t w[2048];
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,p,-1,w,2048))return -1;
    DWORD v=GetFileAttributesW(w);
    if(v==INVALID_FILE_ATTRIBUTES){
        DWORD e=GetLastError();
        return (e==ERROR_FILE_NOT_FOUND || e==ERROR_PATH_NOT_FOUND)?0:-1;
    }
    if(v&FILE_ATTRIBUTE_REPARSE_POINT)return -1;
    return (v&FILE_ATTRIBUTE_DIRECTORY)?2:1;
#else
    struct stat st;
    if(lstat(p,&st))return errno==ENOENT?0:-1;
    return S_ISDIR(st.st_mode)?2:S_ISREG(st.st_mode)?1:-1;
#endif
}
static int parents(char *p,size_t base,int create){
    for(char *s=p+base;*s;s++)if(*s=='/'){
        *s=0;
        int k=kind(p);
        if(!k && create){SDL_CreateDirectory(p);k=kind(p);}
        *s='/';
        if(k!=2 && (k || create))return 0;
    }
    return 1;
}
static int transfer(const char *src,const char *dst){
#ifdef _WIN32
    wchar_t a[2048],b[2048];
    return MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,src,-1,a,2048) &&
           MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,dst,-1,b,2048) && MoveFileW(a,b);
#else
    return link(src,dst)==0 && unlink(src)==0;
#endif
}
static int valid(const char *path,const char *sha){
    char h[65];return UpdSha256_File(path,h) && !strcmp(h,sha);
}
int ReleaseContent_Install(const char *base){
    char marker[2048],src[2048],dst[2048];
    size_t n=strlen(base);
    if(!n||n>1700)return 0;
    snprintf(marker,sizeof marker,"%s" DELIVERY "pending",base);
    if(!parents(marker,n,0))return 0;
    int pending=kind(marker);
    if(!pending)return 1;
    if(pending!=1)return 0;
    for(int pass=0;pass<2;pass++){
        for(size_t i=0;i<sizeof(content)/sizeof(*content);i++){
            const char *name=content[i].name,*sha=content[i].sha;
            snprintf(src,sizeof src,"%s" DELIVERY "%s",base,name);
            snprintf(dst,sizeof dst,"%s%s",base,name);
            if(!parents(src,n,0)||!parents(dst,n,pass))return 0;
            int a=kind(src),b=kind(dst);
            if(a<0||a>1||b<0||b>1)return 0;
            if(!a){if(b!=1||!valid(dst,sha))return 0;continue;}
            if(!valid(src,sha))return 0;
            if(b&&!valid(dst,sha)){
                char backup[2048];
                snprintf(backup,sizeof backup,"%sbt4-backup-100/%s",base,name);
                if(!parents(backup,n,pass)||kind(backup)!=0)return 0;
                if(!pass)continue;
                if(!transfer(dst,backup))return 0;
                if(!transfer(src,dst)){transfer(backup,dst);return 0;}
                SDL_Log("BT4 content: previous file saved at bt4-backup-100/%s",name);
                continue;
            }
            if(pass){
                if(b){if(!SDL_RemovePath(src))return 0;}
                else if(!transfer(src,dst))return 0;
            }
        }
    }
    return SDL_RemovePath(marker);
}
