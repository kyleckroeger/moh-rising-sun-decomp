// AI-assisted GR8E69 reconstruction. See docs/research/frontend-shell-state.md.
#include "ShellManager.h"
#include "FEngElements.h"
#include "FELocalizer.h"
#include "FEGroup.h"
#include <stdio.h>
#include <string.h>

int ShellManager::LocalizeObjects(FEObject *object) {
    char buffer[256];
    memset(buffer, 0, sizeof(buffer));
    if (!engine) {
        printf("ShellManager::LocalizePackage: No Feng Engine passed, so returning without doing anything.\n");
        return 0;
    }
    while (object) {
        if (object->type == 5) {
            LocalizeObjects((FEObject *)((FEGroup *)object)->childList.head);
        } else if (object->type == 2) {
            FEString *field = (FEString *)object;
            if (!field) {
                printf("Error: Could not convert FEng string %s.\n", object->name);
                object = (FEObject *)object->next;
                continue;
            }
            char *label = field->label;
            if (!label) {
                char warning[256];
                memset(warning, 0, sizeof(warning));
                sprintf(warning, "FEString %s has no label.\n", field->name);
            }
            FEWideString *text = localizer->GetString(label, 0);
            if (!text) {
                char original[1024];
                memset(original, 0, sizeof(original));
                field->text.Convert(original);
                if (strlen(label) > 1)
                    printf("\n####### WARNING: No entry in localize.txt for >%s<.\n####### Original Text was >%s<\n", label, original);
            } else {
                field->text = text->text;
                field->flags |= 0x00400000;
            }
        }
        object = (FEObject *)object->next;
    }
    return 0;
}
