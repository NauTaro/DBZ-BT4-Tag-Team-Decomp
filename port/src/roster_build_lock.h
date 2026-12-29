/* Serialize generation and inspection of the same writable roster across
 * processes. Never unlink a lock file while another process may be waiting. */
#ifdef _WIN32
#include <windows.h>
typedef HANDLE RosterLock;
static int roster_take(RosterLock *out,const char *path){
    OVERLAPPED off={0};
    HANDLE h=CreateFileA(path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
                         NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE)return 0;
    if(!LockFileEx(h,LOCKFILE_EXCLUSIVE_LOCK,0,1,0,&off)){CloseHandle(h);return 0;}
    *out=h;return 1;
}
static void roster_release(RosterLock h){
    OVERLAPPED off={0}; UnlockFileEx(h,0,1,0,&off);CloseHandle(h);
}
#else
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <sys/file.h>
extern int flock(int,int);
typedef int RosterLock;
static int roster_take(RosterLock *out,const char *path){
    int fd=open(path,O_RDWR|O_CREAT|O_CLOEXEC|O_NOFOLLOW,0600);
    if(fd<0)return 0;
    while(flock(fd,LOCK_EX)<0){if(errno!=EINTR){close(fd);return 0;}}
    *out=fd;return 1;
}
static void roster_release(RosterLock fd){flock(fd,LOCK_UN);close(fd);}
#endif
