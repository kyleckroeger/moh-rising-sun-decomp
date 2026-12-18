// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#if defined(DECOMP_COMPARE)
#include "SoundManager.h"
#include "SoundEntryPool.h"

inline SoundEntryBank::~SoundEntryBank() {}
inline SoundEntryStream::~SoundEntryStream() {}
long long MathFunRandomI64(long long, long long);

int cSoundMan::GetSoundEntries(SoundEntryPool &pool, unsigned int crc) {
    pool.Clear();
    int added = 0;
    int weights[10], indices[10];
    int stream = -1;
    int percent = 100;
    int row = SearchForAlias(crc);
    int count = 0;
    int firstStream = -1;
    int status = -1;
    if (row != -1) {
        if (row > 0) {
            for (int i = row; i >= 0; i--) {
                if (aliases[i].crc != crc) {
                    row = i + 1;
                    break;
                }
                if (i == 0)
                    row = 0;
            }
        }
        // Keep the observed alias probe before the row bound. This expects a sentinel.
        while (aliases[row].crc == crc && row < rowCount && added < pool.capacity) {
            int group = GetMultSettings(aliases[row].row, stream, weights[count], percent);
            if (status == -1) {
                int pick = MathFunRandomI64(0, 100);
                status = -2;
                if (pick > percent)
                    return 0;
            }
            if (stream != -1 && firstStream == -1)
                firstStream = stream;
            int selected;
            if (group > 0) {
                // Like the original, this expects valid groups of at most ten rows.
                indices[0] = -1;
                while (row < rowCount &&
                       group == GetMultSettings(aliases[row].row, stream, weights[count], percent) &&
                       aliases[row].crc == crc) {
                    if (weights[count] != -1 && count < 10) {
                        indices[count] = row;
                        count++;
                    }
                    row++;
                }
                row--;
                if (indices[0] == -1)
                    selected = -1;
                else
                    selected = indices[SelectGroupEntry(weights, count)];
            } else {
                selected = row;
                if (weights[0] == -1)
                    selected = -1;
            }
            if (selected != -1) {
                SoundEntryBank bank;
                SoundEntryStream streamed;
                SoundEntry *entry;
                if (firstStream == 0)
                    entry = &bank;
                else
                    entry = &streamed;
                entry->SetSoundEntry(aliases[selected].row, columns, columnCount);
                if (firstStream == 0) {
                    bank.field_d8 = bankMan.GetBankHandle(bank);
                    bank.ResolveSlotNum();
                }
                pool.AddEntry(*entry);
                added++;
                status = 1;
            }
            row++;
            count = 0;
        }
    }
    return status;
}
#endif
