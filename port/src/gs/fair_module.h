#pragma once
// Only this process, only a reviewed module with an exact size AND digest.
// AC03: exact fingerprint of the supplied 6.4.1 DLL. No filename matching.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>
#include "update_sign.h"
// Check the executable section of our own loaded DLLs. No remote handles,
// system-wide process enumeration, file names or inventory in telemetry.
static constexpr char fairCodeDigest[]="83582fab3be03ddf39d668bfae331b7b2a88dd81e63ab6309db6df5c4d84bbb7";
static bool fairCodeMatch(const MODULEENTRY32W &m){
    constexpr DWORD length=67376;
    if(m.modBaseSize<length)return false;
    auto read=[&](size_t offset,void *out,size_t n){
        SIZE_T copied=0;
        return offset<=m.modBaseSize && n<=m.modBaseSize-offset &&
            ReadProcessMemory(GetCurrentProcess(),m.modBaseAddr+offset,out,n,&copied)&&copied==n;
    };
    IMAGE_DOS_HEADER dos={};IMAGE_NT_HEADERS64 nt={};
    if(!read(0,&dos,sizeof dos)||dos.e_magic!=IMAGE_DOS_SIGNATURE||dos.e_lfanew<=0||
       !read(dos.e_lfanew,&nt,sizeof nt)||nt.Signature!=IMAGE_NT_SIGNATURE||
       nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC||
       nt.FileHeader.NumberOfSections>96||!(nt.FileHeader.Characteristics&IMAGE_FILE_DLL))return false;
    IMAGE_SECTION_HEADER sections[96];
    size_t pos=size_t(dos.e_lfanew)+offsetof(IMAGE_NT_HEADERS64,OptionalHeader)+nt.FileHeader.SizeOfOptionalHeader;
    if(!read(pos,sections,nt.FileHeader.NumberOfSections*sizeof(*sections)))return false;
    for(unsigned i=0;i<nt.FileHeader.NumberOfSections;i++){
        const auto &s=sections[i];
        if(!(s.Characteristics&IMAGE_SCN_MEM_EXECUTE)||s.Misc.VirtualSize!=length)continue;
        std::vector<unsigned char> bytes(length);
        if(!read(s.VirtualAddress,bytes.data(),length))continue;
        char digest[65];UpdSha256_Hex(bytes.data(),length,digest);
        if(!strcmp(digest,fairCodeDigest))return true;
    }
    return false;
}
#include "fair_identity.h"
// Query only a loaded game's module. Hold a reference during resource reads.
// Retain no path or product strings. Unknown or incomplete metadata is neutral.
static bool fairProduct(HMODULE base){
    HMODULE module=nullptr;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                            reinterpret_cast<LPCWSTR>(base), &module))return false;
    const bool result=[&](){
        if(module!=base)return false;
        auto r=FindResourceW(module,MAKEINTRESOURCEW(1),MAKEINTRESOURCEW(16));
        if(!r)return false;
        DWORD size=SizeofResource(module,r);
        if(size<sizeof(VS_FIXEDFILEINFO)||size>65535)return false;
        auto h=LoadResource(module,r);
        auto p=h?static_cast<const BYTE*>(LockResource(h)):nullptr;
        if(!p)return false;
        WORD length; memcpy(&length,p,sizeof length);
        if(length>size||length<sizeof(VS_FIXEDFILEINFO))return false;
        void *v=nullptr; UINT n=0;
        if(!VerQueryValueW(p,L"\\",&v,&n)||!v||n<sizeof(VS_FIXEDFILEINFO))return false;
        auto ver=*static_cast<const VS_FIXEDFILEINFO*>(v);
        if(ver.dwSignature!=VS_FFI_SIGNATURE)return false;
        if(!VerQueryValueW(p,L"\\VarFileInfo\\Translation",&v,&n)||!v||n%4||n>128)return false;
        auto lang=static_cast<const WORD*>(v);
        const unsigned count=n/4;
        for(unsigned i=0;i<count;i++)for(auto field:{L"ProductName",L"FileDescription"}){
            wchar_t key[96];
            if(swprintf(key,96,L"\\StringFileInfo\\%04x%04x\\%ls",
                       (unsigned)lang[2*i],(unsigned)lang[2*i+1],field)<0)continue;
            if(!VerQueryValueW(p,key,&v,&n)||!v||!n||n>64)continue;
            auto name=static_cast<const wchar_t*>(v);
            if(name[n-1]||wcslen(name)!=n-1)continue;
            if(fair644(name,ver.dwProductVersionMS,ver.dwProductVersionLS)||
               fair644(name,ver.dwFileVersionMS,ver.dwFileVersionLS))return true;
        }
        return false;
    }();
    FreeLibrary(module);
    return result;
}
static std::string fairKnownModule(bool live=false){
    constexpr unsigned expectedSize=128692;
    static constexpr char expectedHash[]="8c419ee3f3984b8bb9ecd337241679bbc66ad1c570e2774ae340b7ad45ba3677";
    if(!expectedSize || expectedSize>32*1024*1024 || sizeof(expectedHash)!=65)return {};
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,GetCurrentProcessId());
    if(snapshot==INVALID_HANDLE_VALUE)return {};
    MODULEENTRY32W e={};e.dwSize=sizeof(e);
    std::string match;
    unsigned checked=0;
    for(BOOL more=Module32FirstW(snapshot,&e);more && checked<256;more=Module32NextW(snapshot,&e)){
        ++checked;
        if(e.hModule==GetModuleHandleW(nullptr))continue;
        if(live && fairProduct(e.hModule)){match="local-product";break;}
        if(live && fairCodeMatch(e)){match="code";break;}
        if(e.szExePath[1]!=':')continue;
        wchar_t root[]={e.szExePath[0],L':',92,0};
        if(GetDriveTypeW(root)!=DRIVE_FIXED)continue;
        WIN32_FILE_ATTRIBUTE_DATA info={};
        if(!GetFileAttributesExW(e.szExePath,GetFileExInfoStandard,&info) ||
           info.nFileSizeHigh || info.nFileSizeLow!=expectedSize ||
           (info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE)))continue;
        HANDLE file=CreateFileW(e.szExePath,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(file==INVALID_HANDLE_VALUE)continue;
        LARGE_INTEGER len={};
        if(GetFileType(file)==FILE_TYPE_DISK && GetFileSizeEx(file,&len) && len.QuadPart==expectedSize){
            std::vector<unsigned char> data(expectedSize);
            DWORD got=0;
            if(ReadFile(file,data.data(),expectedSize,&got,nullptr)&&got==expectedSize){
                char digest[65];UpdSha256_Hex(data.data(),got,digest);
                if(!strcmp(digest,expectedHash))match=digest;
            }
        }
        CloseHandle(file);
        if(!match.empty())break;
    }
    CloseHandle(snapshot);
    return match;
}

