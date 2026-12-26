// AI-assisted reconstruction from GR8E69; see docs/Loading.md. EA's asynchronous file system, for the game's C++ callers: an
// operation is started, polled or waited for, and completed for its result. The header's name is a project choice.
#ifndef GAME_FILE_SYSTEM_H
#define GAME_FILE_SYSTEM_H
extern "C" {
int FILESYS_open(const char *, int, int, void *);
int FILESYS_completeop(int);
void FILESYS_callbackop(int, void (*)(int, int, void *));
int FILESYS_read(int, int, void *, int, int, void *);
int FILESYS_close(int, int, void *);
int FILESYS_waitop(int);
bool FILESYS_closesync(int, int);
int FILESYS_opstatus(int);
void FILESYS_cancelop(int);
int FILESYS_atomic(int (*)(int, void *), int, int, void *);
}
#endif
