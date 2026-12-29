#ifndef BT4_AC_LOCAL
#define BT4_AC_LOCAL
/* Only local gameplay. No identifiers or key codes are collected. */
static inline int ac_reject(int battle,int ui,int down,int keyboard,int injected) {
    return battle && !ui && down && keyboard && injected;
}
#ifdef _WIN32
#include <windows.h>
#include <aclapi.h>
/* Existing ACL remains in place. Restrict new unprivileged memory access
   on the current game process only. Do not change any Windows policy. */
static inline DWORD ac_limit_reads(void) {
    HANDLE self=GetCurrentProcess();
    PACL old=NULL,next=NULL;
    PSECURITY_DESCRIPTOR sd=NULL;
    BYTE storage[SECURITY_MAX_SID_SIZE];
    DWORD size=sizeof storage;
    EXPLICIT_ACCESSW e={0};
    if(!CreateWellKnownSid(WinWorldSid,NULL,storage,&size))return GetLastError();
    DWORD rc=GetSecurityInfo(self,SE_KERNEL_OBJECT,DACL_SECURITY_INFORMATION,
                             NULL,NULL,&old,NULL,&sd);
    if(rc!=ERROR_SUCCESS)return rc;
    if(!old){LocalFree(sd);return ERROR_INVALID_ACL;}
    e.grfAccessPermissions=PROCESS_VM_READ|PROCESS_VM_WRITE|PROCESS_VM_OPERATION|PROCESS_CREATE_THREAD;
    e.grfAccessMode=DENY_ACCESS;
    e.grfInheritance=NO_INHERITANCE;
    BuildTrusteeWithSidW(&e.Trustee,storage);
    rc=SetEntriesInAclW(1,&e,old,&next);
    if(rc==ERROR_SUCCESS)
        rc=SetSecurityInfo(self,SE_KERNEL_OBJECT,DACL_SECURITY_INFORMATION,
                           NULL,NULL,next,NULL);
    if(next)LocalFree(next);
    LocalFree(sd);
    return rc;
}
/* Call only from the game's own WndProc. Always forward releases. */
static inline int ac_keyboard(UINT msg,int battle,int ui) {
    typedef BOOL (WINAPI *Origin)(INPUT_MESSAGE_SOURCE *);
    static Origin origin;
    static int initialized;
    if(!battle || ui || (msg!=WM_KEYDOWN && msg!=WM_SYSKEYDOWN))return 0;
    if(!initialized) {
        union { FARPROC proc; Origin fn; } resolve;
        resolve.proc=GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetCurrentInputMessageSource");
        origin=resolve.fn;
        initialized=1;
    }
    INPUT_MESSAGE_SOURCE src={0};
    if(!origin || !origin(&src))return 0;
    return ac_reject(battle,ui,1,src.deviceType==IMDT_KEYBOARD,src.originId==IMO_INJECTED);
}
#endif
#endif
