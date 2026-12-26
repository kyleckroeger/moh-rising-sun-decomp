// AI-assisted reconstruction from GR8E69 tasks.cpp of the memory-card library: the tasks behind the plain calls, one step at a time; see docs/research/card-tasks.md.
#include "RealmcGCInterface.h"
// Compares a name with a pattern of * and ?; 0 is a match.
static int WildCardCompare(char *, char *);
namespace Realmc {
void GCInterface::UpdateTaskCardExists() {
    int status = mpDriver->CardExists(mTaskCardExists.card) ? 2 : 0;
    if (mTaskCardExists.enable) {
        mTaskMsg.Set(8, status);
        mTaskMsg.details.cardInfo.card = mTaskCardExists.card;
    }
    mTaskCardExists.manager->EndTask(&mTaskCardExists);
}

void GCInterface::UpdateTaskGetCardInfo() {
    int bytes = 0, files = 0;
    int status = 1;
    if (!mpDriver->GetFreeCardSpace(mTaskGetCardInfo.card, &bytes, &files))
        status = 0;
    if (mTaskGetCardInfo.enable) {
        mTaskMsg.Set(9, status);
        mTaskMsg.details.cardInfo.freeBlocks = bytes;
        mTaskMsg.details.cardInfo.freeFiles = files;
    }
    mTaskGetCardInfo.manager->EndTask(&mTaskGetCardInfo);
}

void GCInterface::UpdateTaskMount() {
    mTaskMount.result = 1;
    switch (mpDriver->Mount(mTaskMount.card)) {
    case 0: mTaskMount.result = 0; break;
    case 3: mTaskMount.result = 2; break;
    case 6: case 13: mTaskMount.result = 4; break;
    case 16: mTaskMount.result = 5; break;
    case 2: mTaskMount.result = 6; break;
    default: mTaskMount.result = 1; break;
    }
    mTaskMount.manager->EndTask(&mTaskMount);
    if (mTaskMount.enable) mTaskMsg.Set(21, mTaskMount.result);
}

void GCInterface::UpdateTaskUnmount() {
    int status = 1;
    int result = mpDriver->Unmount(mTaskUnmount.card);
    if (result == 0)
        status = 0;
    else if (result == 3)
        status = 2;
    mTaskUnmount.manager->EndTask(&mTaskUnmount);
    if (mTaskUnmount.enable) mTaskMsg.Set(22, status);
}

void GCInterface::UpdateTaskOpen() {
    OpenFileDescriptor *file = 0;
    int status = 1;
    switch (mpDriver->OpenFile(mTaskOpen.card, mTaskOpen.info,
            mTaskOpen.mode, &file)) {
    case 0: status = 0; break;
    case 4: status = 11; break;
    case 6: status = 14; break;
    case 5: status = 5; break;
    case 1: case 12: default: break;
    }
    mTaskOpen.manager->EndTask(&mTaskOpen);
    if (mTaskOpen.enable) {
        mTaskMsg.Set(13, status);
        mTaskMsg.details.fileName = mTaskOpen.info->name;
        mTaskMsg.details.file = file;
    }
}

void GCInterface::UpdateTaskClose() {
    int status = mpDriver->CloseFile(mTaskClose.file);
    mTaskClose.manager->EndTask(&mTaskClose);
    if (mTaskClose.enable) mTaskMsg.Set(14, status != 0);
}

void GCInterface::UpdateTaskRead() {
    int transferred = 0;
    int status;
    switch (mpDriver->ReadFile(mTaskRead.file,
            mTaskRead.buffer, mTaskRead.length, &transferred)) {
    case 0: status = 0; break;
    case 2: status = 6; break;
    case 3: status = 2; break;
    case 4: status = 10; break;
    case 5: status = 5; break;
    case 6: status = 14; break;
    case 8: status = 7; break;
    case 9: status = 9; break;
    case 10: status = 8; break;
    case 11: status = 23; break;
    case 12: default: status = 1; break;
    }
    if (status) mReadFailed = 1;
    if (mTaskRead.enable) {
        mTaskMsg.Set(18, status);
        mTaskMsg.details.readBytes = transferred;
    }
    mTaskRead.manager->EndTask(&mTaskRead);
}

void GCInterface::UpdateTaskWrite() {
    int transferred = 0;
    int status;
    switch (mpDriver->WriteFile(mTaskWrite.file,
            mTaskWrite.buffer, mTaskWrite.length, &transferred)) {
    case 0: status = 0; break;
    case 2: status = 6; break;
    case 3: status = 2; break;
    case 4: status = 10; break;
    case 5: status = 5; break;
    case 6: status = 14; break;
    case 8: status = 7; break;
    case 9: status = 9; break;
    case 10: status = 8; break;
    case 11: status = 23; break;
    case 12: default: status = 1; break;
    }
    if (status) mWriteFailed = 1;
    if (mTaskWrite.enable) {
        mTaskMsg.Set(19, status);
        mTaskMsg.details.writtenBytes = transferred;
    }
    mTaskWrite.manager->EndTask(&mTaskWrite);
}

void GCInterface::UpdateTaskSeek() {
    int status = 1;
    switch (mpDriver->Seek(mTaskSeek.file,
            mTaskSeek.position, mTaskSeek.origin)) {
    case 0: status = 0; break;
    case 11: status = 23; break;
    }
    if (mTaskSeek.enable) mTaskMsg.Set(17, status);
    mTaskSeek.manager->EndTask(&mTaskSeek);
}

void GCInterface::UpdateTaskFlush() {
    int status = 1;
    if (!mpDriver->FlushWriteBuffer(mTaskFlush.file))
        status = 0;
    mTaskFlush.manager->EndTask(&mTaskFlush);
    if (mTaskFlush.enable) mTaskMsg.Set(20, status);
}

void GCInterface::UpdateTaskDelete() {
    FileInfo info;
    memset(&info, 0, sizeof(info));
    info.name = mTaskDelete.name;
    int status;
    switch (mpDriver->DeleteFile(mTaskDelete.card, &info)) {
    case 0: status = 0; break;
    case 3: status = 2; break;
    case 5: status = 5; break;
    case 10: status = 8; break;
    case 4: status = 11; break;
    case 12: default: status = 1; break;
    }
    TaskDelete &task = mTaskDelete;
    task.manager->EndTask(&task);
    if (task.enable) mTaskMsg.Set(15, status);
}

void GCInterface::UpdateTaskSetAttribute() {
    int status;
    switch (mpDriver->SetAttributes(mTaskSetAttribute.card, mTaskSetAttribute.name,
            (FileAttribute)mTaskSetAttribute.value)) {
    case 0: status = 0; break;
    case 3: status = 2; break;
    case 4: status = 11; break;
    case 10: status = 8; break;
    default: status = 1; break;
    }
    if (mTaskSetAttribute.enable) mTaskMsg.Set(16, status);
    mTaskSetAttribute.manager->EndTask(&mTaskSetAttribute);
}

// Inferred: an enumeration of the task's states; its smallest member is zero.
enum FindState { FindState_Start = 0, FindState_First = 10, FindState_Next = 11, FindState_End = 121 };

void GCInterface::UpdateTaskFindFile() {
    GCMessage *found;
    switch ((FindState)mTaskFind.state) {
    case FindState_Start:
        mTaskFind.state = FindState_First;
        mTaskFind.step = 0;
        // Fall through to the first search.
    case FindState_First:
        found = Find(mTaskFind.card, mTaskFind.name, true);
        if (found->result == 11) {
            mTaskFind.state = FindState_End;
            mTaskFind.step = 0;
        } else {
            mTaskFind.value++;
            if (mTaskFind.enable) mTaskMsg = *found;
            mTaskFind.state = FindState_Next;
            mTaskFind.step = 0;
        }
        break;
    case FindState_Next:
        found = Find(mTaskFind.card, mTaskFind.name, false);
        if (found->result == 11) {
            mTaskFind.state = FindState_End;
            mTaskFind.step = 0;
        } else {
            mTaskFind.value++;
            if (mTaskFind.enable) mTaskMsg = *found;
        }
        break;
    case FindState_End:
        mTaskFind.manager->EndTask(&mTaskFind);
        if (mTaskFind.enable) mTaskMsg.Set(12, 0);
        break;
    }
}

GCMessage *GCInterface::Find(const CardID &card, const char *pattern, bool first) {
    mFindResult.message.Send(0);
    memset(mFindResult.fileName,0,sizeof(mFindResult.fileName));
    mFindResult.message.Set(25,11);
    static FindInfoStruct findFileInfo;
    int result;
    if (first) {
        findFileInfo.name=0; findFileInfo.length=0;
        findFileInfo.time=0; findFileInfo.index=0;
        memset(findFileInfo.game,0,4); memset(findFileInfo.company,0,2);
        result=mpDriver->FindFirst(card,&findFileInfo);
    } else result=mpDriver->FindNext();
    bool found=false;
    while (!result && !found) {
        int match=WildCardCompare((char *)pattern,(char *)findFileInfo.name);
        if (!match) {
            found=true;
            mFindResult.message.result=match;
            mFindResult.message.details.found.length=findFileInfo.length;
            mFindResult.message.details.found.time=findFileInfo.time;
            *(unsigned short *)mFindResult.message.details.found.company=*(unsigned short *)findFileInfo.company;
            *(unsigned int *)mFindResult.message.details.found.game=*(unsigned int *)findFileInfo.game;
            mFindResult.message.details.found.name=findFileInfo.name;
            strcpy(mFindResult.fileName,findFileInfo.name);
        } else result=mpDriver->FindNext();
    }
    return &mFindResult.message;
}
} // namespace Realmc

static int WildCardCompare(char *pattern, char *text) {
    char *retryText = 0, *retryPattern = 0;
    while (*text && *pattern != '*') {
        if (*pattern != *text && *pattern != '?') return 1;
        pattern++; text++;
    }
    while (*text) {
        if (*pattern == '*') {
            if (!*++pattern) return 0;
            retryPattern = pattern;
            retryText = text + 1;
        } else if (*pattern == *text || *pattern == '?') { pattern++; text++; }
        else { pattern = retryPattern; text = retryText++; }
    }
    while (*pattern == '*') pattern++;
    return *pattern;
}