// Additional local-only check. Bound the work per pass, look only at
// executable private mappings of this process. Never treat permissions,
// failed reads, JIT code or an unknown hash as a detection.
static bool fairLocalImage(){
    static uintptr_t cursor=0; // watchThread only
    constexpr SIZE_T length=67376;
    constexpr SIZE_T rounded=(length+4095)&~SIZE_T(4095);
    unsigned probes=0;
    for(unsigned i=0;i<1024 && probes<4;++i){
        MEMORY_BASIC_INFORMATION info={};
        if(!VirtualQuery(reinterpret_cast<void*>(cursor),&info,sizeof info)){
            cursor=0;break;
        }
        uintptr_t start=reinterpret_cast<uintptr_t>(info.BaseAddress);
        uintptr_t end=start+info.RegionSize;
        if(end<=cursor){cursor=0;break;}
        cursor=end;
        if(info.State!=MEM_COMMIT || info.Type!=MEM_PRIVATE ||
           info.RegionSize!=rounded || (info.Protect&PAGE_GUARD) ||
           !(info.Protect&(PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE)))continue;
        ++probes;
        std::vector<unsigned char> data(length);
        SIZE_T n=0;
        if(!ReadProcessMemory(GetCurrentProcess(),info.BaseAddress,data.data(),length,&n)||n!=length)continue;
        char hash[65];UpdSha256_Hex(data.data(),length,hash);
        if(!strcmp(hash,fairCodeDigest))return true;
    }
    return false;
}
