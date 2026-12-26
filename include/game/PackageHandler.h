// AI-assisted reconstruction from GR8E69. See docs/Frontend.md. The header name follows the source file's.
#ifndef GAME_PACKAGE_HANDLER_H
#define GAME_PACKAGE_HANDLER_H
#include "FEHash.h"

class FEObject;
class FEGroup;
class FEPackage;
class FEWideString;
class PackageHandler {
  public:
    virtual ~PackageHandler();
    virtual int Init(const char *);
    virtual void HandleTick();
    virtual int HandleEvent(unsigned int, FEObject *, unsigned long) = 0;
    virtual int HandleSoundEvent(unsigned int, FEObject *);
    int SetScript(FEPackage *, const char *, const char *);
    int SetScript(FEPackage *, unsigned long, const char *);
    int GetCurrentLanguage();
    int SetObjectListIndex(char *, unsigned int);
    int SetNextObjectListIndex(char *);
    int SetPrevObjectListIndex(char *);
    int GetObjectListIndex(char *);
    void SetProfileNameOnScreen(int);
    void Set2ProfileNamesOnScreen();
    int SetGroupString(FEGroup *, const char *, char *);
    int SetGroupString(unsigned int, unsigned int, FEWideString *);
    int SetGroupString(unsigned int, unsigned int, const char *);
    int SetGroupShowOnly(FEGroup *, unsigned long);
    int SetGroupShowOnly(FEGroup *, const char *);
    int SetGroupShowOnly(unsigned long, unsigned long);
    void QueueMessage(unsigned int);
    int HandleMovieEvent(unsigned int, FEObject *);
    int HandleCoopLevelStartEvent(unsigned int, FEObject *);
    int HandleFEngQueries(unsigned int, FEObject *);
    int HandleSaveGameEvent(unsigned int, FEObject *);
    class ShellManager *shell; // +0x00
    class FEngine *engine;     // +0x04
    FEPackage *package;        // +0x08
    char name[0x40];           // +0x0c
    void SetObjectString(FEPackage *, const char *, const char *);
    void SetObjectString(FEPackage *, const char *, FEWideString *);
    // The target PCUw overload takes 16-bit code units, as in CSaveGamePopup.
    void SetObjectString(FEPackage *, const char *, const unsigned short *) asm("SetObjectString__14PackageHandlerP9FEPackagePCcPCUw");
    void EnableButton(FEObject *);
    void DisableButton(FEObject *);
    void EnableButton(FEPackage *, const char *);
    void DisableButton(FEPackage *, const char *);
    void EnableButton(FEPackage *, unsigned long);
    void DisableButton(FEPackage *, unsigned long);
};
#endif
