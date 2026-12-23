// AI-assisted GR8E69 reconstruction; see docs/research/feng-lifecycle.md.
#include "FEngine.h"
#include "FEMessageResponse.h"
#include "FEScript.h"
void FEngine::ProcessResponses(FEMessageResponse *list, FEObject *object, FEPackage *package, unsigned long mask) {
    unsigned long count = list->count;
    for (unsigned long i = 0; i < count; ++i) {
        FEResponse &response = list->responses[i];
        switch (response.id) {
        case 0: {
            FEScript *script = object->FindScript((unsigned long)response.param);
            if (script) { object->SetCurrentScript(script); script->time = 0; }
            break;
        }
        case 1:
            if (response.value == -4 || response.value == -1)
                QueueMessage((unsigned long)response.param, object, package, (FEObject *)response.value, mask);
            else {
                FEObject *target = package->FindObjectByGUID(response.value);
                QueueMessage((unsigned long)response.param, object, package, target, mask);
            }
            break;
        case 2: QueueMessage((unsigned long)response.param, object, package, (FEObject *)-1, mask); break;
        case 3: QueueMessage((unsigned long)response.param, object, package, (FEObject *)-5, mask); break;
        case 0x100: {
            FEObject *target = (unsigned long)response.param ? package->FindObjectByGUID((unsigned long)response.param) : 0;
            if (target || !(unsigned long)response.param) package->SetCurrentButton(this, target, target != 0);
            break;
        }
        case 0x101: resetRequested = (unsigned long)response.param == 1; break;
        case 0x102:
            if (package->currentButton) RecordLastPackageButton(package->hash, package->currentButton->guid);
            else RecordLastPackageButton(package->hash, 0);
            break;
        case 0x103: {
            FEObject *target = 0;
            unsigned long guid = RecallLastPackageButton(package->hash);
            if (guid) target = package->FindObjectByGUID(guid);
            if (!target && (unsigned long)response.param) target = package->FindObjectByGUID((unsigned long)response.param);
            if (target || !(unsigned long)response.param) package->SetCurrentButton(this, target, target != 0);
            break;
        }
        case 0x104: break;
        case 0x105: QueuePackageUserTransfer(package, true, mask); break;
        case 0x106: QueuePackageUserTransfer(package, true, 255); break;
        case 0x107: QueuePackageUserTransfer(package, false, mask); break;
        case 0x108: QueuePackageUserTransfer(package, false, 255); break;
        case 0x200: QueuePackageSwitch(response.param, package); break;
        case 0x201: QueuePackagePush(response.param, package, package->controlMask); break;
        case 0x202:
            for (unsigned long bit = 0; bit < 8; ++bit)
                if (mask & (1 << bit)) QueuePackagePush(response.param, package, 1 << bit);
            break;
        case 0x204: QueuePackagePush(response.param, package, 0); break;
        case 0x203: QueuePackagePop(package); break;
        case 0x2c0: RecordPackageMarker(package->name); break;
        case 0x2c1: {
            char *name = RecallPackageMarker();
            if (name) QueuePackageSwitch(name, package);
            break;
        }
        case 0x2c2: ClearPackageMarkers(); break;
        case 0x300: if (object->currentScript->hash != (unsigned long)response.param) i = list->FindConditionBranchTarget(i); break;
        case 0x301: if (object->currentScript->hash == (unsigned long)response.param) i = list->FindConditionBranchTarget(i); break;
        case 0x500: i = list->FindConditionBranchTarget(i); break;
        case 0x501: break;
        }
    }
}
