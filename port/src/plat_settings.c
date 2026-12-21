/*
 * The player's settings, kept between runs in a small text file of `name=number` lines:
 *
 *     bt3_settings.txt in the current directory, or the path in $BT3_SETTINGS (an empty $BT3_SETTINGS: no file)
 *
 * The settings overlay (port/src/gs/gs_gpu.c) writes it whenever a setting changes. At start an environment
 * variable (BT3_SCALE, BT3_ASPECT, ...) still wins over the file, so a single run can be started differently.
 * Names: scale, aspect_milli, fullscreen, fx_off, glow, music, effects, voices, stage_sounds, hud_layout, game_speed, music_follows_speed, display; the bindings of port/src/gs/gs_input.c
 * (key_p1_cross = an SDL scancode, pad_p1_cross = a controller button, padslot_p1 = which controller,
 * deadzone_p1_ls / deadzone_p1_rs = a stick's deadzone, vibration_p1 and vibration_p1_strength).
 */
#include <pthread.h>
#include <errno.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#else
#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SETTINGS 4096 /* per-fighter rules and bindings can exceed 250 */
static struct { char name[24]; int value; } sSet[MAX_SETTINGS];
/* The few settings that are text (online name, menu language): `name="text"` in the file, after the numbers. A
   release from before these reads past such a line. */
#define MAX_TEXTS 16
static struct { char name[24]; char value[64]; } sText[MAX_TEXTS];
static int sTextCount;
static int sDirty, sReadFailed;
static int sCount;
static pthread_once_t sOnce = PTHREAD_ONCE_INIT;
static pthread_mutex_t sLock = PTHREAD_MUTEX_INITIALIZER;

static const char *path(void) {
    const char *p = getenv("BT3_SETTINGS");
    return p == NULL ? "bt3_settings.txt" : p[0] == '\0' ? NULL : p;
}

static void load(void) {
    char line[128], name[24];
    int value;
    FILE *fp = path() != NULL ? fopen(path(), "r") : NULL;

    if (!fp && path() && errno != ENOENT) sReadFailed = 1;
    while (fp != NULL && fgets(line, sizeof(line), fp) != NULL) {
        int start = 0;
        sscanf(line, " %23[a-z0-9_]=\"%n", name, &start);
        if (start > 0) {
            char *end = strchr(line + start, '"');
            int i, length = end != NULL ? (int)(end - line - start) : -1;
            if (length < 0 || length >= (int)sizeof(sText[0].value)) continue;
            for (i = 0; i < sTextCount && strcmp(sText[i].name, name) != 0; ++i) {}
            if (i < MAX_TEXTS) {
                if (i == sTextCount) ++sTextCount;
                strcpy(sText[i].name, name);
                memcpy(sText[i].value, line + start, length);
                sText[i].value[length] = '\0';
            }
        } else if (sscanf(line, " %23[a-z0-9_]=%d", name, &value) == 2) {
            int i;
            /* Last saved value wins on load, with one writable entry per key.
             * Keeping duplicates made Save update the first while Setting
             * returned the unchanged last entry. */
            for(i=0;i<sCount&&strcmp(sSet[i].name,name)!=0;++i){}
            if(i<MAX_SETTINGS){
                if(i==sCount)strcpy(sSet[sCount++].name,name);
                sSet[i].value=value;
            }
        }
    }
    if (fp != NULL) {
        if (ferror(fp)) sReadFailed = 1;
        fclose(fp);
    }
}

/* The saved value of a setting, or `def` when the file does not have it. */
int Port_Setting(const char *name, int def) {
    int i, v = def;

    pthread_once(&sOnce, load);
    pthread_mutex_lock(&sLock);
    for (i = 0; i < sCount; i++) {
        if (strcmp(sSet[i].name, name) == 0) {
            v = sSet[i].value;
        }
    }
    pthread_mutex_unlock(&sLock);
    return v;
}

