// AI-assisted reconstruction; preserve the original mixed-width/count behavior.
#include "RealmcLocale.h"
#include "RealmcDriver.h"
extern "C" void MUTEX_lock(void *);
extern "C" void MUTEX_unlock(void *);
extern "C" void MEM_clear(void *, unsigned int);
extern "C" void *memcpy(void *, const void *, unsigned int);
namespace Realmc {
extern wchar_t sCardName[];
class GCInterface {
public:
    static unsigned char mMutex[28];
    static Locale *mpLocale;
    wchar_t *GetCardName(const CardID &);
    static wchar_t *GetCardName(const CardID &, wchar_t *, int);
};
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
}
