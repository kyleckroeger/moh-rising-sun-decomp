// AI-assisted reconstruction from GR8E69 public.cpp of the memory-card library: the calls the game makes. Each fills in a task under the mutex and hands it to the task manager.
#include "RealmcGCInterface.h"
namespace Realmc {
void GCInterface::TrcStartGame(const StartGameInfo &info) {
    MUTEX_lock(mMutex);
    TaskTrcStartGame *task = &mTaskTrcStartGame;
    task->Start();
    task->card = info.card;
    task->info = info;
    task->manager->StartTask(task);
    MUTEX_unlock(mMutex);
}

void GCInterface::TrcCardExists(const CardID &card) {
    MUTEX_lock(mMutex);
    mTaskTrcCardExists.Start();
    mTaskTrcCardExists.card = card;
    mTaskTrcCardExists.manager->StartTask(&mTaskTrcCardExists);
    MUTEX_unlock(mMutex);
}
void GCInterface::TrcGetCardInfo(const CardID &card) {
    MUTEX_lock(mMutex);
    mTaskTrcGetCardInfo.Start();
    mTaskTrcGetCardInfo.card = card;
    memset(&mTaskTrcGetCardInfo.cardInfo, 0, 12);
    mTaskTrcGetCardInfo.cardInfo.card = card;
    mTaskTrcGetCardInfo.manager->StartTask(&mTaskTrcGetCardInfo);
    MUTEX_unlock(mMutex);
}

void GCInterface::TrcLoadFile(const CardID &id, const FileInfo &file) {
    MUTEX_lock(mMutex);
    CardID card = id;
    TaskTrcLoadFile *task = &mTaskTrcLoadFile;
    task->Start();
    task->card = card;
    task->info = file;
    task->manager->StartTask(task);
    MUTEX_unlock(mMutex);
}

void GCInterface::TrcSaveFile(const CardID &id, const FileInfo &file) {
    MUTEX_lock(mMutex);
    CardID card = id;
    TaskTrcSaveFile *task = &mTaskTrcSaveFile;
    task->Start();
    task->card = card;
    task->info = file;
    task->originalName = task->info.name;
    task->manager->StartTask(task);
    MUTEX_unlock(mMutex);
}

void GCInterface::TrcListFiles(const CardID &id, const FileInfo &file) {
    MUTEX_lock(mMutex);
    CardID card = id;
    TaskTrcListFiles *task = &mTaskTrcListFiles;
    task->Start();
    task->card = card;
    task->info = file;
    task->unknown78 = 4;
    task->manager->StartTask(task);
    MUTEX_unlock(mMutex);
}

void GCInterface::TrcDeleteFile(const CardID &id, const FileInfo &file) {
    MUTEX_lock(mMutex);
    CardID card = id;
    TaskTrcDeleteFile *task = &mTaskTrcDeleteFile;
    task->Start();
    task->card = card;
    task->info = file;
    task->manager->StartTask(task);
    MUTEX_unlock(mMutex);
}

static wchar_t sCardName[48];

wchar_t *GCInterface::GetCardName(const CardID &card) {
    return GetCardName(card, sCardName, 192);
}
wchar_t *GCInterface::GetCardName(const CardID &card, wchar_t *output, int length) {
    MUTEX_lock(mMutex);
    MEM_clear(output, length * sizeof(wchar_t));
    unsigned short slot[2] = {'A', 0};
    slot[0] += card.slot;
    unsigned short *source = mpLocale->GetString(31, "s", slot);
    int bytes = Locale::GetWstrLength((const wchar_t *)source) * sizeof(wchar_t);
    if (bytes > length) bytes = length;
    memcpy(output, source, bytes);
    MUTEX_unlock(mMutex);
    return output;
}

void GCInterface::CardExists(const CardID &id) {
    MUTEX_lock(mMutex);
    CardID card = id;
    mTaskCardExists.Init(true);
    mTaskCardExists.card = card;
    mTaskCardExists.unknown20 = 0;
    mTaskCardExists.manager->StartTask(&mTaskCardExists);
    MUTEX_unlock(mMutex);
}

void GCInterface::GetCardInfo(const CardID &id) {
    MUTEX_lock(mMutex);
    CardID card = id;
    mTaskGetCardInfo.Init(true);
    mTaskGetCardInfo.card = card;
    mTaskGetCardInfo.manager->StartTask(&mTaskGetCardInfo);
    MUTEX_unlock(mMutex);
}

void GCInterface::Mount(const CardID &id) {
    MUTEX_lock(mMutex);
    CardID card = id;
    mTaskMount.Init(true);
    mTaskMount.card = card;
    mTaskMount.manager->StartTask(&mTaskMount);
    MUTEX_unlock(mMutex);
}

void GCInterface::Unmount(const CardID &id) {
    MUTEX_lock(mMutex);
    CardID card = id;
    mTaskUnmount.Init(true);
    mTaskUnmount.card = card;
    mTaskUnmount.manager->StartTask(&mTaskUnmount);
    MUTEX_unlock(mMutex);
}

void GCInterface::OpenFile(const CardID &id, const FileInfo &info, FileOpenMode mode) {
    MUTEX_lock(mMutex);
    CardID card = id;
    mTaskOpen.Init(true);
    mTaskOpen.card = card;
    mTaskOpen.info = &info;
    mTaskOpen.mode = mode;
    mTaskOpen.manager->StartTask(&mTaskOpen);
    MUTEX_unlock(mMutex);
}

void GCInterface::CloseFile(OpenFileDescriptor *file) {
    MUTEX_lock(mMutex);
    mTaskClose.Init(true);
    mTaskClose.file = file;
    mTaskClose.manager->StartTask(&mTaskClose);
    MUTEX_unlock(mMutex);
}

void GCInterface::Read(OpenFileDescriptor *file, void *buffer, int size) {
    MUTEX_lock(mMutex);
    mTaskRead.Init(true);
    mTaskRead.file = file;
    mTaskRead.buffer = buffer;
    mTaskRead.length = size;
    mTaskRead.done = 0;
    mTaskRead.manager->StartTask(&mTaskRead);
    MUTEX_unlock(mMutex);
}

void GCInterface::Write(OpenFileDescriptor *file, void *buffer, int size) {
    MUTEX_lock(mMutex);
    mTaskWrite.Init(true);
    mTaskWrite.file = file;
    mTaskWrite.buffer = buffer;
    mTaskWrite.length = size;
    mTaskWrite.done = 0;
    mTaskWrite.manager->StartTask(&mTaskWrite);
    MUTEX_unlock(mMutex);
}

void GCInterface::Seek(OpenFileDescriptor *file, int offset, SeekFrom from) {
    MUTEX_lock(mMutex);
    mTaskSeek.Init(true);
    mTaskSeek.file = file;
    mTaskSeek.position = offset;
    mTaskSeek.origin = from;
    mTaskSeek.manager->StartTask(&mTaskSeek);
    MUTEX_unlock(mMutex);
}

void GCInterface::Flush(OpenFileDescriptor *file) {
    MUTEX_lock(mMutex);
    mTaskFlush.Init(true);
    mTaskFlush.file = file;
    mTaskFlush.manager->StartTask(&mTaskFlush);
    MUTEX_unlock(mMutex);
}

void GCInterface::DeleteFile(const CardID &id, const char *, const char *name) {
    MUTEX_lock(mMutex);
    CardID card = id;
    mTaskDelete.Init(true);
    mTaskDelete.card = card;
    strncpy(mTaskDelete.name, name, 36);
    mTaskDelete.manager->StartTask(&mTaskDelete);
    MUTEX_unlock(mMutex);
}

void GCInterface::SetFileAttribute(const CardID &id, const char *, const char *name, FileAttribute attribute) {
    MUTEX_lock(mMutex);
    CardID card = id;
    mTaskSetAttribute.Init(true);
    mTaskSetAttribute.card = card;
    strncpy(mTaskSetAttribute.name, name, 36);
    mTaskSetAttribute.value = attribute;
    mTaskSetAttribute.manager->StartTask(&mTaskSetAttribute);
    MUTEX_unlock(mMutex);
}

void GCInterface::FindFile(const CardID &id, const char *, const char *name) {
    MUTEX_lock(mMutex);
    CardID card = id;
    mTaskFind.Init(true);
    mTaskFind.card = card;
    strncpy(mTaskFind.name, name, 36);
    mTaskFind.value = 0;
    mTaskFind.manager->StartTask(&mTaskFind);
    MUTEX_unlock(mMutex);
}
} // namespace Realmc
