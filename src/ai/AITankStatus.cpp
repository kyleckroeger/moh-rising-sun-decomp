// AI-assisted reconstruction from GR8E69. See docs/research/ai-sight.md.
#include "AIBehavior.h"

static const float initialScale[] __attribute__((section(".rodata.scale"), aligned(4))) = {15.0f};

void CAITankObject::SetInitialStatus() {
    CAIObject *ai = (CAIObject *)this;
    ai->SetAIStatusVar((aistatus_var)0, (int)(health / maxHealth * initialScale[0] + 0.999));
    ai->SetAIStatusVar((aistatus_var)1, ai->unknown599);
    ai->SetAIStatusVar((aistatus_var)2, 4);
    ai->SetAIStatusVar((aistatus_var)3, 1);
    ai->SetAIStatusVar((aistatus_var)4, ai->team);
    ai->SetAIStatusVar((aistatus_var)6, 0);
}

void CAITankObject::UpdateStatus() {
    CAIObject *ai = (CAIObject *)this;
    ai->SetAIStatusVar((aistatus_var)0, (int)(health / maxHealth * 15.0f + 0.999));
    ai->SetAIStatusVar((aistatus_var)2, 4);
    ai->SetAIStatusVar((aistatus_var)3, 1);
}
