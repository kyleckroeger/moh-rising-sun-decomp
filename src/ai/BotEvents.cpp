// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "ScriptRuntime.h"

extern int g_bTeamDM;
extern float s_Damage;
void DebugMsg(const char *, ...);

struct BotSoundInput {
    CVector3 position;
    int type;
    BSObject *source;
};

static inline bool IsTeammate(CBotObject *bot, CAIObject *ai) {
    int team = ((IMovingSceneNode *)bot)->GetTeam();
    return ai->team == team;
}

void CBotObject::ClearEvents() {
    eventIndex = eventCount = 0;
}

void CBotObject::HandleEvent(unsigned short event, void *data) {
    switch (event) {
    case 40:
    case 178:
        DebugMsg("BSEVENT_HIT_BY_BULLET - damage = %f\n", ((float *)data)[1]);
        s_Damage = ((float *)data)[1];
        break;
    case 48:
    case 49: {
        BotSoundInput *sound = (BotSoundInput *)data;
        CAIObject *other = 0;
        eventIndex = 1;
        if (sound->source && sound->source->gameObject) {
            ISceneNode *node = sound->source->gameObject->GetSceneNode();
            if (node) {
                other = node->GetAIObject();
                if (other) {
                    if ((g_bTeamDM && IsTeammate(this, other)) || other == aiObject)
                        eventIndex = 0;
                }
            }
        }
        if (!eventCount && eventIndex) {
            const CVector3 &origin = aiObject->physics.position;
            CVector3 &offset = soundOffset;
            offset.x = sound->position.x - origin.x;
            offset.y = sound->position.y - origin.y;
            offset.z = sound->position.z - origin.z;
            if (other && sound->type == 7)
                soundPosition = other->physics.position;
            else
                soundPosition = sound->position;
            soundPosition.z += 1.0f;
            soundTime = GetClock();
        }
        break;
    }
    }
}
