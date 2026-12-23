// AI-assisted reconstruction; see docs/research/card-interface-lifecycle.md.
extern "C" void *memset(void *, int, unsigned int);
extern "C" char *strcpy(char *, const char *);
int WildCardCompare(char *, char *); // Private tasks.cpp dependency.
namespace Realmc {
struct CardID {
    unsigned short slot, type;
    CardID() : slot(0), type(0) {}
};
struct FindInfoStruct {
    CardID card;
    const char *name;
    unsigned int length, time;
    int index;
    unsigned int game;
    unsigned short company;
    void Clear();
    FindInfoStruct() { Clear(); }
};
class GCDriver {
public:
    int FindFirst(const CardID &, FindInfoStruct *);
    int FindNext();
};
struct FindResult {
    int id, result;
    unsigned char unknown08[0x40-8];
    const char *name;
    unsigned int length, time;
    unsigned short company;
    unsigned char game[4];
    unsigned char unknown52[0x70-0x52];
    int args[8];
    void *table;
    char filename[36];
    void Reset(int nextID) {
        id=nextID; result=0;
        args[0]=0;args[1]=0;args[2]=0;args[3]=0;
        args[4]=0;args[5]=0;args[6]=0;args[7]=0;
    }
    void Set(int nextID, int nextResult) {
        id=nextID;
        args[0]=0;args[1]=0;args[2]=0;args[3]=0;
        args[4]=0;args[5]=0;args[6]=0;args[7]=0;
        result=nextResult;
    }
};
class GCInterface {
public:
    static FindResult mFindResult;
    static GCDriver *mpDriver;
    static FindResult *Find(const CardID &,const char *,bool);
};
FindResult *GCInterface::Find(const CardID &card, const char *pattern, bool first) {
    mFindResult.Reset(0);
    memset(mFindResult.filename,0,sizeof(mFindResult.filename));
    mFindResult.Set(25,11);
    static FindInfoStruct findFileInfo;
    int result;
    if (first) {
        findFileInfo.name=0; findFileInfo.length=0;
        findFileInfo.time=0; findFileInfo.index=0;
        memset(&findFileInfo.game,0,4); memset(&findFileInfo.company,0,2);
        result=mpDriver->FindFirst(card,&findFileInfo);
    } else result=mpDriver->FindNext();
    bool found=false;
    while (!result && !found) {
        int match=WildCardCompare((char *)pattern,(char *)findFileInfo.name);
        if (!match) {
            found=true;
            mFindResult.result=match;
            mFindResult.length=findFileInfo.length;
            mFindResult.time=findFileInfo.time;
            mFindResult.company=findFileInfo.company;
            *(unsigned int *)mFindResult.game=findFileInfo.game;
            mFindResult.name=findFileInfo.name;
            strcpy(mFindResult.filename,findFileInfo.name);
        } else result=mpDriver->FindNext();
    }
    return &mFindResult;
}
}
