#ifndef BT4_FAIR_WINDOWS_H
#define BT4_FAIR_WINDOWS_H
/* Narrow process-only protections. No other processes, registry changes,
   background service, global hooks or ban on a failed API call. */
static void fair_online_process(void) {
#ifdef _WIN32
    static int tried;
    if (tried) return;
    tried=1;
    HMODULE k=GetModuleHandleW(L"kernel32.dll");
    typedef BOOL (WINAPI *ReadPolicy)(HANDLE, PROCESS_MITIGATION_POLICY, PVOID, SIZE_T);
    typedef BOOL (WINAPI *WritePolicy)(PROCESS_MITIGATION_POLICY, PVOID, SIZE_T);
    ReadPolicy readPolicy=k?(ReadPolicy)(void*)GetProcAddress(k,"GetProcessMitigationPolicy"):NULL;
    WritePolicy writePolicy=k?(WritePolicy)(void*)GetProcAddress(k,"SetProcessMitigationPolicy"):NULL;
    PROCESS_MITIGATION_IMAGE_LOAD_POLICY images={0};
    if (readPolicy && writePolicy &&
        readPolicy(GetCurrentProcess(),ProcessImageLoadPolicy,&images,sizeof images)) {
        images.NoRemoteImages=1;
        images.NoLowMandatoryLabelImages=1;
        if (writePolicy(ProcessImageLoadPolicy,&images,sizeof images) &&
            readPolicy(GetCurrentProcess(),ProcessImageLoadPolicy,&images,sizeof images) &&
            images.NoRemoteImages && images.NoLowMandatoryLabelImages) {
            fprintf(stderr,"bt4: online image policy active\n");
            return;
        }
    }
    fprintf(stderr,"bt4: online image policy unavailable\n");
#endif
}
#endif
