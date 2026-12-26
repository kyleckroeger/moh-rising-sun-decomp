// AI-assisted reconstruction from GR8E69 trctasks.cpp of the memory-card library: the state machines behind the calls that talk to the player; see docs/research/card-trc.md.
#include "RealmcGCInterface.h"
namespace Realmc {
inline unsigned short *GCMessage::LcGetSlotString(int slot) {
    static unsigned short slotA[2] = {'A', 0};
    static unsigned short slotB[2] = {'B', 0};
    if (slot == 1) return slotB;
    return slotA;
}

// Chooses the choices a message offers from the option bits, and looks up its text and theirs.
inline void GCMessage::LC_SetOptions(int options, int task, char *signature) {
    int choices[16];
    memset(choices, 0, sizeof(choices));
    int count = 0;
    if (options & 1) choices[count++] = 1;
    if (options & 2) choices[count++] = 5;
    if (options & 4) {
        if (task == 6)
            choices[count++] = 3;
        else
            choices[count++] = 2;
    }
    if (options & 8) choices[count++] = 7;
    if ((options & 16) && task == 1) choices[count++] = 4;
    if (options & 32) choices[count++] = 6;
    if (options & 64) choices[count++] = 5;
    if (options & 256) choices[count++] = 9;
    if (options & 128) choices[count++] = 8;
    if (options & 512) choices[count++] = 10;

    details.optionCount = count;
    details.optionIDs[0] = choices[0]; details.optionIDs[1] = choices[1];
    details.optionIDs[2] = choices[2]; details.optionIDs[3] = choices[3];
    switch (args[0]) {
    case 0: details.text = locale->GetString(details.textID, 0); break;
    case 1: details.text = locale->GetString(details.textID, signature, args[1]); break;
    case 2: details.text = locale->GetString(details.textID, signature, args[1], args[2]); break;
    case 3: details.text = locale->GetString(details.textID, signature, args[1], args[2], args[3]); break;
    case 4: details.text = locale->GetString(details.textID, signature, args[1], args[2], args[3], args[4]); break;
    case 7: details.text = locale->GetString(details.textID, signature, args[1], args[2], args[3], args[4], args[5], args[6], args[7]); break;
    }
    count = details.optionCount;
    if (count > 0) details.optionText[0] = locale->GetString(details.optionIDs[0], 0);
    if (count > 1) details.optionText[1] = locale->GetString(details.optionIDs[1], 0);
    if (count > 2) details.optionText[2] = locale->GetString(details.optionIDs[2], 0);
    if (count > 3) details.optionText[3] = locale->GetString(details.optionIDs[3], 0);
}

// Inferred: the machines switch on an enumeration whose smallest member is 0.
enum TrcState { TrcState_Start = 0, TrcState_Last = 122 };

// The option the player's answer chose; the name is inferred.
static inline int Choice(int options, int parent) {
    return GCInterface::ConvertUmsgToOption(GCInterface::mUserMsg, options, (TaskID)parent);
}

void GCInterface::UpdateTaskTrcStartGame() {
    if (!mMsgTimer.Ready())
        return;
    switch ((TrcState)mTaskTrcStartGame.state) {
    case 0:
        mTaskTrcStartGame.mounted = 0;
        mTaskTrcStartGame.Next(99);
        // Fall through to mount.
    case 99:
        switch (mTaskTrcStartGame.step) {
        case 0:
            if (mTaskTrcStartGame.mounted) {
                mpDriver->Unmount(mTaskTrcStartGame.card);
                mTaskTrcStartGame.mounted = 0;
            }
            mTaskTrcStartGame.step = 103;
            mTaskTrcMount.Start(mTaskTrcStartGame.card, mTaskTrcStartGame.id);
            break;
        case 103:
            mTaskTrcStartGame.finalResult = mTaskTrcMount.result;
            if (mTaskTrcMount.result == 0 || mTaskTrcMount.result == 3) {
                mTaskTrcStartGame.mounted = 1;
                mTaskTrcStartGame.card = mTaskTrcMount.card;
                mTaskTrcStartGame.Next(24);
            } else {
                mTaskTrcStartGame.mounted = 0;
                mTaskTrcStartGame.Next(121);
            }
            break;
        }
        break;
    case 24:
        switch (mTaskTrcStartGame.step) {
        case 0:
            mTaskTrcStartGame.step = 25;
            mTaskTrcCheckSpace.Start(mTaskTrcStartGame.card, mTaskTrcStartGame.info,
                mTaskTrcStartGame.id, true);
            break;
        case 25:
            mTaskTrcStartGame.Next(121);
            mTaskTrcStartGame.finalResult = mTaskTrcCheckSpace.result;
            switch (mTaskTrcCheckSpace.choice) {
            case 1:
                mTaskTrcStartGame.Next(99);
                break;
            case 0:
            case 4:
            case 16:
                if (mTaskTrcCheckSpace.result == 3)
                    mTaskTrcStartGame.Next(99);
                break;
            }
            break;
        }
        break;
    case 121:
        if (mTaskTrcStartGame.mounted) {
            mpDriver->Unmount(mTaskTrcStartGame.card);
            mTaskTrcStartGame.mounted = 0;
        }
        mTaskTrcStartGame.End();
        mTaskMsg.Set(1, mTaskTrcStartGame.finalResult);
        break;
    }
}

void GCInterface::UpdateTaskTrcCardExists() {
    switch ((TrcState)mTaskTrcCardExists.state) {
    case 0:
        mTaskTrcCardExists.mounted = 0;
        mTaskTrcCardExists.Next(99);
        // Fall through to mount.
    case 99:
        mTaskTrcCardExists.Next(103);
        mTaskTrcMount.Start(mTaskTrcCardExists.card, mTaskTrcCardExists.id);
        break;
    case 103:
        if (mTaskTrcMount.result != 0 && mTaskTrcMount.result != 3)
            mTaskTrcCardExists.mounted = 0;
        else
            mTaskTrcCardExists.mounted = 1;
        mTaskTrcCardExists.result = mTaskTrcMount.result;
        mTaskTrcCardExists.Next(122);
        // Fall through to completion.
    case 122:
        if (mTaskTrcCardExists.mounted) {
            mpDriver->Unmount(mTaskTrcCardExists.card);
            mTaskTrcCardExists.mounted = 0;
        }
        mTaskMsg.Set(2, mTaskTrcCardExists.result);
        mTaskMsg.details.cardInfo.card = mTaskTrcCardExists.card;
        mTaskTrcCardExists.manager->EndTask(&mTaskTrcCardExists);
        break;
    }
}

void GCInterface::UpdateTaskTrcGetCardInfo() {
    switch ((TrcState)mTaskTrcGetCardInfo.state) {
    case 0:
        mTaskTrcGetCardInfo.mounted = 0;
        mTaskTrcGetCardInfo.Next(99);
        // Fall through to mount.
    case 99:
        mTaskTrcGetCardInfo.Next(103);
        mTaskTrcMount.Start(mTaskTrcGetCardInfo.card, mTaskTrcGetCardInfo.id);
        break;
    case 103:
        if (mTaskTrcMount.result != 0 && mTaskTrcMount.result != 3) {
            mTaskTrcGetCardInfo.result = mTaskTrcMount.result;
            mTaskTrcGetCardInfo.mounted = 0;
            mTaskTrcGetCardInfo.Next(122);
            break;
        }
        mTaskTrcGetCardInfo.mounted = 1;
        mTaskTrcGetCardInfo.result = mTaskTrcMount.result;
        mTaskTrcGetCardInfo.Next(21);
        // Fall through to query.
    case 21:
        if (!mpDriver->GetFreeCardSpace(mTaskTrcGetCardInfo.card,
            &mTaskTrcGetCardInfo.cardInfo.freeBlocks, &mTaskTrcGetCardInfo.cardInfo.freeFiles))
            mTaskTrcGetCardInfo.result = 0;
        mTaskTrcGetCardInfo.Next(122);
        // Fall through to completion.
    case 122:
        if (mTaskTrcGetCardInfo.mounted) {
            mpDriver->Unmount(mTaskTrcGetCardInfo.card);
            mTaskTrcGetCardInfo.mounted = 0;
        }
        mTaskMsg.Set(3, mTaskTrcGetCardInfo.result);
        mTaskMsg.details.cardInfo = mTaskTrcGetCardInfo.cardInfo;
        mTaskTrcGetCardInfo.manager->EndTask(&mTaskTrcGetCardInfo);
        break;
    }
}

void GCInterface::UpdateTaskTrcLoadFile() {
    if (!mMsgTimer.Ready())
        return;
    switch ((TrcState)mTaskTrcLoadFile.state) {
    case 0:
        mTaskTrcLoadFile.mounted = 0;
        mTaskTrcLoadFile.Next(99);
        // Fall through to the initial mount.
    case 99:
        switch (mTaskTrcLoadFile.step) {
        case 0:
            mTaskTrcLoadFile.result = 27;
            if (mTaskTrcLoadFile.mounted) {
                mpDriver->Unmount(mTaskTrcLoadFile.card);
                mTaskTrcLoadFile.mounted = 0;
            }
            mTaskTrcLoadFile.step = 103;
            mTaskTrcMount.Start(mTaskTrcLoadFile.card, 4);
            break;
        case 103:
            if (mTaskTrcMount.result == 0 || mTaskTrcMount.result == 3) {
                mTaskTrcLoadFile.mounted = 1;
                mTaskTrcLoadFile.Next(98);
            } else {
                mTaskTrcLoadFile.mounted = 0;
                mTaskTrcLoadFile.result = mTaskTrcMount.result;
                mTaskTrcLoadFile.Next(121);
            }
            break;
        }
        break;
    case 98:
        if (CheckCard(mTaskTrcLoadFile.card) == 3) {
            mTaskTrcLoadFile.Next(116);
            return;
        }
        switch (mTaskTrcLoadFile.step) {
        case 0:
            mTaskMsg.AskSlot(23, mTaskTrcLoadFile.card.slot, 512, mTaskTrcLoadFile.id);
            mUserMsg = UserMessage_None;
            mTaskTrcLoadFile.step = 95;
            break;
        case 95:
            if (mUserMsg) {
                mTaskTrcLoadFile.Next(79);
            }
            break;
        }
        break;
    case 79: {
        OpenFileDescriptor *file = 0;
        mTaskTrcLoadFile.opened = 0;
        switch (mpDriver->OpenFile(mTaskTrcLoadFile.card, &mTaskTrcLoadFile.info, (FileOpenMode)1,
            &file)) {
        case 0:
            mTaskMsg.Set(13, 0);
            mTaskTrcLoadFile.opened = 1;
            mTaskTrcLoadFile.file = file;
            if (mpDriver->GetOpenFileSize(file) == -1) {
                mTaskTrcLoadFile.result = 14;
                mTaskTrcLoadFile.Next(112);
            } else {
                mTaskMsg.result = 0;
                mTaskMsg.details.file = mTaskTrcLoadFile.file;
                mTaskMsg.details.fileName = mTaskTrcLoadFile.info.name;
                mTaskTrcLoadFile.Next(75);
            }
            break;
        case 4:
            mTaskTrcLoadFile.result = 10;
            mTaskTrcLoadFile.Next(121);
            break;
        case 6:
            mTaskTrcLoadFile.result = 14;
            mTaskTrcLoadFile.Next(112);
            break;
        default:
            mTaskTrcLoadFile.result = 1;
            mTaskTrcLoadFile.Next(112);
            break;
        }
        break;
    }
    case 75:
        switch (mTaskTrcLoadFile.step) {
        case 0:
            mTaskMsg.AskSlot(24, mTaskTrcLoadFile.card.slot, 0, mTaskTrcLoadFile.id);
            mMsgTimer.Start();
            mTaskTrcLoadFile.step = 74;
            break;
        case 74:
            mTaskMsg.Send(26);
            mTaskTrcLoadFile.step = 75;
            mReadFailed = 0;
            mUserMsg = UserMessage_None;
            break;
        case 75:
            if (mReadFailed) {
                mTaskTrcLoadFile.result = 15;
                mTaskTrcLoadFile.Next(112);
            } else if (mUserMsg == 2)
                mTaskTrcLoadFile.Next(77);
            break;
        }
        break;
    case 77:
        switch (mTaskTrcLoadFile.step) {
        case 0:
            mTaskMsg.Send(28);
            mTaskTrcLoadFile.step = 78;
            mUserMsg = UserMessage_None;
            break;
        case 78:
            if (mUserMsg == 6) {
                mTaskTrcLoadFile.result = 0;
                mTaskTrcLoadFile.Next(121);
            } else if (mUserMsg == 7) {
                mTaskTrcLoadFile.result = 14;
                mTaskTrcLoadFile.Next(112);
            }
            break;
        }
        break;
    case 112:
        if (CheckCard(mTaskTrcLoadFile.card) == 3) {
            mTaskTrcLoadFile.Next(116);
            return;
        }
        switch (mTaskTrcLoadFile.step) {
        case 0:
            if (mTaskTrcLoadFile.opened) {
                mpDriver->CloseFile(mTaskTrcLoadFile.file);
                mTaskTrcLoadFile.opened = 0;
            }
            if (mTaskTrcLoadFile.result == 14) {
                mTaskMsg.AskNamed(22, mTaskTrcLoadFile.card.slot, 37, mTaskTrcLoadFile.id,
                    mTaskTrcLoadFile.info.Label(), mTaskTrcLoadFile.info.text28);
                mUserMsg = UserMessage_None;
            } else {
                mTaskMsg.AskSlot(25, mTaskTrcLoadFile.card.slot, 5, mTaskTrcLoadFile.id);
                mUserMsg = UserMessage_None;
            }
            mTaskTrcLoadFile.step = 113;
            break;
        case 113:
            if (mUserMsg) {
                int choice;
                if (mTaskTrcLoadFile.result == 14)
                    choice = Choice(37, mTaskTrcLoadFile.id);
                else
                    choice = Choice(5, mTaskTrcLoadFile.id);
                switch (choice) {
                case 1:
                    mTaskTrcLoadFile.Next(99);
                    break;
                case 32:
                    mTaskTrcLoadFile.Next(85);
                    break;
                case 4:
                    mTaskTrcLoadFile.result = 20;
                    mTaskTrcLoadFile.Next(121);
                    break;
                }
            }
            break;
        }
        break;
    case 85:
        if (CheckCard(mTaskTrcLoadFile.card) == 3) {
            mTaskTrcLoadFile.Next(116);
            return;
        }
        switch (mTaskTrcLoadFile.step) {
        case 0:
            mTaskMsg.Ask(28, 36, 6);
            mUserMsg = UserMessage_None;
            mTaskTrcLoadFile.step = 86;
            break;
        case 86:
            if (mUserMsg) {
                switch (Choice(36, mTaskTrcLoadFile.id)) {
                case 32:
                    mTaskTrcLoadFile.Next(87);
                    break;
                case 4:
                    mTaskTrcLoadFile.result = 20;
                    mTaskTrcLoadFile.Next(121);
                    break;
                }
            }
            break;
        }
        break;
    case 87:
        mTaskMsg.AskSlot(29, mTaskTrcLoadFile.card.slot, 0, mTaskTrcLoadFile.id);
        mMsgTimer.Start();
        mTaskTrcLoadFile.driverResult = mpDriver->DeleteFile(mTaskTrcLoadFile.card,
            &mTaskTrcLoadFile.info);
        switch (mTaskTrcLoadFile.driverResult) {
        case 0:
            mTaskTrcLoadFile.result = 21;
            mTaskTrcLoadFile.Next(121);
            break;
        case 5:
            mTaskTrcLoadFile.result = 5;
            mTaskTrcLoadFile.Next(114);
            break;
        default:
            mTaskTrcLoadFile.result = 1;
            mTaskTrcLoadFile.Next(114);
            break;
        }
        break;
    case 114:
        if (CheckCard(mTaskTrcLoadFile.card) == 3) {
            mTaskTrcLoadFile.Next(116);
            return;
        }
        switch (mTaskTrcLoadFile.step) {
        case 0:
            if (mTaskTrcLoadFile.result == 5)
                mTaskMsg.AskSlot(14, mTaskTrcLoadFile.card.slot, 5, mTaskTrcLoadFile.id);
            else
                mTaskMsg.AskSlot(30, mTaskTrcLoadFile.card.slot, 5, 6);
            mUserMsg = UserMessage_None;
            mTaskTrcLoadFile.step = 115;
            break;
        case 115:
            if (mUserMsg) {
                if (Choice(5, mTaskTrcLoadFile.id) == 4) {
                    mTaskTrcLoadFile.result = 1;
                    mTaskTrcLoadFile.Next(121);
                } else
                    mTaskTrcLoadFile.Next(99);
            }
            break;
        }
        break;
    case 116:
        switch (mTaskTrcLoadFile.step) {
        case 0:
            mpDriver->Unmount(mTaskTrcLoadFile.card);
            mTaskTrcLoadFile.mounted = 0;
            mTaskTrcLoadFile.step = 103;
            mTaskTrcMount.Start(mTaskTrcLoadFile.card, mTaskTrcLoadFile.id);
            break;
        case 103:
            mTaskTrcLoadFile.Next(121);
            if (mTaskTrcMount.result == 0 || mTaskTrcMount.result == 3) {
                mTaskTrcLoadFile.mounted = 1;
                mTaskTrcLoadFile.result = 24;
            } else {
                mTaskTrcLoadFile.mounted = 0;
                mTaskTrcLoadFile.result = 20;
            }
            break;
        }
        break;
    case 121:
        if (mTaskTrcLoadFile.opened) {
            mTaskTrcLoadFile.opened = 0;
            if (mpDriver->CloseFile(mTaskTrcLoadFile.file))
                mTaskTrcLoadFile.Next(112);
        }
        // Completion still runs when CloseFile changes the state above.
        if (mTaskTrcLoadFile.mounted) {
            mpDriver->Unmount(mTaskTrcLoadFile.card);
            mTaskTrcLoadFile.mounted = 0;
        }
        mTaskMsg.Set(4, mTaskTrcLoadFile.result);
        mTaskTrcLoadFile.End();
        break;
    }
}

void GCInterface::UpdateTaskTrcSaveFile() {
    if (!mMsgTimer.Ready())
        return;
    switch ((TrcState)mTaskTrcSaveFile.state) {
    case 0:
        mTaskTrcSaveFile.mounted = 0;
        mTaskTrcSaveFile.Next(99);
        // Fall through to mount.
    case 99:
        switch (mTaskTrcSaveFile.step) {
        case 0:
            mTaskTrcSaveFile.result = 27;
            if (mTaskTrcSaveFile.mounted) {
                mpDriver->Unmount(mTaskTrcSaveFile.card);
                mTaskTrcSaveFile.mounted = 0;
            }
            mTaskTrcSaveFile.step = 103;
            mTaskTrcMount.Start(mTaskTrcSaveFile.card, mTaskTrcSaveFile.id);
            break;
        case 103:
            if (mTaskTrcMount.result == 0 || mTaskTrcMount.result == 3) {
                mTaskTrcSaveFile.mounted = 1;
                mTaskTrcSaveFile.Next(24);
            } else {
                mTaskTrcSaveFile.mounted = 0;
                mTaskTrcSaveFile.result = mTaskTrcMount.result;
                mTaskTrcSaveFile.Next(121);
            }
            break;
        }
        break;
    case 24:
        switch (mTaskTrcSaveFile.step) {
        case 0:
            mTaskTrcSaveFile.step = 25;
            mTaskTrcCheckSpace.Start(mTaskTrcSaveFile.card, mTaskTrcSaveFile.info,
                mTaskTrcSaveFile.id, false);
            break;
        case 25:
            mTaskTrcSaveFile.result = mTaskTrcCheckSpace.result;
            switch (mTaskTrcCheckSpace.choice) {
            case 4:
                mTaskTrcSaveFile.result = 20;
                mTaskTrcSaveFile.Next(121);
                break;
            case 1:
                mTaskTrcSaveFile.Next(99);
                break;
            case 0:
                if (mTaskTrcCheckSpace.result == 3)
                    mTaskTrcSaveFile.Next(116);
                else if (mTaskTrcCheckSpace.exists)
                    mTaskTrcSaveFile.Next(60);
                else
                    mTaskTrcSaveFile.Next(108);
                break;
            default:
                mTaskTrcSaveFile.result = 1;
                mTaskTrcSaveFile.Next(121);
                break;
            }
            break;
        }
        break;
    case 60:
        if (CheckCard(mTaskTrcSaveFile.card) == 3) {
            mTaskTrcSaveFile.Next(116);
            return;
        }
        switch (mTaskTrcSaveFile.step) {
        case 0:
            mTaskMsg.AskReplace(18, mTaskTrcSaveFile.card.slot, 12, mTaskTrcSaveFile.id,
                mTaskTrcSaveFile.info.Label(), mTaskTrcSaveFile.info.text24,
                mTaskTrcSaveFile.info.text28);
            mUserMsg = UserMessage_None;
            mTaskTrcSaveFile.step = 61;
            break;
        case 61:
            if (mUserMsg) {
                switch (Choice(12, mTaskTrcSaveFile.id)) {
                case 8:
                    mTaskTrcSaveFile.Next(108);
                    break;
                case 4:
                    mTaskTrcSaveFile.result = 20;
                    mTaskTrcSaveFile.Next(121);
                    break;
                }
            }
            break;
        }
        break;
    case 108:
        if (CheckCard(mTaskTrcSaveFile.card) == 3) {
            mTaskTrcSaveFile.Next(116);
            return;
        }
        switch (mTaskTrcSaveFile.step) {
        case 0:
            mTaskMsg.AskSlot(19, mTaskTrcSaveFile.card.slot, 512, mTaskTrcSaveFile.id);
            mUserMsg = UserMessage_None;
            mTaskTrcSaveFile.step = 95;
            break;
        case 95:
            if (mUserMsg) {
                mTaskTrcSaveFile.Next(79);
            }
            break;
        }
        break;
    case 79:
        switch (mTaskTrcSaveFile.step) {
        case 0:
            mTaskMsg.AskSlot(20, mTaskTrcSaveFile.card.slot, 0, mTaskTrcSaveFile.id);
            mMsgTimer.Start();
            mTaskTrcSaveFile.step = 79;
            break;
        case 79:
            if (mTaskTrcStartGame.info.useTemporary)
                mTaskTrcSaveFile.info.name = mTaskTrcStartGame.info.temporaryName;
            mTaskTrcSaveFile.driverResult = mpDriver->OpenFile(mTaskTrcSaveFile.card,
                &mTaskTrcSaveFile.info, (FileOpenMode)512, &mTaskTrcSaveFile.handle);
            if (!mTaskTrcSaveFile.driverResult) {
                mTaskTrcSaveFile.opened = 1;
                mTaskTrcSaveFile.result = 0;
                mTaskMsg.Set(13, 0);
                mTaskMsg.details.file = mTaskTrcSaveFile.handle;
                mTaskMsg.details.fileName = mTaskTrcSaveFile.info.name;
                mTaskTrcSaveFile.Next(66);
            } else {
                if (mTaskTrcSaveFile.driverResult == 5)
                    mTaskTrcSaveFile.result = 5;
                else
                    mTaskTrcSaveFile.result = 1;
                if (mTaskTrcStartGame.info.useTemporary) {
                    mTaskTrcSaveFile.info.name = mTaskTrcStartGame.info.temporaryName;
                    mpDriver->DeleteFile(mTaskTrcSaveFile.card, &mTaskTrcSaveFile.info);
                }
                mTaskTrcSaveFile.Next(121);
            }
            break;
        }
        break;
    case 66:
        switch (mTaskTrcSaveFile.step) {
        case 0:
            mTaskMsg.Send(27);
            mTaskTrcSaveFile.step = 67;
            mWriteFailed = 0;
            mUserMsg = UserMessage_None;
            break;
        case 67:
            if (mWriteFailed)
                mTaskTrcSaveFile.result = 1;
            else if (mUserMsg == 1)
                mTaskTrcSaveFile.result = 0;
            else
                return;
            mTaskTrcSaveFile.Next(121);
            break;
        }
        break;
    case 69:
        if (CheckCard(mTaskTrcSaveFile.card) == 3) {
            mTaskTrcSaveFile.Next(116);
            return;
        }
        switch (mTaskTrcSaveFile.step) {
        case 0:
            if (mTaskTrcSaveFile.driverResult == 5) {
                mTaskTrcSaveFile.result = 5;
                mTaskMsg.AskSlot(14, mTaskTrcSaveFile.card.slot, 5, mTaskTrcSaveFile.id);
            } else {
                mTaskMsg.AskSlot(21, mTaskTrcSaveFile.card.slot, 5, mTaskTrcSaveFile.id);
            }
            mUserMsg = UserMessage_None;
            mTaskTrcSaveFile.step = 70;
            break;
        case 70:
            if (mUserMsg) {
                mTaskTrcSaveFile.choice = Choice(5, mTaskTrcSaveFile.id);
                if (mTaskTrcSaveFile.choice == 4)
                    mTaskTrcSaveFile.Next(122);
                else
                    mTaskTrcSaveFile.Next(99);
            }
            break;
        }
        break;
    case 116:
        switch (mTaskTrcSaveFile.step) {
        case 0:
            mpDriver->Unmount(mTaskTrcSaveFile.card);
            mTaskTrcSaveFile.mounted = 0;
            mTaskTrcSaveFile.step = 103;
            mTaskTrcMount.Start(mTaskTrcSaveFile.card, mTaskTrcSaveFile.id);
            break;
        case 103:
            mTaskTrcSaveFile.Next(121);
            if (mTaskTrcMount.result == 0 || mTaskTrcMount.result == 3) {
                mTaskTrcSaveFile.mounted = 1;
                mTaskTrcSaveFile.result = 24;
            } else {
                mTaskTrcSaveFile.mounted = 0;
                mTaskTrcSaveFile.result = 20;
            }
            break;
        }
        break;
    case 121:
        if (mTaskTrcSaveFile.opened) {
            mpDriver->CloseFile(mTaskTrcSaveFile.handle);
            mTaskTrcSaveFile.opened = 0;
        }
        switch (mTaskTrcSaveFile.result) {
        case 0:
            if (mTaskTrcStartGame.info.useTemporary) {
                mTaskTrcSaveFile.info.name = mTaskTrcSaveFile.originalName;
                mpDriver->DeleteFile(mTaskTrcSaveFile.card, &mTaskTrcSaveFile.info);
                mTaskTrcSaveFile.info.name = mTaskTrcStartGame.info.temporaryName;
                mpDriver->RenameFile(mTaskTrcSaveFile.card, &mTaskTrcSaveFile.info,
                    mTaskTrcSaveFile.originalName);
            }
            mTaskTrcSaveFile.Next(122);
            break;
        case 20:
        case 24:
            mTaskTrcSaveFile.Next(122);
            break;
        case 1:
        case 5:
        case 10:
        default:
            mTaskTrcSaveFile.Next(69);
            break;
        }
        break;
    case 122:
        if (mTaskTrcSaveFile.mounted) {
            mpDriver->Unmount(mTaskTrcSaveFile.card);
            mTaskTrcSaveFile.mounted = 0;
        }
        mTaskMsg.Set(5, mTaskTrcSaveFile.result);
        mTaskTrcSaveFile.End();
        break;
    }
}

void GCInterface::UpdateTaskTrcDeleteFile() {
    if (!mMsgTimer.Ready())
        return;
    switch ((TrcState)mTaskTrcDeleteFile.state) {
    case 0:
        mTaskTrcDeleteFile.mounted = 0;
        mTaskTrcDeleteFile.Next(99);
        // Fall through to mount.
    case 99:
        switch (mTaskTrcDeleteFile.step) {
        case 0:
            mTaskTrcDeleteFile.result = 27;
            if (mTaskTrcDeleteFile.mounted) {
                mpDriver->Unmount(mTaskTrcDeleteFile.card);
                mTaskTrcDeleteFile.mounted = 0;
            }
            mTaskTrcDeleteFile.step = 103;
            mTaskTrcMount.Start(mTaskTrcDeleteFile.card, 5);
            break;
        case 103:
            switch (mTaskTrcMount.result) {
            case 0:
                mTaskTrcDeleteFile.mounted = 1;
                mTaskTrcDeleteFile.Next(85);
                break;
            case 3:
                mTaskTrcDeleteFile.mounted = 1;
                mTaskTrcDeleteFile.Next(116);
                break;
            default:
                mTaskTrcDeleteFile.mounted = 0;
                mTaskTrcDeleteFile.result = mTaskTrcMount.result;
                mTaskTrcDeleteFile.Next(122);
                break;
            }
            break;
        }
        break;
    case 85:
        if (CheckCard(mTaskTrcDeleteFile.card) == 3) {
            mTaskTrcDeleteFile.Next(116);
            return;
        }
        switch (mTaskTrcDeleteFile.step) {
        case 0:
            mTaskMsg.Ask(28, 36, mTaskTrcDeleteFile.id);
            mUserMsg = UserMessage_None;
            mTaskTrcDeleteFile.step = 86;
            break;
        case 86:
            if (mUserMsg) {
                mTaskTrcDeleteFile.choice = Choice(36, mTaskTrcDeleteFile.id);
                switch (mTaskTrcDeleteFile.choice) {
                case 32:
                    mTaskTrcDeleteFile.Next(87);
                    break;
                case 4:
                    mTaskTrcDeleteFile.result = 20;
                    mTaskTrcDeleteFile.Next(121);
                    break;
                }
            }
            break;
        }
        break;
    case 87: {
        mTaskMsg.AskSlot(29, mTaskTrcDeleteFile.card.slot, 0, mTaskTrcDeleteFile.id);
        mMsgTimer.Start();
        int status = mpDriver->DeleteFile(mTaskTrcDeleteFile.card, &mTaskTrcDeleteFile.info);
        mTaskTrcDeleteFile.driverResult = status;
        switch (status) {
        case 3:
        case 4:
            mTaskTrcDeleteFile.result = 10;
            break;
        case 0:
            mTaskTrcDeleteFile.result = 0;
            break;
        case 5:
            mTaskTrcDeleteFile.result = 5;
            break;
        default:
            mTaskTrcDeleteFile.result = 1;
            break;
        }
        mTaskTrcDeleteFile.Next(121);
        break;
    }
    case 121:
        mTaskTrcDeleteFile.Next(122);
        switch (mTaskTrcDeleteFile.result) {
        case 0:
        case 20:
        case 24:
            break;
        case 1:
        case 5:
        case 10:
        default:
            mTaskTrcDeleteFile.Next(114);
            break;
        }
        break;
    case 114:
        if (CheckCard(mTaskTrcDeleteFile.card) == 3) {
            mTaskTrcDeleteFile.Next(116);
            return;
        }
        switch (mTaskTrcDeleteFile.step) {
        case 0:
            if (mTaskTrcDeleteFile.result == 5)
                mTaskMsg.AskSlot(14, mTaskTrcDeleteFile.card.slot, 5, 5);
            else
                mTaskMsg.AskSlot(30, mTaskTrcDeleteFile.card.slot, 5, mTaskTrcDeleteFile.id);
            mUserMsg = UserMessage_None;
            mTaskTrcDeleteFile.step = 115;
            break;
        case 115:
            if (mUserMsg) {
                mTaskTrcDeleteFile.choice = Choice(5, mTaskTrcDeleteFile.id);
                if (mTaskTrcDeleteFile.choice == 4) {
                    mTaskTrcDeleteFile.result = 20;
                    mTaskTrcDeleteFile.Next(122);
                } else {
                    mTaskTrcDeleteFile.Next(99);
                }
            }
            break;
        }
        break;
    case 116:
        switch (mTaskTrcDeleteFile.step) {
        case 0:
            mpDriver->Unmount(mTaskTrcDeleteFile.card);
            mTaskTrcDeleteFile.mounted = 0;
            mTaskTrcDeleteFile.step = 103;
            mTaskTrcMount.Start(mTaskTrcDeleteFile.card, mTaskTrcDeleteFile.id);
            break;
        case 103:
            mTaskTrcDeleteFile.Next(121);
            if (mTaskTrcMount.result == 0 || mTaskTrcMount.result == 3) {
                mTaskTrcDeleteFile.mounted = 1;
                mTaskTrcDeleteFile.result = 24;
            } else {
                mTaskTrcDeleteFile.mounted = 0;
                mTaskTrcDeleteFile.result = 20;
            }
            break;
        }
        break;
    case 122:
        if (mTaskTrcDeleteFile.mounted) {
            mpDriver->Unmount(mTaskTrcDeleteFile.card);
            mTaskTrcDeleteFile.mounted = 0;
        }
        mTaskMsg.Set(6, mTaskTrcDeleteFile.result);
        mTaskTrcDeleteFile.End();
        break;
    }
}

void GCInterface::UpdateTaskTrcListFiles() {
    if (!mMsgTimer.Ready())
        return;
    GCMessage *found;
    switch ((TrcState)mTaskTrcListFiles.state) {
    case 0:
        mTaskTrcListFiles.mounted = 0;
        mTaskTrcListFiles.result = 27;
        mTaskTrcListFiles.Next(99);
        // Fall through to mount.
    case 99:
        switch (mTaskTrcListFiles.step) {
        case 0:
            mTaskTrcListFiles.step = 103;
            mTaskTrcMount.Start(mTaskTrcListFiles.card, 7);
            break;
        case 103:
            if (mTaskTrcMount.result == 0) {
                mTaskTrcListFiles.mounted = 1;
                mTaskTrcListFiles.result = mTaskTrcMount.result;
                mTaskTrcListFiles.Next(12);
            } else {
                mTaskTrcListFiles.result = mTaskTrcMount.result;
                mTaskTrcListFiles.Next(121);
            }
            break;
        }
        break;
    case 12:
        switch (mTaskTrcListFiles.step) {
        case 0:
            found = Find(mTaskTrcListFiles.card, mTaskTrcListFiles.info.name, true);
            if (found->result == 11) {
                mTaskTrcListFiles.result = 11;
                mTaskTrcListFiles.Next(121);
            } else {
                mTaskMsg = *found;
                mTaskTrcListFiles.step = 11;
            }
            break;
        case 11:
            found = Find(mTaskTrcListFiles.card, mTaskTrcListFiles.info.name, false);
            if (found->result == 11)
                mTaskTrcListFiles.Next(121);
            else
                mTaskMsg = *found;
            break;
        }
        break;
    case 121:
        if (mTaskTrcListFiles.mounted) {
            mpDriver->Unmount(mTaskTrcListFiles.card);
            mTaskTrcListFiles.mounted = 0;
        }
        mTaskMsg.Set(7, mTaskTrcListFiles.result);
        mTaskTrcListFiles.manager->EndTask(&mTaskTrcListFiles);
        break;
    }
}

void GCInterface::UpdateTaskTrcMountCard() {
    switch ((TrcState)mTaskTrcMount.state) {
    case 0:
        mTaskTrcMount.Next(99);
        break;
    case 99:
        if (mTaskTrcMount.mounted) {
            mpDriver->Unmount(mTaskTrcMount.card);
            mTaskTrcMount.mounted = 0;
        }
        mTaskTrcMount.Next(100);
        mTaskTrcMountOperation.Start(mTaskTrcMount.card, mTaskTrcMount.parentID);
        break;
    case 100:
        mTaskTrcMount.mounted = mTaskTrcMountOperation.mounted;
        mTaskTrcMount.keepMounted = mTaskTrcMountOperation.success;
        mTaskTrcMount.choice = mTaskTrcMountOperation.choice;
        mTaskTrcMount.card = mTaskTrcMountOperation.card;
        if (CheckCard(mTaskTrcMount.card) == 3)
            mTaskTrcMount.removed = 1;
        switch (mTaskTrcMount.choice) {
        case 1:
            mTaskTrcMount.Next(99);
            break;
        case 2:
            mTaskMsg.Ask(26, 68, mTaskTrcMount.parentID);
            mTaskTrcMount.Next(63);
            mUserMsg = UserMessage_None;
            break;
        case 4:
            mTaskTrcMount.Next(121);
            break;
        default:
            mTaskTrcMount.Next(101);
            break;
        }
        break;
    case 63:
        if (!mUserMsg) {
            if (CheckCard(mTaskTrcMount.card) == 3) {
                mTaskTrcMount.result = 3;
                mTaskTrcMount.Next(116);
            }
            return;
        }
        mTaskTrcMount.choice = Choice(68, mTaskTrcMount.parentID);
        if (mTaskTrcMount.choice == 64) {
            mTaskMsg.AskSlot(27, mTaskTrcMount.card.slot, 0, mTaskTrcMount.parentID);
            mMsgTimer.Start();
            mTaskTrcMount.formatResult = mpDriver->FormatCard(mTaskTrcMount.card);
            mTaskTrcMount.Next(59);
        } else {
            mTaskTrcMount.Next(121);
        }
        break;
    case 59:
        if (!mMsgTimer.Ready())
            return;
        mMsgTimer.active = 0;
        switch (mTaskTrcMount.formatResult) {
        case 0:
            mTaskTrcMount.choice = 0;
            mTaskTrcMount.keepMounted = 1;
            mTaskTrcMount.Next(121);
            break;
        case 3:
            mTaskTrcMount.Next(116);
            break;
        case 5:
        default:
            mTaskMsg.AskSlot(14, mTaskTrcMount.card.slot, 5, mTaskTrcMount.parentID);
            mTaskTrcMount.Next(104);
            mUserMsg = UserMessage_None;
            break;
        }
        break;
    case 104:
        if (!mUserMsg) {
            if (CheckCard(mTaskTrcMount.card) == 3)
                mTaskTrcMount.Next(99);
            return;
        }
        mTaskTrcMount.choice = Choice(5, mTaskTrcMount.parentID);
        mTaskTrcMount.Next(101);
        break;
    case 101:
        if (mTaskTrcMount.choice == 1)
            mTaskTrcMount.Next(99);
        else
            mTaskTrcMount.Next(121);
        break;
    case 116:
        mTaskTrcMount.result = 1;
        mTaskMsg.AskSlot(35, mTaskTrcMount.card.slot, 512, mTaskTrcMount.id);
        mTaskTrcMount.Next(117);
        mUserMsg = UserMessage_None;
        break;
    case 117:
        if (mUserMsg)
            mTaskTrcMount.Next(99);
        break;
    case 121:
        if (mTaskTrcMount.mounted && !mTaskTrcMount.keepMounted) {
            mpDriver->Unmount(mTaskTrcMount.card);
            mTaskTrcMount.mounted = 0;
        }
        switch (mTaskTrcMount.choice) {
        case 0:
            if (mTaskTrcMount.removed)
                mTaskTrcMount.result = 3;
            else
                mTaskTrcMount.result = 0;
            break;
        case 4:
            mTaskTrcMount.result = 20;
            break;
        default:
            if (!mTaskTrcMountOperation.foundCard) {
                if (mTaskTrcMountOperation.wrongDevice)
                    mTaskTrcMount.result = 6;
                else
                    mTaskTrcMount.result = 2;
            } else if (mTaskTrcMountOperation.ioError) {
                mTaskTrcMount.result = 5;
            } else if (!mTaskTrcMount.keepMounted) {
                mTaskTrcMount.result = 4;
            } else {
                mTaskTrcMount.result = 1;
            }
            break;
        }
        mTaskTrcMount.End();
        break;
    }
}

void GCInterface::UpdateTaskTrcMountCardOperation() {
    switch ((TrcState)mTaskTrcMountOperation.state) {
    case 0: {
        unsigned short first = mTaskTrcMountOperation.card.slot;
        unsigned short last = mTaskTrcMountOperation.card.slot;
        if (mTaskTrcMountOperation.parentID == 1 && mTaskTrcStartGame.info.scanBoth) {
            first = 0;
            last = 1;
        }
        for (int retry = 0; retry < 5 && !mTaskTrcMountOperation.foundCard; retry++) {
            CardID card;
            for (card.slot = first; card.slot <= last
                && !mTaskTrcMountOperation.foundCard; card.slot++) {
                switch (mpDriver->CardExists(card)) {
                case 0:
                    mTaskTrcMountOperation.foundCard = 1;
                    mTaskTrcMountOperation.card.slot = card.slot;
                    break;
                case 2:
                    mTaskTrcMountOperation.wrongDevice = 1;
                    mTaskTrcMountOperation.card.slot = card.slot;
                    break;
                }
            }
        }
        if (mTaskTrcMountOperation.wrongDevice) {
            mTaskTrcMountOperation.driverResult = 2;
            mTaskMsg.AskSlot(12, mTaskTrcMountOperation.card.slot, 5,
                mTaskTrcMountOperation.parentID);
            mTaskTrcMountOperation.Next(105);
            mUserMsg = UserMessage_None;
        } else if (mTaskTrcMountOperation.foundCard) {
            mTaskTrcMountOperation.Next(99);
        } else {
            mTaskTrcMountOperation.driverResult = 3;
            mTaskMsg.AskSlot(11, mTaskTrcMountOperation.card.slot, 5,
                mTaskTrcMountOperation.parentID);
            mTaskTrcMountOperation.Next(105);
            mUserMsg = UserMessage_None;
        }
        break;
    }
    case 105:
        if (!mUserMsg) {
            if (mTaskTrcMountOperation.driverResult == 2
                && mpDriver->CardExists(mTaskTrcMountOperation.card) == 3) {
                mTaskTrcMountOperation.choice = 1;
                mTaskTrcMountOperation.Next(121);
            }
        } else {
            mTaskTrcMountOperation.choice = Choice(5, mTaskTrcMountOperation.parentID);
            mTaskTrcMountOperation.Next(121);
        }
        break;
    case 99:
        mTaskTrcMountOperation.driverResult = mpDriver->Mount(mTaskTrcMountOperation.card);
        mUserMsg = UserMessage_None;
        switch (mTaskTrcMountOperation.driverResult) {
        case 5:
        case 16:
            mTaskTrcMountOperation.ioError = 1;
            mTaskMsg.AskSlot(14, mTaskTrcMountOperation.card.slot, 5, 5);
            mTaskTrcMountOperation.Next(106);
            break;
        case 2:
            mTaskTrcMountOperation.wrongDevice = 1;
            mTaskMsg.AskSlot(12, mTaskTrcMountOperation.card.slot, 5, 5);
            mTaskTrcMountOperation.Next(106);
            break;
        case 6:
        case 13:
            mTaskTrcMountOperation.mounted = 1;
            mTaskMsg.AskSlot(13, mTaskTrcMountOperation.card.slot, 7, 5);
            mTaskTrcMountOperation.Next(106);
            break;
        case 3:
            mTaskTrcMountOperation.foundCard = 0;
            mTaskTrcMountOperation.choice = 1;
            mTaskTrcMountOperation.Next(121);
            break;
        default:
            mTaskTrcMountOperation.mounted = 1;
            mTaskTrcMountOperation.choice = 0;
            mTaskTrcMountOperation.success = 1;
            mTaskTrcMountOperation.Next(121);
            break;
        }
        break;
    case 106:
        if (!mUserMsg) {
            if (mpDriver->CardExists(mTaskTrcMountOperation.card) == 3) {
                mTaskTrcMountOperation.choice = 1;
                mTaskTrcMountOperation.Next(121);
            }
            return;
        }
        switch (mTaskTrcMountOperation.driverResult) {
        case 2:
        case 5:
        case 16:
            mTaskTrcMountOperation.choice = Choice(5, mTaskTrcMountOperation.parentID);
            break;
        case 6:
        case 13:
            mTaskTrcMountOperation.choice = Choice(7, mTaskTrcMountOperation.parentID);
            break;
        }
        mTaskTrcMountOperation.Next(121);
        // The user's answer completes the task in the same update.
    case 121:
        mTaskTrcMountOperation.End();
        break;
    }
}

void GCInterface::UpdateTaskTrcCheckSpace() {
    switch ((TrcState)mTaskTrcCheckSpace.state) {
    case 0:
        mTaskTrcCheckSpace.choice = 0;
        if (mTaskTrcCheckSpace.parentID == 1) {
            mTaskTrcCheckSpace.totalBlocks = mTaskTrcStartGame.info.requiredBlocks;
            mTaskTrcCheckSpace.totalFiles = mTaskTrcStartGame.info.requiredFiles;
        } else {
            mTaskTrcCheckSpace.totalBlocks = mpDriver->GetFileBlocks(mTaskTrcCheckSpace.card,
                &mTaskTrcCheckSpace.info, 0);
            mTaskTrcCheckSpace.totalFiles = 1;
        }
        mTaskTrcCheckSpace.neededBlocks = mTaskTrcCheckSpace.totalBlocks;
        mTaskTrcCheckSpace.neededFiles = mTaskTrcCheckSpace.totalFiles;
        if (mTaskTrcStartGame.info.useTemporary) {
            mTaskTrcCheckSpace.temporaryBlocks = mTaskTrcStartGame.info.temporaryBlocks;
            mTaskTrcCheckSpace.temporaryFiles = 1;
            mTaskTrcCheckSpace.Next(92);
        } else {
            mTaskTrcCheckSpace.Next(18);
        }
        break;
    case 92: {
        const char *name = mTaskTrcCheckSpace.info.name;
        mTaskTrcCheckSpace.info.name = mTaskTrcStartGame.info.temporaryName;
        mpDriver->DeleteFile(mTaskTrcCheckSpace.card, &mTaskTrcCheckSpace.info);
        mTaskTrcCheckSpace.info.name = name;
        mTaskTrcCheckSpace.Next(18);
        // Fall through to query the newly available space.
    }
    case 18:
        if (mpDriver->GetFreeCardSpace(mTaskTrcCheckSpace.card,
            (int *)&mTaskTrcCheckSpace.freeBlocks, (int *)&mTaskTrcCheckSpace.freeFiles)) {
            mTaskTrcCheckSpace.choice = 1;
            mTaskTrcCheckSpace.Next(121);
            return;
        }
        mTaskTrcCheckSpace.Next(10);
        // Fall through to the first matching file.
    case 10:
        mTaskTrcCheckSpace.choice = 128;
        mTaskTrcCheckSpace.found = Find(mTaskTrcCheckSpace.card, mTaskTrcCheckSpace.info.name,
            true);
        if (mTaskTrcCheckSpace.found->result == 11)
            mTaskTrcCheckSpace.Next(24);
        else
            mTaskTrcCheckSpace.Next(13);
        break;
    case 13:
        if (strcmp(mTaskTrcCheckSpace.found->details.found.name, mTaskTrcCheckSpace.info.name) == 0)
            mTaskTrcCheckSpace.exists = 1;
        if (mTaskTrcCheckSpace.enable) {
            mTaskMsg.id = 23;
            mTaskMsg.details = mTaskTrcCheckSpace.found->details;
            mUserMsg = UserMessage_None;
            mTaskTrcCheckSpace.Next(5);
        } else if (mTaskTrcCheckSpace.exists) {
            mTaskTrcCheckSpace.Next(109);
        }
        break;
    case 5:
        if (mUserMsg) {
            mTaskTrcCheckSpace.choice = Choice(384, mTaskTrcCheckSpace.parentID);
            if (mTaskTrcCheckSpace.choice == 128)
                mTaskTrcCheckSpace.Next(109);
            else
                mTaskTrcCheckSpace.Next(11);
        }
        break;
    case 109: {
        unsigned int sector = mpDriver->GetSectorSize(mTaskTrcCheckSpace.card);
        mTaskTrcCheckSpace.reclaimedBlocks += (mTaskTrcCheckSpace.found->details.found.length + sector - 1) / sector;
        mTaskTrcCheckSpace.reclaimedFiles++;
        mTaskTrcCheckSpace.Next(11);
        break;
    }
    case 11:
        mTaskTrcCheckSpace.found = Find(mTaskTrcCheckSpace.card, mTaskTrcCheckSpace.info.name,
            false);
        if (mTaskTrcCheckSpace.found->result == 11)
            mTaskTrcCheckSpace.Next(24);
        else
            mTaskTrcCheckSpace.Next(13);
        break;
    case 24: {
        mTaskTrcCheckSpace.choice = 0;
        if (mTaskTrcCheckSpace.reclaimedBlocks >= mTaskTrcCheckSpace.neededBlocks)
            mTaskTrcCheckSpace.neededBlocks = 0;
        else
            mTaskTrcCheckSpace.neededBlocks -= mTaskTrcCheckSpace.reclaimedBlocks;
        if (mTaskTrcCheckSpace.reclaimedFiles >= mTaskTrcCheckSpace.neededFiles)
            mTaskTrcCheckSpace.neededFiles = 0;
        else
            mTaskTrcCheckSpace.neededFiles -= mTaskTrcCheckSpace.reclaimedFiles;
        if (CheckCard(mTaskTrcCheckSpace.card) == 3) {
            mTaskTrcCheckSpace.result = 3;
            mTaskTrcCheckSpace.Next(121);
        }
        // The retail code continues the capacity calculation after the card check.
        bool full = false;
        if (mTaskTrcCheckSpace.freeBlocks < mTaskTrcCheckSpace.neededBlocks
            || mTaskTrcCheckSpace.freeFiles < mTaskTrcCheckSpace.neededFiles) {
            full = true;
        } else if (mTaskTrcStartGame.info.useTemporary) {
            mTaskTrcCheckSpace.freeBlocks -= mTaskTrcCheckSpace.neededBlocks;
            mTaskTrcCheckSpace.freeFiles -= mTaskTrcCheckSpace.neededFiles;
            if (mTaskTrcCheckSpace.freeBlocks < mTaskTrcCheckSpace.temporaryBlocks
                || mTaskTrcCheckSpace.freeFiles < mTaskTrcCheckSpace.temporaryFiles)
                full = true;
        }
        if (full) {
            if (mTaskTrcCheckSpace.info.unknown2c)
                mTaskMsg.AskLabel(17, mTaskTrcCheckSpace.card.slot, 21,
                    mTaskTrcCheckSpace.parentID, mTaskTrcCheckSpace.info.Label());
            else if (mTaskTrcStartGame.info.useTemporary)
                mTaskMsg.AskTemporarySpace(16, mTaskTrcCheckSpace.card.slot, 21,
                    mTaskTrcCheckSpace.info.Label(), mTaskTrcCheckSpace.totalFiles,
                    mTaskTrcCheckSpace.totalBlocks, mTaskTrcCheckSpace.info.text24,
                    mTaskTrcCheckSpace.temporaryFiles, mTaskTrcCheckSpace.temporaryBlocks,
                    mTaskTrcCheckSpace.parentID);
            else
                mTaskMsg.AskSpace(15, mTaskTrcCheckSpace.card.slot, 21,
                    mTaskTrcCheckSpace.info.Label(), mTaskTrcCheckSpace.totalFiles,
                    mTaskTrcCheckSpace.totalBlocks, mTaskTrcCheckSpace.parentID);
            mUserMsg = UserMessage_None;
            mTaskTrcCheckSpace.Next(28);
        } else {
            mTaskTrcCheckSpace.result = 0;
            mTaskTrcCheckSpace.Next(121);
        }
        break;
    }
    case 28:
        if (!mUserMsg) {
            if (CheckCard(mTaskTrcCheckSpace.card) == 3) {
                mTaskTrcCheckSpace.result = 3;
                mTaskTrcCheckSpace.Next(121);
            }
            return;
        }
        mTaskTrcCheckSpace.choice = Choice(21, mTaskTrcCheckSpace.parentID);
        mTaskTrcCheckSpace.Next(121);
        // Fall through to completion.
    case 121:
        switch (mTaskTrcCheckSpace.choice) {
        case 0:
            break;
        case 4:
            mTaskTrcCheckSpace.result = 9;
            break;
        case 16:
            mTaskTrcCheckSpace.result = 26;
            break;
        default:
            mTaskTrcCheckSpace.result = 1;
            break;
        }
        mTaskTrcCheckSpace.End();
        break;
    }
}
} // namespace Realmc
