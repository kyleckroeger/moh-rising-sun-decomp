// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptRuntime.h"
#include "Endian.h"
#include "Toilet.h"
#include <stdio.h>
#include <string.h>

int BSFileLoadClass(const char *, bool, BSClass_struct **);
int BSUtilComputeClassMemoryRequirements(BSClass_struct *);
int BSFindAnyEventHandler(unsigned short, BSClass_struct *);

int BSFileReadClass(const char *name, bool, bool, BSClass_struct **result) {
    char filename[100];
    char diagnostic[256];
    unsigned int j;
    int status = 0;
    int size;
    sprintf(filename, "%s.sin", name);
    int offset = 264;
    char *file = (char *)TLT_LoadFileFromLevelBigFile(filename, &size);
    ChangeEndian(*(int *)(file + 32));
    *result = (BSClass_struct *)(file + 100);
    ChangeEndian(*(int *)(file + 172));
    ChangeEndian((*result)->instanceMemorySize);
    ChangeEndian((*result)->stringCount);
    ChangeEndian((*result)->levelCount);
    ChangeEndian((*result)->strings);
    if ((*result)->debugMarker != -1)
        sprintf(diagnostic, "ERROR:  script %s is a debugging version.  Incompatible with nondebug engine\n", filename);
    (*result)->loaded = 1;
    (*result)->next = 0;
    (*result)->levels = 0;
    (*result)->informationFile = file;
    if ((*result)->stringCount > 0) {
        (*result)->strings = (char **)(file + (int)(*result)->strings);
        offset += (*result)->stringCount * sizeof(char *);
        for (int i = 0; i < (*result)->stringCount; ++i) {
            char **strings = (*result)->strings;
            ChangeEndian(strings[i]);
            strings[i] = file + (int)strings[i];
            unsigned int length = strlen(strings[i]) + 1;
            if (length % 4)
                length += 4 - length % 4;
            offset += length;
        }
    } else {
        (*result)->strings = 0;
    }

    (*result)->levels = (BSLevelView *)(file + offset);
    offset += (*result)->levelCount * sizeof(BSLevelView);
    for (int i = 0; i < (*result)->levelCount; ++i) {
        BSLevelView *level = &(*result)->levels[i];
        ChangeEndian(level->contextWordCount);
        ChangeEndian(level->field04);
        ChangeEndian(level->initialState);
        ChangeEndian(level->stateCount);
        level->codeBases = (int **)(file + offset);
        offset += (level->inheritedCodeCount + 1) * sizeof(int *);
        level->states = (BSStateView **)(file + offset);
        offset += level->stateCount * sizeof(BSStateView *);
        for (j = 0; j < level->stateCount; ++j) {
            BSStateView **states = level->states;
            ChangeEndian(states[j]);
            if ((int)states[j] != -2 && (int)states[j] != -1) {
                states[j] = (BSStateView *)(file + offset);
                offset += sizeof(BSStateView);
                ChangeEndian(states[j]->code);
                ChangeEndian(states[j]->events);
                ChangeEndian(states[j]->messages);
                ChangeEndian(states[j]->parent);
            }
        }
        for (j = 0; j < level->stateCount; ++j) {
            BSStateView *state = level->states[j];
            if ((int)state == -2 || (int)state == -1)
                continue;
            if (state->eventCount) {
                state->events = (BSEventView *)(file + offset);
                offset += state->eventCount * sizeof(BSEventView);
                for (int k = 0; k < state->eventCount; ++k) {
                    BSEventView *entry = &state->events[k];
                    ChangeEndian(entry->code);
                    ChangeEndian(entry->eventNumber);
                }
            } else {
                state->events = 0;
            }
        }
        for (j = 0; j < level->stateCount; ++j) {
            BSStateView *state = level->states[j];
            if ((int)state == -2 || (int)state == -1)
                continue;
            if (state->messageCount) {
                state->messages = (BSCode_MessageHandlerEntry_struct *)(file + offset);
                offset += state->messageCount * sizeof(BSCode_MessageHandlerEntry_struct);
                for (int k = 0; k < state->messageCount; ++k) {
                    BSCode_MessageHandlerEntry_struct *entry = &state->messages[k];
                    ChangeEndian(entry->code);
                    ChangeEndian(entry->matchValue);
                    ChangeEndian(entry->messageId);
                }
            } else {
                state->messages = 0;
            }
        }
    }

    sprintf(filename, "%s.cbs", name);
    file = (char *)TLT_LoadFileFromLevelBigFile(filename, &size);
    ChangeEndian(*(int *)(file + 32));
    BSClass_struct *parent = 0;
    if (file[36]) {
        status = BSFileLoadClass(file + 36, true, &parent);
        if (status)
            return status;
        for (int i = 0; i < (*result)->levelCount; ++i) {
            BSLevelView *level = &(*result)->levels[i];
            if (i < parent->levelCount) {
                BSLevelView *inherited = &parent->levels[i];
                for (int j = 0; j < level->stateCount; ++j) {
                    if ((int)level->states[j] == -2)
                        level->states[j] = inherited->states[j];
                    else if ((int)level->states[j] == -1)
                        level->states[j] = 0;
                }
            }
        }
    }
    (*result)->codeFile = file;
    int count = *(int *)(file + 100);
    offset = 104;
    ChangeEndian(count);
    for (int i = 0; i < count; ++i) {
        unsigned int words = *(unsigned int *)(file + offset);
        offset += 4;
        ChangeEndian(words);
        unsigned int slot = (*result)->levels[i].inheritedCodeCount;
        if (words) {
            (*result)->levels[i].codeBases[slot] = (int *)(file + offset);
            offset += words * sizeof(int);
            int *code = (*result)->levels[i].codeBases[slot];
            for (unsigned int j = 0; j < words; ++j)
                ChangeEndian(code[j]);
        } else {
            (*result)->levels[i].codeBases[slot] = 0;
        }
        if (slot) {
            if (!parent)
                return 5;
            BSLevelView *inherited = &parent->levels[i];
            for (j = 0; j < slot; ++j)
                (*result)->levels[i].codeBases[j] = inherited->codeBases[j];
        }
    }
    (*result)->instanceMemorySize = BSUtilComputeClassMemoryRequirements(*result);
    for (int i = 0; i < 16; ++i)
        (*result)->eventMask[i] = 0;
    for (unsigned int i = 0; i < 512; ++i) {
        if (BSFindAnyEventHandler(i, *result))
            (*result)->eventMask[i / 32] |= 1U << (i % 32);
    }
    return 0;
}