/* Stores a setting; Port_SettingsWrite puts the changes into the file. */
void Port_SettingSave(const char *name, int value) {
    int i;

    pthread_once(&sOnce, load);
    pthread_mutex_lock(&sLock);
    for (i = 0; i < sCount && strcmp(sSet[i].name, name) != 0; i++) {
    }
    if (i < MAX_SETTINGS) {
        if (i == sCount) {
            snprintf(sSet[sCount++].name, sizeof(sSet[0].name), "%s", name);
            sDirty = 1;
        }
        if (sSet[i].value != value) {
            sSet[i].value = value;
            sDirty = 1;
        }
    }
    pthread_mutex_unlock(&sLock);
}

/* A saved text setting copied into out (size bytes), or `def` when the file does not have it. */
void Port_SettingText(const char *name, const char *def, char *out, int size) {
    int i;

    pthread_once(&sOnce, load);
    pthread_mutex_lock(&sLock);
    snprintf(out, (size_t)size, "%s", def);
    for (i = 0; i < sTextCount; i++) {
        if (strcmp(sText[i].name, name) == 0) {
            snprintf(out, (size_t)size, "%s", sText[i].value);
        }
    }
    pthread_mutex_unlock(&sLock);
}

/* Stores a text setting (a double quote or a line break in it becomes an apostrophe or a space: the file's form). */
void Port_SettingTextSave(const char *name, const char *value) {
    char clean[64];
    int i;

    snprintf(clean, sizeof(clean), "%s", value);
    for (i = 0; clean[i] != '\0'; i++) {
        clean[i] = clean[i] == '"' ? '\'' : clean[i] == '\n' || clean[i] == '\r' ? ' ' : clean[i];
    }
    pthread_once(&sOnce, load);
    pthread_mutex_lock(&sLock);
    for (i = 0; i < sTextCount && strcmp(sText[i].name, name) != 0; i++) {
    }
    if (i < MAX_TEXTS) {
        if (i == sTextCount) {
            snprintf(sText[i].name, sizeof(sText[i].name), "%s", name);
            sText[i].value[0] = '\0';
            sTextCount++;
            sDirty = 1;
        }
        if (strcmp(sText[i].value, clean) != 0) {
            strcpy(sText[i].value, clean);
            sDirty = 1;
        }
    }
    pthread_mutex_unlock(&sLock);
}

/* Never truncate the only good settings file. Keep pending changes on error. */
void Port_SettingsWrite(void) {
    char temp[4096];
    pthread_once(&sOnce, load);
    pthread_mutex_lock(&sLock);
    const char *dst = path();
    if (sDirty && !sReadFailed && dst) {
#ifdef _WIN32
        unsigned long pid = GetCurrentProcessId();
#else
        unsigned long pid = (unsigned long)getpid();
#endif
        int n = snprintf(temp, sizeof(temp), "%s.%lu.tmp", dst, pid);
        FILE *fp = NULL;
        if (n > 0 && n < (int)sizeof(temp)) {
#ifdef _WIN32
            int fd = _open(temp, _O_WRONLY | _O_CREAT | _O_EXCL | _O_TEXT, _S_IREAD | _S_IWRITE);
            if (fd >= 0 && !(fp = _fdopen(fd, "w"))) { _close(fd); remove(temp); }
#else
            fp = fopen(temp, "wx");
#endif
        }
        if (fp) {
            for (int i = 0; i < sCount; ++i)
                fprintf(fp, "%s=%d\n", sSet[i].name, sSet[i].value);
            for (int i = 0; i < sTextCount; ++i)
                fprintf(fp, "%s=\"%s\"\n", sText[i].name, sText[i].value);
            int ok = !ferror(fp) && fflush(fp) == 0;
#ifdef _WIN32
            ok = ok && _commit(_fileno(fp)) == 0;
#else
            ok = ok && fsync(fileno(fp)) == 0;
#endif
            if (fclose(fp)) ok = 0;
#ifdef _WIN32
            ok = ok && MoveFileExA(temp, dst, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
#else
            ok = ok && rename(temp, dst) == 0;
#endif
            if (ok) sDirty = 0;
            else remove(temp);
        }
    }
    pthread_mutex_unlock(&sLock);
}
