#ifndef EACORE_H
#define EACORE_H

/* EA's core library: memory, mutexes, threads' cooperative tasks, files and streams. The function names are the original
   symbols; parameter names and the option record's member names say what the code does with them and are inferred. */

#ifdef __cplusplus
extern "C" {
#endif

/* FILESYS_getopts fills as much of it as `size` allows. */
struct FILESYSOPTS {
    int size;
    void* (*malloc)(const char*, int, int);
    int (*mfree)(void*);
    char* threadStack;
    int threadStackSize;
};

/* inferred layout */
struct MUTEX {
    int unknown00;
    int mutex[6];                    /* an OSMutex */
};

struct OSThread;
struct SIGNAL;

typedef void (*FILEOPCALLBACK)(int op, int status, void* data);
typedef int (*SyncTaskFunc)(int, int);

void DEBUG_break(void);
void REAL_abortmessage(const char* format, ...);
void SYSTEM_abortmessage(const char* format, ...);
void REAL_restore(void);
void REAL_exit(void);
void REAL_addexit(void (*function)(void));
void REAL_removeexit(void (*function)(void));

/* memory */
void* MEM_alloc(const char* name, int size, int flags);
void* MEM_allocz(const char* name, int size, int flags);
void* MEM_allocalign(const char* name, int size, int align, int offset, int flags);
int MEM_free(void* address);
int MEM_size(void* address);
const char* MEM_name(void* address);
int MEM_largestunused(int flags);
int MEM_totalunused(int flags);
int MEM_initadr(void* address, int size);
void MEM_restore(void);
void MEM_clear(void* address, int size);
void MEM_copy(void* dest, const void* source, int size);
void MEM_move(char* dest, const char* source, int size);
void MEM_fill(void* dest, int value, int size);

int MUTEX_create(struct MUTEX* mutex);
void MUTEX_destroy(struct MUTEX* mutex);
void MUTEX_lock(struct MUTEX* mutex);
void MUTEX_unlock(struct MUTEX* mutex);

/* threads: 0 is the main one and -1 the current one; priorities go from -3 to 3 */
void THREAD_init(void);
void THREAD_restore(void);
int THREAD_create(struct OSThread* thread, void* (*function)(void*), void* stack, unsigned int size, int priority);
int THREAD_createparam(struct OSThread* thread, void* (*function)(void*), void* param, void* stack, unsigned int size,
                       int priority);
void THREAD_destroy(struct OSThread* thread);
void THREAD_exit(void);
int THREAD_testexit(struct OSThread* thread);
int THREAD_waitexit(struct OSThread* thread, int);
int THREAD_iscurrent(struct OSThread* thread);
int THREAD_getpriority(struct OSThread* thread);
int THREAD_setpriority(struct OSThread* thread, int priority);
void THREAD_yield(int ms);
void THREAD_yieldticks(int ticks);

/* a signal is a message queue with one slot */
int SIGNAL_create(struct SIGNAL* signal);
void SIGNAL_set(struct SIGNAL* signal);
void SIGNAL_wait(struct SIGNAL* signal);

int TIMER_init(int hz);
void TIMER_restore(void);
int TIMER_gettick(void);
int TIMER_elapsedticks(void);
int TIMER_getfrequency(void);
extern int TIMERhz;

void SYNCTASK_init(void);
void SYNCTASK_add(SyncTaskFunc func, int interval, int delay);
void SYNCTASK_del(SyncTaskFunc func);
int SYNCTASK_run(int arg);

/* the file system: operations run in a thread; the ...sync forms wait for them */
int FILESYS_init(int handles, int bufferSize, int operations);
int FILESYS_initadr(int handles, int bufferSize, int operations, void* memory);
int FILESYS_overhead(int handles, int bufferSize, int operations);
void FILESYS_restore(void);
int FILESYS_getopts(FILESYSOPTS* opts);
void FILESYS_setmemcallbacks(void* (*malloc)(const char*, int, int), int (*mfree)(void*));
int FILESYS_opstatus(int op);
void FILESYS_callbackop(int op, FILEOPCALLBACK callback);
void FILESYS_priorityop(int op, int priority);
void FILESYS_cancelop(int op);
int FILESYS_waitop(int op);
int FILESYS_completeop(int op);
/* runs the function with other operations of a lower priority held back */
int FILESYS_atomic(int (*function)(int, void*), int, int priority, void* data);
int FILESYS_exists(const char* name, int priority, void* data);
int FILESYS_open(const char* name, int mode, int priority, void* data);
int FILESYS_close(int handle, int priority, void* data);
int FILESYS_read(int handle, int position, void* buffer, int count, int priority, void* data);
int FILESYS_write(int handle, int position, void* buffer, int count, int priority, void* data);
int FILESYS_size(int handle, int priority, void* data);
int FILESYS_addbig(const char* name, int memflags, int priority, void* data);
int FILESYS_delbig(int handle, int priority, void* data);
bool FILESYS_existssync(const char* name, int priority);
bool FILESYS_opensync(const char* name, int mode, int priority, int* handle);
bool FILESYS_closesync(int handle, int priority);
int FILESYS_readsync(int handle, int offset, void* buffer, int size, int priority);
int FILESYS_writesync(int handle, int offset, void* buffer, int size, int priority);
int FILESYS_sizesync(int handle, int priority);
bool FILESYS_addbigsync(const char* name, int mode, int priority, int* handle);
bool FILESYS_delbigsync(int handle, int priority);

/* whole files; the ...z forms unpack compressed ones */
bool FILE_exists(const char* name);
int FILE_size(const char* name);
int FILE_sizez(const char* name);
void* FILE_loadz(const char* name, int memflags);
void* FILE_loadbigheader(const char* name, int memflags);
/* a member of a big file by its name, or else its index: a pointer into a loaded file's header, or null */
void* BIG_locateentryz(void* header, const char* name, int index, int* offset, int* size);

void ASYNCFILE_init(int count, int flags);
void ASYNCFILE_restore(void);
int ASYNCFILE_load(const char* name, int memflags);
int ASYNCFILE_getstatus(int id);
int ASYNCFILE_release(int id, char** buffer, int* size);
int ASYNCFILE_cancel(int id);

/* streams: requests are read into a ring buffer, whose chunks are sorted by type to taps */
int STREAM_overhead(int requests, int types, int taps);
int STREAM_create(int requests, int types, int taps, void* memory, int size);
void STREAM_destroy(int handle);
void STREAM_setfilter(int handle, int type, int mask, int value, int tap);
void STREAM_setpriority(int handle, int priority, int priorityClass);
void STREAM_setgreedylevel(int handle, int level);
void STREAM_setgreedystate(int handle, int state);
void* STREAM_taphandle(int handle, int tap);
int STREAM_queuefile(int handle, const char* name, int position, int id);
int STREAM_queuemem(int handle, unsigned char* data, int size, int id);
void STREAM_cancelrequest(int handle, int request);
void STREAM_kill(int handle);
unsigned char* STREAM_get(int handle);
void STREAM_release(int handle, unsigned char* chunk);
void* STREAM_gettable(int handle);
int STREAM_state(int handle);
int STREAM_isendofstream(int handle);
int STREAM_buffersize(int handle);

#ifdef __cplusplus
}
#endif

#endif
