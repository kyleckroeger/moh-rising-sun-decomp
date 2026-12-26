// AI-assisted reconstruction from GR8E69 bsfile.cpp. See docs/Script.md.
#include "DwiContainers.h"
#include "Endian.h"
#include "ScriptSystem.h"
#include "Toilet.h"
#include <stdio.h>
#include <string.h>


BSClass_struct *g_pcClassList;

int BSFileGetMemoryRequirements() { return 0; }

int BSInitFile() { return 0; }

int BSEndFile() { g_pcClassList = 0; return 0; }

void BSFileDeleteClass(BSClass_struct *) {}

int BSFileGetClass(const char *name, BSClass_struct **result) {
    return BSFileLoadClass(name, true, result);
}

int BSFileLoadClass(const char *name, bool, BSClass_struct **result) {
    *result = GetClassFromDatabase(name);
    if (*result) {
        int status = 0;
        if (!(*result)->loaded) status = BSFileReadClass(name, true, false, result);
        return status;
    }
    BSFileReadClass(name, true, true, result);
    return AddClassToDatabase(*result);
}

BSClass_struct *GetClassFromDatabase(const char *name) {
    BSClass_struct *current = g_pcClassList;
    while (current) {
        if (!strcasecmp(name, current->name)) return current;
        current = current->next;
    }
    return 0;
}

int AddClassToDatabase(BSClass_struct *scriptClass) {
    scriptClass->next = g_pcClassList;
    g_pcClassList = scriptClass;
    return 0;
}

int BSFindAnyEventHandler(unsigned short event, BSClass_struct *scriptClass) {
    for (int level = 0; level < scriptClass->levelCount; ++level) {
        for (int state = 0; state < scriptClass->levels[level].stateCount; ++state) {
            BSCode_StateTableEntry_struct *entry = scriptClass->levels[level].states[state];
            if (entry) {
                for (int handler = 0; handler < entry->eventCount; ++handler) {
                    if (entry->events[handler].eventNumber == event)
                        return 1;
                }
            }
        }
    }
    return 0;
}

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

    (*result)->levels = (BSCode_struct *)(file + offset);
    offset += (*result)->levelCount * sizeof(BSCode_struct);
    for (int i = 0; i < (*result)->levelCount; ++i) {
        BSCode_struct *level = &(*result)->levels[i];
        ChangeEndian(level->contextWordCount);
        ChangeEndian(level->field04);
        ChangeEndian(level->initialState);
        ChangeEndian(level->stateCount);
        level->codeBases = (int **)(file + offset);
        offset += (level->inheritedCodeCount + 1) * sizeof(int *);
        level->states = (BSCode_StateTableEntry_struct **)(file + offset);
        offset += level->stateCount * sizeof(BSCode_StateTableEntry_struct *);
        for (j = 0; j < level->stateCount; ++j) {
            BSCode_StateTableEntry_struct **states = level->states;
            ChangeEndian(states[j]);
            if ((int)states[j] != -2 && (int)states[j] != -1) {
                states[j] = (BSCode_StateTableEntry_struct *)(file + offset);
                offset += sizeof(BSCode_StateTableEntry_struct);
                ChangeEndian(states[j]->code);
                ChangeEndian(states[j]->events);
                ChangeEndian(states[j]->messages);
                ChangeEndian(states[j]->parent);
            }
        }
        for (j = 0; j < level->stateCount; ++j) {
            BSCode_StateTableEntry_struct *state = level->states[j];
            if ((int)state == -2 || (int)state == -1)
                continue;
            if (state->eventCount) {
                state->events = (BSCode_EventHandlerEntry_struct *)(file + offset);
                offset += state->eventCount * sizeof(BSCode_EventHandlerEntry_struct);
                for (int k = 0; k < state->eventCount; ++k) {
                    BSCode_EventHandlerEntry_struct *entry = &state->events[k];
                    ChangeEndian(entry->code);
                    ChangeEndian(entry->eventNumber);
                }
            } else {
                state->events = 0;
            }
        }
        for (j = 0; j < level->stateCount; ++j) {
            BSCode_StateTableEntry_struct *state = level->states[j];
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
            BSCode_struct *level = &(*result)->levels[i];
            if (i < parent->levelCount) {
                BSCode_struct *inherited = &parent->levels[i];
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
            BSCode_struct *inherited = &parent->levels[i];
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
