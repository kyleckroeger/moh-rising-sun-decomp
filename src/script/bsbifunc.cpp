// AI-assisted reconstruction from GR8E69: the script built-in functions. See docs/Script.md, docs/research/bot-weapons.md
// and docs/research/script-firing.md. Several functions are adapted from Frontline's src/game/bsbifunc.cpp (CC0);
// docs/research/frontline-scripts.md and docs/research/frontline-retune.md list them and what differs here.
//
// The headers down to FESimpleImage.h are in the original's order, which its string pool records.
#include "ScriptBuiltins.h"
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "CRC.h"
#include "GameObjects.h"
#include "FEngStandard.h"
#include "FEString.h"
#include "FESimpleImage.h"
#include "StringCRC.h"
#include "ScriptSchedule.h"
#include "SoundManager.h"
#include "Objectives.h"
#include "Toilet.h"
#include "Endian.h"
#include "MPWeaponSet.h"
#include "GameSettings.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "SceneObjects.h"
#include <stdio.h>
#include "CameraShake.h"
#include "SoundEventInit.h"
#include "Weapon.h"
#include "CMatrix.h"
#include "TriggerObject.h"
#include "Camera.h"
#include "AITargeting.h"
#include "AIFilterGlobal.h"
#include "AISplinePath.h"
#include "AIBehavior.h"
#include "AIMovement.h"
#include "MathFun.h"
#include "ScriptTimers.h"
#include "CVector3.h"
#include "Screen.h"
#include <string.h>
#include "SoundEvents.h"
#include "Moh3SoundEvents.h"
#include "NPCVocal.h"
#include "ParticleClock.h"
#include "ParticleRecipe.h"
#include "Light.h"
#include "Bullet.h"
#include "Explosion.h"
#include "HitByBulletInfo.h"
#include "ScriptProjectile.h"
#include "ScriptMuzzle.h"
#include <stdlib.h>
#include "SoundAmbience.h"
#include "Impact.h"
#include "ScriptedGag.h"
#include "Shell.h"
#include "Fog.h"
#include "ScriptFog.h"
#include "WorldObject.h"
#include "MatrixInit.h"
#include "PopUpMessage.h"
#include "bsbifunc.h"
#include "ShellManager.h"
#include "DwiNew.h"

extern "C" char *strlwr(char *);
extern "C" char *strncpy(char *, const char *, unsigned int);
extern "C" double tan(double);
extern "C" float acosf(float);
extern "C" float cosf(float);
extern "C" float sinf(float);
extern "C" float sqrtf(float);
extern "C" int FILESYS_closesync(int, int);
extern "C" int FILESYS_opensync(const char *, int, int, int *);
extern "C" int FILESYS_sizesync(int, int);
extern "C" int FILESYS_writesync(int, int, const void *, int, int);
extern "C" int printf(const char *, ...);
extern "C" int rand();
extern "C" void *DWI_alloc(const char *, int, int);
extern "C" void SNDstopall();

extern int g_bCoopMultiplayer;
extern int g_levelWeaponSetID;
extern int g_bInMultiplayerMode;
extern int g_logicalFrameNum;
extern int g_iGermanCreationQueueHeadIndex;
extern int g_iGermanCreationQueueTailIndex;
extern int g_numActiveSoldiers;
extern int g_maxActiveSoldiers;
extern unsigned int g_pNumTriggers;
extern TriggerObject g_pTriggerObjects[];
extern float g_numTicks;
extern BSGO_Basic *g_pBoxList;
extern BSGO_Basic *g_pTankList;
extern int g_iNumberOfEnemiesSpawned;
extern CCamera g_camera;
extern int g_bTeamDM;

void GetBaseName(const char *, char *);
void DebugMsg(const char *, ...);
void BSBifuncInvalid(int **, void *);
int ChooseTargetByID(CAIObject *, BSObject *);
void SetMovePoint(EMovePointType, ISceneNode *, CVector3 &, float);
void RegisterNavPoint(int, BSObject *);
int GetNavPoint(int);
void BSSendMessage(unsigned short, BSObject *, TriggerObject *, BSObject *, void *);
int BSMessageAreInSameGroup(BSObject *, BSObject *);
int IsPlayerHoldingWeapon();
long long MathFunRandomI64(long long, long long);
void SwapHierObject(CHierObject *, int, int);
void DelayDestroyObject(BSGO_Basic *);
void DestroySubHierObject(CHierObject *, int);
int DestroyBSObject(BSObject *);
void MarkDumpObjectForDestruction(CStaticObject *);
void ChangeLetterboxWidth(float);
void BSRegisterMessageToEvent(unsigned short, unsigned short, BSObject *);
void BSUnregisterMessageToEvent(unsigned short, unsigned short, BSObject *);
float MathFunNormalizeAngleNegativePiToPi(float);
float MathFunGetTiltAngleDiffNoRoll(CVector3 *, CVector3 *, CVector3 *, CVector3 *);
float MathFunAtan2F(float, float);
void MathFunRotateAboutZ(float *, float *, float);
void GetObjInfo(int, BSObject *, float, ISceneNode *, bool &, int &, float &);
int SetObjInfo(int, void *, void *, ISceneNode *);
void MakeNoise(void *, CAIObject *, const CVector3 &, int, float, bool, int);
void MakeNoise(ISceneNode *, int, float, int);
void LoadOneShotSound(int, int, int);
void PromptUserMessage(char *, PopUpMessageHandler *, PopUpMessage *);
void SetUpMessage(short);
void QueuePromptBuffer();
void ReplacePromptIfNecessary(int, int &);
void GetAEMSStructureValues(int, int *, int *, int *, int *);
int MUSIC_SetLevel(int);
int MUSIC_SendEvent(int);
void MUSIC_Fade(float, int);
int MUSIC_SetLatency(int);
void *BSEventGetEventMemoryBlock(unsigned int);
unsigned short GetAzimuth(const CVector3 &, const CPlayerObject *);
CWeapon *GetSoldierWeaponInSlot(int);
float MathFunRandomReal(float, float);
void DetachFromSoldier(int, bool, ISceneNode *);
void SetMuzzleStatusForPlayer(bool, int);
static void EvaluatePointOnPath(int, float, CVector3 &);
void ForceUpdateProximityTriggerStatus(BSGO_Basic *, bool);
void FixTeleportLocation(CVector3 &);
void SlowMOH_Start(float, float, float, float, BSObject *);
void SlowMOH_Stop();
int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);
unsigned int GetStringCRC(const char *);
void DisplayHintText(const char *);
void BotDead(CBotObject *);

struct BuiltinDispatch {
    int crc;
    void (*function)(int **, void *);
};

// A built-in is found by the CRC of its upper-case name. The order is the original's.
BuiltinDispatch g_BIFCRCArray[583] = {
    { 0x12f32503, BIFunc_AIGetSoldierMatchListStruct },
    { 0x964da7fb, BIFunc_AISetupTargetMatchList },
    { 0x2f8a0d98, BIFunc_RegisterDistanceToTarget },
    { 0x8bda7042, BIFunc_RegisterCheckObjectsInsideRange },
    { 0x94501de8, BIFunc_RegisterCheckObjectsOutsideRange },
    { 0x341ec924, BIFunc_RegisterCheckObjectsInsideAngularRange },
    { 0x9083b67a, BIFunc_RegisterCheckObjectsOutsideAngularRange },
    { 0x652d0b73, BIFunc_RegisterCheckObjectsInsideRange_Secondary },
    { 0x251682ad, BIFunc_RegisterCheckObjectsOutsideRange_Secondary },
    { 0x6e79bd98, BIFunc_StopCheckObjectsInsideRange_Secondary },
    { 0x12c5edeb, BIFunc_StopCheckObjectsOutsideRange_Secondary },
    { 0x3c3f1ef9, BIFunc_SetGameFOV },
    { 0xf4e9df7c, BIFunc_ChangeClipPlane },
    { 0x2ee203db, BIFunc_ChangeLetterboxWidth },
    { 0x21c8d9a4, BIFunc_RegisterTargetSearch },
    { 0xbbc62dfb, BIFunc_RegisterTargetCheck },
    { 0xb8e276bf, BIFunc_RegisterCorpseSearch },
    { 0x20f8bb15, BIFunc_RegisterPositionCheck },
    { 0x9e4b43b7, BIFunc_RegisterForPropertyMessage },
    { 0xba10c813, BIFunc_StopDistanceToTarget },
    { 0x7bece1ac, BIFunc_StopTargetSearch },
    { 0x9a213e05, BIFunc_StopTargetCheck },
    { 0xe2c64eb7, BIFunc_StopCorpseSearch },
    { 0x51c66f6a, BIFunc_StopCheckObjectsInsideRange },
    { 0xa13fa90d, BIFunc_StopCheckObjectsOutsideRange },
    { 0xd6352def, BIFunc_StopCheckObjectsInsideAngularRange },
    { 0x9cd786a6, BIFunc_StopCheckObjectsOutsideAngularRange },
    { 0x2e79171f, BIFunc_StopPositionCheck },
    { 0x6ec8021b, BIFunc_StopPropertyMessage },
    { 0xb8361e70, BIFunc_AIChooseTarget },
    { 0x121faf7d, BIFunc_AIChooseTargetByID },
    { 0x98c28c30, BIFunc_Soldier_AIChooseTargetByID },
    { 0x78db2174, BIFunc_AISetHearingRadius },
    { 0x6ee27dee, BIFunc_RegisterLocationTarget },
    { 0xb43530b3, BIFunc_DeRegisterLocationTarget },
    { 0x003879b2, BIFunc_SetLocationTarget },
    { 0x210f63a1, BIFunc_AIGetDistanceToTargetXY },
    { 0xf84ccb7a, BIFunc_AIGetDistanceToTargetXYZ },
    { 0xb3fb9a02, BIFunc_AIFireAtCurrentTarget },
    { 0x8d725d13, BIFunc_Soldier_AIFireAtCurrentTarget },
    { 0xd9b324f1, BIFunc_AIFireMMGAtCurrentTarget },
    { 0xf16918d9, BIFunc_FireProjectile },
    { 0x3359980c, BIFunc_FireProjectileAtPath },
    { 0xfdc504db, BIFunc_FireAllGuns },
    { 0xbb541352, BIFunc_FireAllTurret01s },
    { 0xb13cf9eb, BIFunc_AllowFakeBullets },
    { 0x140a2ff2, BIFunc_HierObjectSetLookObject },
    { 0x15ebdf6a, BIFunc_HierObjectMapWeapon },
    { 0xc42e27e3, BIFunc_HierObjectGetAimAngle },
    { 0x2bba76bf, BIFunc_HierObjectFire },
    { 0x92a89039, BIFunc_HierObjectRegisterBulletDamage },
    { 0xfc405a70, BIFunc_AIFindTank },
    { 0x78d830bc, BIFunc_CanMeleeTarget },
    { 0xd4b2fc4f, BIFunc_GetConstrainedRotateAngle },
    { 0xa0cebc0b, BIFunc_DoDamageIfLocationMatches },
    { 0x241ef173, BIFunc_ActivateAiming },
    { 0x5e62a957, BIFunc_SuspendAiming },
    { 0xc3576027, BIFunc_ResumeAiming },
    { 0x83996827, BIFunc_Soldier_ActivateAiming },
    { 0xbedd9cb3, BIFunc_Soldier_SuspendAiming },
    { 0xa98b9a2d, BIFunc_Soldier_ResumeAiming },
    { 0x8c01763e, BIFunc_ActivatePropAiming },
    { 0xf2a49f87, BIFunc_SuspendPropAiming },
    { 0x2b6abf9b, BIFunc_ResumePropAiming },
    { 0x06dc5573, BIFunc_Soldier_ActivatePropAiming },
    { 0x4a4e3e9c, BIFunc_Soldier_SuspendPropAiming },
    { 0x7c6eabac, BIFunc_Soldier_ResumePropAiming },
    { 0x1861c7fa, BIFunc_AIStartSplinePathWalk },
    { 0xa9c7c76e, BIFunc_AIStopSplinePathWalk },
    { 0x5334541a, BIFunc_AIContinueSplinePathWalk },
    { 0xd3c0b279, BIFunc_AILoopSplinePathWalk },
    { 0x26e800eb, BIFunc_Soldier_AIStartSplinePathWalk },
    { 0x4e770d89, BIFunc_Soldier_AIStopSplinePathWalk },
    { 0x5e0fe76e, BIFunc_Soldier_AIContinueSplinePathWalk },
    { 0x0ef9ec5e, BIFunc_IsOnAStarMesh },
    { 0x741835b2, BIFunc_IsNearbyPositionOnAStarMesh },
    { 0x0fdbdabf, BIFunc_AIStartAStarPathWalk },
    { 0x3fdd9694, BIFunc_AIStartAStarPathWalkToLastPositionOnNetwork },
    { 0xa2326a84, BIFunc_AIStopAStarPathWalk },
    { 0xe1cfa139, BIFunc_AtClosestPointToPlayerOffNetwork },
    { 0x41f83f73, BIFunc_AIFindTacticalPosition },
    { 0x12d7db14, BIFunc_EnterAStarVolume },
    { 0xfc1e9382, BIFunc_ExitAStarVolume },
    { 0xeada5f97, BIFunc_RegisterAStarLinkPoint },
    { 0x3277be4e, BIFunc_RegisterAStarVolume },
    { 0xdbe28f7f, BIFunc_AIAddCorpseThreat },
    { 0x1a73ef08, BIFunc_FinishedInvestigation },
    { 0xe7c1cba0, BIFunc_GetWayPointInfo },
    { 0x12f981b6, BIFunc_GetWayPointOrienatationAngle },
    { 0x1c05cb68, BIFunc_RegisterCoverpoint },
    { 0x2be96ad7, BIFunc_AIForceToClosestCoverPoint },
    { 0x87ed85c7, BIFunc_AIForceToClosestMMG },
    { 0xa2554f7d, BIFunc_AIForceToMMGFeeder },
    { 0x4b7d4fe5, BIFunc_AIStartCoverPointWalk },
    { 0xfadb4f71, BIFunc_AIStopCoverPointWalk },
    { 0xfd93ce49, BIFunc_ArrivedAtCoverpoint },
    { 0x265cd526, BIFunc_EndCoverpoint },
    { 0x65b6e865, BIFunc_AIInvalidateCoverPointByID },
    { 0xccf5aa4d, BIFunc_AIInvalidateCoverPoint },
    { 0x6d1c58cb, BIFunc_AIMatchObjectID },
    { 0x2d335aaa, BIFunc_AISetMovePoint },
    { 0x0844a37b, BIFunc_AISetMovePointOnOther },
    { 0x722bc49a, BIFunc_AIStartMovePointWalk },
    { 0xdfc274a1, BIFunc_AIStopMovePointWalk },
    { 0x236c63bf, BIFunc_AIContinueMovePointWalk },
    { 0x4859de77, BIFunc_AISnapToMovePoint },
    { 0x2f7481c6, BIFunc_AISnapToMovePointAndAngle },
    { 0x84e500c0, BIFunc_AIGetDistanceToMovePoint },
    { 0x2da1a82b, BIFunc_AIGetPanAngleToMovePoint },
    { 0x4140ae20, BIFunc_AIStartAStarPathWalkToMovePoint },
    { 0x39d6ed49, BIFunc_AISetRunAwayMovepoint },
    { 0x6188a5e9, BIFunc_RegisterNavPoint },
    { 0x41b6e26f, BIFunc_GetNavPoint },
    { 0x8ab4c3fe, BIFunc_Soldier_AISetMovePoint },
    { 0x89deb3b4, BIFunc_Soldier_AIGetDistanceToMovePoint },
    { 0xd68b82e0, BIFunc_SetAnimationState },
    { 0x33e77c34, BIFunc_MPSetAiming },
    { 0x4b46343b, BIFunc_SetAnimationStatePartitionOnOther },
    { 0x7381eae1, BIFunc_SetAnimationStateOnPartition },
    { 0x807d5848, BIFunc_EnablePartition },
    { 0x897192be, BIFunc_EnablePartitionOnOther },
    { 0x6782c57d, BIFunc_SetAnimationStateOnOther },
    { 0xb1b12cf5, BIFunc_SetAnimationOnHierObject },
    { 0x8b4c4b1b, BIFunc_PlayWeaponAnimation },
    { 0xc81719ba, BIFunc_PlayFacialAnimation },
    { 0x122a11de, BIFunc_PlayTurnAnimation },
    { 0xfc7c7f98, BIFunc_SetAnimCallback },
    { 0x249292e1, BIFunc_SetAnimCallbackOnOther },
    { 0xa58ce237, BIFunc_SetAnimAdjust },
    { 0xa556ba3b, BIFunc_SetAllowAnimationTranslation },
    { 0xff3071c7, BIFunc_AICollisionTest },
    { 0x939163b3, BIFunc_Soldier_AICollisionTest },
    { 0x0cf4ea8a, BIFunc_SetGravity },
    { 0xc67460c7, BIFunc_SetGroundCheck },
    { 0x63312223, BIFunc_InduceGroundCheck },
    { 0x17d2a2c5, BIFunc_SetHDCollision },
    { 0x10937c0e, BIFunc_DisableCollision },
    { 0xded6f4f3, BIFunc_SetCollision },
    { 0xe7f48a50, BIFunc_SetCanBePushed },
    { 0x5ba09dd4, BIFunc_PathMechAllowCollisionDamage },
    { 0x2d1a465f, BIFunc_SetHeadAsRoot },
    { 0xcc5908ec, BIFunc_SetCollisionToPlayer },
    { 0x468edcc0, BIFunc_SendEvent },
    { 0x85bfa7e5, BIFunc_SendEventSelf },
    { 0xe90a1b5f, BIFunc_SendEventParent },
    { 0xa7be6cf0, BIFunc_SendEventParentImmediate },
    { 0x56e2c2eb, BIFunc_SendEventImmediate },
    { 0x496772e8, BIFunc_SendEventWeaponImmediate },
    { 0x4a8cfee0, BIFunc_SendEventDelayed },
    { 0x5d5bc3b4, BIFunc_SendMessage },
    { 0xa87b9e5d, BIFunc_SendMessageViaProxy },
    { 0xec31c395, BIFunc_SendMessages },
    { 0x0b379420, BIFunc_GetEventSystemMemBlock },
    { 0x07b7fc8d, BIFunc_RegisterTimerEvent },
    { 0x588e383b, BIFunc_RegisterMultipleTimerEvent },
    { 0x4b01356e, BIFunc_CancelTimerEvent },
    { 0x54ed2131, BIFunc_EnableNonVisDestruct },
    { 0x5a159893, BIFunc_MatchGroup },
    { 0xd0ebb473, BIFunc_SetCookie },
    { 0x21c7a70e, BIFunc_GetCookie },
    { 0x76fea2b2, BIFunc_GetCurrentFrameNumber },
    { 0x9a32c852, BIFunc_GetMyInstanceData },
    { 0x3991029a, BIFunc_GetInstanceDataFor },
    { 0xe44d223b, BIFunc_GetObjInfo },
    { 0x3820de6f, BIFunc_Soldier_GetObjInfo },
    { 0xca0803a9, BIFunc_SetObjInfo },
    { 0x1665fffd, BIFunc_Soldier_SetObjInfo },
    { 0xd499906a, BIFunc_GetDistanceToObjectFromTrigger },
    { 0x16bfc660, BIFunc_GetTargetFor },
    { 0xc2fc052a, BIFunc_GetTargetRangeFor },
    { 0x0e340d83, BIFunc_GetTargetRelativeBearingFor },
    { 0x7ed13b74, BIFunc_GetRelativeBearingBetween },
    { 0xb2cf5f41, BIFunc_GetSpeedRelativeToPlayer },
    { 0xa1ff66c3, BIFunc_GetCurrentWeaponClass },
    { 0x56e67702, BIFunc_GetCurrentNPCWeaponClass },
    { 0xfedb1263, BIFunc_SetWeaponEnable },
    { 0x620db9b9, BIFunc_GetRandomInteger },
    { 0x796b0cde, BIFunc_GetRandomFloat },
    { 0x6351c832, BIFunc_TranslateRel },
    { 0xa58b3453, BIFunc_RotateRel },
    { 0xa3f9cc03, BIFunc_ScaleRel },
    { 0x39f9d882, BIFunc_MoveFromObjToObj },
    { 0x777723a8, BIFunc_InitToInvalid },
    { 0xcfcb99aa, BIFunc_DisplayPrompt },
    { 0x1635adbc, BIFunc_DisplayLetterbox },
    { 0x718b53d7, BIFunc_LetterboxTransition },
    { 0x3a8e0b07, BIFunc_AddObjective },
    { 0x887e576b, BIFunc_ShowObjective },
    { 0x4c1cba24, BIFunc_ChangeObjectivePrompt },
    { 0x3c8d264c, BIFunc_SetObjective },
    { 0x3393f0cf, BIFunc_GetObjective },
    { 0xefa04bc9, BIFunc_CheckMainObjectiveStatus },
    { 0x65bd26bb, BIFunc_AddHint },
    { 0x021ae679, BIFunc_AddTriggeredHint },
    { 0x5eb15bf2, BIFunc_RemoveTriggeredHint },
    { 0xbe056ba6, BIFunc_FloatToInt },
    { 0x73342bb3, BIFunc_CreateChild },
    { 0x0f361bec, BIFunc_DestroyChild },
    { 0x78e03854, BIFunc_DestroyObject },
    { 0xcccc1482, BIFunc_DestroyScript },
    { 0x22f18e41, BIFunc_CanICreateChild },
    { 0x2e31bb07, BIFunc_Attach },
    { 0x831a0599, BIFunc_AttachChild },
    { 0xcd205a5a, BIFunc_AttachParent },
    { 0xb4d3fcca, BIFunc_CreateChildRootHierObject },
    { 0xa48346dc, BIFunc_CreateChildSubHierObject },
    { 0x1091d215, BIFunc_CreateChildSubHierAnimObject },
    { 0xeeac8bc5, BIFunc_SwapHierObject },
    { 0x4562276d, BIFunc_DestroySubHierObject },
    { 0x654bc7e2, BIFunc_CreateParticleSystemByType },
    { 0xb7b6eecd, BIFunc_CreateParticleSystemByName },
    { 0x0de25c13, BIFunc_CreateParticleSystemByNameAtAttachPoint },
    { 0xa181a3dd, BIFunc_CreateParticleSystemByNameAtWeaponsAttachPoint },
    { 0x39dcb6b7, BIFunc_ResetParticleSystemRotation },
    { 0xd93681f8, BIFunc_BSObject_AsSceneNode },
    { 0x7551c57b, BIFunc_SetParticleSystemVelocity },
    { 0x27515812, BIFunc_DestroyParticleSystem },
    { 0x375edaa9, BIFunc_ClearDecals },
    { 0x6eb8bdc7, BIFunc_ProjectorCreateByType },
    { 0xbc4594e8, BIFunc_ProjectorCreateByName },
    { 0x0ddc6456, BIFunc_ProjectorDestroy },
    { 0xd5365ed6, BIFunc_GlareCreateByType },
    { 0x07cb77f9, BIFunc_GlareCreateByName },
    { 0x71be7dc0, BIFunc_GlareDestroy },
    { 0x0983d290, BIFunc_CreateLightByType },
    { 0x469f1332, BIFunc_DestroyLight },
    { 0x72f45cb6, BIFunc_SetLightVolumeTransitionDuration },
    { 0x16f0f2c9, BIFunc_SetMaxLightPriority },
    { 0x4b5c0ad1, BIFunc_ActivateAnimatedLightByID },
    { 0x7258c1d7, BIFunc_DeactivateAnimatedLightByID },
    { 0x1125d8dd, BIFunc_CreateMPDumpObject },
    { 0x273f0933, BIFunc_CreateDumpObject },
    { 0xed594b1c, BIFunc_DestroyDumpObject },
    { 0x0d4bbbf4, BIFunc_AddPlayerAmmo },
    { 0xb51df512, BIFunc_PlayerEjectShell },
    { 0x3e80717f, BIFunc_DisablePlayerShoot },
    { 0x6bd753b6, BIFunc_SetPlayerCollision },
    { 0xac5252f0, BIFunc_SetWeaponDraw },
    { 0x9da425da, BIFunc_SetPropDraw },
    { 0xaaa49f29, BIFunc_SetDrawEnabled },
    { 0xc1231e5e, BIFunc_IsDrawEnabled },
    { 0x5281731a, BIFunc_PlayerIsMyWeaponAProjectile },
    { 0x9839fedc, BIFunc_PlayerFireMyWeapon },
    { 0x1a4e1a2b, BIFunc_PlayerStartReloading },
    { 0xc346e9e3, BIFunc_PlayerReloadSingle },
    { 0xabf4ba02, BIFunc_PlayerClearReloading },
    { 0x46945630, BIFunc_PlayerFinishedReloading },
    { 0xdef42097, BIFunc_PlayerSwitchWeapons },
    { 0x957b67ee, BIFunc_PlayerDeath },
    { 0x13e17ef7, BIFunc_PlayerGetWeaponRefireRate },
    { 0xe92c0317, BIFunc_PlayerAddHitDirection },
    { 0xe7cce2f1, BIFunc_PlayerCanSwitchWeapon },
    { 0x20dcbaf5, BIFunc_PlayerHasMeleeWeapon },
    { 0xbded7360, BIFunc_PlayerWeaponInfo },
    { 0x26b3b853, BIFunc_PlayerHasGrenade },
    { 0x974c5a70, BIFunc_PlayerThrowGrenade },
    { 0x1017794e, BIFunc_PlayerResetGrenadeCount },
    { 0x111337af, BIFunc_IsPlayerAiming },
    { 0x1b0a9e98, BIFunc_IsPlayerDisguised },
    { 0x8c8a2096, BIFunc_IsPlayerCrouching },
    { 0x72a819b5, BIFunc_IsPlayerInvincible },
    { 0xad078995, BIFunc_SetPlayerWielding },
    { 0x691ee6c9, BIFunc_SetPlayerFallingDamage },
    { 0xb694c248, BIFunc_MakePlayerInvincible },
    { 0xa8f1cbd7, BIFunc_PlayerRespawn },
    { 0x2e3210ee, BIFunc_PlayerGetWeaponClass },
    { 0xee22ff64, BIFunc_PlayerGeneratedTrigger },
    { 0x48041169, BIFunc_SetFullscreenMode },
    { 0xff7ea3dc, BIFunc_PlayerToggleDuckForShoulderClimb },
    { 0xb6fdcfee, BIFunc_PlayerJumpOverShoulderClimb },
    { 0x0e86756a, BIFunc_PlayerInsideCrouchAction },
    { 0xa6d36e3a, BIFunc_PlayerOutsideCrouchAction },
    { 0xd9e756c5, BIFunc_ToggleCoopMechanicIcon },
    { 0x6b4c2b72, BIFunc_GetRotateRel },
    { 0x9284bda6, BIFunc_GetTranslateRel },
    { 0xd41edb12, BIFunc_PlayerActivateLookatTrigger },
    { 0x229e3e14, BIFunc_PlayerDeactivateLookatTrigger },
    { 0x402d2d45, BIFunc_PlayerStartLookAt },
    { 0x47470e18, BIFunc_PlayerStopLookAt },
    { 0x355829ba, BIFunc_GetGenericSoundStructureMemory },
    { 0xa638f607, BIFunc_GetSoundInfo },
    { 0xea6c53a1, BIFunc_PlaySound },
    { 0x4d5aa397, BIFunc_EndSound },
    { 0x2637782c, BIFunc_PlaySoundAtOffset },
    { 0xd36cd3fe, BIFunc_PlaySoundFromInputTrigger },
    { 0xa72035c2, BIFunc_PlayAliasSound },
    { 0xec1ba77b, BIFunc_PlayAliasSoundOnOther },
    { 0xb36497ee, BIFunc_PlayVocal },
    { 0x63c658c8, BIFunc_RemoveVocal },
    { 0x0f1ca0d9, BIFunc_Soldier_RemoveVocal },
    { 0x282be596, BIFunc_PlaySoundAtOffset2 },
    { 0x27de69d0, BIFunc_ActivateSoundBuss },
    { 0xcfc5b80d, BIFunc_IsAliasSoundLooping },
    { 0x40030dc5, BIFunc_PlaySoundFromInputTrigger2 },
    { 0xdcd964ca, BIFunc_PlayWeaponBringInSound },
    { 0x36a906e2, BIFunc_SEDEvent },
    { 0xeb839e89, BIFunc_AEMSEvent },
    { 0xd941efac, BIFunc_PathfinderSetLevel },
    { 0xc0d84ad7, BIFunc_PathfinderEvent },
    { 0xc3ba7e0e, BIFunc_PathfinderFadeVolume },
    { 0x58e8f73c, BIFunc_PathfinderSetLatency },
    { 0xf9a52b55, BIFunc_MakeNoise },
    { 0x2842faf8, BIFunc_MakeNoiseFromInputTrigger },
    { 0x86004007, BIFunc_GetVoiceHandle },
    { 0x8ce20cdd, BIFunc_StopCurrentVoice },
    { 0xb8bddedf, BIFunc_DebugTTYPrint },
    { 0xa374620e, BIFunc_AILog },
    { 0x4d412cd6, BIFunc_ScriptError },
    { 0xad26b30a, BIFunc_DoSomethingInteresting },
    { 0x452c5879, BIFunc_BreakPoint },
    { 0xfa951af7, BIFunc_PlayerSetCameraShake },
    { 0x32952724, BIFunc_PlayerStartCameraShake },
    { 0x4a90f4bf, BIFunc_PlayerStopCameraShake },
    { 0x42c2cc20, BIFunc_PlayerStartBackgroundCameraShake },
    { 0xc16452ea, BIFunc_PlayerStopBackgroundCameraShake },
    { 0x7d1760b3, BIFunc_PlayerSuperAimMode },
    { 0x3e612cca, BIFunc_PlayerCanCrouch },
    { 0x297bf47f, BIFunc_PlayerMotionShake },
    { 0x94caa3f6, BIFunc_PlayerScreenFlash },
    { 0xd9d2c490, BIFunc_PlayerScreenFadeIn },
    { 0xe3698cc8, BIFunc_PlayerScreenFadeOut },
    { 0x960318f6, BIFunc_PlayerTextureFadeIn },
    { 0x47f79979, BIFunc_PlayerTextureFadeOut },
    { 0x01aecd70, BIFunc_PlayerStartPath },
    { 0x8b2ed074, BIFunc_PlayerStopPath },
    { 0xfedfe1c9, BIFunc_DisplayPromptText },
    { 0x0c13b920, BIFunc_DisplayPromptInteger },
    { 0x735d53e8, BIFunc_AISendFlag },
    { 0xa9bda7aa, BIFunc_AISetStatusVar },
    { 0x3464b177, BIFunc_LoadOneShotSoundBank },
    { 0xc244d1d4, BIFunc_SetSoundZone },
    { 0x639712e4, BIFunc_GetWeaponInfo },
    { 0x44972e0b, BIFunc_AttachToProp },
    { 0x246c5e83, BIFunc_AttachAndAlignToProp },
    { 0xac1a7982, BIFunc_DetachFromProp },
    { 0x4b710232, BIFunc_DetachAllFromProp },
    { 0xd1716aab, BIFunc_AttachPlayerToProp },
    { 0x71b4af7b, BIFunc_DetachPlayerFromProp },
    { 0xf723b56b, BIFunc_AttachToSoldier },
    { 0x7f34a182, BIFunc_DetachFromSoldier },
    { 0xc7de0099, BIFunc_Soldier_DetachFromSoldier },
    { 0xbc9bcd2d, BIFunc_AttachToWaypoint },
    { 0x65c580e5, BIFunc_DetachFromWaypoint },
    { 0x59995ef7, BIFunc_AttachToAnimObject },
    { 0x07d4e19c, BIFunc_AttachToHierObject },
    { 0x168266f4, BIFunc_SendEventToAllAttached },
    { 0xc70c360b, BIFunc_AttachToSoldierEmptyHand },
    { 0xe6d2e978, BIFunc_GetPropById },
    { 0xebbcb029, BIFunc_AmbientTrack_Select },
    { 0x19d49737, BIFunc_AmbientTrack_Volume },
    { 0xff624707, BIFunc_AmbientTrack_Azimuth },
    { 0x324b4fac, BIFunc_UseBinoculars },
    { 0x05dbebf9, BIFunc_Soldier_SetupGrenadeShot },
    { 0x4ebf673d, BIFunc_CatchGrenade },
    { 0xd1aa7e61, BIFunc_GetGrenadeTimer },
    { 0x1fb4844d, BIFunc_SetGrenadeTimer },
    { 0xafa4973f, BIFunc_GiveEnemyGrenadeWeapon },
    { 0xc52a3e0a, BIFunc_Soldier_GiveEnemyGrenadeWeapon },
    { 0x09bf42de, BIFunc_SetMood },
    { 0xebb65033, BIFunc_SetExpression },
    { 0xace69eee, BIFunc_SetBlinkState },
    { 0xdbed8612, BIFunc_SetJawMotion },
    { 0xcc745189, BIFunc_SetMuzzleFireForPlayer },
    { 0xd5c54bc3, BIFunc_UpdateFragCount },
    { 0x0c31d8c4, BIFunc_UpdatePlayerStats },
    { 0x5bdb25c8, BIFunc_HierObjectPlayAnimation },
    { 0x548fb1cd, BIFunc_StaticObjectPlayAnimation },
    { 0xf3dccbc9, BIFunc_StartMotionPlayback },
    { 0xd413fa51, BIFunc_StopMotionPlayback },
    { 0xa74c7d58, BIFunc_ResumeMotionPlayback },
    { 0x22234704, BIFunc_ModifyMotionData },
    { 0x2f3eac00, BIFunc_EndLevel },
    { 0xe76f6e9d, BIFunc_AttachPlayerToMountedMachineGun },
    { 0xa2f7eb85, BIFunc_SetGrenadeSlot },
    { 0xa2fccdeb, BIFunc_CreateExplosion },
    { 0x84b6caf4, BIFunc_CreateExplosionAtAttachPoint },
    { 0xefec1dea, BIFunc_CreateImpact },
    { 0x53cb9a6d, BIFunc_GetBSObject },
    { 0xa2a416f9, BIFunc_ApplyForceToObject },
    { 0x2ea79a61, BIFunc_EjectPlayerFromObject },
    { 0xab822024, BIFunc_MechFollowPath },
    { 0x2a86c58a, BIFunc_MechSetPathFlag },
    { 0x290a77f0, BIFunc_MovingMechForceUpdateTrigger },
    { 0x55b117b6, BIFunc_MechSetFlag },
    { 0x6e063060, BIFunc_DebugInitFromTrigger },
    { 0xbf10d8e0, BIFunc_PlayVibrationEvent },
    { 0xcabd719f, BIFunc_BlockNewVibrations },
    { 0xaf06e673, BIFunc_FadeOut },
    { 0xdfa821b1, BIFunc_FadeIn },
    { 0x301c356d, BIFunc_AttachMMGProp },
    { 0xba8e27ed, BIFunc_DetachMMGProp },
    { 0x1c836d7f, BIFunc_AttachHierBaseToMMG },
    { 0x2a3733b8, BIFunc_SetDetonationTime },
    { 0x41742eb9, BIFunc_SetDetonationTimeForPlayerTurret },
    { 0x86d203b7, BIFunc_SetSingleAnimEndsEventDelivery },
    { 0x223af512, BIFunc_GetFogStart },
    { 0x86669509, BIFunc_GetFogEnd },
    { 0x7cfbf937, BIFunc_GetFogRed },
    { 0x6dd94ebc, BIFunc_GetFogGreen },
    { 0x60644b64, BIFunc_GetFogBlue },
    { 0x35bd54e1, BIFunc_SetFogParams },
    { 0x4037d02c, BIFunc_SetDefaultFogParams },
    { 0xa2fadd61, BIFunc_SetMotionBlur },
    { 0x28d728a5, BIFunc_SetMotionBlurDuration },
    { 0xa7ad8956, BIFunc_ReverseParticleVsTranslucentSorting },
    { 0x8592038d, BIFunc_SetFarClipPlane },
    { 0xbb77ce51, BIFunc_SetHeadTrackPlayer },
    { 0xc1a14ec2, BIFunc_SetMGWaypointFlag },
    { 0x070e747a, BIFunc_PlayerForceToWeapon },
    { 0xdb912483, BIFunc_RegisterAlarm },
    { 0x340a992e, BIFunc_UnregisterAlarm },
    { 0x94777a7f, BIFunc_GetClosestAlarm },
    { 0x006d68e1, BIFunc_AlarmIsAvailable },
    { 0xd7ff37a1, BIFunc_SetAlarmOccupy },
    { 0x094ce95b, BIFunc_IsAlarmActivated },
    { 0x09b6286c, BIFunc_SetAlarmActivated },
    { 0x9a1d5549, BIFunc_EjectHelmet },
    { 0xcb5ce5bd, BIFunc_SetInShadow },
    { 0xef59bf71, BIFunc_ResetMMG },
    { 0x13c0186c, BIFunc_RegisterMountedMachineGun },
    { 0x2ac4d36a, BIFunc_DeregisterMountedMachineGun },
    { 0xb1f4eb62, BIFunc_GetMountedMachineGunByLinkCode },
    { 0xda73403d, BIFunc_ArrivedAtMMG },
    { 0xd5c99c26, BIFunc_CantReachMMG },
    { 0xaafc5385, BIFunc_RegisterMMGFeeder },
    { 0x8e7b077a, BIFunc_GetMMGFeederByLinkCode },
    { 0x3816b4b0, BIFunc_HitFromBehindMMG },
    { 0xf5db6b1c, BIFunc_ModifyTotalKillableEnemyCount },
    { 0x8f0de4a2, BIFunc_ChangePlayersTeam },
    { 0xa1bf996f, BIFunc_ChangeNPCTeam },
    { 0x4a384f65, BIFunc_AISetTeam },
    { 0x1e807eff, BIFunc_UnhingeCameraPitch },
    { 0xeffb33a0, BIFunc_TogglePlayerVsTriggerChecks },
    { 0x10f65ab2, BIFunc_GetFlexProperty },
    { 0x3514e41a, BIFunc_LoadCompartment },
    { 0x49aaa75a, BIFunc_IsInAnyOtherCompartment },
    { 0x542d38cb, BIFunc_AISetHighLevelState },
    { 0x04084eb7, BIFunc_SoldierSetScriptHighLevelState },
    { 0x53a98dfe, BIFunc_AIChooseBehavior },
    { 0xb627cbc8, BIFunc_AIChooseNewBehavior },
    { 0xdd22f2ba, BIFunc_AIStartBehavior },
    { 0x31ce2c97, BIFunc_AIStopBehavior },
    { 0x6c6bff81, BIFunc_AIClearBehavior },
    { 0x7de64c09, BIFunc_AIGetBehaviorCapability },
    { 0xb114d1ac, BIFunc_AIGetPreviousBehaviorType },
    { 0xf044f481, BIFunc_AIGetPreviousBehaviorScript },
    { 0x53ee9914, BIFunc_AISetPreviousBehaviorScript },
    { 0xf70fe1e5, BIFunc_AIGetNextBehaviorType },
    { 0xf726767a, BIFunc_AIGetNextBehaviorScript },
    { 0x3b512ff7, BIFunc_AIFinishedBehavior },
    { 0x227e2384, BIFunc_AIIsBehaviorEnabled },
    { 0xff8e5de9, BIFunc_AIEnableBehavior },
    { 0x56f9f37c, BIFunc_AIDisableBehavior },
    { 0xa88a49de, BIFunc_Soldier_AIEnableBehavior },
    { 0xee135267, BIFunc_Soldier_AIDisableBehavior },
    { 0x9de3047e, BIFunc_EmergencyTeleportToPlayer },
    { 0x2139c8c6, BIFunc_TeleportToPlayerByNavPoint },
    { 0xf9881550, BIFunc_EnterBuddyTeleportArea },
    { 0xf20dafa0, BIFunc_ExitBuddyTeleportArea },
    { 0x38a5382b, BIFunc_IsBuddyInArea },
    { 0xf3d8da9d, BIFunc_Soldier_SetCurrentWeapon },
    { 0xc1cea884, BIFunc_Soldier_GetCurrentWeapon },
    { 0xc47f417e, BIFunc_Soldier_GetWeaponType },
    { 0x00ea99f1, BIFunc_Soldier_GetLocomotionInfo },
    { 0x132e37cc, BIFunc_Soldier_EnableSkeletalPartition },
    { 0x8daf3d88, BIFunc_Soldier_DisableSkeletalPartition },
    { 0x8530e7e0, BIFunc_Soldier_CreateImpact },
    { 0xce5ddf9f, BIFunc_Soldier_CreateExplosion },
    { 0xeda296f1, BIFunc_SetAccuracy },
    { 0x88e81ac7, BIFunc_AnimObject_SetAnimCallback },
    { 0xce2b57f1, BIFunc_SignalBuddyLeadCheckpointReached },
    { 0x8f09ca7f, BIFunc_SignalBuddyLeadCheckpointReachedByPlayer },
    { 0x9a142d42, BIFunc_GetBuddyLeadCheckpointFromID },
    { 0x8aebf775, BIFunc_RegisterBuddyFollowObject },
    { 0x2347c70f, BIFunc_BuddyCantReachTarget },
    { 0xa1b38ab2, BIFunc_BuddyFinishedMovingAway },
    { 0x04b6396a, BIFunc_SetDistances },
    { 0x1ab5d672, BIFunc_GetDistanceToPlayer },
    { 0xf4ab1e20, BIFunc_RegisterGagAction },
    { 0xdfa60a4d, BIFunc_StartGag },
    { 0x57dd356c, BIFunc_StartGagCRC },
    { 0x7de278e3, BIFunc_StartScriptedBehavior },
    { 0x95a45f04, BIFunc_StopScriptedBehavior },
    { 0x10e605d5, BIFunc_SetScriptedBehaviorCapability },
    { 0x3b5ceb30, BIFunc_SetScriptedBehaviorType },
    { 0x3a72ccef, BIFunc_GetScriptedBehaviorType },
    { 0x7a0b1ea3, BIFunc_GrenadeResponseFinished },
    { 0x97a2ce76, BIFunc_HasPistol },
    { 0xae156074, BIFunc_SwordDrawn },
    { 0x28b9e624, BIFunc_ValidationBuild },
    { 0x959d5d22, BIFunc_StartSlowMOH },
    { 0xff5356ae, BIFunc_StopSlowMOH },
    { 0xf0b61b98, BIFunc_GetAnimatedTextureCRC },
    { 0x30c1e18a, BIFunc_InitializeAnimatedTexture },
    { 0xed643d17, BIFunc_SetAnimatedTextureState },
    { 0xfb0fd321, BIFunc_SetAnimatedTextureFrame },
    { 0xd3cfa6e4, BIFunc_SetAnimatedTextureFrameRate },
    { 0x7bdd12cc, BIFunc_ResetAnimatedTexture },
    { 0x72a95ba3, BIFunc_AdvanceAnimatedTexture },
    { 0xc74b51fe, BIFunc_AddFilmCanister },
    { 0xfcee887e, BIFunc_HasFilmCanister },
    { 0xc0328d26, BIFunc_HasAnyFilmCanister },
    { 0x3c3f777d, BIFunc_AddReplayItem },
    { 0xa4c4dbcd, BIFunc_HasReplayItem },
    { 0xdbac5f29, BIFunc_GiveCheatNumber },
    { 0x1b9e2dc6, BIFunc_RegisterSavePoint },
    { 0x25247596, BIFunc_PerformSavePointResponse },
    { 0xdc0b5334, BIFunc_SerializeValue },
    { 0x71f65827, BIFunc_SerializingIn },
    { 0xb6c48e7b, BIFunc_SerializingOut },
    { 0x6e5b9a47, BIFunc_Serializable },
    { 0xb0e5587d, BIFunc_SerializeData },
    { 0x46655040, BIFunc_SaveGagState },
    { 0x7470d41c, BIFunc_SetJapanese },
    { 0xb2509031, BIFunc_RegisterMovie },
    { 0x6108fd7d, BIFunc_CreateMPRankedAmmoWeapon },
    { 0x00e434df, BIFunc_CreateMPHealth },
    { 0x65831e9c, BIFunc_MPGetPlayerBody },
    { 0x88e4e169, BIFunc_MPGetPlayerVelocity },
    { 0x24eaa892, BIFunc_SetMMGLocation },
    { 0xd7739a0b, BIFunc_AttachPlayerToPropCoop },
    { 0x8dd0141f, BIFunc_AttachPlayerToPropCoop2 },
    { 0xb155a35a, BIFunc_AttachPlayerIDToPropCoop },
    { 0x0618f7da, BIFunc_DetachPlayerFromPropCoop },
    { 0xc7d24270, BIFunc_IsPlayerAttached },
    { 0xce26e187, BIFunc_GetDistanceBetweenPlayers },
    { 0x03ac20fe, BIFunc_ForcePlayersApart },
    { 0x2718425f, BIFunc_ForcePlayersCrouch },
    { 0x6d2e3e72, BIFunc_ForcePlayersStand },
    { 0x605c2cc9, BIFunc_ForceTriggeringPlayerCrouch },
    { 0x9b8fd79c, BIFunc_ForceTriggeringPlayerStand },
    { 0x6c2ff24c, BIFunc_GetActionedPlayerID },
    { 0xa161c199, BIFunc_GetTriggeringPlayerID },
    { 0x01aa6c78, BIFunc_CreateParticleSystemAtPlayer },
    { 0x717eff2f, BIFunc_CreateLightAtPlayer },
    { 0xf410801a, BIFunc_UpdateFirePosition },
    { 0x1ec13fec, BIFunc_AttachPlayerToMountedMachineGunCoop },
    { 0xe19a8cdb, BIFunc_PlayerActivateLookatTriggerCoop },
    { 0x04850e2e, BIFunc_PlayerDeactivateLookatTriggerCoop },
    { 0x050086cf, BIFunc_PlayerStartLookAtCoop },
    { 0x47666992, BIFunc_AttachTriggeringPlayerToMMG },
    { 0xf0aa0110, BIFunc_DetachTriggeringPlayer },
    { 0xde660bd9, BIFunc_IsPlayerUsingHierMMG },
    { 0x9ff5a511, BIFunc_IsPlayerFiringWeapon },
    { 0x3a4cb007, BIFunc_ArePlayersAttachedToHierMMG },
    { 0xa0fc340f, BIFunc_ForcePlayerWarpToStartPoint },
    { 0x12096aa7, BIFunc_GetMMGPlayerID },
    { 0x1a2dedf7, BIFunc_SetParanoiaParameters },
    { 0x890e0650, BIFunc_RegisterCompartmentTrigger },
    { 0x2cd78c66, BIFunc_MPAddBotHealth },
    { 0x0ade0a43, BIFunc_SetSplitScreen },
    { 0xb994041f, BIFunc_AssignCptDistances },
    { 0xaa211c0e, BIFunc_ForcePlayerWarp },
    { 0x845bfd54, BIFunc_SetForceWarpTriggerActiveStatus },
    { 0xb7ff2bbc, BIFunc_ForcePlayerWarpToStartPointID },
    { 0x9ca3d3ae, BIFunc_ActivateEOWCheck },
    { 0x0fce79a8, BIFunc_DeactivateEOWCheck },
    { 0x31098e09, BIFunc_CoopForcedCompartmentLoad },
    { 0x2d88d03b, BIFunc_LoadCompartmentAndWarpIfNecessary },
    { 0xb2319a8c, BIFunc_DoCatchup },
    { 0xcd1b60c8, BIFunc_RegisterCompartmentWarpTrigger },
    { 0x57c19022, BIFunc_RegisterCheckPointTrigger },
    { 0x041811c8, BIFunc_DisplayTutorialText },
    { 0x5c617382, BIFunc_KillTutorialText },
    { 0xf2cb67e0, BIFunc_DisplayBIGPromptText },
    { 0x4058158c, BIFunc_ToggleTutorialIcon },
    { 0x66e6aa53, BIFunc_CoopTimedTaskTrigger },
    { 0x2474d725, BIFunc_HasTimedTaskFinished },
    { 0x86636e62, BIFunc_CoopTimedTaskTriggerDelay },
    { 0xcf08220a, BIFunc_IsPlayerLooking },
    { 0xcf9d2f8d, BIFunc_HowManyPlayersAttached },
    { 0xfdf7b50b, BIFunc_BotDeath },
    { 0x3d2df404, BIFunc_CoopChangePlayerSkin },
    { 0x2b658c66, BIFunc_PlayerHolsterWeapon },
    { 0xded9d749, BIFunc_LinkPlayerRespawnToPoint },
    { 0xf7a0aee4, BIFunc_PlayerLookAtMech },
    { 0x01ba51cf, BIFunc_PlayerLockInPlace },
    { 0x90bb233f, BIFunc_InCoop },
    { 0x59d67400, BIFunc_IsVisibleToPlayers },
    { 0x54b46f75, BIFunc_PlayerExcludeCollision },
    { 0xf1627e1b, BIFunc_SetAvatarMMGOffset },
    { 0x1fe54bb5, BIFunc_IsPlayerUsingMMG },
    { 0xee4ff5b2, BIFunc_BotDoneReloading },
};

CPlayerObject *g_pTriggeringPlayer = 0;
int g_numHints = 0;
int g_lastHintDisplayed = 0;
// The original has these two unnamed values here (the cosines of 30 and 40 degrees). Nothing in the executable reads them.
static float unknown_802c476c = 0.866f;
static float unknown_802c4770 = 0.766f;
static int g_iHintBufferIndex = 0;
int g_CurrentMission = -1;
int g_CurrentLevel = -1;
int g_CurrentSoundBank = -1;
static MPWeaponSetResource *g_pMPWeaponSet = 0;
static BSSchedule g_DistanceToTargetSchedule;
static BSSchedule g_TargetSearchSchedule;
static BSSchedule g_TargetCheckSchedule;
static BSSchedule g_CorpseSearchSchedule;
static BSSchedule g_CheckObjectsInsideRangeSchedule;
static BSSchedule g_CheckObjectsOutsideRangeSchedule;
static BSSchedule g_CheckObjectsInsideAngularRangeSchedule;
static BSSchedule g_CheckObjectsOutsideAngularRangeSchedule;
static BSSchedule g_PositionSchedule;
static BSSchedule g_CheckObjectsInsideRangeSchedule_Secondary;
static BSSchedule g_CheckObjectsOutsideRangeSchedule_Secondary;
static PopUpMessage g_popUpMessage;
BSBuiltinView *g_pBuiltInFunctions;
PopUpMessageHandler *g_pPopUpMessageHandler;
int g_CurrentHintPrompts[20];
int g_iCurrentBIFIndex;
int g_pNumBuiltInFunctions;
static char g_szHintBuffer[8][80];
unsigned char g_pGenericSoundMemory[80];
int g_iHighestObjectiveNumber;
static int g_prompt = 0;
static int g_promptstart = 19;
static char g_promptBuffer[20][80];
static char *g_promptCursor = g_promptBuffer[0];
static int g_promptLineWidth = 40;
static int g_promptMaxSize = 48;
static int g_promptColumn = 0;

// CRC of a path's base name, as used to name assets from script strings.
unsigned int AssetCRC(char *name) {
    char base[256];
    GetBaseName(name, base);
    return GetStringCRC(base);
}

struct BuiltinData {
    int unknown; // The loader leaves the first word untouched.
    int version, checksum, count;
    BSBuiltinView *functions;
};

static inline bool IsMissionOneLevel16() {
    bool matches = false;
    if (g_GameSettings.profile->saveData.mission == 1)
        matches = g_GameSettings.profile->saveData.level == 16;
    return matches;
}

int BSInitBIFuncs() {
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)1, 0);
    BuiltinData *data = (BuiltinData *)TLT_LoadFileFromLevelBigFile((const char *)(*resource->data)->values[0], 0);
    ChangeEndian(data->version);
    ChangeEndian(data->checksum);
    ChangeEndian(data->count);
    ChangeEndian(data->functions);
    BSBuiltinView *functions = (BSBuiltinView *)((char *)data + (int)data->functions);
    for (int i = 0; i < data->count; ++i) {
        ChangeEndian(functions[i].crc);
        ChangeEndian(functions[i].field08);
        ChangeEndian(functions[i].stackAdjustment);
        ChangeEndian(functions[i].argumentCount);
    }
    if (data->version != 30) {
        DebugMsg("Version error on bif data file\n");
        DebugMsg("  engine version = %d.  file version = %d\n", 30, data->version);
        DebugMsg("  The script compiler and/or the engine needs to be updated\n");
    }
    if (data->checksum != 300704) {
        DebugMsg("Checksum error on bif data file\n");
        DebugMsg("  engine checksum = %d.  file checksum = %d\n", 300704, data->checksum);
        DebugMsg("  Scripts need to be rebuilt or the engine needs to be built with a new bsstruct.h\n");
    }
    // Re-read the offset after converting the records and reporting any diagnostics.
    data->functions = (BSBuiltinView *)((char *)data + (int)data->functions);
    g_pBuiltInFunctions = data->functions;
    g_pNumBuiltInFunctions = data->count;
    for (int i = 0; i < data->count; ++i)
        g_pBuiltInFunctions[i].function = BSBifuncInvalid;
    for (int i = 0; i < data->count; ++i) {
        for (int j = 0; j < 583; ++j) {
            if (g_BIFCRCArray[j].crc == g_pBuiltInFunctions[i].crc) {
                g_pBuiltInFunctions[i].function = g_BIFCRCArray[j].function;
                break;
            }
        }
    }
    g_SoundMan.GetSchedule().Init();
    g_SoundMan.paused = 0;
    g_DistanceToTargetSchedule.Init(DoDistanceToTarget, 5, 1);
    if (g_bCoopMultiplayer)
        g_TargetSearchSchedule.Init(DoTargetSearch, 3, 1);
    else
        g_TargetSearchSchedule.Init(DoTargetSearch, 5, 1);
    g_TargetCheckSchedule.Init(DoTargetCheck, 5, 7);
    g_CorpseSearchSchedule.Init(DoCorpseSearch, 5, 29);
    g_CheckObjectsInsideRangeSchedule.Init(DoCheckObjectsInsideRange, 5, 1);
    g_CheckObjectsOutsideRangeSchedule.Init(DoCheckObjectsOutsideRange, 5, 1);
    g_CheckObjectsInsideAngularRangeSchedule.Init(DoCheckObjectsInsideAngularRange, 5, 1);
    g_CheckObjectsOutsideAngularRangeSchedule.Init(DoCheckObjectsOutsideAngularRange, 5, 1);
    g_PositionSchedule.Init(DoPositionCheck, 5, 1);
    g_CheckObjectsInsideRangeSchedule_Secondary.Init(DoCheckObjectsInsideRange, 5, 1);
    g_CheckObjectsOutsideRangeSchedule_Secondary.Init(DoCheckObjectsOutsideRange, 5, 1);
    g_pPopUpMessageHandler = new ("source/ai_script/bsbifunc.cpp:497") PopUpMessageHandler(g_systemFileData[1].name, g_systemFileData[0].name, g_systemFileData[2].name);
    g_pPopUpMessageHandler->LoadSubtitles(g_systemFileData[4].name,
        g_systemFileData[3].name, g_systemFileData[5].name);
    *(unsigned int *)(g_pGenericSoundMemory + 76) = 0xaeaeaeae;
    g_numHints = 0;
    if (g_bInMultiplayerMode && !IsMissionOneLevel16()) {
        if (g_levelWeaponSetID < 1 || g_levelWeaponSetID > 15) {
            DebugMsg("Invalid weapon set ID (%d)! Defaulting to 1... \n\n\n", g_levelWeaponSetID);
            g_levelWeaponSetID = 1;
        }
        g_pMPWeaponSet = (MPWeaponSetResource *)TLT_FindNextResourceByTypeAndVal(
            (TLTResourceID)13, 0, g_levelWeaponSetID, 0);
    } else {
        g_pMPWeaponSet = 0;
    }
    return 0;
}

int BSResetBIFuncs() {
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)1, 0);
    TLT_LoadFileFromLevelBigFile((const char *)(*resource->data)->values[0], 0);
    g_SoundMan.GetSchedule().Init();
    g_SoundMan.paused = 0;
    g_DistanceToTargetSchedule.Reset(DoDistanceToTarget, 5, 1);
    if (g_bCoopMultiplayer)
        g_TargetSearchSchedule.Reset(DoTargetSearch, 3, 1);
    else
        g_TargetSearchSchedule.Reset(DoTargetSearch, 5, 1);
    g_TargetCheckSchedule.Reset(DoTargetCheck, 5, 7);
    g_CorpseSearchSchedule.Reset(DoCorpseSearch, 5, 29);
    g_CheckObjectsInsideRangeSchedule.Reset(DoCheckObjectsInsideRange, 5, 1);
    g_CheckObjectsOutsideRangeSchedule.Reset(DoCheckObjectsOutsideRange, 5, 1);
    g_CheckObjectsInsideAngularRangeSchedule.Reset(DoCheckObjectsInsideAngularRange, 5, 1);
    g_CheckObjectsOutsideAngularRangeSchedule.Reset(DoCheckObjectsOutsideAngularRange, 5, 1);
    g_PositionSchedule.Reset(DoPositionCheck, 5, 1);
    g_CheckObjectsInsideRangeSchedule_Secondary.Reset(DoCheckObjectsInsideRange, 5, 1);
    g_CheckObjectsOutsideRangeSchedule_Secondary.Reset(DoCheckObjectsOutsideRange, 5, 1);
    if (g_pPopUpMessageHandler) {
        delete g_pPopUpMessageHandler;
        g_pPopUpMessageHandler = 0;
    }
    g_pPopUpMessageHandler = new PopUpMessageHandler(g_systemFileData[1].name,
        g_systemFileData[0].name, g_systemFileData[2].name);
    g_pPopUpMessageHandler->LoadSubtitles(g_systemFileData[4].name,
        g_systemFileData[3].name, g_systemFileData[5].name);
    *(unsigned int *)(g_pGenericSoundMemory + 76) = 0xaeaeaeae;
    g_numHints = 0;
    return 0;
}

int BSCleanUpBIFuncs() {
    g_DistanceToTargetSchedule.Shutdown();
    g_TargetSearchSchedule.Shutdown();
    g_TargetCheckSchedule.Shutdown();
    cSoundMan &sound = g_SoundMan;
    SNDstopall();
    sound.GetSchedule().Shutdown();
    sound.PurgeStreams();
    g_CorpseSearchSchedule.Shutdown();
    g_CheckObjectsInsideRangeSchedule.Shutdown();
    g_CheckObjectsOutsideRangeSchedule.Shutdown();
    g_CheckObjectsInsideAngularRangeSchedule.Shutdown();
    g_CheckObjectsOutsideAngularRangeSchedule.Shutdown();
    g_PositionSchedule.Shutdown();
    g_CheckObjectsInsideRangeSchedule_Secondary.Shutdown();
    g_CheckObjectsOutsideRangeSchedule_Secondary.Shutdown();
    if (g_pPopUpMessageHandler)
        delete g_pPopUpMessageHandler;
    return 0;
}

int BSUpdateBIFuncs() {
    g_DistanceToTargetSchedule.Update();
    g_TargetSearchSchedule.Update();
    g_TargetCheckSchedule.Update();
    g_CorpseSearchSchedule.Update();
    g_CheckObjectsInsideRangeSchedule.Update();
    g_CheckObjectsOutsideRangeSchedule.Update();
    g_CheckObjectsInsideAngularRangeSchedule.Update();
    g_CheckObjectsOutsideAngularRangeSchedule.Update();
    g_PositionSchedule.Update();
    g_CheckObjectsInsideRangeSchedule_Secondary.Update();
    g_CheckObjectsOutsideRangeSchedule_Secondary.Update();
    return 0;
}

void BSBifuncInvalid(int **stack, void *) {
    DebugMsg("WARNING: Your engine has no implementation for BIF CRC 0x%x\n...ignoring\n",
             g_pBuiltInFunctions[g_iCurrentBIFIndex].crc);
    DebugMsg("  look in source\\ai_script\\bsbifunc.h for string name of BIF CRC\n");
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_EnablePartition(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int which = *(*stack - (count - 2));
    int enable = *(*stack - (count - 3));
    CSoldierObject *object = soldier->gameObject->GetSceneNode()->AsSoldierObject();
    CSoldierObject::Partition partition = CSoldierObject::PartitionNone;
    switch (which) {
    case 1:
        partition = CSoldierObject::Partition2;
        break;
    case 2:
        partition = CSoldierObject::Partition3;
        break;
    }
    if (enable)
        object->EnableSkeletalPartition(partition);
    else
        object->DisableSkeletalPartition(partition);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_MPSetAiming(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ISceneNode *node = (ISceneNode *)*(*stack - (count - 1));
    bool enable = *(bool *)(*stack - (count - 2));
    ((CAnimObjectInterface *)node->AsAnimatedPlayerObject())->EnableAimModifier(enable);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_EnablePartitionOnOther(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int which = *(*stack - (count - 1));
    int enable = *(*stack - (count - 2));
    ISceneNode *other = (ISceneNode *)*(*stack - (count - 3));
    CSoldierObject *object = other->AsSoldierObject();
    CSoldierObject::Partition partition = CSoldierObject::PartitionNone;
    switch (which) {
    case 1:
        partition = CSoldierObject::Partition2;
        break;
    case 2:
        partition = CSoldierObject::Partition3;
        break;
    }
    if (enable)
        object->EnableSkeletalPartition(partition);
    else
        object->DisableSkeletalPartition(partition);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetAnimationStatePartitionOnOther(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    const char *state = (const char *)*(*stack - (count - 1));
    int flags = *(*stack - (count - 2));
    ISceneNode *other = (ISceneNode *)*(*stack - (count - 3));
    int which = *(*stack - (count - 4));
    CSoldierObject::Partition partition;
    if (which == 1)
        partition = CSoldierObject::Partition2;
    else if (which == 2)
        partition = CSoldierObject::Partition3;
    else
        partition = CSoldierObject::Partition1;
    other->AsSoldierObject()->SetAnimationState(state, flags, partition);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetAnimationStateOnOther(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    const char *state = (const char *)*(*stack - (count - 1));
    int flags = *(*stack - (count - 2));
    CAnimObjectInterface *other = (CAnimObjectInterface *)*(*stack - (count - 3));
    other->SetAnimationState(state, flags);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetAnimationOnHierObject(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = *(*stack - (count - 1));
    const char *state = (const char *)*(*stack - (count - 2));
    int flags = *(*stack - (count - 3));
    CStaticObject *sub = g_pBSObject->gameObject->GetSceneNode()->AsHierObject()->GetSubObject(index);
    ((CHierObject *)sub)->SetAnimationState(state, flags);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetAnimationState(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    const char *state = (const char *)*(*stack - (count - 1));
    int flags = *(*stack - (count - 2));
    ((CAnimObjectInterface *)((ISceneNode *)object)->AsAnimObject())->SetAnimationState(state, flags);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetAnimationStateOnPartition(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    CSoldierObject *object = soldier->gameObject->GetSceneNode()->AsSoldierObject();
    const char *state = (const char *)*(*stack - (count - 2));
    int flags = *(*stack - (count - 3));
    int which = *(*stack - (count - 4));
    CSoldierObject::Partition partition;
    if (which == 1)
        partition = CSoldierObject::Partition2;
    else if (which == 2)
        partition = CSoldierObject::Partition3;
    else
        partition = CSoldierObject::Partition1;
    object->SetAnimationState(state, flags, partition);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayWeaponAnimation(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    char *animation = (char *)*(*stack - (count - 1));
    int mode = *(*stack - (count - 2));
    CPlayerWeaponObject *weapon = (CPlayerWeaponObject *)*(*stack - (count - 3));
    CPlayerWeaponObject::Partition partition = (CPlayerWeaponObject::Partition)(*(*stack - (count - 4)) == 4);
    char state[256];
    sprintf(state, "PlayerWeapon\\%s\\%s:%s", weapon->name, weapon->name, animation);
    weapon->SetAnimationState(state, mode, partition);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayWeaponBringInSound(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CPlayerWeaponObject *source = (CPlayerWeaponObject *)*(*stack - (count - 1));
    CWeapon *weapon = source->weapon;
    ChangeWeaponSoundEvent storage;
    ChangeWeaponSoundEvent &event = storage;
    event.field_3c = weapon->GetWeaponSoundType();
    int result = event.ChangeWeaponSoundEvent::SendEvent();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_PlayTurnAnimation(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    const char *state = (const char *)*(*stack - (count - 1));
    int flags = *(*stack - (count - 2));
    float angle = *(float *)(*stack - (count - 3));
    CSoldierObject *soldier = ((ISceneNode *)((ISceneNode *)object)->AsAnimObject())->AsSoldierObject();
    soldier->SpecifyTurnAngle(angle);
    ((CAnimObjectInterface *)soldier)->SetAnimationState(state, flags);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetAnimCallback(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ((CAnimObjectInterface *)object)->SetAnimCallback((EAnimCallback)args[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetAnimCallbackOnOther(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *other = (BSObject *)*(*stack - (count - 1));
    EAnimCallback callback = (EAnimCallback)*(*stack - (count - 2));
    ((CAnimObjectInterface *)other->gameObject->GetSceneNode())->SetAnimCallback(callback);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetAnimAdjust(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *animated = (BSObject *)*(*stack - (count - 1));
    BSObject *location = (BSObject *)*(*stack - (count - 2));
    bool flag = *(bool *)(*stack - (count - 3));
    CMatrix matrix;
    CMatrix *m = &matrix;
    location->nativeObject->GetRotationMatrix(*m);
    float x, y, z;
    m->ToEulerXYZ(x, y, z);
    CVector3 position;
    location->nativeObject->GetPosition(position);
    animated->gameObject->GetSceneNode()->AsAnimObject()->StartAnimAdjust(position, z, flag);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetAllowAnimationTranslation(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)*(*stack - (count - 1));
    int allow = *(*stack - (count - 2));
    if (!target)
        target = g_pBSObject;
    if (target && target->gameObject && target->gameObject->GetSceneNode() && target->gameObject->GetSceneNode()->AsAnimObject())
        target->gameObject->GetSceneNode()->AsAnimObject()->allowAnimationTranslation = allow;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetJapanese(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ((CSoldierObject *)object)->japanese = args[1];
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DoSomethingInteresting(int **stack, void *object) {
    CVector3 position;
    g_camera.GetPosition(position);
    ((CAnimObjectInterface *)object)->SetMoveTarget(position);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AISetupTargetMatchList(int **stack, void *object) {
    CAIObject *ai = (CAIObject *)((ISceneNode *)object)->GetAIObject();
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    aistatus_match **list = (aistatus_match **)*(*stack - (count - 1));
    int size = *(*stack - (count - 2));
    ai->SetupTargetMatchList(*list, size);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIChooseTarget(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float time = *(float *)&args[1];
    int result = ((ISceneNode *)object)->GetAIObject()->ChooseTarget(time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

// A null target clears both target kinds. In single player an AI target is set
// directly and anything else becomes a script target; in multiplayer only AI
// targets are accepted. The targeting address test is kept as observed.
int ChooseTargetByID(CAIObject *ai, BSObject *target) {
    int chosen = 0;
    if (!target) {
        ai->targeting.SetTarget(0);
        ai->targeting.SetNonAITarget(0);
    } else {
        CAIObject *other;
        if (target->gameObject && target->gameObject->GetSceneNode())
            other = target->gameObject->GetSceneNode()->GetAIObject();
        else
            other = 0;
        if (!g_bInMultiplayerMode) {
            if (other)
                ai->targeting.SetTarget(other);
            else
                ai->targeting.SetNonAITarget(target);
            chosen = 1;
        } else if (other && &ai->targeting) {
            ai->targeting.SetTarget(other);
            chosen = 1;
        } else
            chosen = 0;
    }
    return chosen;
}

void BIFunc_AIChooseTargetByID(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)args[1];
    int result = ChooseTargetByID(((ISceneNode *)object)->GetAIObject(), target);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_Soldier_AIChooseTargetByID(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    BSObject *target = (BSObject *)*(*stack - (count - 2));
    int result = ChooseTargetByID(soldier->gameObject->GetSceneNode()->GetAIObject(), target);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_RegisterLocationTarget(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CAITargeting::RegisterLocationTarget(*(*stack - (count - 1)), *(bool *)(*stack - (count - 2)),
                                         (ETeam)*(*stack - (count - 3)), g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DeRegisterLocationTarget(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int id = args[1];
    if (id == -1)
        id = (int)g_pBSObject;
    CAITargeting::DeRegisterLocationTarget(id);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetLocationTarget(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    _LocationTargetInfo target = CAITargeting::GetLocationTarget(*(*stack - (count - 2)));
    soldier->gameObject->GetSceneNode()->GetAIObject()->targeting.SetNonAITarget(target.object);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AISetHearingRadius(int **stack, void *object) {
    CAIObject *ai = ((ISceneNode *)object)->GetAIObject();
    ai->parameters.hearingRadius = reinterpret_cast<float *>(*stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount)[1];
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIGetSoldierMatchListStruct(int **stack, void *object) {
    CAIObject::MatchList *matchList = &((ISceneNode *)object)->GetAIObject()->matchList;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)matchList;
}

void BIFunc_AIStartSplinePathWalk(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned int id = *(*stack - (count - 1));
    bool forward = *(bool *)(*stack - (count - 2));
    CAIFilterObject *filter = ((ISceneNode *)object)->GetAIDoodad()->filter;
    CAISplinePath *path = g_aigAIFilterGlobalObject.GetSplinePath(id, forward);
    filter->object->splinePath.StartSplinePathWalkForward(path);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_IsOnAStarMesh(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *object = (BSObject *)args[1];
    CVector3 position;
    object->gameObject->GetSceneNode()->GetPosition(position);
    int result = AIPathFinding::IsPointOnNetwork(position);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_IsNearbyPositionOnAStarMesh(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    ECollisionTestDirection arg0 = (ECollisionTestDirection)*(*stack - (count - 2));
    float arg1 = *(float *)&*(*stack - (count - 3));
    int result = soldier->gameObject->GetSceneNode()->GetAIObject()->IsNearbyPositionOnAStarMesh(arg0, arg1);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_Soldier_AIStartSplinePathWalk(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    unsigned int id = *(*stack - (count - 2));
    bool forward = *(bool *)(*stack - (count - 3));
    CAIFilterObject *filter = soldier->gameObject->GetSceneNode()->GetAIDoodad()->filter;
    CAISplinePath *path = g_aigAIFilterGlobalObject.GetSplinePath(id, forward);
    filter->object->splinePath.StartSplinePathWalkForward(path);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIStopSplinePathWalk(int **stack, void *object) {
    ((ISceneNode *)object)->GetAIObject()->splinePath.StopSplinePathWalk();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_AIStopSplinePathWalk(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    (&soldier->gameObject->GetSceneNode()->GetAIObject()->splinePath)->StopSplinePathWalk();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIContinueSplinePathWalk(int **stack, void *object) {
    ((ISceneNode *)object)->GetAIObject()->splinePath.ContinueSplinePathWalk();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_AIContinueSplinePathWalk(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    (&soldier->gameObject->GetSceneNode()->GetAIObject()->splinePath)->ContinueSplinePathWalk();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AILoopSplinePathWalk(int **stack, void *object) {
    ((ISceneNode *)object)->GetAIObject()->splinePath.LoopSplinePathWalk();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// Inferred inline helper: copies the current target, then measures to the copy.
static inline float DistanceToTargetXY(CAIFilterObject *filter) {
    CAITarget target;
    CAIObject *ai = filter->object;
    target = ai->targeting.target;
    return ai->GetDistanceSquaredXYReal(target);
}

void BIFunc_AIGetDistanceToTargetXY(int **stack, void *object) {
    float value = DistanceToTargetXY(((ISceneNode *)object)->GetAIDoodad()->filter);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = value;
    **stack = *(int *)&result;
}

void BIFunc_AIGetDistanceToTargetXYZ(int **stack, void *object) {
    float distance = ((ISceneNode *)object)->GetAIObject()->targeting.GetDistanceToTargetSquaredXYZReal();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = distance;
    **stack = *(int *)&result;
}

void BIFunc_AIStartAStarPathWalk(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)*(*stack - (count - 1));
    EAStarDestinationInfo info = (EAStarDestinationInfo)*(*stack - (count - 2));
    int result = ((ISceneNode *)object)->GetAIObject()->areaPathFinding.StartAStarPathWalk(target, info);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AIStartAStarPathWalkToLastPositionOnNetwork(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int started = 0;
    BSObject *target = (BSObject *)args[1];
    CAIObject *ai = ((ISceneNode *)object)->GetAIObject();
    CVector3 point;
    target->gameObject->GetSceneNode()->GetAIObject()->areaPathFinding.GetClosestPositionOnAStar(&point);
    if (!(ai->physics.position.DistanceSquared(point) <= 1.0f)) {
        SetMovePoint(MovePointType3, (ISceneNode *)object, point, 1.2f);
        started = ai->areaPathFinding.StartAStarPathWalk(AStarDestinationUnknown);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = started;
}

void BIFunc_AtClosestPointToPlayerOffNetwork(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *player = (BSObject *)*(*stack - (count - 1));
    BSObject *soldier = (BSObject *)*(*stack - (count - 2));
    CVector3 closest;
    CVector3 position;
    soldier->gameObject->GetSceneNode()->GetAIObject()->areaPathFinding.GetClosestPositionOnAStar(&closest);
    player->gameObject->GetSceneNode()->GetPosition(position);
    float distance = position.DistanceSquared(closest);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = distance < 4.0f;
}

void BIFunc_AIStartAStarPathWalkToMovePoint(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    EAStarDestinationInfo info = (EAStarDestinationInfo)args[1];
    int result = ((ISceneNode *)object)->GetAIObject()->areaPathFinding.StartAStarPathWalk(info);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AIStopAStarPathWalk(int **stack, void *object) {
    ((ISceneNode *)object)->GetAIObject()->areaPathFinding.StopAStarPathWalk();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIStartCoverPointWalk(int **stack, void *object) {
    int result = ((CCoverpointBehavior *)((ISceneNode *)object)->GetAIObject()->FindMatchingBehavior(BehaviorTypeCoverpoint))->StartCoverPointWalk();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AIStopCoverPointWalk(int **stack, void *object) {
    ((CCoverpointBehavior *)((ISceneNode *)object)->GetAIObject()->FindMatchingBehavior(BehaviorTypeCoverpoint))->StopCoverPointWalk();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIInvalidateCoverPointByID(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int id = args[1];
    if (id)
        CCoverpointBehavior::InvalidateCoverPointByID(id);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIInvalidateCoverPoint(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CCoverPoint *point = (CCoverPoint *)((BSObject *)args[1])->nativeObject;
    if (point)
        point->Invalidate();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIMatchObjectID(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *first = (BSObject *)*(*stack - (count - 1));
    BSObject *second = (BSObject *)*(*stack - (count - 2));
    int match = 0;
    if (first->nativeObject && second->nativeObject) {
        int id = first->nativeObject->GetID();
        if (id == second->nativeObject->GetID() && id)
            match = 1;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = match;
}

void BIFunc_AIFindTacticalPosition(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    float range = *(float *)(*stack - (count - 2));
    CAISoldierObject *ai = (CAISoldierObject *)soldier->gameObject->GetSceneNode()->GetAIObject();
    CVector3 point;
    int found = ai->tactics.FindTacticalPoint(&point, range);
    if (found)
        SetMovePoint(MovePointType3, soldier->gameObject->GetSceneNode(), point, 1.2f);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = found;
}

void BIFunc_ArrivedAtCoverpoint(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    ((CCoverpointBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeCoverpoint))->Arrived();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_EndCoverpoint(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    ((CCoverpointBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeCoverpoint))->EndCoverpoint();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AISetRunAwayMovepoint(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    ISceneNode *from = (ISceneNode *)*(*stack - (count - 2));
    float distance = *(float *)(*stack - (count - 3));
    bool flag = *(bool *)(*stack - (count - 4));
    CVector3 point;
    int found = soldier->gameObject->GetSceneNode()->GetAIObject()->FindRunAwayPoint(from, distance, &point, flag);
    if (found)
        SetMovePoint(MovePointType3, soldier->gameObject->GetSceneNode(), point, 1.2f);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = found;
}

void BIFunc_RegisterNavPoint(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    RegisterNavPoint(args[1], g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetNavPoint(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int point = GetNavPoint(args[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = point;
}

void BIFunc_AIFireAtCurrentTarget(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float duration = *(float *)(*stack - (count - 1));
    EFireMethod method = (EFireMethod)*(*stack - (count - 2));
    ((ISceneNode *)object)->AsSoldierObject()->FireCurrentWeapon(duration, method);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_AIFireAtCurrentTarget(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    float arg0 = *(float *)&*(*stack - (count - 2));
    EFireMethod arg1 = (EFireMethod)*(*stack - (count - 3));
    soldier->gameObject->GetSceneNode()->AsSoldierObject()->FireCurrentWeapon(arg0, arg1);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIFireMMGAtCurrentTarget(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *gun = (BSObject *)*(*stack - (count - 1));
    BSObject *soldier = (BSObject *)*(*stack - (count - 2));
    CSoldierObject *shooter = soldier->gameObject->GetSceneNode()->AsSoldierObject();
    shooter->FireMMG(gun->gameObject->GetSceneNode()->AsStaticObject());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AICollisionTest(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ECollisionTestDirection direction = (ECollisionTestDirection)*(*stack - (count - 1));
    float distance = *(float *)(*stack - (count - 2));
    float clearance = ((ISceneNode *)object)->GetAIObject()->PerformCollisionTest(direction, distance, CAIObject::CollisionTestStyleDefault);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = clearance;
    **stack = *(int *)&result;
}

void BIFunc_Soldier_AICollisionTest(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    ECollisionTestDirection direction = (ECollisionTestDirection)*(*stack - (count - 2));
    float distance = *(float *)(*stack - (count - 3));
    float clearance = soldier->gameObject->GetSceneNode()->GetAIObject()->PerformCollisionTest(direction, distance, CAIObject::CollisionTestStyleDefault);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = clearance;
    **stack = *(int *)&result;
}

// Copies the point into the script data, then has locomotion track that copy.
void SetMovePoint(EMovePointType type, ISceneNode *node, CVector3 &point, float arrival) {
    AIScriptDataView *data = (AIScriptDataView *)((BSObject *)node->GetScriptObject())->gameObject->GetScriptData();
    data->movePoint.x = point.x;
    data->movePoint.y = point.y;
    data->movePoint.z = point.z;
    node->GetAIObject()->locomotion.SetupArbitraryPointUpdate(type, &data->movePoint, arrival);
}

static inline void GetFront(TriggerObject *trigger, CVector3 &point) {
    CMatrix matrix;
    CMatrix *m = &matrix;
    trigger->GetMatrix(*m);
    point = matrix.GetFront();
}

static inline void Transform(CVector3 &vout, const CVector3 &v, const CMatrix &m) {
    vout.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    vout.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    vout.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
}

static inline void Offset(CVector3 &out, const CVector3 &p, const CMatrix &m, float amount) {
    CVector3 tmp;
    Transform(tmp, p, m);
    CVector3 v(tmp);
    out.Set(v.x * amount, v.y * amount, v.z * amount);
}

void BIFunc_AISetMovePoint(int **stack, void *object) {
    CVector3 point;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int type = *(*stack - (count - 1));
    int found = 0;
    switch (type) {
    case 1:
    case 2:
        ((ISceneNode *)object)->GetAIObject()->targeting.GetTargetGuessPosition(point);
        found = 1;
        break;
    case 3: {
        BSObject *target = (BSObject *)*(*stack - (count - 2));
        if (target && target->gameObject && target->gameObject->GetSceneNode()) {
            target->gameObject->GetSceneNode()->GetPosition(point);
            found = 1;
        }
        break;
    }
    case 4:
    case 5: {
        BSObject *target = (BSObject *)*(*stack - (count - 2));
        if (target) {
            target->nativeObject->GetPosition(point);
            found = 1;
        }
        break;
    }
    case 6: {
        BSObject *target = (BSObject *)*(*stack - (count - 2));
        GetFront(target->nativeObject, point);
        CVector3 position;
        target->nativeObject->GetPosition(position);
        point -= position;
        found = 1;
        break;
    }
    case 7: {
        ISceneNode *node = (ISceneNode *)*(*stack - (count - 2));
        node->GetPosition(point);
        found = 1;
        break;
    }
    case 10: {
        BSObject *target = (BSObject *)*(*stack - (count - 2));
        if (target) {
            target->nativeObject->GetPosition(point);
            CMatrix matrix;
            target->nativeObject->GetMatrix(matrix);
            CVector3 offset(0.0f, -1.0f, 0.0f);
            CVector3 scaled;
            Offset(scaled, offset, matrix, 1.5f);
            point += scaled;
            found = 1;
        }
        break;
    }
    case 11:
        point = *(CVector3 *)*(*stack - (count - 2));
        found = 1;
        break;
    }
    float arrival = *(float *)(*stack - (count - 3));
    if (found) {
        SetMovePoint((EMovePointType)type, (ISceneNode *)object, point, arrival);
    } else {
        ((ISceneNode *)object)->GetPosition(point);
        SetMovePoint(MovePointType3, (ISceneNode *)object, point, arrival);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = found;
}

void BIFunc_Soldier_AISetMovePoint(int **stack, void *) {
    CVector3 point;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int type = *(*stack - (count - 2));
    int found = 0;
    switch (type) {
    case 1:
    case 2:
        soldier->gameObject->GetSceneNode()->GetAIObject()->targeting.GetTargetGuessPosition(point);
        found = 1;
        break;
    case 3: {
        BSObject *target = (BSObject *)*(*stack - (count - 3));
        if (target) {
            target->gameObject->GetSceneNode()->GetPosition(point);
            found = 1;
        }
        break;
    }
    case 4:
    case 5: {
        BSObject *target = (BSObject *)*(*stack - (count - 3));
        if (target) {
            target->nativeObject->GetPosition(point);
            found = 1;
        }
        break;
    }
    case 6: {
        BSObject *target = (BSObject *)*(*stack - (count - 3));
        GetFront(target->nativeObject, point);
        CVector3 position;
        target->nativeObject->GetPosition(position);
        point -= position;
        found = 1;
        break;
    }
    case 7: {
        ISceneNode *node = (ISceneNode *)*(*stack - (count - 3));
        node->GetPosition(point);
        found = 1;
        break;
    }
    case 10: {
        BSObject *target = (BSObject *)*(*stack - (count - 3));
        if (target) {
            target->nativeObject->GetPosition(point);
            CMatrix matrix;
            target->nativeObject->GetMatrix(matrix);
            CVector3 offset(0.0f, -1.0f, 0.0f);
            CVector3 scaled;
            Offset(scaled, offset, matrix, 1.5f);
            point += scaled;
            found = 1;
        }
        break;
    }
    case 11:
        point = *(CVector3 *)*(*stack - (count - 3));
        found = 1;
        break;
    }
    // The soldier form dispatches even when the point was not filled in.
    SetMovePoint((EMovePointType)type, soldier->gameObject->GetSceneNode(), point,
                 *(float *)(*stack - (count - 4)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = found;
}

void BIFunc_AISetMovePointOnOther(int **stack, void *) {
    CVector3 point;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    BSObject *marker = (BSObject *)*(*stack - (count - 2));
    float arrival = *(float *)(*stack - (count - 3));
    marker->nativeObject->GetPosition(point);
    SetMovePoint(MovePointType4, soldier->gameObject->GetSceneNode(), point, arrival);
}

void BIFunc_AIStartMovePointWalk(int **stack, void *object) {
    CAIObject *ai = ((ISceneNode *)object)->GetAIObject();
    CVector3 point;
    AIScriptDataView *data = (AIScriptDataView *)((BSObject *)((ISceneNode *)object)->GetScriptObject())->gameObject->GetScriptData();
    point.Set(data->movePoint.x, data->movePoint.y, data->movePoint.z);
    ai->locomotion.StartWalkToArbitraryPoint(point);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIStopMovePointWalk(int **stack, void *object) {
    ((ISceneNode *)object)->GetAIObject()->locomotion.StopWalkToArbitraryPoint();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIContinueMovePointWalk(int **stack, void *object) {
    ((ISceneNode *)object)->GetAIObject()->locomotion.ContinueWalkToArbitraryPoint();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AISnapToMovePoint(int **stack, void *object) {
    CAISoldierObject *ai = (CAISoldierObject *)((ISceneNode *)object)->GetAIObject();
    CAISnap *snap = &ai->snap;
    snap->position = ai->locomotion.arbitraryPosition;
    snap->useAngle = 0;
    snap->active = 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AISnapToMovePointAndAngle(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float angle = *(float *)&args[1];
    CAISoldierObject *ai = (CAISoldierObject *)((ISceneNode *)object)->GetAIObject();
    CAISnap *snap = &ai->snap;
    snap->position = ai->locomotion.arbitraryPosition;
    snap->useAngle = 1;
    snap->angle = angle;
    snap->active = 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIGetDistanceToMovePoint(int **stack, void *object) {
    float distance = ((ISceneNode *)object)->GetAIObject()->locomotion.GetDistanceToArbitraryPoint();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = distance;
    **stack = *(int *)&result;
}

void BIFunc_AIGetPanAngleToMovePoint(int **stack, void *object) {
    ISceneNode *node = (ISceneNode *)object;
    AIScriptDataView *data = (AIScriptDataView *)((BSObject *)node->GetScriptObject())->gameObject->GetScriptData();
    CVector3 target(data->movePoint.x, data->movePoint.y, data->movePoint.z);
    CVector3 position;
    node->GetPosition(position);
    CVector3 direction;
    node->GetRightward(direction);
    float angle = MathFunGetPanAngleDiffNoRoll(&position, &target, &direction);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = angle;
    **stack = *(int *)&result;
}

void BIFunc_Soldier_AIGetDistanceToMovePoint(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    float distance = soldier->gameObject->GetSceneNode()->GetAIDoodad()->filter->object->locomotion.GetDistanceToArbitraryPoint();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = distance;
    **stack = *(int *)&result;
}

void BIFunc_AISendFlag(int **stack, void *object) {
    CAIObject *ai = ((ISceneNode *)object)->GetAIObject();
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int flag = *(*stack - (count - 1));
    switch (flag) {
    default:
        ai->statusFlags |= flag;
        break;
    case 1:
        ai->targeting.alerted = flag;
        break;
    case 2:
        if (*(*stack - (count - 2)))
            ai->statusFlags |= 2;
        else {
            ai->statusFlags &= ~2;
            ai->statusFlags2 &= ~1;
        }
        break;
    case 4:
        ai->statusFlags |= 4;
        break;
    case 8:
        if (*(*stack - (count - 2)))
            ai->statusFlags |= 8;
        else
            ai->statusFlags &= ~8;
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AISetStatusVar(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    aistatus_var var = (aistatus_var)*(*stack - (count - 1));
    int value = *(*stack - (count - 2));
    CAIObject *ai = ((ISceneNode *)object)->GetAIObject();
    int previous = ai->status.GetVarValue(var);
    ai->status.SetVarValue(var, value);
    if (var == 11 && value == 15 && previous != 15)
        ai->OnDeath();
    if (var == 11 && value == 15) {
        ISceneNode *anim = (ISceneNode *)((ISceneNode *)object)->AsAnimObject();
        if (anim && (anim->GetCollisionId() == 13 || anim->GetCollisionId() == 2))
            anim->SetCollisionId((EClsnId)25);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

static inline int ChooseThrow(CAIObject *ai, EGrenadeThrow type, float &result) {
    if (ai->targeting.HasValidTarget()) {
        if ((type & 1) && (result = ai->targeting.TestGrenadeShot(0.3490659f)) != -1.0f)
            return 1;
        if ((type & 2) && (result = ai->targeting.TestGrenadeShot(0.78539824f)) != -1.0f)
            return 2;
        if ((type & 4) && (result = ai->targeting.TestGrenadeShot(0.087266475f)) != -1.0f)
            return 4;
    }
    return 0;
}

int SetUpGrenadeShot(EGrenadeThrow type, ISceneNode *node) {
    CAIObject *ai = node->GetAIDoodad()->filter->object;
    // GR8E69 copies this slot even when no throw was tried.
    float result;
    int selected = ChooseThrow(ai, type, result);
    AIScriptDataView *data = (AIScriptDataView *)((BSObject *)node->GetScriptObject())->gameObject->GetScriptData();
    data->grenadeShot = result;
    return selected;
}

void BIFunc_Soldier_SetupGrenadeShot(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    EGrenadeThrow type = (EGrenadeThrow)*(*stack - (count - 2));
    int result = SetUpGrenadeShot(type, soldier->gameObject->GetSceneNode());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_SetGravity(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int gravity = args[1];
    ((ISceneNode *)object)->AsAnimObject()->gravity = gravity;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetGroundCheck(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int groundCheck = args[1];
    ((ISceneNode *)object)->AsAnimObject()->groundCheck = groundCheck;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_InduceGroundCheck(int **stack, void *object) {
    CSoldierObject *soldier = ((ISceneNode *)object)->AsSoldierObject();
    if (soldier->groundCheckPending) {
        soldier->groundCheckState = 0;
        BSObjectTriggerEvent(soldier->scriptObject, 141, 0, 0, true);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetHDCollision(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int highDetail = args[1];
    ISceneNode *anim = (ISceneNode *)((ISceneNode *)object)->AsAnimObject();
    if (anim->GetCollisionId() == 13 || anim->GetCollisionId() == 2) {
        if (highDetail)
            anim->SetCollisionId((EClsnId)13);
        else
            anim->SetCollisionId((EClsnId)2);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetCollisionToPlayer(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int toPlayer = args[1];
    ISceneNode *anim = (ISceneNode *)((ISceneNode *)object)->AsAnimObject();
    if (toPlayer)
        anim->SetCollisionId((EClsnId)2);
    else
        anim->SetCollisionId((EClsnId)25);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetCanBePushed(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int canBePushed = *(*stack - (count - 2));
    if (!soldier)
        soldier = g_pBSObject;
    soldier->gameObject->GetSceneNode()->AsSoldierObject()->canBePushed = canBePushed;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetInShadow(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int inShadow = *(*stack - (count - 1));
    float amount = *(float *)(*stack - (count - 2));
    if (object) {
        CAIFilterObject *filter = ((ISceneNode *)object)->GetAIDoodad()->filter;
        if (filter) {
            CAIObject *ai = filter->object;
            ai->inShadow = inShadow;
            if (inShadow)
                ai->shadowAmount = amount;
            else
                ai->shadowAmount = 1.0f;
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_EnterAStarVolume(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int volume = *(*stack - (count - 2));
    CAIObject *ai = soldier->gameObject->GetSceneNode()->GetAIObject();
    if (ai)
        ai->areaPathFinding.EnterAStarVolume(volume);
}

void BIFunc_ExitAStarVolume(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int volume = *(*stack - (count - 2));
    CAIObject *ai = soldier->gameObject->GetSceneNode()->GetAIObject();
    if (ai)
        ai->areaPathFinding.ExitAStarVolume(volume);
}

void BIFunc_RegisterAStarLinkPoint(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CAIAreaPathFinding::RegisterAStarLinkPoint(g_pBSObject->nativeObject, *(*stack - (count - 1)),
                                               *(*stack - (count - 2)), *(*stack - (count - 3)));
}

void BIFunc_RegisterAStarVolume(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CAIAreaPathFinding::RegisterAStarVolume(g_pBSObject->nativeObject, args[1]);
}

void BIFunc_DisableCollision(int **stack, void *object) {
    ((ISceneNode *)((ISceneNode *)object)->AsAnimObject())->SetCollisionId((EClsnId)-1);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetCollision(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)*(*stack - (count - 1));
    EScriptCollisionType type = (EScriptCollisionType)*(*stack - (count - 2));
    if (!target)
        target = g_pBSObject;
    ISceneNode *node = target->gameObject->GetSceneNode();
    ETeam team = (ETeam)0;
    switch (target->nativeObject->GetNativeBindingType()) {
    case 1:
    case 4:
    {
        ISceneNode *player = (ISceneNode *)node->AsPlayerObject();
        if (!player)
            player = (ISceneNode *)node->AsStaticObject();
        node = player;
    }
        break;
    case 3:
        node = (ISceneNode *)node->AsAnimObject();
        team = (ETeam)node->GetAIObject()->team;
        break;
    case 11:
        node = (ISceneNode *)node->AsAnimObject();
        break;
    case 2:
        break;
    default: {
        char message[256];
        sprintf(message, "Calling SetCollision() on unsupported type! - [%d]\n", target->nativeObject->GetNativeBindingType());
        break;
    }
    }
    node->SetCollisionId(GetCollisionIDFromScriptCollisionType(type, team));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PathMechAllowCollisionDamage(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int allow = args[1];
    ((ISceneNode *)object)->AsStaticObject()->flags.allowCollisionDamage = allow;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetHeadAsRoot(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ((CSoldierObject *)object)->SetHeadTrans(reinterpret_cast<bool *>(args)[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetPlayerCollision(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    EPlayerCollisionType type = (EPlayerCollisionType)args[1];
    CPlayerObject *player = g_scene.GetPlayer(0);
    if (player)
        ((ISceneNode *)player)->SetCollisionId(GetCollisionIDFromScriptCollisionType(type));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SendEventSelf(int **stack, void *) {
    BSObjectTriggerEvent(g_pBSObject, (*stack)[-1], (void *)(*stack)[0], g_pBSObject, false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SendEventWeaponImmediate(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int event = *(*stack - (count - 2));
    void *data = (void *)*(*stack - (count - 3));
    if (soldier && soldier != (BSObject *)-1 && soldier->gameObject && soldier->gameObject->GetSceneNode() &&
        soldier->gameObject->GetSceneNode()->AsSoldierObject() &&
        CurrentWeaponNode(soldier->gameObject->GetSceneNode()->AsSoldierObject()) &&
        CurrentWeaponNode(soldier->gameObject->GetSceneNode()->AsSoldierObject())->GetScriptObject())
        BSObjectTriggerEvent((BSObject *)CurrentWeaponNode(soldier->gameObject->GetSceneNode()->AsSoldierObject())->GetScriptObject(), event, data, g_pBSObject, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SendEventParent(int **stack, void *) {
    BSObjectTriggerEvent(g_pBSObject->nativeObject->scriptObject, (*stack)[-1], (void *)(*stack)[0], g_pBSObject, false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SendEventParentImmediate(int **stack, void *) {
    BSObjectTriggerEvent(g_pBSObject->nativeObject->scriptObject, (*stack)[-1], (void *)(*stack)[0], g_pBSObject, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SendEvent(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)*(*stack - (count - 1));
    int event = *(*stack - (count - 2));
    void *data = (void *)*(*stack - (count - 3));
    if (target && target != (BSObject *)-1)
        BSObjectTriggerEvent(target, event, data, g_pBSObject, false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SendEventImmediate(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)*(*stack - (count - 1));
    int event = *(*stack - (count - 2));
    void *data = (void *)*(*stack - (count - 3));
    if (target && target != (BSObject *)-1)
        BSObjectTriggerEvent(target, event, data, g_pBSObject, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SendEventDelayed(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int delay = *(*stack - (count - 1));
    BSObject *target = (BSObject *)*(*stack - (count - 2));
    int event = *(*stack - (count - 3));
    void *data = (void *)*(*stack - (count - 4));
    BSRegisterTimerEvent(delay, event, target, data, TIMER_KEEP_EARLIER);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SendMessage(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSSendMessage(*(*stack - (count - 1)), g_pBSObject, g_pBSObject->nativeObject, g_pBSObject,
                  (void *)*(*stack - (count - 2)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SendMessageViaProxy(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *proxy = (BSObject *)*(*stack - (count - 1));
    int message = *(*stack - (count - 2));
    void *data = (void *)*(*stack - (count - 3));
    BSSendMessage(message, proxy, proxy->nativeObject, proxy, data);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SendMessages(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int *messages = (int *)*(*stack - (count - 1));
    BSObject *target = (BSObject *)*(*stack - (count - 2));
    void *data = (void *)*(*stack - (count - 3));
    if (!target)
        target = g_pBSObject;
    int total = messages[0];
    for (int i = 0; i < total; i++) {
        int message = messages[i + 1];
        BSSendMessage(message, g_pBSObject, g_pBSObject->nativeObject, target, data);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_MatchGroup(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int same = BSMessageAreInSameGroup(g_pBSObject, (BSObject *)args[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = same;
}

void BIFunc_GetCookie(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    int cookie = soldier->gameObject->GetSceneNode()->GetAIObject()->cookie;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = cookie;
}

void BIFunc_SetCookie(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int cookie = *(*stack - (count - 2));
    soldier->gameObject->GetSceneNode()->GetAIObject()->cookie = cookie;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetCurrentFrameNumber(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = g_logicalFrameNum;
}

void BIFunc_PlayerIsMyWeaponAProjectile(int **stack, void *object) {
    CPlayerObject *player = (CPlayerObject *)object;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    bool projectile = player->GetCurrentWeapon()->properties->projectile;
    **stack = projectile;
}

void BIFunc_SetPlayerWielding(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ((CPlayerObject *)object)->flags.wielding = args[1];
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerFireMyWeapon(int **stack, void *object) {
    ((ISceneNode *)object)->AsPlayerObject()->FireMyWeapon(
        reinterpret_cast<float *>(*stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount)[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerStartReloading(int **stack, void *object) {
    ((ISceneNode *)object)->AsPlayerObject()->GetCurrentWeapon()->StartReloading();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerReloadSingle(int **stack, void *object) {
    ((ISceneNode *)object)->AsPlayerObject()->GetCurrentWeapon()->ReloadSingle();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerClearReloading(int **stack, void *object) {
    ((ISceneNode *)object)->AsPlayerObject()->GetCurrentWeapon()->reloading = 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerFinishedReloading(int **stack, void *object) {
    ((ISceneNode *)object)->AsPlayerObject()->GetCurrentWeapon()->DoneReloading();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerSetCameraShake(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float a = *(float *)(*stack - (count - 1));
    float b = *(float *)(*stack - (count - 2));
    float c = *(float *)(*stack - (count - 3));
    float d = *(float *)(*stack - (count - 4));
    DebugMsg("in playerSetCameraShake ");
    CPlayerObject *player = g_scene.GetPlayer(0);
    if (g_bInMultiplayerMode && g_pBSObject && g_pBSObject->gameObject && g_pBSObject->gameObject->GetSceneNode() &&
        g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject())
        player = g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject();
    player->SetCameraShake(a, b, c, d);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerStartCameraShake(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float intensity = *(float *)(*stack - (count - 1));
    float time = *(float *)(*stack - (count - 2));
    CPlayerObject *player = g_scene.GetPlayer(0);
    if (g_bInMultiplayerMode && g_pBSObject && g_pBSObject->gameObject && g_pBSObject->gameObject->GetSceneNode() &&
        g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject())
        player = g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject();
    if (player)
        player->StartCameraShake(intensity, time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerStopCameraShake(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float time = *(float *)&args[1];
    CPlayerObject *player = g_scene.GetPlayer(0);
    if ((g_bInMultiplayerMode || g_bCoopMultiplayer) && g_pBSObject && g_pBSObject->gameObject && g_pBSObject->gameObject->GetSceneNode() &&
        g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject())
        player = g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject();
    player->StopCameraShake(time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerStartBackgroundCameraShake(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float intensity = *(float *)(*stack - (count - 1));
    float time = *(float *)(*stack - (count - 2));
    CPlayerObject *player = g_scene.GetPlayer(0);
    if (g_bInMultiplayerMode && g_pBSObject && g_pBSObject->gameObject && g_pBSObject->gameObject->GetSceneNode() &&
        g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject())
        player = g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject();
    player->StartBackgroundCameraShake(intensity, time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerStopBackgroundCameraShake(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float time = *(float *)&args[1];
    CPlayerObject *player = g_scene.GetPlayer(0);
    if (g_bInMultiplayerMode && g_pBSObject && g_pBSObject->gameObject && g_pBSObject->gameObject->GetSceneNode() &&
        g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject())
        player = g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject();
    player->StopBackgroundCameraShake(time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerCanCrouch(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int canCrouch = args[1];
    CPlayerObject *player = g_scene.GetPlayer(0);
    if (player)
        player->flags.canCrouch = canCrouch;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerMotionShake(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float amount = *(float *)(*stack - (count - 1));
    float time = *(float *)(*stack - (count - 2));
    CPlayerObject *player = g_scene.GetPlayer(0);
    if (player)
        player->DoMotionShake(amount, time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerScreenFlash(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned char r = *(*stack - (count - 1));
    unsigned char g = *(*stack - (count - 2));
    unsigned char b = *(*stack - (count - 3));
    unsigned char a = *(*stack - (count - 4));
    float time = *(float *)(*stack - (count - 5));
    float hold = *(float *)(*stack - (count - 6));
    CFader::Flash(CColor(r, g, b, a), time, hold);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerScreenFadeIn(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned char r = *(*stack - (count - 1));
    unsigned char g = *(*stack - (count - 2));
    unsigned char b = *(*stack - (count - 3));
    unsigned char a = *(*stack - (count - 4));
    float time = *(float *)(*stack - (count - 5));
    CFader::FadeIn(CColor(r, g, b, a), time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerScreenFadeOut(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned char r = *(*stack - (count - 1));
    unsigned char g = *(*stack - (count - 2));
    unsigned char b = *(*stack - (count - 3));
    unsigned char a = *(*stack - (count - 4));
    float time = *(float *)(*stack - (count - 5));
    CFader::FadeOut(CColor(r, g, b, a), time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// Player texture-fade built-ins that this build leaves as stubs.

void BIFunc_PlayerTextureFadeIn(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerTextureFadeOut(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerStartPath(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned int first = *(*stack - (count - 1));
    unsigned int second = *(*stack - (count - 2));
    float speed = *(float *)(*stack - (count - 3));
    CAISplinePath *firstPath;
    CAISplinePath *secondPath;
    if (first)
        firstPath = FindSplinePath(first);
    else
        firstPath = 0;
    if (second)
        secondPath = FindSplinePath(second);
    else
        secondPath = 0;
    g_scene.GetPlayer(0)->MoveOnPath(firstPath, secondPath, speed);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerStopPath(int **stack, void *) {
    g_scene.GetPlayer(0)->StopPath();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerDeath(int **stack, void *object) {
    CPlayerObject *player = ((ISceneNode *)object)->AsPlayerObject();
    if (g_bInMultiplayerMode) {
        player->StartDeathSequence();
        player->DropMPDumpObject();
    } else {
        g_scene.GetPlayer(0)->StartDeathSequence();
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerGetWeaponRefireRate(int **stack, void *object) {
    CWeapon *weapon = ((ISceneNode *)object)->AsPlayerObject()->GetCurrentWeapon();
    int rate = 0;
    if (weapon)
        rate = weapon->properties->refireRate;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = rate;
}

void BIFunc_PlayerAddHitDirection(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int direction = args[1];
    CPlayerObject *player = ((ISceneNode *)object)->AsPlayerObject();
    if (direction == 0)
        player->hud.AddHitDirection(1);
    else if (direction == 1)
        player->hud.AddHitDirection(3);
    else if (direction == 2)
        player->hud.AddHitDirection(4);
    else if (direction == 3)
        player->hud.AddHitDirection(2);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// Weapon class 20 and an empty hand both count as not holding a weapon.
int IsPlayerHoldingWeapon() {
    CWeapon *weapon = g_scene.GetPlayer(0)->GetCurrentWeapon();
    int weaponClass = -1;
    if (weapon)
        weaponClass = weapon->weaponClass;
    if (weaponClass == 20 || weaponClass == -1)
        return 0;
    return 1;
}

void BIFunc_IsPlayerAiming(int **stack, void *object) {
    CPlayerObject *player = ((ISceneNode *)object)->AsPlayerObject();
    int aiming = (player->pathFlags >> 27) & 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = aiming;
}

void BIFunc_IsPlayerDisguised(int **stack, void *) {
    BSObject *script = (BSObject *)((ISceneNode *)g_scene.GetPlayer(0))->GetScriptObject();
    int *data = (int *)script->gameObject->GetScriptData();
    int disguised = 0;
    if (data[4] && data[5])
        disguised = !IsPlayerHoldingWeapon();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = disguised;
}

void BIFunc_IsPlayerCrouching(int **stack, void *) {
    CPlayerObject *player;
    if (g_bInMultiplayerMode)
        player = g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject();
    else
        player = g_scene.GetPlayer(0);
    int result = player->IsPlayerCrouching();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_SetPlayerFallingDamage(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    bool enable = reinterpret_cast<bool *>(args)[1];
    g_scene.GetPlayer(0)->SetFallingDamageState(enable);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_MakePlayerInvincible(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int invincible = args[1];
    g_scene.GetPlayer(0)->flags.invincible = invincible;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerRespawn(int **stack, void *object) {
    ((ISceneNode *)object)->AsPlayerObject()->Respawn();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerGetWeaponClass(int **stack, void *object) {
    int weaponClass = 0;
    CPlayerObject *player = ((ISceneNode *)object)->AsPlayerObject();
    if (player->GetCurrentWeapon())
        weaponClass = player->GetCurrentWeapon()->weaponClass;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = weaponClass;
}

// Player action built-ins that this build leaves as stubs.

void BIFunc_PlayerGeneratedTrigger(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_SetFullscreenMode(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerToggleDuckForShoulderClimb(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerJumpOverShoulderClimb(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerInsideCrouchAction(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerOutsideCrouchAction(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ToggleCoopMechanicIcon(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayFacialAnimation(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ((CSoldierObject *)object)->SetFaceAnimationState(args[1], -1);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_RegisterTimerEvent(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSRegisterTimerEvent(*(*stack - (count - 1)), *(*stack - (count - 2)), g_pBSObject,
                         (void *)*(*stack - (count - 3)), TIMER_REPLACE_DUPLICATES);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_RegisterMultipleTimerEvent(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSRegisterTimerEvent(*(*stack - (count - 1)), *(*stack - (count - 2)), g_pBSObject,
                         (void *)*(*stack - (count - 3)), TIMER_APPEND);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CancelTimerEvent(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSCancelTimerEvent(args[1], g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_EnableNonVisDestruct(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int enable = *(*stack - (count - 2));
    soldier->gameObject->GetSceneNode()->AsSoldierObject()->nonVisDestructDisabled = enable ^ 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerHasMeleeWeapon(int **stack, void *object) {
    int melee = 0;
    CPlayerObject *player = ((ISceneNode *)object)->AsPlayerObject();
    if (player->GetCurrentWeapon()) {
        melee = 1;
        player->GetCurrentWeapon();
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = melee;
}

void BIFunc_PlayerCanSwitchWeapon(int **stack, void *object) {
    int result = ((ISceneNode *)object)->AsPlayerObject()->CanPlayerSwitchWeapon();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_PlayerSwitchWeapons(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int direction = args[1];
    int result = ((ISceneNode *)object)->AsPlayerObject()->CycleWeapon(direction, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_PlayerHasGrenade(int **stack, void *object) {
    bool has = ((CPlayerObject *)object)->GetNumGrenades() != 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = has;
}

void BIFunc_PlayerThrowGrenade(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ((CPlayerObject *)object)->ThrowGrenade(reinterpret_cast<float *>(args)[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerResetGrenadeCount(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ((CPlayerObject *)object)->ResetGrenadeCount(args[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetRandomInteger(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int low = *(*stack - (count - 1));
    int high = *(*stack - (count - 2));
    int value;
    if (low == high)
        value = high;
    else
        value = MathFunRandomI64(low, high);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = value;
}

void BIFunc_GetRandomFloat(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float low = *(float *)(*stack - (count - 1));
    float high = *(float *)(*stack - (count - 2));
    float value;
    if (low == high)
        value = low;
    else
        value = MathFunRandomReal(low, high);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = value;
    **stack = *(int *)&result;
}

void BIFunc_GetMyInstanceData(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)g_pBSObject->gameObject->GetScriptData();
}

void BIFunc_GetInstanceDataFor(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)args[1];
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)target->gameObject->GetScriptData();
}

void BIFunc_BSObject_AsSceneNode(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)args[1];
    ISceneNode *node = 0;
    if (target->gameObject)
        node = target->gameObject->GetSceneNode();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)node;
}

void BIFunc_CreateChildRootHierObject(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    TriggerObject *trigger = g_pBSObject->nativeObject;
    int type = *(*stack - (count - 1));
    int flags = *(*stack - (count - 2));
    char *asset = (char *)*(*stack - (count - 3));
    int result = CreateRootHierObject(trigger, type, flags, AssetCRC(asset))[2];
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_CreateChildSubHierObject(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int parent = *(*stack - (count - 1));
    int child = *(*stack - (count - 2));
    unsigned int attachment = *(*stack - (count - 3));
    int flags = *(*stack - (count - 4));
    char *asset = (char *)*(*stack - (count - 5));
    CHierObject *hier = ((ISceneNode *)object)->AsHierObject();
    CreateSubHierObject(hier, parent, child, attachment, flags, AssetCRC(asset));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CreateChildSubHierAnimObject(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int parent = *(*stack - (count - 1));
    int child = *(*stack - (count - 2));
    unsigned int attachment = *(*stack - (count - 3));
    int flags = *(*stack - (count - 4));
    char *asset = (char *)*(*stack - (count - 5));
    char *animation = (char *)*(*stack - (count - 6));
    CHierObject *hier = ((ISceneNode *)object)->AsHierObject();
    CreateSubHierAnimObject(hier, parent, child, attachment, flags, AssetCRC(asset), AssetCRC(animation));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SwapHierObject(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int first = *(*stack - (count - 1));
    int second = *(*stack - (count - 2));
    SwapHierObject(((ISceneNode *)object)->AsHierObject(), first, second);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DestroySubHierObject(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = args[1];
    CHierObject *hier = ((ISceneNode *)object)->AsHierObject();
    if (index == 0)
        DelayDestroyObject(g_pBSObject->gameObject.operator->());
    else
        DestroySubHierObject(hier, index);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CreateChild(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int result = 0;
    int id = *(*stack - (count - 1));
    int type = *(*stack - (count - 2));
    char *asset = (char *)*(*stack - (count - 3));
    switch (type) {
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        result = (int)CreateObject(g_pBSObject->nativeObject, id, type, AssetCRC(asset), 0);
        break;
    case 3: {
        int *child = CreateObject(g_pBSObject->nativeObject, id, type, AssetCRC(asset), 0);
        if (child)
            result = child[2];
        break;
    }
    default: {
        int *child = CreateObject(g_pBSObject->nativeObject, id, type, AssetCRC(asset), 0);
        if (child)
            result = child[2];
        break;
    }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_DestroyChild(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ISceneNode *child = (ISceneNode *)*(*stack - (count - 1));
    switch (*(*stack - (count - 2))) {
    case 0:
        break;
    case 1: case 2: case 3: case 4: case 5: case 6: case 10: case 11:
        child->MarkForDestruction(0);
        break;
    case 7: case 8: case 9:
        ((CAnimObjectInterface *)child)->CleanUp();
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DestroyObject(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ISceneNode *node = (ISceneNode *)args[1];
    switch (g_pBSObject->nativeObject->GetNativeBindingType()) {
    case 6:
        node->MarkForDestruction(0);
        break;
    case 7: case 8: case 9:
        ((CAnimObjectInterface *)node)->CleanUp();
        break;
    default:
        BSObject *target = (BSObject *)node;
        if (!target)
            target = g_pBSObject;
        CAITargeting::DeRegisterLocationTarget((int)g_pBSObject);
        BSGO_Basic *gameObject = target->gameObject.operator->();
        if (gameObject)
            DelayDestroyObject(gameObject);
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DestroyScript(int **stack, void *) {
    DestroyBSObject(g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DestroyDumpObject(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    MarkDumpObjectForDestruction((CStaticObject *)args[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CanICreateChild(int **stack, void *) {
    int can = 0;
    if (g_iGermanCreationQueueHeadIndex == g_iGermanCreationQueueTailIndex)
        can = g_numActiveSoldiers < g_maxActiveSoldiers;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = can;
}

void BIFunc_Attach(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int result = 0;
    ISceneNode *parent = (ISceneNode *)*(*stack - (count - 1));
    ISceneNode *child = (ISceneNode *)*(*stack - (count - 2));
    unsigned int flags = *(*stack - (count - 3));
    if (child && parent)
        result = child->Attach(*parent, 0, flags);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AttachChild(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int result = 0;
    ISceneNode *child = (ISceneNode *)*(*stack - (count - 1));
    unsigned int flags = *(*stack - (count - 2));
    if (child && object)
        result = child->Attach(*(ISceneNode *)object, 0, flags);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AttachParent(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int result = 0;
    ISceneNode *parent = (ISceneNode *)*(*stack - (count - 1));
    unsigned int flags = *(*stack - (count - 2));
    if (object && parent)
        result = ((ISceneNode *)object)->Attach(*parent, 0, flags);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_RegisterDistanceToTarget(int **stack, void *object) {
    int result = 0;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned short time = *(*stack - (count - 1));
    int nearSquared = *(*stack - (count - 2));
    int farSquared = *(*stack - (count - 3));
    int repeat = *(*stack - (count - 4));
    nearSquared *= nearSquared;
    farSquared *= farSquared;
    CAIObject *ai = ((ISceneNode *)object)->GetAIObject();
    if (ai->targeting.HasValidTarget())
        result = (int)g_DistanceToTargetSchedule.Register(g_pBSObject, time, repeat != 0, nearSquared, farSquared, 0, 0, 0);
    else
        BSObjectTriggerEvent(g_pBSObject, 67, 0, g_pBSObject, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_RegisterCheckObjectsInsideAngularRange(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int type = *(*stack - (count - 1));
    int id = *(*stack - (count - 2));
    unsigned short event = *(*stack - (count - 3));
    float angle = *(float *)(*stack - (count - 4));
    int range = *(*stack - (count - 5));
    int repeat = *(*stack - (count - 6));
    BSScheduleRegistrationRecord_struct *record = g_CheckObjectsInsideAngularRangeSchedule.Register(g_pBSObject, event, repeat != 0, type, id, (int)angle, range, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)record;
}

void BIFunc_RegisterCheckObjectsOutsideAngularRange(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int type = *(*stack - (count - 1));
    int id = *(*stack - (count - 2));
    unsigned short event = *(*stack - (count - 3));
    float angle = *(float *)(*stack - (count - 4));
    int range = *(*stack - (count - 5));
    int repeat = *(*stack - (count - 6));
    BSScheduleRegistrationRecord_struct *record = g_CheckObjectsOutsideAngularRangeSchedule.Register(g_pBSObject, event, repeat != 0, type, id, (int)angle, range, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)record;
}

void BIFunc_RegisterCheckObjectsInsideRange(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int type = *(*stack - (count - 1));
    int id = *(*stack - (count - 2));
    unsigned short event = *(*stack - (count - 3));
    int inner = *(*stack - (count - 4));
    inner *= inner;
    int outer = *(*stack - (count - 5));
    outer *= outer;
    int repeat = *(*stack - (count - 6));
    BSScheduleRegistrationRecord_struct *record = g_CheckObjectsInsideRangeSchedule.Register(g_pBSObject, event, repeat != 0, type, id, inner, outer, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)record;
}

void BIFunc_RegisterCheckObjectsOutsideRange(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int type = *(*stack - (count - 1));
    int id = *(*stack - (count - 2));
    unsigned short event = *(*stack - (count - 3));
    int inner = *(*stack - (count - 4));
    inner *= inner;
    int outer = *(*stack - (count - 5));
    outer *= outer;
    int repeat = *(*stack - (count - 6));
    BSScheduleRegistrationRecord_struct *record = g_CheckObjectsOutsideRangeSchedule.Register(g_pBSObject, event, repeat != 0, type, id, inner, outer, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)record;
}

void BIFunc_RegisterCheckObjectsInsideRange_Secondary(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int type = *(*stack - (count - 1));
    int id = *(*stack - (count - 2));
    unsigned short event = *(*stack - (count - 3));
    int inner = *(*stack - (count - 4));
    inner *= inner;
    int outer = *(*stack - (count - 5));
    outer *= outer;
    int repeat = *(*stack - (count - 6));
    BSScheduleRegistrationRecord_struct *record = g_CheckObjectsInsideRangeSchedule_Secondary.Register(g_pBSObject, event, repeat != 0, type, id, inner, outer, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)record;
}

void BIFunc_RegisterCheckObjectsOutsideRange_Secondary(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int type = *(*stack - (count - 1));
    int id = *(*stack - (count - 2));
    unsigned short event = *(*stack - (count - 3));
    int inner = *(*stack - (count - 4));
    inner *= inner;
    int outer = *(*stack - (count - 5));
    outer *= outer;
    int repeat = *(*stack - (count - 6));
    BSScheduleRegistrationRecord_struct *record = g_CheckObjectsOutsideRangeSchedule_Secondary.Register(g_pBSObject, event, repeat != 0, type, id, inner, outer, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)record;
}

void BIFunc_StopCheckObjectsInsideRange_Secondary(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSScheduleRegistrationRecord_struct *record = (BSScheduleRegistrationRecord_struct *)args[1];
    if (record)
        g_CheckObjectsInsideRangeSchedule_Secondary.Unregister(record);
    else
        g_CheckObjectsInsideRangeSchedule_Secondary.Unregister(g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StopCheckObjectsOutsideRange_Secondary(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSScheduleRegistrationRecord_struct *record = (BSScheduleRegistrationRecord_struct *)args[1];
    if (record)
        g_CheckObjectsOutsideRangeSchedule_Secondary.Unregister(record);
    else
        g_CheckObjectsOutsideRangeSchedule_Secondary.Unregister(g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetGameFOV(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float fov = *(float *)(*stack - (count - 1));
    int mode = *(*stack - (count - 2));
    CPlayerObject *player = g_scene.GetPlayer(0);
    player->fov = fov;
    player->fovMode = mode;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ChangeClipPlane(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float farClip = reinterpret_cast<float *>(args)[1];
    ClipSettings *clip = &g_scene.GetPlayer(0)->clip;
    clip->farClip = farClip;
    clip->field_158 = 0;
    clip->field_15c = 0;
    clip->changed = 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ChangeLetterboxWidth(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ChangeLetterboxWidth(reinterpret_cast<float *>(args)[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_RegisterTargetSearch(int **stack, void *object) {
    CAIObject *ai = ((ISceneNode *)object)->GetAIObject();
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int mode = *(*stack - (count - 1));
    float a = *(float *)(*stack - (count - 2));
    float b = *(float *)(*stack - (count - 3));
    aistatus_match **list = (aistatus_match **)*(*stack - (count - 4));
    int size = *(*stack - (count - 5));
    unsigned short event = *(*stack - (count - 6));
    int repeat = *(*stack - (count - 7));
    switch (mode) {
    case 2:
        ai->SetupFieldOfViewModeList(*list, size, a, b);
        break;
    case 3:
        ai->SetupLineOfSightModeList(*list, size, a);
        break;
    }
    int result = (int)g_TargetSearchSchedule.Register(g_pBSObject, event, repeat != 0, mode, 0, 0, 0, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_RegisterCorpseSearch(int **stack, void *object) {
    int zero = 0; // The original keeps the final zero argument in a saved register.
    CAIObject *ai = ((ISceneNode *)object)->GetAIObject();
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float fov = *(float *)(*stack - (count - 1));
    float range = *(float *)(*stack - (count - 2));
    unsigned short event = *(*stack - (count - 3));
    ai->SetupFieldOfViewCorpse(fov, range);
    BSScheduleRegistrationRecord_struct *record = g_CorpseSearchSchedule.Register(g_pBSObject, event, true, 0, 0, 0, 0, zero);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)record;
}

void BIFunc_RegisterTargetCheck(int **stack, void *object) {
    int result = 0;
    CAIObject *ai = ((ISceneNode *)object)->GetAIObject();
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int mode = *(*stack - (count - 1));
    float a = *(float *)(*stack - (count - 2));
    float b = *(float *)(*stack - (count - 3));
    BSObject *target = (BSObject *)*(*stack - (count - 4));
    unsigned short event = *(*stack - (count - 5));
    int repeat = *(*stack - (count - 6));
    DebugMsg("Register %p\n", g_pBSObject);
    if (target && target->gameObject && target->gameObject->GetSceneNode() && target->gameObject->GetSceneNode()->GetAIObject()) {
        CAIObject *other = target->gameObject->GetSceneNode()->GetAIObject();
        switch (mode) {
        case 1:
            break;
        case 2:
            ai->SetupFieldOfViewModeObject(CAITarget(other), a, b);
            break;
        case 3:
            ai->SetupLineOfSightModeObject(CAITarget(other), a);
            break;
        case 5:
            ai->SetupLineOfSightModeObject(CAITarget(other), a);
            break;
        }
        result = (int)g_TargetCheckSchedule.Register(g_pBSObject, event, repeat != 0, mode, (int)a, (int)target, 0, 0);
    } else if (ai->targeting.IsNonAITarget())
        result = (int)g_TargetCheckSchedule.Register(g_pBSObject, event, repeat != 0, 3, (int)a, (int)target, 0, 0);
    else
        BSObjectTriggerEvent(g_pBSObject, 67, 0, g_pBSObject, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_RegisterPositionCheck(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int id = *(*stack - (count - 1));
    float range = *(float *)(*stack - (count - 2));
    unsigned short event = *(*stack - (count - 3));
    BSScheduleRegistrationRecord_struct *record =
        g_PositionSchedule.Register(g_pBSObject, event, true, id, (int)range, 0, 0, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)record;
}

void BIFunc_RegisterForPropertyMessage(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int property = *(*stack - (count - 1));
    int event = *(*stack - (count - 2));
    BSRegisterMessageToEvent(event, property, g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StopPropertyMessage(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int property = *(*stack - (count - 1));
    int event = *(*stack - (count - 2));
    BSUnregisterMessageToEvent(event, property, g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StopTargetSearch(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSScheduleRegistrationRecord_struct *record = (BSScheduleRegistrationRecord_struct *)args[1];
    if (record)
        g_TargetSearchSchedule.Unregister(record);
    else
        g_TargetSearchSchedule.Unregister((BSObject *)((ISceneNode *)object)->GetScriptObject());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StopTargetCheck(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSScheduleRegistrationRecord_struct *record = (BSScheduleRegistrationRecord_struct *)args[1];
    if (record)
        g_TargetCheckSchedule.Unregister(record);
    else
        g_TargetCheckSchedule.Unregister((BSObject *)((ISceneNode *)object)->GetScriptObject());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StopDistanceToTarget(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSScheduleRegistrationRecord_struct *record = (BSScheduleRegistrationRecord_struct *)args[1];
    if (record)
        g_DistanceToTargetSchedule.Unregister(record);
    else
        g_DistanceToTargetSchedule.Unregister((BSObject *)((ISceneNode *)object)->GetScriptObject());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StopCheckObjectsInsideRange(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSScheduleRegistrationRecord_struct *record = (BSScheduleRegistrationRecord_struct *)args[1];
    if (record)
        g_CheckObjectsInsideRangeSchedule.Unregister(record);
    else
        g_CheckObjectsInsideRangeSchedule.Unregister(g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StopCheckObjectsOutsideRange(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSScheduleRegistrationRecord_struct *record = (BSScheduleRegistrationRecord_struct *)args[1];
    if (record)
        g_CheckObjectsOutsideRangeSchedule.Unregister(record);
    else
        g_CheckObjectsOutsideRangeSchedule.Unregister(g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StopCheckObjectsInsideAngularRange(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSScheduleRegistrationRecord_struct *record = (BSScheduleRegistrationRecord_struct *)args[1];
    if (record)
        g_CheckObjectsInsideAngularRangeSchedule.Unregister(record);
    else
        g_CheckObjectsInsideAngularRangeSchedule.Unregister(g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StopCheckObjectsOutsideAngularRange(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSScheduleRegistrationRecord_struct *record = (BSScheduleRegistrationRecord_struct *)args[1];
    if (record)
        g_CheckObjectsOutsideAngularRangeSchedule.Unregister(record);
    else
        g_CheckObjectsOutsideAngularRangeSchedule.Unregister(g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StopPositionCheck(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSScheduleRegistrationRecord_struct *record = (BSScheduleRegistrationRecord_struct *)args[1];
    if (record)
        g_PositionSchedule.Unregister(record);
    else
        g_PositionSchedule.Unregister(g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetWeaponEnable(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int weapon = *(*stack - (count - 1));
    bool enable = *(bool *)(*stack - (count - 2));
    int result = ((ISceneNode *)object)->AsPlayerObject()->SetWeaponEnable(weapon, enable);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_BreakPoint(int **stack, void *) {
    printf("break point!\n");
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// Debug-output built-ins that this build leaves as stubs.

void BIFunc_DebugTTYPrint(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AILog(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ScriptError(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetTargetFor(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    BSObject *target = soldier->gameObject->GetSceneNode()->GetAIObject()->targeting.GetTargetScript();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)target;
}

void BIFunc_GetTargetRangeFor(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ISceneNode *node = ((BSObject *)args[1])->gameObject->GetSceneNode();
    float range;
    if (!node->GetAIObject()->targeting.IsNonAITarget()) {
        ISceneNode *target = node->GetAIObject()->targeting.GetTargetScript()->gameObject->GetSceneNode();
        CVector3 targetPosition;
        CVector3 position;
        node->GetPosition(position);
        target->GetPosition(targetPosition);
        targetPosition -= position;
        range = sqrtf(targetPosition.LengthSquared());
    } else {
        CVector3 lastSeen;
        CVector3 position;
        node->GetPosition(position);
        node->GetAIObject()->targeting.GetLastSeenTargetPosition(lastSeen);
        position -= lastSeen;
        range = sqrtf(position.LengthSquared());
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = range;
    **stack = *(int *)&result;
}

void BIFunc_GetTargetRelativeBearingFor(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *source = (BSObject *)*(*stack - (count - 1));
    ISceneNode *node = source->gameObject->GetSceneNode();
    CVector3 position;
    CVector3 target;
    CVector3 right;
    target = node->GetAIObject()->targeting.modifiedPosition;
    node->GetPosition(position);
    node->GetRightward(right);
    float value = MathFunNormalizeAngleNegativePiToPi(MathFunGetPanAngleDiffNoRoll(&position, &target, &right));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = value;
    **stack = *(int *)&result;
}

static inline CVector3 Difference(const CVector3 &a, const CVector3 &b) {
    return CVector3(a.x - b.x, a.y - b.y, a.z - b.z);
}

void BIFunc_GetSpeedRelativeToPlayer(int **stack, void *object) {
    ISceneNode *node = (ISceneNode *)((ISceneNode *)object)->AsStaticObject();
    float value = 0.0f;
    if (node) {
        CVector3 velocity = node->GetWorldLinearVelocity();
        CVector3 player;
        player = ((ISceneNode *)g_scene.GetPlayer(0))->GetWorldLinearVelocity();
        CVector3 diff = Difference(velocity, player);
        value = sqrtf(diff.LengthSquared());
    } else {
        printf("Non static object calling GetSpeedRelativeToPlayer()! \n");
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = value;
    **stack = *(int *)&result;
}

void BIFunc_GetRelativeBearingBetween(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *source = (BSObject *)*(*stack - (count - 1));
    BSObject *other = (BSObject *)*(*stack - (count - 2));
    ISceneNode *node = source->gameObject->GetSceneNode();
    CVector3 target;
    if (other->gameObject && other->gameObject->GetSceneNode())
        other->gameObject->GetSceneNode()->GetPosition(target);
    else if (other->nativeObject)
        other->nativeObject->GetPosition(target);
    CVector3 position;
    CVector3 right;
    node->GetPosition(position);
    node->GetRightward(right);
    float value = MathFunNormalizeAngleNegativePiToPi(MathFunGetPanAngleDiffNoRoll(&position, &target, &right));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = value;
    **stack = *(int *)&result;
}

void GetScriptPosition(BSObject *object, ISceneNode *node, CVector3 &out) {
    if (!node && object && object->gameObject)
        node = object->gameObject->GetSceneNode();
    if (node)
        node->GetPosition(out);
    else if (object && object->nativeObject)
        object->nativeObject->GetPosition(out);
}

static inline void ResolveTarget(BSObject *target, BSGO_Basic *&game, ISceneNode *&node) {
    if (target)
        game = target->gameObject.Get();
    if (game)
        node = game->GetSceneNode();
}

// Inferred: heights are read through an indexed component, x and y by name.
static inline float Component(const CVector3 &v, int i) { return (&v.x)[i]; }

static inline void Difference(CVector3 &to, const CVector3 &a, const CVector3 &b) {
    to.x = a.x - b.x;
    to.y = a.y - b.y;
    to.z = a.z - b.z;
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline float Pan(CVector3 &right, CVector3 &delta) {
    float heading = MathFunAtan2F(-right.y, right.x);
    return MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(delta.x, delta.y) - heading);
}

static inline BSObject *FirstPlayerScript() {
    return (BSObject *)((ISceneNode *)g_scene.GetPlayer(0))->GetScriptObject();
}

void GetObjInfo(int kind, BSObject *target, float input, ISceneNode *self, bool &isFloat, int &integer, float &real) {
    CVector3 origin;
    CAIObject *ai = 0;
    BSGO_Basic *game = 0;
    ISceneNode *node = 0;
    CVector3 point, position;
    float dx, dy, dz; // Shared by the distance selectors.
    if (self)
        ai = self->GetAIObject();

    switch (kind) {
    case 1:
        integer = (int)FirstPlayerScript();
        break;
    case 2:
        integer = (int)g_pBSObject;
        break;
    case 3:
        if (target)
            integer = (int)ai->targeting.GetTargetScript();
        break;
    case 4:
        return;
    case 10:
        // The original calls GetSceneNode twice when a game object exists.
        ResolveTarget(target, game, node);
        ResolveTarget(target, game, node);
        GetScriptPosition(target, node, point);
        GetScriptPosition(g_pBSObject, self, origin);
        dx = origin.x - point.x;
        dy = origin.y - point.y;
        isFloat = true;
        real = sqrtf(dx * dx + dy * dy);
        break;
    case 11:
        ResolveTarget(target, game, node);
        GetScriptPosition(target, node, point);
        GetScriptPosition(g_pBSObject, self, origin);
        origin -= point;
        isFloat = true;
        real = sqrtf(origin.LengthSquared());
        break;
    case 12:
        ResolveTarget(target, game, node);
        GetScriptPosition(target, node, point);
        GetScriptPosition(g_pBSObject, self, origin);
        dx = origin.x - point.x;
        dy = origin.y - point.y;
        isFloat = true;
        real = dx * dx + dy * dy;
        break;
    case 73:
        GetScriptPosition(FirstPlayerScript(), 0, point);
        GetScriptPosition(g_pBSObject, self, origin);
        dx = origin.x - point.x;
        dy = origin.y - point.y;
        isFloat = true;
        real = dx * dx + dy * dy;
        break;
    case 13:
        ResolveTarget(target, game, node);
        GetScriptPosition(target, node, point);
        GetScriptPosition(g_pBSObject, self, origin);
        dx = origin.x - point.x;
        dy = origin.y - point.y;
        isFloat = true;
        dz = Component(origin, 2) - Component(point, 2);
        real = dx * dx + dy * dy + dz * dz;
        break;
    case 14: {
        ResolveTarget(target, game, node);
        CVector3 right;
        self->GetPosition(origin);
        GetScriptPosition(target, node, point);
        self->GetRightward(right);
        float angle = MathFunGetPanAngleDiffNoRoll(&origin, &point, &right);
        isFloat = true;
        real = angle;
        break;
    }
    case 15: {
        ResolveTarget(target, game, node);
        CVector3 right, front;
        self->GetPosition(origin);
        GetScriptPosition(target, node, point);
        self->GetRightward(right);
        self->GetForward(front);
        float angle = MathFunGetTiltAngleDiffNoRoll(&origin, &point, &right, &front);
        isFloat = true;
        real = angle;
        break;
    }
    case 16:
        ResolveTarget(target, game, node);
        self->GetPosition(origin);
        GetScriptPosition(target, node, point);
        isFloat = true;
        real = Component(point, 2) - Component(origin, 2);
        break;
    case 17: {
        CVector3 right, guess;
        self->GetAIObject()->targeting.GetTargetGuessPosition(guess);
        self->GetPosition(origin);
        guess -= origin;
        self->GetRightward(right);
        float angle = Pan(right, guess);
        isFloat = true;
        real = angle;
        break;
    }
    case 18: {
        CVector3 right, forward, guess;
        self->GetAIObject()->targeting.GetTargetGuessPosition(guess);
        self->GetPosition(origin);
        self->GetRightward(right);
        float heading = MathFunAtan2F(-right.y, right.x);
        self->GetForward(forward);
        MathFunRotateAboutZ(&forward.x, &forward.y, -heading);
        guess -= origin;
        MathFunRotateAboutZ(&guess.x, &guess.y, -MathFunAtan2F(guess.x, guess.y));
        float pitch = MathFunAtan2F(-forward.z, forward.y);
        float angle = MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(-guess.z, guess.y) - pitch);
        isFloat = true;
        real = angle;
        break;
    }
    case 20: {
        CVector3 right;
        BSObject *script = (BSObject *)self->GetScriptObject();
        AIScriptDataView *data = (AIScriptDataView *)script->gameObject->GetScriptData();
        self->GetPosition(origin);
        point.x = data->movePoint.x;
        point.y = data->movePoint.y;
        point.z = data->movePoint.z;
        point -= origin;
        self->GetRightward(right);
        float angle = Pan(right, point);
        isFloat = true;
        real = angle;
        break;
    }
    case 21: {
        CVector3 right;
        ai->locomotion.GetCurrentObjectivePosition(position);
        self->GetPosition(origin);
        position -= origin;
        self->GetRightward(right);
        float angle = Pan(right, position);
        isFloat = true;
        real = angle;
        break;
    }
    case 23:
        integer = 0;
        ResolveTarget(target, game, node);
        if (node) {
            self->GetPosition(point);
            CVector3 from(point);
            node->GetPosition(point);
            position = point;
            from.z += input;
            position.z += 0.8f;
            integer = CAIFilterGlobal::CheckVisionLineToEnvironment(from, position, self, 0) ^ 1;
        }
        break;
    case 24:
        real = 0.0f;
        isFloat = true;
        if (ai->targeting.IsLastSeenTargetPositionSet()) {
            CAITarget current = ai->targeting.GetTarget();
            if (current.HasTarget()) {
                ai->targeting.GetLastSeenTargetPosition(position);
                origin.Set(position.x, position.y, position.z);
                point = current.GetPosition();
                origin -= point;
                real = sqrtf(origin.LengthSquared());
            }
        }
        break;
    case 25:
        integer = 0;
        if (self->AsSoldierObject() && ai->targeting.IsLastSeenTargetPositionSet()) {
            CAITarget current = ai->targeting.GetTarget();
            ai->targeting.GetLastSeenTargetPosition(position);
            integer = ai->IsObjectInLineOfSight(position, input, false, &current);
        }
        break;
    case 26:
        ResolveTarget(target, game, node);
        GetScriptPosition(target, node, point);
        position = point;
        integer = ai->IsObjectInLineOfSight(position, input, false, 0);
        break;
    case 27:
        ResolveTarget(target, game, node);
        GetScriptPosition(target, node, point);
        position = point;
        integer = ai->IsObjectInFieldOfView(position, input, 50.0f, false, 0);
        break;
    case 28:
        ResolveTarget(target, game, node);
        GetScriptPosition(target, node, point);
        position = point;
        integer = ai->IsObjectInFieldOfView(position, input, 50.0f, false, 0);
        break;
    case 29:
        // These two selectors take an actual scene node in the target slot.
        if (target) {
            ((ISceneNode *)target)->GetPosition(point);
            position = point;
            integer = ai->IsObjectInFieldOfView(position, input, 0.87266469f, false, 0);
        } else
            integer = 0;
        break;
    case 30:
        if (target) {
            ((ISceneNode *)target)->GetPosition(point);
            position = point;
            integer = ai->IsObjectReachable(position);
        } else
            integer = 0;
        break;
    case 35:
        ResolveTarget(target, game, node);
        if (node) {
            CVector3 other, delta, forward;
            if (self)
                self->GetPosition(origin);
            else if (g_pBSObject && g_pBSObject->nativeObject)
                g_pBSObject->nativeObject->GetPosition(origin);
            node->GetForward(forward);
            node->GetPosition(other);
            Difference(delta, origin, other);
            Normalize(delta);
            real = delta.x * forward.x + delta.y * forward.y;
            isFloat = true;
        } else {
            isFloat = true;
            real = 0.0f;
        }
        break;
    case 36:
        return;
    case 37: {
        ResolveTarget(target, game, node);
        CVector3 forward, other, delta;
        self->GetForward(forward);
        self->GetPosition(origin);
        GetScriptPosition(target, node, point);
        // GR8E69 reads a different local from the vector just filled.
        // Only the homogeneous component of 'other' has been initialized.
        Difference(delta, other, origin);
        integer = delta.x * forward.x + delta.y * forward.y < 0.0f;
        break;
    }
    case 38: {
        ResolveTarget(target, game, node);
        CVector3 other, delta, right;
        node->GetRightward(right);
        self->GetPosition(origin);
        GetScriptPosition(target, node, other);
        Difference(delta, origin, other);
        Normalize(delta);
        real = delta.x * right.x + delta.y * right.y;
        isFloat = true;
        break;
    }
    case 44: {
        target = FirstPlayerScript();
        if (target) {
            float *hp = (float *)target->gameObject->GetScriptData();
            if (hp)
                real = *hp;
        }
        isFloat = true;
        break;
    }
    case 45: {
        target = FirstPlayerScript();
        if (target)
            real = target->nativeObject->GetInt("HitPoints");
        isFloat = true;
        break;
    }
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
        // Selectors with no action. The compare tree needs one range between
        // 38 and 44; its exact bounds are inferred.
        return;
    case 50:
    case 51:
        return;
    case 60:
        if (target) {
            if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
                if (target->gameObject && target->gameObject->GetSceneNode() &&
                    target->gameObject->GetSceneNode()->AsPlayerObject())
                    integer = 1;
                else
                    integer = 0;
            } else
                integer = target == FirstPlayerScript();
        }
        break;
    case 61:
        if (target->gameObject)
            integer = target->gameObject->GetSceneNode()->GetAIObject()->team == 1;
        else
            integer = target->nativeObject->GetInt("Team") == 1;
        break;
    case 62:
        if (target->gameObject)
            integer = target->gameObject->GetSceneNode()->GetAIObject()->team == 2;
        else
            integer = target->nativeObject->GetInt("Team") == 2;
        break;
    case 63:
        if (target->gameObject)
            integer = target->gameObject->GetSceneNode()->GetAIObject()->team == 0;
        else
            integer = target->nativeObject->GetInt("Team") == 0;
        break;
    case 64:
        if (target)
            integer = target->nativeObject->GetInt("ID");
        break;
    case 65:
        if (target->gameObject && target->gameObject->GetSceneNode() &&
            target->gameObject->GetSceneNode()->GetAIObject())
            integer = target->gameObject->GetSceneNode()->GetAIObject()->team == 0;
        else
            integer = target->nativeObject->GetInt("Team") == 0;
        break;
    case 66:
        if (target)
            integer = target->nativeObject->GetBool("Retrigger");
        break;
    case 67:
        if (target)
            integer = target->nativeObject->GetInt("RetriggerTime");
        break;
    case 68:
        if (target)
            integer = target->nativeObject->GetBool("NonVisDestruct");
        break;
    case 69:
        if (target)
            integer = target->nativeObject->GetInt("NonVisDestructTime");
        break;
    case 70:
        if (target)
            integer = target->nativeObject->GetInt("HitPoints");
        break;
    case 71:
        if (target)
            integer = target->nativeObject->GetInt("HitPoints");
        break;
    case 72:
        if (target && target->gameObject)
            integer = (int)target->gameObject->GetSceneNode();
        break;
    case 80:
        if (target) {
            real = sqrtf(target->gameObject->GetSceneNode()->AsStaticObject()->velocity.LengthSquared());
            isFloat = true;
        }
        break;
    }
}

void BIFunc_GetObjInfo(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int integer = 0;
    bool isFloat = false;
    float real = 0.0f;
    float result;
    int kind = *(*stack - (count - 1));
    BSObject *target = (BSObject *)*(*stack - (count - 2));
    float input = *(float *)(*stack - (count - 3));
    GetObjInfo(kind, target, input, (ISceneNode *)object, isFloat, integer, real);
    if (isFloat) {
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        result = real;
        **stack = *(volatile int *)&result;
    } else {
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        **stack = integer;
    }
}

void BIFunc_Soldier_GetObjInfo(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ISceneNode *node = 0;
    int integer = 0;
    bool isFloat = false;
    float real = 0.0f;
    float result;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int kind = *(*stack - (count - 2));
    BSObject *target = (BSObject *)*(*stack - (count - 3));
    float input = *(float *)(*stack - (count - 4));
    node = soldier->gameObject->GetSceneNode();
    GetObjInfo(kind, target, input, node, isFloat, integer, real);
    if (isFloat) {
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        result = real;
        **stack = *(volatile int *)&result;
    } else {
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        **stack = integer;
    }
}

static inline void RaiseTarget(CVector3 &position) {
    position.z += 0.5f;
}

int SetObjInfo(int which, void *object, void *value, ISceneNode *node) {
    BSObject *target = (BSObject *)object;
    int number = (int)value;
    switch (which) {
    case 2: {
        BSObject *player = (BSObject *)((ISceneNode *)g_scene.GetPlayer(0))->GetScriptObject();
        if (player) {
            float *hp = (float *)player->gameObject->GetScriptData();
            if (player->nativeObject && hp) {
                float limit = player->nativeObject->GetInt("HitPoints");
                float sum = *hp + number;
                if (!(sum <= limit))
                    sum = limit;
                if (!(sum >= 0.0f))
                    sum = 0.0f;
                *hp = sum;
                return 1;
            }
        }
        break;
    }
    case 4:
        node->AsSoldierObject()->SetCurrentWeapon(number & ~128, number / 128, false);
        return 1;
    case 5: {
        CSoldierObject *soldier = node->AsSoldierObject();
        if (soldier)
            soldier->field_338 = number ? 1 : 0;
        break;
    }
    case 6: {
        // The fallback reads target->nativeObject even when the game object is absent.
        CAIObject *ai = node->GetAIObject();
        ISceneNode *other = 0;
        BSGO_Basic *gameObject = 0;
        if (target)
            gameObject = target->gameObject.Get();
        if (gameObject)
            other = gameObject->GetSceneNode();
        CVector3 position;
        if (other) {
            other->GetPosition(position);
            RaiseTarget(position);
            ai->targeting.SetLastSeenTargetPosition(position);
        } else if (target->nativeObject) {
            target->nativeObject->GetPosition(position);
            ai->targeting.SetLastSeenTargetPosition(position);
        }
        break;
    }
    }
    return 0;
}

void BIFunc_SetObjInfo(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int result = SetObjInfo(*(*stack - (count - 1)), (void *)*(*stack - (count - 2)), (void *)*(*stack - (count - 3)), (ISceneNode *)object);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_Soldier_SetObjInfo(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int which = *(*stack - (count - 2));
    void *target = (void *)*(*stack - (count - 3));
    void *value = (void *)*(*stack - (count - 4));
    int result = SetObjInfo(which, target, value, soldier->gameObject->GetSceneNode());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_GetDistanceToObjectFromTrigger(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *object = (BSObject *)args[1];
    CVector3 objectPosition;
    object->gameObject->GetSceneNode()->GetPosition(objectPosition);
    CVector3 triggerPosition;
    g_pBSObject->nativeObject->GetPosition(triggerPosition);
    float distance = triggerPosition.Distance(objectPosition);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = distance;
    **stack = *(int *)&result;
}

void BIFunc_MakeNoiseFromInputTrigger(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    TriggerObject *trigger = (TriggerObject *)*(*stack - (count - 1));
    int loud = *(*stack - (count - 2));
    float radius = *(float *)(*stack - (count - 3));
    int type = 49;
    if (!loud)
        type = 48;
    loud = type;
    CVector3 position;
    trigger->GetPosition(position);
    MakeNoise(object, 0, position, loud, radius, true, 1);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_MakeNoise(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int loud = *(*stack - (count - 1));
    float radius = *(float *)(*stack - (count - 2));
    int type = 49;
    if (!loud)
        type = 48;
    if (g_pBSObject) {
        if (g_pBSObject->gameObject && g_pBSObject->gameObject->GetSceneNode())
            MakeNoise(g_pBSObject->gameObject->GetSceneNode(), type, radius, type == 48 ? 1 : 3);
        else if (g_pBSObject && g_pBSObject->nativeObject) {
            CVector3 position;
            g_pBSObject->nativeObject->GetPosition(position);
            MakeNoise(object, 0, position, type, radius, true, type == 48 ? 1 : 3);
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetVoiceHandle(int **stack, void *object) {
    int handle = -1;
    CSoldierObject *soldier = ((ISceneNode *)object)->AsSoldierObject();
    if (soldier)
        handle = soldier->voiceHandle;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = handle;
}

void BIFunc_StopCurrentVoice(int **stack, void *object) {
    int result = 1;
    CSoldierObject *soldier = ((ISceneNode *)object)->AsSoldierObject();
    if (soldier && soldier->voiceHandle != -12) {
        SoundManagerView *manager = &g_SoundMan;
        manager->schedule.RemoveSound(soldier->voiceHandle);
        soldier->voiceHandle = -12;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_RegisterCoverpoint(int **stack, void *) {
    CCoverpointBehavior::RegisterCoverpoint(g_pBSObject->nativeObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIForceToClosestCoverPoint(int **stack, void *object) {
    CCoverpointBehavior *cover = (CCoverpointBehavior *)((ISceneNode *)((ISceneNode *)object)->AsSoldierObject())->GetAIObject()->FindMatchingBehavior(BehaviorTypeCoverpoint);
    if (cover) {
        ((ISceneNode *)((ISceneNode *)object)->AsSoldierObject())->GetAIObject()->EnableBehavior(BehaviorTypeCoverpoint);
        cover->ForceToCoverPoint();
        cover->UpdateHeuristicScore();
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIForceToClosestMMG(int **stack, void *object) {
    CMountedMachineGunBehavior *mmg = (CMountedMachineGunBehavior *)((ISceneNode *)((ISceneNode *)object)->AsSoldierObject())->GetAIObject()->FindMatchingBehavior(BehaviorTypeMountedMachineGun);
    if (mmg) {
        ((ISceneNode *)((ISceneNode *)object)->AsSoldierObject())->GetAIObject()->EnableBehavior(BehaviorTypeMountedMachineGun);
        mmg->ForceToMMG();
        mmg->UpdateHeuristicScore();
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIForceToMMGFeeder(int **stack, void *object) {
    CMountedMachineGunBehavior *mmg = (CMountedMachineGunBehavior *)((ISceneNode *)((ISceneNode *)object)->AsSoldierObject())->GetAIObject()->FindMatchingBehavior(BehaviorTypeMountedMachineGun);
    if (mmg) {
        ((ISceneNode *)((ISceneNode *)object)->AsSoldierObject())->GetAIObject()->EnableBehavior(BehaviorTypeMountedMachineGun);
        mmg->ForceToMMGFeeder();
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DisplayLetterbox(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int letterbox = args[1];
    g_scene.GetPlayer(0)->letterbox = letterbox;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_LetterboxTransition(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int time = *(*stack - (count - 1));
    _LetterboxTransitionStyle style = (_LetterboxTransitionStyle)*(*stack - (count - 2));
    g_scene.GetPlayer(0)->hud.LetterboxTransition(time, style);
}

void BIFunc_LoadOneShotSoundBank(int **stack, void *) {
    int mission = g_GameSettings.profile->saveData.mission;
    int level = g_GameSettings.profile->saveData.level;
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int bank = args[1];
    g_CurrentMission = mission;
    g_CurrentLevel = level;
    g_CurrentSoundBank = bank;
    LoadOneShotSound(bank, mission, level);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetSoundZone(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    g_SoundMan.soundZone = args[1];
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// In GR8E69 this built-in only pops its arguments.
void BIFunc_DebugInitFromTrigger(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

static inline void SetNewest(PopUpMessageHandler *handler, short viewport, short message) {
    handler->slots658[viewport] = message;
}

void SetUpMessage(short viewport) {
    static short yPUMID = 0;
    if (yPUMID == 255)
        yPUMID = 0;
    else
        ++yPUMID;
    if (!g_bCoopMultiplayer && !g_bInMultiplayerMode)
        viewport = 0;
    g_popUpMessage.Set_viewportID(viewport);
    g_popUpMessage.Set_messageID(yPUMID);
    SetNewest(g_pPopUpMessageHandler, viewport, yPUMID);
}

void QueuePromptBuffer() {
    g_prompt = (g_prompt + 1) % 20;
    g_promptCursor = g_promptBuffer[g_prompt];
    g_promptColumn = 0;
}

// Inferred inline helper. The row is taken by reference; the original keeps its value in a register.
static inline double LineY(const int &line) {
    return (line + 1.0) * CScreen::m_sHeightScale;
}

void displayPromptBuffer(short viewport, float duration) {
    int i = g_prompt;
    while (i != g_promptstart) {
        int line = 2;
        g_popUpMessage.Set_placement(4);
        const int &coop = g_bCoopMultiplayer;
        g_popUpMessage.Set_screenLocs((unsigned short)(320.0f * CScreen::m_sWidthScale),
                                     (unsigned short)LineY(line));
        g_popUpMessage.Set_property(1);
        float seconds;
        if (!(duration >= 0.0f)) {
            if (coop)
                seconds = 3.5f;
            else if (g_bInMultiplayerMode)
                seconds = 1.0f;
            else
                seconds = 5.0f;
        } else
            seconds = duration;
        g_popUpMessage.Set_onScreenTime(seconds);
        g_popUpMessage.Set_textSize(22);
        g_popUpMessage.Set_rgba(63, 63, 63, 128);
        g_popUpMessage.SetString(g_promptBuffer[i]);
        SetUpMessage(viewport);
        PromptUserMessage(g_promptBuffer[i], g_pPopUpMessageHandler, &g_popUpMessage);
        i = i ? i - 1 : 19;
    }
    g_promptstart = g_prompt;
    g_prompt = (g_prompt + 1) % 20;
    g_promptCursor = g_promptBuffer[g_prompt];
    g_promptColumn = 0;
}

void appendMessageToPrompt(const char *text, int) {
    int length = strlen(text);
    int maxSize = g_promptMaxSize;
    int width = g_promptLineWidth;
    while (length > maxSize - g_promptColumn) {
        const char *cursor = text;
        while (cursor - text <= width - g_promptColumn) {
            const char *space = strchr(cursor, ' ');
            if (space) {
                if (space + 1 - text > maxSize - g_promptColumn)
                    break;
                cursor = space + 1;
            } else {
                break;
            }
        }
        int bytes = cursor - text;
        strncpy(g_promptCursor, text, bytes);
        g_promptCursor[bytes] = 0;
        text = cursor;
        QueuePromptBuffer();
        length = strlen(text);
    }
    strcpy(g_promptCursor, text);
    g_promptCursor += length;
    g_promptColumn += length;
}

void DisplayHintText(const char *text) {
    int count = 0;
    int length = strlen(text);
    if (g_bInMultiplayerMode)
        return;
    while (length > g_promptLineWidth) {
        const char *cursor = text;
        while (true) {
            if (cursor - text > g_promptLineWidth)
                break;
            const char *space = strchr(cursor, ' ');
            if (space) {
                if (space + 1 - text > g_promptMaxSize)
                    break;
                cursor = space + 1;
            } else {
                if (length > g_promptMaxSize)
                    break;
                cursor = text + length;
                break;
            }
        }
        int bytes = cursor - text;
        strncpy(g_szHintBuffer[g_iHintBufferIndex], text, bytes);
        g_szHintBuffer[g_iHintBufferIndex][bytes] = 0;
        g_iHintBufferIndex = g_iHintBufferIndex == 7 ? 0 : g_iHintBufferIndex + 1;
        ++count;
        text = cursor;
        length = strlen(text);
    }
    if (length > 0) {
        ++count;
        strcpy(g_szHintBuffer[g_iHintBufferIndex], text);
        g_iHintBufferIndex = g_iHintBufferIndex == 7 ? 0 : g_iHintBufferIndex + 1;
    }
    if (g_pTriggeringPlayer)
        SetUpMessage(g_pTriggeringPlayer->promptSlot);
    else
        SetUpMessage(-1);
    int i = g_iHintBufferIndex ? g_iHintBufferIndex - 1 : 7;
    while (--count >= 0) {
        int line = 2;
        g_popUpMessage.Set_placement(4);
        const int &coop = g_bCoopMultiplayer;
        g_popUpMessage.Set_screenLocs((unsigned short)(320.0f * CScreen::m_sWidthScale), (unsigned short)LineY(line));
        g_popUpMessage.Set_property(1);
        float duration;
        if (coop)
            duration = 3.5f;
        else if (g_bInMultiplayerMode)
            duration = 1.0f;
        else
            duration = 5.0f;
        g_popUpMessage.Set_onScreenTime(duration);
        g_popUpMessage.Set_textSize(22);
        g_popUpMessage.Set_rgba(115, 115, 100, 255);
        g_popUpMessage.SetString(g_szHintBuffer[i]);
        PromptUserMessage(g_szHintBuffer[i], g_pPopUpMessageHandler, &g_popUpMessage);
        i = i ? i - 1 : 7;
    }
}

void BIFunc_DisplayPrompt(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int message = args[1];
    ReplacePromptIfNecessary(message, message);
    if (message > 0) {
        const char *text = g_pPopUpMessageHandler->tables[0].GetString(message);
        if (text) {
            int count = 0;
            int length = strlen(text);
            int slot = g_prompt;
            while (length > g_promptLineWidth) {
                const char *cursor = text;
                while (true) {
                    if (cursor - text > g_promptLineWidth)
                        break;
                    const char *space = strchr(cursor, ' ');
                    if (space) {
                        if (space + 1 - text > g_promptMaxSize)
                            break;
                        cursor = space + 1;
                    } else {
                        if (length > g_promptMaxSize)
                            break;
                        cursor = text + length;
                        break;
                    }
                }
                int bytes = cursor - text;
                strncpy(g_promptBuffer[slot], text, bytes);
                g_promptBuffer[slot][bytes] = 0;
                slot = slot == 19 ? 0 : slot + 1;
                ++count;
                text = cursor;
                length = strlen(text);
            }
            if (length > 0) {
                ++count;
                strcpy(g_promptBuffer[slot], text);
                g_promptBuffer[slot][length] = 0;
                slot = slot == 19 ? 0 : slot + 1;
            }
            if (g_pTriggeringPlayer)
                SetUpMessage(g_pTriggeringPlayer->promptSlot);
            else
                SetUpMessage(-1);
            int i = slot ? slot - 1 : 19;
            for (int left = count - 1; left >= 0; --left) {
                int line = 2;
                g_popUpMessage.Set_placement(4);
                const int &coop = g_bCoopMultiplayer;
                g_popUpMessage.Set_screenLocs((unsigned short)(320.0f * CScreen::m_sWidthScale), (unsigned short)LineY(line));
                g_popUpMessage.Set_property(1);
                float duration;
                if (coop)
                    duration = 3.5f;
                else if (g_bInMultiplayerMode)
                    duration = 1.0f;
                else
                    duration = 5.0f;
                g_popUpMessage.Set_onScreenTime(duration);
                g_popUpMessage.Set_textSize(22);
                g_popUpMessage.Set_rgba(63, 63, 63, 128);
                g_popUpMessage.SetString(g_promptBuffer[i]);
                PromptUserMessage(g_promptBuffer[i], g_pPopUpMessageHandler, &g_popUpMessage);
                i = i ? i - 1 : 19;
            }
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DisplayPromptText(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int message = *(*stack - (count - 1));
    int show = *(*stack - (count - 2));
    const char *text = g_pPopUpMessageHandler->tables[0].GetString(message);
    if (text) {
        int slot = -1;
        if (object) {
            CVector3 position;
            ((ISceneNode *)object)->GetPosition(position);
            slot = g_scene.FindClosestPlayer(position)->promptSlot;
        } else if (g_pTriggeringPlayer)
            slot = g_pTriggeringPlayer->promptSlot;
        appendMessageToPrompt(text, slot);
        if (show && g_promptCursor != g_promptBuffer[g_prompt])
            displayPromptBuffer(slot, -1.0f);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DisplayPromptInteger(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int value = *(*stack - (count - 1));
    int show = *(*stack - (count - 2));
    char text[32];
    int slot = -1;
    sprintf(text, "%d", value);
    if (object) {
        CVector3 position;
        ((ISceneNode *)object)->GetPosition(position);
        slot = g_scene.FindClosestPlayer(position)->promptSlot;
    } else if (g_pTriggeringPlayer)
        slot = g_pTriggeringPlayer->promptSlot;
    appendMessageToPrompt(text, slot);
    if (show && g_promptCursor != g_promptBuffer[g_prompt])
        displayPromptBuffer(slot, -1.0f);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// Prompt, tutorial-text and SED-event built-ins that this build leaves as stubs.

void BIFunc_DisplayBIGPromptText(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DisplayTutorialText(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_KillTutorialText(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ToggleTutorialIcon(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SEDEvent(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// This overload is a stub in the disc-one executable.
int PlaySoundFromTriggerOrObject(TriggerObject *, BSObject *, void *, int, int, CVector3 &) {
    return -1;
}

void BIFunc_PlaySoundFromInputTrigger(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    TriggerObject *trigger = (TriggerObject *)*(*stack - (count - 1));
    int sound = *(*stack - (count - 2));
    int flags = *(*stack - (count - 3));
    CVector3 offset(0.0f, 0.0f, 0.0f);
    int handle = PlaySoundFromTriggerOrObject(trigger, g_pBSObject, object, sound, flags, offset);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = handle;
}

void BIFunc_PlaySoundAtOffset(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int sound = *(*stack - (count - 1));
    int flags = *(*stack - (count - 2));
    CVector3 offset(*(float *)(*stack - (count - 3)), *(float *)(*stack - (count - 4)), *(float *)(*stack - (count - 5)));
    int handle = PlaySoundFromTriggerOrObject(g_pBSObject->nativeObject, g_pBSObject, object, sound, flags, offset);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = handle;
}

void BIFunc_PlaySound(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int sound = *(*stack - (count - 1));
    int flags = *(*stack - (count - 2));
    int handle = -12;
    CVector3 offset(0.0f, 0.0f, 0.0f);
    if (sound != -1)
        handle = PlaySoundFromTriggerOrObject(g_pBSObject->nativeObject, g_pBSObject, object, sound, flags, offset);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = handle;
}

int PlaySoundFromTriggerOrObject2(TriggerObject *trigger, BSObject *owner, void *object,
                                  unsigned int alias, int param, CVector3 &offset, bool dialog) {
    ScriptSoundAliasEvent sound;
    ScriptDialogSoundAliasEvent voice;
    ScriptSoundAliasEvent *event = &sound;
    PositionSoundEmitter fixed;
    SceneNodeSoundEmitter attached;
    ISceneNode *node = (ISceneNode *)object;
    if (node) {
        if (node->AsSoldierObject() && dialog == true)
            event = &voice;
        attached.SetSceneNode(node);
        event->SetEmitter(&attached);
    } else {
        CVector3 position;
        trigger->GetPosition(position);
        position += offset;
        fixed.SetPosition(position);
        event->SetEmitter(&fixed);
    }
    event->alias = alias;
    event->field_10[0] = (int)owner;
    event->field_10[1] = param;
    int result = event->SendEvent();
    return result ? result : -12;
}

void BIFunc_PlaySoundFromInputTrigger2(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    TriggerObject *trigger = (TriggerObject *)*(*stack - (count - 1));
    unsigned int sound = *(*stack - (count - 2));
    int flags = *(*stack - (count - 3));
    CVector3 offset(0.0f, 0.0f, 0.0f);
    int handle = PlaySoundFromTriggerOrObject2(trigger, g_pBSObject, object, sound, flags, offset, false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = handle;
}

void BIFunc_PlaySoundAtOffset2(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned int sound = *(*stack - (count - 1));
    int flags = *(*stack - (count - 2));
    CVector3 offset(*(float *)(*stack - (count - 3)), *(float *)(*stack - (count - 4)), *(float *)(*stack - (count - 5)));
    int handle = PlaySoundFromTriggerOrObject2(g_pBSObject->nativeObject, g_pBSObject, object, sound, flags, offset, false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = handle;
}

// Belongs with the class; the original inlines it in the two alias queries below.
inline SoundEntryBank::~SoundEntryBank() {}

void BIFunc_IsAliasSoundLooping(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned int sound = args[1];
    int looping = 0;
    if (sound && sound != GetStringCRC("none")) {
        SoundEntryBank storage;
        SoundEntryBank &entry = storage;
        g_SoundMan.GetSound(entry, sound);
        looping = entry.looping;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = looping;
}

void BIFunc_PlayAliasSound(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned int sound = *(*stack - (count - 1));
    int flags = *(*stack - (count - 2));
    CVector3 offset(0.0f, 0.0f, 0.0f);
    int handle;
    if (GetStringCRC("none") != sound)
        handle = PlaySoundFromTriggerOrObject2(g_pBSObject->nativeObject,
            g_pBSObject, object, sound, flags, offset, false);
    else
        handle = -1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = handle;
}

void BIFunc_PlayAliasSoundOnOther(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)*(*stack - (count - 1));
    unsigned int sound = *(*stack - (count - 2));
    int flags = *(*stack - (count - 3));
    CVector3 offset(0.0f, 0.0f, 0.0f);
    ISceneNode *node = 0;
    TriggerObject *trigger = 0;
    if (target) {
        trigger = target->nativeObject;
        if (target->gameObject)
            node = target->gameObject->GetSceneNode();
    }
    int handle = -1;
    if (trigger || node)
        handle = PlaySoundFromTriggerOrObject2(trigger, g_pBSObject, node,
            sound, flags, offset, false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = handle;
}

void BIFunc_PlayVocal(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned int sound = *(*stack - (count - 1));
    int flags = *(*stack - (count - 2));
    CVector3 offset(0.0f, 0.0f, 0.0f);
    int handle;
    if (GetStringCRC("none") != sound)
        handle = PlaySoundFromTriggerOrObject2(g_pBSObject->nativeObject,
            g_pBSObject, object, sound, flags, offset, true);
    else
        handle = -1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = handle;
}

void BIFunc_RemoveVocal(int **stack, void *object) {
    ISceneNode *node = (ISceneNode *)object;
    if (node && node->AsSoldierObject())
        g_npcVocalMan.RemoveVocal(node->AsSoldierObject(), 1);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_RemoveVocal(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)args[1];
    if (target) {
        ISceneNode *node = target->gameObject->GetSceneNode();
        if (node && node->AsSoldierObject())
            g_npcVocalMan.RemoveVocal(node->AsSoldierObject(), 1);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ActivateSoundBuss(int **stack, void *) {
    SoundManagerView *manager = &g_SoundMan;
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    manager->schedule.ActivateBuss(args[1]);
}

void BIFunc_EndSound(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int sound = args[1];
    if (sound > 0) {
        SoundManagerView *manager = &g_SoundMan;
        manager->schedule.RemoveSound(sound);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

int SendSoundEvent(void *data, ISceneNode *node, CVector3 &position) {
    PositionSoundEmitter fixed;
    SceneNodeSoundEmitter attached;
    SoundEmitter *source;
    if (node) {
        attached.SetSceneNode(node);
        source = &attached;
    } else {
        fixed.SetPosition(position);
        source = &fixed;
    }
    int result = 0;
    switch (*(int *)data) {
    case 1: {
        GunshotSoundEvent event((const AEMS_GUNSHOT *)data);
        event.emitter = source;
        result = event.SendEvent();
        break;
    }
    case 3: {
        ProjImpactSoundEvent event((const AEMS_PROJIMPACTEVENT *)data);
        event.emitter = source;
        result = event.SendEvent();
        break;
    }
    case 4: {
        OpCodesSoundEvent event((const AEMS_OPCODESEVENT1 *)data);
        event.emitter = source;
        result = event.SendEvent();
        break;
    }
    case 6: {
        ReloadSoundEvent event((const AEMS_RELOADEVENT1 *)data);
        event.emitter = source;
        result = event.SendEvent();
        break;
    }
    case 7:
        break;
    case 8:
    case 15: {
        AiVocalsSoundEvent event((const AEMS_AIVOCALSEVENT1 *)data);
        event.emitter = source;
        result = event.SendEvent();
        break;
    }
    case 14:
        break;
    case 16: {
        VehicleMvmtSoundEvent event((const AEMS_VEHICLEMOVEMENTEVENT *)data);
        event.SetEmitter(source);
        result = event.SendEvent();
        break;
    }
    }
    return result;
}

int UpdateSoundEvent(void *data, int handle) {
    switch (*(int *)data) {
    case 1: {
        GunshotSoundEvent event((const AEMS_GUNSHOT *)data);
        event.UpdateEvent(handle);
        break;
    }
    case 3: {
        ProjImpactSoundEvent event((const AEMS_PROJIMPACTEVENT *)data);
        event.UpdateEvent(handle);
        break;
    }
    case 4: {
        OpCodesSoundEvent event((const AEMS_OPCODESEVENT1 *)data);
        event.UpdateEvent(handle);
        break;
    }
    case 6: {
        ReloadSoundEvent event((const AEMS_RELOADEVENT1 *)data);
        event.UpdateEvent(handle);
        break;
    }
    case 7:
        break;
    case 8:
    case 15: {
        AiVocalsSoundEvent event((const AEMS_AIVOCALSEVENT1 *)data);
        event.UpdateEvent(handle);
        break;
    }
    case 14:
        break;
    case 16: {
        VehicleMvmtSoundEvent event((const AEMS_VEHICLEMOVEMENTEVENT *)data);
        event.UpdateEvent(handle);
        break;
    }
    }
    return 0;
}

int EndSoundEvent(void *data, int handle) {
    switch (*(int *)data) {
    case 1: {
        GunshotSoundEvent event((const AEMS_GUNSHOT *)data);
        event.EndEvent(handle);
        break;
    }
    case 3: {
        ProjImpactSoundEvent event((const AEMS_PROJIMPACTEVENT *)data);
        event.EndEvent(handle);
        break;
    }
    case 4: {
        OpCodesSoundEvent event((const AEMS_OPCODESEVENT1 *)data);
        event.EndEvent(handle);
        break;
    }
    case 6: {
        ReloadSoundEvent event((const AEMS_RELOADEVENT1 *)data);
        event.EndEvent(handle);
        break;
    }
    case 7:
        break;
    case 8:
    case 15: {
        AiVocalsSoundEvent event((const AEMS_AIVOCALSEVENT1 *)data);
        event.EndEvent(handle);
        break;
    }
    case 14:
        break;
    case 16: {
        VehicleMvmtSoundEvent event((const AEMS_VEHICLEMOVEMENTEVENT *)data);
        event.EndEvent(handle);
        break;
    }
    }
    return 0;
}

void BIFunc_AEMSEvent(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int action = *(*stack - (count - 1));
    int *data = (int *)*(*stack - (count - 2));
    int handle = *(*stack - (count - 3));
    int usePosition = *(*stack - (count - 4));
    float scale = *(float *)(*stack - (count - 6));
    ISceneNode *node = (ISceneNode *)object;
    int result = -12;
    // Construction and destruction are observable even for ignored requests.
    SoundEntryBank bank;
    // Preserve the virtual soldier query. The emitter remains the original
    // scene node even when the query returns a different object.
    object = node ? node->AsSoldierObject() : 0;
    CVector3 position;
    int type = data[0];
    if (action != 4) {
        // The caller must supply a recognized event type with the indexed word.
        int a, index, c, size;
        GetAEMSStructureValues(type, &a, &index, &c, &size);
        int *word = &data[index];
        *word *= scale;
        if (usePosition && !node)
            g_pBSObject->nativeObject->GetPosition(position);
    }
    switch (action) {
    case 0:
    case 1:
        result = SendSoundEvent(data, node, position);
        if (!result)
            result = -1;
        break;
    case 2:
        if (handle > 0)
            result = UpdateSoundEvent(data, handle);
        break;
    case 3:
        if (handle > 0)
            result = EndSoundEvent(data, handle);
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_PathfinderSetLevel(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    MUSIC_SetLevel(args[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PathfinderEvent(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    MUSIC_SendEvent(args[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PathfinderFadeVolume(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int volume = *(*stack - (count - 1));
    int time = *(*stack - (count - 2));
    MUSIC_Fade(volume * 0.01f, time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PathfinderSetLatency(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    MUSIC_SetLatency(args[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetGenericSoundStructureMemory(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)g_pGenericSoundMemory;
}

void BIFunc_FloatToInt(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float value = reinterpret_cast<float *>(args)[1];
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = static_cast<int>(value);
}

void BIFunc_InitToInvalid(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_ResetParticleSystemRotation(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    IMovingSceneNode *system = (IMovingSceneNode *)args[1];
    if (system) {
        CMatrix matrix;
        CMatrix *m = &matrix;
        system->GetTMLocalToWorld(*m);
        CVector3 position = m->GetPos();
        m->GetSlot(0);
        m->SetPos(position);
        system->SetTMLocalToWorld(*m);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CreateParticleSystemByType(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned int type = *(*stack - (count - 1));
    CVector3 offset(*(float *)(*stack - (count - 2)), *(float *)(*stack - (count - 3)), *(float *)(*stack - (count - 4)));
    CMatrix matrix;
    if (object)
        ((ISceneNode *)object)->GetTMLocalToWorld(matrix);
    else
        g_pBSObject->nativeObject->GetMatrix(matrix);
    matrix.PreTranslate(offset);
    IParticleSystem *system = CPSManager::Create(type, true, eParticleSystemDefault);
    if (system) {
        system->SetTMLocalToWorld(matrix);
        if (!system->IsEternal())
            system = 0;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)system;
}

void BIFunc_CreateParticleSystemByName(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    char *name = (char *)*(*stack - (count - 1));
    CVector3 offset(*(float *)(*stack - (count - 2)), *(float *)(*stack - (count - 3)), *(float *)(*stack - (count - 4)));
    CMatrix matrix;
    if (object)
        ((ISceneNode *)object)->GetTMLocalToWorld(matrix);
    else
        g_pBSObject->nativeObject->GetMatrix(matrix);
    matrix.PreTranslate(offset);
    IParticleSystem *system = CPSManager::Create(AssetCRC(name), true, eParticleSystemDefault);
    if (system) {
        system->SetTMLocalToWorld(matrix);
        if (!system->IsEternal())
            system = 0;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)system;
}

void BIFunc_CreateParticleSystemByNameAtAttachPoint(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    char *name = (char *)*(*stack - (count - 1));
    unsigned int flags = *(*stack - (count - 2));
    BSObject *target = (BSObject *)*(*stack - (count - 3));
    ISceneNode *node = target->gameObject->GetSceneNode();
    IParticleSystem *system = CPSManager::Create(AssetCRC(name), true, eParticleSystemDefault);
    if (node && system) {
        system->Attach(*node, 0, flags);
        if (!system->IsEternal())
            system = 0;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)system;
}

void BIFunc_CreateParticleSystemByNameAtWeaponsAttachPoint(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    char *name = (char *)*(*stack - (count - 1));
    unsigned int flags = *(*stack - (count - 2));
    BSObject *target = (BSObject *)*(*stack - (count - 3));
    CSoldierObject *soldier = target->gameObject->GetSceneNode()->AsSoldierObject();
    ISceneNode *weapon = (ISceneNode *)soldier->weapons[soldier->currentWeaponSlot];
    IParticleSystem *system = CPSManager::Create(AssetCRC(name), true, eParticleSystemDefault);
    if (weapon && system) {
        system->Attach(*weapon, 0, flags);
        if (!system->IsEternal())
            system = 0;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)system;
}

void BIFunc_SetParticleSystemVelocity(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    IParticleSystem *system = (IParticleSystem *)*(*stack - (count - 1));
    float x = *(float *)(*stack - (count - 2));
    float y = *(float *)(*stack - (count - 3));
    float z = *(float *)(*stack - (count - 4));
    if (system) {
        CParticleSystem *procedural = system->AsProceduralParticleSystem();
        if (procedural) {
            CVector3 velocity(x, y, z);
            procedural->SetSystemInitialVelocity(velocity);
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DestroyParticleSystem(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    IParticleSystem *system = (IParticleSystem *)args[1];
    if (system)
        system->DeActivate();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ClearDecals(int **stack, void *) {
    CDecalManager::ClearDecals();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ProjectorCreateByType(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned int type = *(*stack - (count - 1));
    CVector3 offset(*(float *)(*stack - (count - 2)), *(float *)(*stack - (count - 3)), *(float *)(*stack - (count - 4)));
    CMatrix matrix;
    if (object) {
        ISceneNode *node = (ISceneNode *)object;
        node->GetTMLocalToWorld(matrix);
        if (node->AsStaticObject() && !node->AsStaticObject()->AsThrownObject() &&
            !node->AsStaticObject()->AsHierTankObject()) {
            BoundingVolumeView *volume = (BoundingVolumeView *)node->GetWorldBoundingVolume((ISceneNode::EVolumeType)3);
            if (volume) {
                CVector3 center = volume->center;
                matrix.SetPos(center);
            }
        }
    } else {
        g_pBSObject->nativeObject->GetMatrix(matrix);
    }
    matrix.PreTranslate(offset);
    IMovingSceneNode *projector = CProjector::Create(type, true);
    if (projector)
        projector->SetTMLocalToWorld(matrix);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)projector;
}

void BIFunc_ProjectorCreateByName(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    char *name = (char *)*(*stack - (count - 1));
    CVector3 offset(*(float *)(*stack - (count - 2)), *(float *)(*stack - (count - 3)), *(float *)(*stack - (count - 4)));
    CMatrix matrix;
    if (object) {
        ISceneNode *node = (ISceneNode *)object;
        node->GetTMLocalToWorld(matrix);
        if (node->AsStaticObject() && !node->AsStaticObject()->AsThrownObject() &&
            !node->AsStaticObject()->AsHierTankObject()) {
            BoundingVolumeView *volume = (BoundingVolumeView *)node->GetWorldBoundingVolume((ISceneNode::EVolumeType)3);
            if (volume) {
                CVector3 center = volume->center;
                matrix.SetPos(center);
            }
        }
    } else {
        g_pBSObject->nativeObject->GetMatrix(matrix);
    }
    matrix.PreTranslate(offset);
    IMovingSceneNode *projector = CProjector::Create(AssetCRC(name), true);
    if (projector)
        projector->SetTMLocalToWorld(matrix);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)projector;
}

// In GR8E69 this built-in only pops its arguments.
void BIFunc_ProjectorDestroy(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GlareCreateByType(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned int type = *(*stack - (count - 1));
    CVector3 offset(*(float *)(*stack - (count - 2)), *(float *)(*stack - (count - 3)), *(float *)(*stack - (count - 4)));
    CMatrix matrix;
    if (object) {
        ISceneNode *node = (ISceneNode *)object;
        node->GetTMLocalToWorld(matrix);
        if (node->AsStaticObject() && !node->AsStaticObject()->AsThrownObject() &&
            !node->AsStaticObject()->AsHierTankObject()) {
            BoundingVolumeView *volume = (BoundingVolumeView *)node->GetWorldBoundingVolume((ISceneNode::EVolumeType)3);
            if (volume) {
                CVector3 center = volume->center;
                matrix.SetPos(center);
            }
        }
    } else {
        g_pBSObject->nativeObject->GetMatrix(matrix);
    }
    matrix.PreTranslate(offset);
    IMovingSceneNode *glare = CGlare::Create(type, true);
    if (glare)
        glare->SetPosition(matrix.GetPos());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)glare;
}

void BIFunc_GlareCreateByName(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    char *name = (char *)*(*stack - (count - 1));
    CVector3 offset(*(float *)(*stack - (count - 2)), *(float *)(*stack - (count - 3)), *(float *)(*stack - (count - 4)));
    CMatrix matrix;
    if (object) {
        ISceneNode *node = (ISceneNode *)object;
        node->GetTMLocalToWorld(matrix);
        if (node->AsStaticObject() && !node->AsStaticObject()->AsThrownObject() &&
            !node->AsStaticObject()->AsHierTankObject()) {
            BoundingVolumeView *volume = (BoundingVolumeView *)node->GetWorldBoundingVolume((ISceneNode::EVolumeType)3);
            if (volume) {
                CVector3 center = volume->center;
                matrix.SetPos(center);
            }
        }
    } else {
        g_pBSObject->nativeObject->GetMatrix(matrix);
    }
    matrix.PreTranslate(offset);
    IMovingSceneNode *glare = CGlare::Create(AssetCRC(name), true);
    if (glare)
        glare->SetPosition(matrix.GetPos());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)glare;
}

// In GR8E69 this built-in only pops its arguments.
void BIFunc_GlareDestroy(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CreateLightByType(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float x = *(float *)(*stack - (count - 2));
    unsigned int type = *(*stack - (count - 1));
    float y = *(float *)(*stack - (count - 3));
    float z = *(float *)(*stack - (count - 4));
    int attach = *(*stack - (count - 5));
    CVector3 offset(x, y, z);
    CLight *light = CLight::Create(type);
    if (light) {
        if (object && attach)
            ((ISceneNode *)object)->SetAttachedLight(light, offset);
        else {
            CMatrix matrix;
            g_pBSObject->nativeObject->GetMatrix(matrix);
            matrix.PreTranslate(offset);
            light->SetTMLocalToWorld(matrix);
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)light;
}

void BIFunc_DestroyLight(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CLight *light = (CLight *)args[1];
    if (light)
        light->MarkForDestruction(0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetLightVolumeTransitionDuration(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)*(*stack - (count - 1));
    float duration = *(float *)(*stack - (count - 2));
    ISceneNode *node;
    if (target)
        node = target->gameObject->GetSceneNode();
    else
        node = (ISceneNode *)object;
    IMovingSceneNode *moving = node->AsMovingNode();
    if (moving)
        moving->SetLightVolumeTransitionDuration(duration);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetMaxLightPriority(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int priority = args[1];
    CStaticObject *staticObject = ((ISceneNode *)object)->AsStaticObject();
    if (staticObject)
        staticObject->maxLightPriority = priority;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ActivateAnimatedLightByID(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int id = args[1];
    TriggerObject *trigger = g_pTriggerObjects;
    for (unsigned int i = 0; i < g_pNumTriggers; i++, trigger++) {
        if (trigger->IsAnimatedLight() && trigger->GetID() == id)
            CLight::Create((void *)trigger->properties.legacy);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DeactivateAnimatedLightByID(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CLight::DestroyByPropertyID(args[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetEventSystemMemBlock(int **stack, void *) {
    void *block = BSEventGetEventMemoryBlock(32);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)block;
}

void BIFunc_AddObjective(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int objective = *(*stack - (count - 1));
    g_Objectives.AddObjective(objective, *(*stack - (count - 2)), *(bool *)(*stack - (count - 3)),
                              *(bool *)(*stack - (count - 4)), *(bool *)(*stack - (count - 5)));
    if (objective > g_iHighestObjectiveNumber)
        g_iHighestObjectiveNumber = objective;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ChangeObjectivePrompt(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int objective = *(*stack - (count - 1));
    unsigned int prompt = *(*stack - (count - 2));
    if (objective <= g_iHighestObjectiveNumber)
        g_Objectives.ChangeObjectivePrompt(objective, prompt);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StaticObjectPlayAnimation(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int animation = *(*stack - (count - 1));
    int start = *(*stack - (count - 2));
    int flags = *(*stack - (count - 3));
    EBSEventEnum event = (EBSEventEnum)*(*stack - (count - 4));
    g_pBSObject->gameObject->GetSceneNode()->AsStaticObject()->PlayAnimation(animation, start, flags, event);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_HierObjectPlayAnimation(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = *(*stack - (count - 1));
    int animation = *(*stack - (count - 2));
    int start = *(*stack - (count - 3));
    int flags = *(*stack - (count - 4));
    EBSEventEnum event = (EBSEventEnum)*(*stack - (count - 5));
    g_pBSObject->gameObject->GetSceneNode()->AsHierObject()->GetSubObject(index)->PlayAnimation(animation, start, flags, event);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StartMotionPlayback(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = *(*stack - (count - 1));
    int motion = *(*stack - (count - 2));
    int flags = *(*stack - (count - 3));
    EBSEventEnum event = (EBSEventEnum)*(*stack - (count - 4));
    BSObject *target = (BSObject *)*(*stack - (count - 5));
    if (!target)
        target = g_pBSObject;
    if (index < 0)
        target->gameObject->GetSceneNode()->AsStaticObject()->StartMotionPlayback(motion, flags, event);
    else
        target->gameObject->GetSceneNode()->AsHierObject()->GetSubObject(index)->StartMotionPlayback(motion, flags, event);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StopMotionPlayback(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = args[1];
    if (index < 0)
        g_pBSObject->gameObject->GetSceneNode()->AsStaticObject()->StopMotionPlayback();
    else
        g_pBSObject->gameObject->GetSceneNode()->AsHierObject()->GetSubObject(index)->StopMotionPlayback();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ResumeMotionPlayback(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    if (args[1] < 0)
        g_pBSObject->gameObject->GetSceneNode()->AsStaticObject()->ResumeMotionPlayback();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ModifyMotionData(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = *(*stack - (count - 1));
    BSObject *target = (BSObject *)*(*stack - (count - 2));
    const char *name = (const char *)*(*stack - (count - 3));
    if (!target)
        target = g_pBSObject;
    if (index < 0) {
        CStaticObject *object = target->gameObject->GetSceneNode()->AsStaticObject();
        object->StopMotionPlayback();
        object->ModifyMotionData(InitMotionData(name));
    } else {
        CHierObject *hier = target->gameObject->GetSceneNode()->AsHierObject();
        MotionData *data = InitMotionData(name);
        CStaticObject *sub = hier->GetSubObject(index);
        sub->StopMotionPlayback();
        ((CHierObject *)sub)->ModifyMotionData(data);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_TranslateRel(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = *(*stack - (count - 1));
    float x = *(float *)(*stack - (count - 2));
    float y = *(float *)(*stack - (count - 3));
    float z = *(float *)(*stack - (count - 4));
    float vx = *(float *)(*stack - (count - 5));
    float vy = *(float *)(*stack - (count - 6));
    float vz = *(float *)(*stack - (count - 7));
    EBSEventEnum event = (EBSEventEnum)*(*stack - (count - 8));
    CVector3 offset(x, y, z);
    CVector3 velocity(vx, vy, vz);
    if (index != -1)
        g_pBSObject->gameObject->GetSceneNode()->AsHierObject()->GetSubObject(index)
            ->TranslateFromScript(offset, velocity, event);
    else
        g_pBSObject->gameObject->GetSceneNode()->AsStaticObject()
            ->TranslateFromScript(offset, velocity, event);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_RotateRel(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = *(*stack - (count - 1));
    float x = *(float *)(*stack - (count - 2)) * (3.141593f / 180.0f);
    float y = *(float *)(*stack - (count - 3)) * (3.141593f / 180.0f);
    float z = *(float *)(*stack - (count - 4)) * (3.141593f / 180.0f);
    float vx = *(float *)(*stack - (count - 5)) * (3.141593f / 180.0f);
    float vy = *(float *)(*stack - (count - 6)) * (3.141593f / 180.0f);
    float vz = *(float *)(*stack - (count - 7)) * (3.141593f / 180.0f);
    EBSEventEnum event = (EBSEventEnum)*(*stack - (count - 8));
    CVector3 offset(x, y, z);
    CVector3 velocity(vx, vy, vz);
    if (index != -1)
        g_pBSObject->gameObject->GetSceneNode()->AsHierObject()->GetSubObject(index)
            ->RotateFromScript(offset, velocity, event);
    else
        g_pBSObject->gameObject->GetSceneNode()->AsStaticObject()
            ->RotateFromScript(offset, velocity, event);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetRotateRel(int **stack, void *) {
    volatile float result = 0.0f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = *(int *)&result;
}

void BIFunc_GetTranslateRel(int **stack, void *) {
    volatile float result = 0.0f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = *(int *)&result;
}

void BIFunc_ShowObjective(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int id = args[1];
    g_Objectives.ShowObjective(id);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetObjective(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int objective = *(*stack - (count - 1));
    bool complete = *(*stack - (count - 2)) != 0;
    g_Objectives.SetObjectiveStatus(objective, complete);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetObjective(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int id = args[1];
    int result = g_Objectives.GetObjectiveStatus(id);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_CheckMainObjectiveStatus(int **stack, void *) {
    int result = g_Objectives.CheckIfAllMainObjectivsAreCompleted();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_GetWayPointInfo(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int arg = *(*stack - (count - 1));
    int type = *(*stack - (count - 2));
    int info = *(*stack - (count - 3));
    int result = 0;
    TriggerObject *waypoint = 0;
    switch (type) {
    case 0:
        waypoint = &g_pTriggerObjects[arg];
        break;
    case 1:
        waypoint = (arg ? (BSObject *)arg : g_pBSObject)->nativeObject;
        break;
    }
    switch (info) {
    case 0: {
        CVector3 direction, front, right, position;
        g_pBSObject->gameObject->GetSceneNode()->GetForward(front);
        g_pBSObject->gameObject->GetSceneNode()->GetRightward(right);
        g_pBSObject->gameObject->GetSceneNode()->GetPosition(position);
        waypoint->GetPosition(direction);
        direction -= position;
        float length = sqrtf(direction.LengthSquared());
        if (length != 0.0f)
            direction *= 1.0f / length;
        CVector3 *unit = &direction;
        float ahead = front.x * unit->x + front.y * unit->y + front.z * unit->z;
        float side = right.x * unit->x + right.y * unit->y + right.z * unit->z;
        // Keep the original threshold order and unordered comparisons.
        if (!(side >= 0.7071f))
            result = 3;
        else if (!(side <= -0.7071f))
            result = 2;
        else
            result = ahead < 0.0f;
        break;
    }
    case 1: {
        CVector3 direction, position;
        waypoint->GetPosition(direction);
        g_pBSObject->gameObject->GetSceneNode()->GetPosition(position);
        direction -= position;
        float distance = sqrtf(direction.LengthSquared());
        result = *(volatile int *)&distance;
        break;
    }
    case 2: {
        CVector3 direction, front, right, position;
        g_pBSObject->gameObject->GetSceneNode()->GetPosition(position);
        waypoint->GetPosition(direction);
        direction -= position;
        g_pBSObject->gameObject->GetSceneNode()->GetForward(front);
        g_pBSObject->gameObject->GetSceneNode()->GetRightward(right);
        CVector3 *dir = &direction;
        dir->z = 0.0f;
        float ahead = dir->x * front.x + dir->y * front.y;
        float side = dir->x * right.x + dir->y * right.y;
        float angle = MathFunAtan2F(side, ahead);
        result = *(volatile int *)&angle;
        break;
    }
    case 7:
        // This query always uses the raw script argument.
        result = IsMGUsed(((BSObject *)arg)->nativeObject);
        break;
    case 8:
        result = waypoint ? waypoint->GetInt("RetriggerTime") : 0;
        break;
    case 9: {
        CMatrix matrix;
        CMatrix *orientation = &matrix;
        CVector3 inverse, position, cover;
        waypoint->GetMatrix(*orientation);
        waypoint->GetPosition(cover);
        g_pBSObject->gameObject->GetSceneNode()->GetPosition(position);
        position.x -= cover.x;
        position.y -= cover.y;
        position.z = -cover.z;
        inverse = matrix.GetFront();
        inverse.x = -inverse.x;
        inverse.y = -inverse.y;
        inverse.z = 0.0f;
        float coverAngle = MathFunAtan2F(inverse.x, inverse.y);
        float targetAngle = MathFunAtan2F(position.x, position.y);
        float diff = MathFunNormalizeAngleNegativePiToPi(targetAngle - coverAngle);
        if (!(diff <= 1.5707964f))
            diff = 1.5707964f;
        if (!(diff >= -1.5707964f))
            diff = -1.5707964f;
        printf("******WAYPOINTINFO_TARGET_ANGLE_TO_COVER *****\n");
        printf("CoverInvAngle: %f, CoverToTargAngle: %f, AngleDiff: %f\n", coverAngle, targetAngle, diff);
        result = *(volatile int *)&diff;
        break;
    }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_GetWayPointOrienatationAngle(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *object = (BSObject *)*(*stack - (count - 1));
    BSObject *waypoint = (BSObject *)*(*stack - (count - 2));
    ISceneNode *node = object->gameObject->GetSceneNode();
    CMatrix matrix;
    CMatrix &orientation = matrix;
    CVector3 direction, front, right;
    waypoint->nativeObject->GetMatrix(orientation);
    direction = orientation.GetFront();
    node->GetForward(front);
    node->GetRightward(right);
    direction.z = 0.0f;
    float ahead = direction.x * front.x + direction.y * front.y;
    float side = direction.x * right.x + direction.y * right.y;
    float angle = MathFunAtan2F(side, ahead);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    float result = angle;
    **stack = *(volatile int *)&result;
}

void BIFunc_GetSoundInfo(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int info = *(*stack - (count - 1));
    int source = *(*stack - (count - 2));
    int result = 0;
    CWeapon *weapon = 0;
    CVector3 position;
    switch (source) {
    case 0: {
        CPlayerObject *player = (CPlayerObject *)g_pBSObject->gameObject->GetSceneNode();
        ((ISceneNode *)player)->GetPosition(position);
        weapon = player->GetCurrentWeapon();
        break;
    }
    case 2: {
        CSoldierObject *soldier = (CSoldierObject *)g_pBSObject->gameObject->GetSceneNode();
        ((ISceneNode *)soldier)->GetPosition(position);
        weapon = soldier->weapons[soldier->currentWeaponSlot];
        break;
    }
    case 5:
        g_pBSObject->gameObject->GetSceneNode()->GetPosition(position);
        break;
    case 1:
        g_pBSObject->nativeObject->GetPosition(position);
        break;
    }
    switch (info) {
    case 0:
        result = GetAzimuth(position, g_scene.GetPlayer(0));
        break;
    case 1: {
        CVector3 listener;
        ((ISceneNode *)g_scene.GetPlayer(0))->GetPosition(listener);
        position -= listener;
        result = (int)sqrtf(position.LengthSquared());
        break;
    }
    case 2:
        result = weapon->GetWeaponSoundType();
        break;
    case 3: {
        CStaticObject *object = g_pBSObject->gameObject->GetSceneNode()->AsStaticObject();
        int mission = g_GameSettings.profile->saveData.mission;
        if (mission == 4 && g_GameSettings.profile->saveData.level == 2) {
            if (object->pathState > 1) {
                result = (int)((object->pathSpeed + 0.16f) * (220.0f / (object->pathField104 + 0.16f)));
                break;
            }
        } else if (object->pathState > 1) {
            result = (int)(object->pathSpeed * (220.0f / object->pathField104));
            break;
        }
        result = (int)(sqrtf(object->velocity.LengthSquared()) * 220.0f * object->field_90);
        break;
    }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

// A negative slot selects the current weapon of the running script's soldier.
CWeapon *GetSoldierWeaponInSlot(int slot) {
    CSoldierObject *soldier = (CSoldierObject *)g_pBSObject->gameObject->GetSceneNode();
    return slot < 0 ? soldier->weapons[soldier->currentWeaponSlot] : soldier->weapons[slot];
}

void BIFunc_GetCurrentWeaponClass(int **stack, void *object) {
    CSoldierObject *soldier = ((ISceneNode *)object)->AsSoldierObject();
    int type = -1;
    CWeapon *weapon = soldier->weapons[soldier->currentWeaponSlot];
    if (weapon)
        type = weapon->properties->weaponType;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = type;
}

void BIFunc_GetCurrentNPCWeaponClass(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)args[1];
    ISceneNode *node = 0;
    if (target && target->gameObject && target->gameObject->GetSceneNode())
        node = target->gameObject->GetSceneNode();
    CSoldierObject *soldier = node->AsSoldierObject();
    int type = -1;
    CWeapon *weapon = soldier->weapons[soldier->currentWeaponSlot];
    if (weapon)
        type = weapon->properties->weaponType;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = type;
}

void BIFunc_GetWeaponInfo(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int result = -1;
    int target = *(*stack - (count - 1));
    EWeaponInfo info = (EWeaponInfo)*(*stack - (count - 2));
    if (target == 2) {
        CSoldierObject *soldier = (CSoldierObject *)g_pBSObject->gameObject->GetSceneNode();
        if (info == WeaponInfo2)
            result = soldier->currentWeaponSlot;
        else
            result = GetWeaponInfoHelper(soldier->weapons[soldier->currentWeaponSlot], info);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_SetGrenadeSlot(int **stack, void *object) {
    int slot = -1;
    for (int i = 0; i < 4; i++) {
        CWeapon *weapon = GetSoldierWeaponInSlot(i);
        if (weapon && weapon->weaponClass == 7) {
            slot = i;
            break;
        }
    }
    AIScriptDataView *data = (AIScriptDataView *)
        ((BSObject *)((ISceneNode *)object)->GetScriptObject())->gameObject->GetScriptData();
    data->grenadeSlot = slot;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CatchGrenade(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    CThrownBullet *grenade = (CThrownBullet *)*(*stack - (count - 2));
    ((CGrenadeResponseBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeGrenadeResponse))->caught = 1;
    grenade->SetCollisionId((EClsnId)10);
    grenade->SomebodyCaughtYou();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetGrenadeTimer(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CBullet *bullet = (CBullet *)args[1];
    int result = (int)bullet->field_b0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_SetGrenadeTimer(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CBullet *grenade = (CBullet *)*(*stack - (count - 1));
    grenade->field_b0 = *(*stack - (count - 2));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerWeaponInfo(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int crc = *(*stack - (count - 1));
    int info = *(*stack - (count - 2));
    CPlayerObject *player;
    if (object && ((ISceneNode *)object)->AsPlayerObject())
        player = ((ISceneNode *)object)->AsPlayerObject();
    else
        player = g_scene.GetPlayer(0);
    CPlayerWeaponObject *weaponObject = player->GetWeaponByCRC(crc);
    CWeapon *weapon;
    if (weaponObject)
        weapon = weaponObject->weapon;
    else {
        weapon = player->thrownWeapon;
        if (weapon && weapon->crc != crc)
            weapon = 0;
    }
    int result = -1;
    if (weapon) {
        switch (info) {
        case 0:
            result = weapon->reserveAmmo + weapon->loadedAmmo;
            break;
        case 1:
            result = weapon->properties->infoValue1;
            break;
        case 2:
            result = weaponObject && weaponObject->IsSelectable() ? 1 : 0;
            break;
        case 3:
            result = weapon->loadedAmmo;
            break;
        case 4:
            result = weapon->loadedAmmo == weapon->properties->clipSize;
            break;
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AddPlayerAmmo(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int crc = *(*stack - (count - 1));
    int amount = *(*stack - (count - 2));
    bool notify = *(bool *)(*stack - (count - 3));
    int message = *(*stack - (count - 4));
    CPlayerObject *player = g_scene.GetPlayer(0);
    CPlayerWeaponObject *object = player->GetWeaponByCRC(crc);
    short slot = player->promptSlot;
    CWeapon *weapon;
    if (object)
        weapon = object->weapon;
    else {
        // This fallback assumes a valid thrown weapon before comparing its CRC.
        weapon = player->thrownWeapon;
        if (weapon->crc != crc)
            weapon = 0;
    }
    if (!weapon) {
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        return;
    }
    weapon->AddAmo(amount);
    if (object) {
        if (!object->IsSelectable() && notify) {
            object->flags |= 0x20000000;
            object->DoneReloading();
            if (message >= 0) {
                appendMessageToPrompt(g_pPopUpMessageHandler->tables[0].GetString(message), slot);
                displayPromptBuffer(slot, -1.0f);
            }
        }
        if (!player->GetCurrentWeapon()) {
            object->state = 3;
            ((ISceneNode *)player)->TriggerScriptEvent(164, 0, false);
            player->CycleWeapon(1, 0);
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerSuperAimMode(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int superAim = args[1];
    g_scene.GetPlayer(0)->flags.superAimMode = superAim;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_IsPlayerInvincible(int **stack, void *) {
    int invincible = g_scene.GetPlayer(0)->IsInvincible();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = invincible;
}

void BIFunc_PlayerEjectShell(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int kind = args[1];
    CPlayerObject *player = ((ISceneNode *)object)->AsPlayerObject();
    CPlayerWeaponObject *weapon = player->GetCurrentPlayerWeapon();
    int shell;
    switch (kind) {
    case 0:
        shell = 0x1f3ea5cd;
        break;
    case 1:
        shell = 0x1f3ea5cd;
        break;
    case 3:
        shell = 0x57756861;
        break;
    case 4:
        shell = 0xa8626e1c;
        break;
    case 2:
    default:
        shell = 0x357a1c01;
        break;
    }
    if (weapon && !player->pathBits.noShells)
        weapon->CreateEjectedShell(shell);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DisablePlayerShoot(int **stack, void *object) {
    CPlayerObject *player = ((ISceneNode *)object)->AsPlayerObject();
    if (player->GetCurrentWeapon())
        player->GetCurrentWeapon()->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_UseBinoculars(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    bool use = *(bool *)(*stack - (count - 1));
    char *name = (char *)*(*stack - (count - 2));
    g_scene.GetPlayer(0)->pathBits.binoculars = use;
    g_scene.GetPlayer(0)->SetHideWeapon(use);
    g_scene.GetPlayer(0)->FreeBinocularOverlay();
    if (use) {
        char *extension = strchr(name, '.');
        if (extension)
            *extension = 0;
        sprintf(name, "%s.%s", name, "gsh");
        CSprite *sprite = new ("source/ai_script/bsbifunc.cpp:10239") CSprite(name, CSprite::SpriteLoadUnknown1);
        sprite->scaleVertical = 0;
        sprite->scaleHorizontal = 0;
        g_scene.GetPlayer(0)->binocularOverlay = sprite;
        g_scene.GetPlayer(0)->SetZoom(15.0f);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetWeaponDraw(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    bool draw = reinterpret_cast<bool *>(args)[1];
    CSoldierObject *soldier = ((ISceneNode *)object)->AsSoldierObject();
    ISceneNode *weapon = (ISceneNode *)soldier->weapons[soldier->currentWeaponSlot];
    if (weapon)
        weapon->SetDrawEnabled(draw);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetPropDraw(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    bool enable = reinterpret_cast<bool *>(args)[1];
    ISceneNode *prop = ((ISceneNode *)object)->AsSoldierObject()->GetAttachedObjectAt("JO_prop");
    if (prop)
        prop->SetDrawEnabled(enable);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetDrawEnabled(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ISceneNode *node = (ISceneNode *)object;
    bool enable = reinterpret_cast<bool *>(args)[1];
    if (node) {
        node->SetDrawEnabled(enable);
        if (!enable)
            node->SetCollisionId((EClsnId)-1);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_IsDrawEnabled(int **stack, void *object) {
    int enabled = 1;
    if (object)
        enabled = ((ISceneNode *)object)->IsDrawEnabled();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = enabled;
}

void BIFunc_PlayerActivateLookatTrigger(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float time = *(float *)(*stack - (count - 1));
    float angle = *(float *)(*stack - (count - 2));
    g_scene.GetPlayer(0)->HandleLookatTrigger(g_pBSObject, time, angle);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerDeactivateLookatTrigger(int **stack, void *) {
    g_scene.GetPlayer(0)->HandleLookatTrigger(0, 0.0f, 0.0f);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerStartLookAt(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)*(*stack - (count - 1));
    float time = *(float *)(*stack - (count - 2));
    if (target == 0 || target == (BSObject *)-1)
        target = (BSObject *)object;
    if (target) {
        if (target->gameObject) {
            ISceneNode *node = target->gameObject->GetSceneNode();
            g_scene.GetPlayer(0)->lookAt.Enable(node, time);
        } else {
            CVector3 position;
            target->nativeObject->GetPosition(position);
            g_scene.GetPlayer(0)->lookAt.Enable(position, time);
        }
    } else {
        CVector3 position;
        g_pBSObject->nativeObject->GetPosition(position);
        g_scene.GetPlayer(0)->lookAt.Enable(position, time);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerStopLookAt(int **stack, void *) {
    g_scene.GetPlayer(0)->lookAt.Disable();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CreateMPDumpObject(int **stack, void *object) {
    TriggerObject *trigger;
    if (object)
        trigger = ((BSObject *)((ISceneNode *)object)->GetScriptObject())->nativeObject;
    else
        trigger = g_pBSObject->nativeObject;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    char *name = (char *)*(*stack - (count - 1));
    bool flag = *(bool *)(*stack - (count - 2));
    int team = *(*stack - (count - 3));
    EPowerupType type = (EPowerupType)*(*stack - (count - 4));
    unsigned int crc = AssetCRC(name);
    int result = 0;
    if (crc && crc != -1) {
        CMatrix matrix;
        CMatrix *m = &matrix;
        trigger->GetRotationMatrix(*m);
        CVector3 position;
        if (object)
            ((ISceneNode *)object)->GetPosition(position);
        else
            trigger->GetPosition(position);
        matrix.SetPos(position);
        result = CreateDumpObject(matrix, crc, flag, g_pBSObject, team, type);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_CreateDumpObject(int **stack, void *object) {
    TriggerObject *trigger;
    if (object)
        trigger = ((BSObject *)((ISceneNode *)object)->GetScriptObject())->nativeObject;
    else
        trigger = g_pBSObject->nativeObject;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    char *name = (char *)*(*stack - (count - 1));
    bool flag = *(bool *)(*stack - (count - 2));
    unsigned int crc = AssetCRC(name);
    int result = 0;
    if (crc && crc != -1) {
        CMatrix matrix;
        CMatrix *m = &matrix;
        trigger->GetRotationMatrix(*m);
        CVector3 position;
        if (object)
            ((ISceneNode *)object)->GetPosition(position);
        else
            trigger->GetPosition(position);
        matrix.SetPos(position);
        if (!g_pBSObject->gameObject.operator->())
            result = CreateDumpObject(matrix, crc, flag, g_pBSObject, 0, PowerupTypeUnknown0);
        else
            result = CreateDumpObject(matrix, crc, flag, 0, 0, PowerupTypeUnknown0);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

static inline void Cross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 result;
    result.x = a.y * b.z - a.z * b.y;
    result.y = a.z * b.x - a.x * b.z;
    result.z = a.x * b.y - a.y * b.x;
    out.x = result.x;
    out.y = result.y;
    out.z = result.z;
}

static void AdjustAim(CVector3 &direction, float spread) {
    CVector3 up(0.0f, 0.0f, 1.0f);
    CVector3 right;
    Cross(right, direction, up);
    Normalize(right);
    Cross(up, right, direction);
    Normalize(up);
    float limit = spread * 0.5f;
    float x = MathFunRandomReal(-limit, limit);
    float y = MathFunRandomReal(-limit, limit);
    right *= x;
    up *= y;
    direction += right;
    direction += up;
    Normalize(direction);
}

void BIFunc_FireProjectile(int **stack, void *owner) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    char *name = (char *)*(*stack - (count - 1));
    float spread = *(float *)(*stack - (count - 2));
    int overrideDamage = *(*stack - (count - 3));
    float damage = *(float *)(*stack - (count - 4));
    float radius = *(float *)(*stack - (count - 5));
    BSObject *source = (BSObject *)*(*stack - (count - 6));
    BSObject *target = (BSObject *)*(*stack - (count - 7));
    int attachment = *(*stack - (count - 8));
    float angle = *(float *)(*stack - (count - 9));
    int overrideEffects = *(*stack - (count - 10));
    char *effect0 = (char *)*(*stack - (count - 11));
    char *effect1 = (char *)*(*stack - (count - 12));
    char *effect2 = (char *)*(*stack - (count - 13));
    char *effect3 = (char *)*(*stack - (count - 14));
    float scale = 512.0f;
    CVector3 position;
    CVector3 direction;
    int bullet = 0;
    float speed = 5.0f;
    bool projectile = true;
    ReadWeapon(name, bullet, speed, projectile);
    EClsnId id = (EClsnId)18;
    if (projectile)
        id = (EClsnId)4;
    if (source && source->gameObject && source->gameObject->GetSceneNode()) {
        if (attachment) {
            CStaticObject *object = source->gameObject->GetSceneNode()->AsStaticObject();
            AttachMesh *mesh = *(AttachMesh **)object->model;
            AttachMesh::Node *node = FindAttachment(mesh, attachment);
            CMatrix matrix;
            source->gameObject->GetSceneNode()->GetTMLocalToWorld(matrix);
            CMatrix::s_TempMat = matrix;
            matrix.Multiply(node->matrix, CMatrix::s_TempMat);
            position = matrix.GetPos();
        } else {
            source->gameObject->GetSceneNode()->GetPosition(position);
        }
    } else if (source && source->nativeObject) {
        source->nativeObject->GetPosition(position);
    }
    CVector3 velocity(0.0f, 0.0f, 0.0f);
    if (target && target->gameObject && target->gameObject->GetSceneNode()) {
        ISceneNode *node = target->gameObject->GetSceneNode();
        node->GetPosition(direction);
        if (node->GetAIDoodad() && node->GetAIDoodad()->filter) {
            velocity = CVector3(node->GetAIDoodad()->filter->object->physics.displacement);
        } else if (node->AsMovingNode()) {
            velocity = node->AsMovingNode()->GetWorldLinearVelocity();
        }
    } else if (target && target->nativeObject) {
        target->nativeObject->GetPosition(direction);
    }
    direction -= position;
    float time = sqrtf(direction.LengthSquared()) / speed;
    velocity *= time;
    direction += velocity;
    bool fire = true;
    if (!(angle < 0.0f)) {
        // These cache the first accepted angle. The tangent below uses the current one.
        static float cosAngle = cosf(angle * 0.017453294f);
        static float sinAngle = sinf(angle * 0.017453294f);
        CVector3 flat(direction.x, direction.y, 0.0f);
        float height = direction.z;
        float distance = sqrtf(flat.LengthSquared());
        if (!(height <= distance * (cosAngle / sinAngle))) {
            fire = false;
        } else {
            float speedXY = sqrtf(distance * distance * 0.0013638377f /
                                  ((sinAngle / cosAngle) * distance - height));
            scale = (speedXY / cosAngle - 0.1f) * 568.888916f;
            direction.z = 0.0f;
            float xy = sqrtf(direction.LengthSquaredXY());
            direction.z = xy * (float)tan(angle * 0.017453294f);
        }
    }
    if (fire) {
        AdjustAim(direction, spread);
        CBullet *shot = g_pBulletFactory->CreateBullet(bullet, projectile, position, direction, speed,
                                                      id, scale, (ISceneNode *)owner);
        if (shot) {
            if (overrideDamage) {
                shot->SetDamage(damage);
                shot->SetBlastRadius(radius);
            }
            if (overrideEffects) {
                shot->SetExplosionParticleSystem(AssetCRC(effect0), (CBullet::EXPLOSION_PARTICLE_TYPE)0);
                shot->SetExplosionParticleSystem(AssetCRC(effect1), (CBullet::EXPLOSION_PARTICLE_TYPE)1);
                shot->SetExplosionParticleSystem(AssetCRC(effect2), (CBullet::EXPLOSION_PARTICLE_TYPE)2);
                shot->SetExplosionParticleSystem(AssetCRC(effect3), (CBullet::EXPLOSION_PARTICLE_TYPE)3);
            }
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

int g_bFakeBulletsEnabled = 0;

void BIFunc_AllowFakeBullets(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    g_bFakeBulletsEnabled = args[1];
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_FireAllGuns(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = *(*stack - (count - 1));
    char *name = (char *)*(*stack - (count - 2));
    BSObject *source = (BSObject *)*(*stack - (count - 3));
    int sound = *(*stack - (count - 4));
    int chance = *(*stack - (count - 5));

    float scale = 512.0f;
    CVector3 position;
    CVector3 direction;
    int bullet = 0;
    float speed = 5.0f;
    bool projectile = true;
    CBullet *lastShot = 0;
    int crc = AssetCRC(name);
    int weaponIndex = 0;
    WeaponProperties *props = g_pWeaponFactory->GetWeaponPropertiesByCRC(crc, &weaponIndex);
    if (props) {
        bullet = props->bulletIndex;
        speed = props->bulletSpeedScale;
        if (!props->projectile)
            projectile = false;
    }
    AttachMesh **meshRef = GunMesh(source, index);
    CStaticObject *base = source->gameObject->GetSceneNode()->AsStaticObject();
    if (base) {
        CVector3 velocity = ((ISceneNode *)base)->GetWorldLinearVelocity();
        speed += sqrtf(velocity.LengthSquared());
        // GR8E69 adds to the still-unset coordinates. Each shot replaces
        // them with the transformed origin before passing them on.
        CVector3 offset(velocity);
        offset *= g_numTicks;
        position += offset;
    }
    AttachMesh *mesh = *meshRef;
    int n = mesh->nodeCount;
    AttachMesh::Node *node = mesh->nodes;
    CMatrix world;
    int roll = MathFunGetRandomPercent();
    if (g_bFakeBulletsEnabled && roll > chance)
        return;

    for (int i = 0; i < n; ++i, ++node) {
        if (node->id != (int)0xe6e804d5)
            continue;
        GunTransform(world, source, index, *node);
        position = world.GetPos();
        direction = world.GetFront();
        CVector3 right = world.GetRight();
        CVector3 up;
        up = world.GetUp();
        CBullet *shot = g_pBulletFactory->CreateBullet(bullet, projectile, position, direction, speed,
                                                      (EClsnId)4, scale, source->gameObject->GetSceneNode());
        if (shot) {
            g_scene.ExcludeCollision(*source->gameObject->GetSceneNode(), *shot, -1);
            lastShot = shot;
        }
        if (g_camera.IsPointVisible(position, *g_pDrawContext))
            ShowGunFlash(world);
    }

    if (sound) {
        GunshotSoundEvent shot;
        GunshotSoundEvent &event = shot;
        CVector3 point;
        CPlayerObject *player = g_scene.GetPlayer(0);
        if (base) {
            ((ISceneNode *)base)->GetPosition(point);
            shot.field_24 = GetAzimuth(point, player);
            event.field_38 = 0;
        } else {
            event.field_24 = 0;
            event.field_38 = 1;
        }
        CVector3 listener;
        ((ISceneNode *)player)->GetPosition(listener);
        point -= listener;
        shot.field_28 = sqrtf(point.LengthSquared());
        if (lastShot)
            lastShot->GetPosition(point);
        shot.field_40 = GetAzimuth(point, player);
        point -= listener;
        shot.field_44 = (int)sqrtf(point.LengthSquared());
        shot.field_3c = props->soundType;
        event.field_48 = 0;
        event.field_4c = 0;
        shot.SendEvent();
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

static inline void Normalize(CVector3 &v, float length) {
    if (length != 0.0f)
        v *= 1.0f / length;
}

void BIFunc_FireAllTurret01s(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = *(*stack - (count - 1));
    char *name = (char *)*(*stack - (count - 2));
    BSObject *source = (BSObject *)*(*stack - (count - 3));
    int aim = *(*stack - (count - 5));
    BSObject *target = (BSObject *)*(*stack - (count - 6));
    int chance = *(*stack - (count - 7));
    int unrestricted = *(*stack - (count - 8));

    float scale = 512.0f;
    CVector3 position;
    CVector3 destination;
    int bullet = 0;
    float speed = 5.0f;
    bool projectile = true;
    float spread = 0.0f;
    int crc = AssetCRC(name);
    int weaponIndex = 0;
    WeaponProperties *props = g_pWeaponFactory->GetWeaponPropertiesByCRC(crc, &weaponIndex);
    if (props) {
        bullet = props->bulletIndex;
        speed = props->bulletSpeedScale;
        if (!props->projectile)
            projectile = false;
        spread = props->turretSpread;
    }
    AttachMesh *mesh = *GunMesh(source, index);
    int n = mesh->nodeCount;
    AttachMesh::Node *node = mesh->nodes;
    CMatrix world;
    int roll = MathFunGetRandomPercent();
    bool fire = false;
    if (g_bFakeBulletsEnabled && roll > chance)
        return;

    for (int i = 0; i < n; ++i, ++node) {
        if (node->id != 0x1e7e33c8)
            continue;
        GunTransform(world, source, index, *node);
        position = world.GetPos();
        CVector3 direction;
        if (!aim) {
            direction = world.GetFront();
            fire = true;
        } else {
            if (target && target->gameObject && target->gameObject->GetSceneNode()) {
                ISceneNode *sceneNode = target->gameObject->GetSceneNode();
                sceneNode->GetPosition(destination);
                if (sceneNode->AsMovingNode()) {
                    CPlayerObject *player = target->gameObject->GetSceneNode()->AsPlayerObject();
                    CHierObject *gun;
                    if (player && (player->pathFlags & 0x8000) && (gun = player->mmgHierarchy) != 0) {
                        Difference(direction, position, destination);
                        float time = sqrtf(direction.LengthSquared()) / speed;
                        CVector3 velocity = ((ISceneNode *)gun)->GetWorldLinearVelocity();
                        velocity *= time;
                        destination += velocity;
                    }
                }
            }
            Difference(direction, destination, position);
            if (unrestricted) {
                fire = true;
            } else {
                CVector3 flat(direction);
                flat.z = 0.0f;
                Normalize(flat, sqrtf(flat.LengthSquaredXY()));
                Normalize(direction, sqrtf(direction.LengthSquared()));
                CVector3 front(world.GetFront());
                front.z = 0.0f;
                Normalize(front, sqrtf(front.LengthSquaredXY()));
                float angle = acosf(front.x * flat.x + front.y * flat.y + front.z * flat.z) * 57.295776f;
                if (!(angle <= -90.0f) && !(angle >= 90.0f))
                    fire = true;
            }
        }
        if (fire) {
            AdjustAim(direction, spread);
            CBullet *shot = g_pBulletFactory->CreateBullet(bullet, projectile, position, direction, speed,
                                                          (EClsnId)4, scale, source->gameObject->GetSceneNode());
            if (shot)
                g_scene.ExcludeCollision(*source->gameObject->GetSceneNode(), *shot, -1);
            if (g_camera.IsPointVisible(position, *g_pDrawContext))
                ShowGunFlash(world);
        }
        fire = false;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AttachToProp(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *other = (BSObject *)*(*stack - (count - 1));
    int slot = *(*stack - (count - 2));
    bool flag = *(bool *)(*stack - (count - 3));
    BSObject *propObject = (BSObject *)*(*stack - (count - 4));
    ISceneNode *node;
    if (other)
        node = other->gameObject->GetSceneNode();
    else
        node = (ISceneNode *)object;
    CAttachableObject *prop = (CAttachableObject *)propObject->gameObject->GetSceneNode();
    bool isAnim = node->AsAnimObject() != 0;
    bool isPlayer = node->AsPlayerObject() != 0;
    if (isPlayer)
        prop->AttachObject(node->AsPlayerObject(), slot, flag);
    else if (isAnim)
        prop->AttachObject(node->AsAnimObject(), slot);
    else
        prop->AttachObject(node->AsStaticObject(), slot);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AttachAndAlignToProp(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *other = (BSObject *)*(*stack - (count - 1));
    int slot = *(*stack - (count - 2));
    BSObject *propObject = (BSObject *)*(*stack - (count - 3));
    ISceneNode *node;
    if (other)
        node = other->gameObject->GetSceneNode();
    else
        node = (ISceneNode *)object;
    CAttachableObject *prop = (CAttachableObject *)propObject->gameObject->GetSceneNode();
    bool isAnim = node->AsAnimObject() != 0;
    if (isAnim)
        prop->AttachAndAlignObject(node->AsAnimObject(), slot);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AttachToWaypoint(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *other = (BSObject *)*(*stack - (count - 1));
    BSObject *waypoint = (BSObject *)*(*stack - (count - 2));
    int direction = *(*stack - (count - 3));
    ISceneNode *node = other ? other->gameObject->GetSceneNode() : (ISceneNode *)object;
    CAnimObject *anim = node->AsAnimObject();
    CMatrix matrix;
    if (waypoint) {
        waypoint->nativeObject->GetMatrix(matrix);
        if (direction == 2)
            RotateYaw(matrix, 3.1415927f);
        else if (direction == 3)
            RotateYaw(matrix, 1.5707964f);
        else if (direction == 4)
            RotateYaw(matrix, -1.5707964f);
        anim->AttachToLocation(matrix, 30.0f);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DetachFromWaypoint(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)args[1];
    ISceneNode *node;
    if (target)
        node = target->gameObject->GetSceneNode();
    else
        node = (ISceneNode *)object;
    node->AsAnimObject()->SetAttached(false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AttachPlayerToProp(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int slot = *(*stack - (count - 1));
    bool flag = *(bool *)(*stack - (count - 2));
    BSObject *prop = (BSObject *)*(*stack - (count - 3));
    if (!prop)
        prop = g_pBSObject;
    CAttachableObject *attachable = (CAttachableObject *)prop->gameObject->GetSceneNode();
    attachable->AttachObject(g_scene.GetPlayer(0), slot, flag);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DetachFromProp(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *other = (BSObject *)*(*stack - (count - 1));
    CAttachableObject *prop = (CAttachableObject *)((BSObject *)*(*stack - (count - 2)))->gameObject->GetSceneNode();
    ISceneNode *node;
    if (other)
        node = other->gameObject->GetSceneNode();
    else
        node = (ISceneNode *)object;
    prop->DetachObject(node);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DetachAllFromProp(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *prop = (BSObject *)args[1];
    if (!prop)
        prop = g_pBSObject;
    ((CAttachableObject *)prop->gameObject->GetSceneNode())->DetachAllObjects();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DetachPlayerFromProp(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *prop = (BSObject *)args[1];
    if (!prop)
        prop = g_pBSObject;
    CAttachableObject *attachable = (CAttachableObject *)prop->gameObject->GetSceneNode();
    attachable->DetachObject((ISceneNode *)g_scene.GetPlayer(0));
    CHeadsUpDisplay *hud = &g_scene.GetPlayer(0)->hud;
    if (hud->field_7cc == 0.0f)
        hud->field_7cc = 1.0f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AttachToSoldier(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *item = (BSObject *)*(*stack - (count - 1));
    int hand = *(*stack - (count - 2));
    int flags = *(*stack - (count - 3));
    ISceneNode *node = item->gameObject->GetSceneNode();
    switch (hand) {
    case 0:
        ((CAnimObjectInterface *)object)->AttachObject((CStaticObject *)node,
            (char *)"lt_hand", flags);
        break;
    case 1:
        ((CAnimObjectInterface *)object)->AttachObject((CStaticObject *)node,
            (char *)"rt_hand", flags);
        break;
    }
    g_scene.Remove(*node);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AttachToSoldierEmptyHand(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *item = (BSObject *)*(*stack - (count - 1));
    int flags = *(*stack - (count - 2));
    int result = -1;
    ISceneNode *node = item->gameObject->GetSceneNode();
    if (!g_scene.IsNodeInScene(node)) {
        if (item)
            DebugMsg("Prop %d has already been attached or destroyed. Check with Designers for possible duplicate ID.\n",
                item->nativeObject->GetInt("ID"));
    } else {
        if (!((CAnimObjectInterface *)object)->AttachObject((CStaticObject *)node,
                (char *)"rt_hand", flags)) {
            if (!((CAnimObjectInterface *)object)->AttachObject((CStaticObject *)node,
                    (char *)"lt_hand", flags))
                goto done;
            result = 0;
        } else {
            result = 1;
        }
        g_scene.Remove(*node);
    }
done:
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void DetachFromSoldier(int slot, bool drop, ISceneNode *node) {
    CStaticObject *item = 0;
    switch (slot) {
    case 0:
        item = (CStaticObject *)
            ((CAnimObjectInterface *)node->AsSoldierObject())->DetachObject((char *)"lt_hand");
        break;
    case 1:
        item = (CStaticObject *)
            ((CAnimObjectInterface *)node->AsSoldierObject())->DetachObject((char *)"rt_hand");
        break;
    case 2:
        item = (CStaticObject *)
            ((CAnimObjectInterface *)node->AsSoldierObject())->DetachObject((char *)"JO_gun");
        break;
    case 3:
        item = (CStaticObject *)
            ((CAnimObjectInterface *)node->AsSoldierObject())->DetachObject((char *)"JO_prop");
        break;
    }
    if (item) {
        if (drop) {
            g_scene.Add(*item, 0);
            CWeapon *weapon = item->AsWeaponObject();
            if (weapon)
                weapon->forceProximityUpdate = 1;
        } else if (item->GetScriptObject()) {
            BSGO_Basic *game = item->GetScriptObject()->gameObject.Get();
            if (game)
                DelayDestroyObject(game);
        }
    }
}

void BIFunc_DetachFromSoldier(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    DetachFromSoldier(*(*stack - (count - 1)), *(bool *)(*stack - (count - 2)), (ISceneNode *)object);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_DetachFromSoldier(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int slot = *(*stack - (count - 2));
    bool drop = *(bool *)(*stack - (count - 3));
    DetachFromSoldier(slot, drop, soldier->gameObject->GetSceneNode());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AttachToAnimObject(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *item = (BSObject *)*(*stack - (count - 1));
    int mode = *(*stack - (count - 2));
    int flags = *(*stack - (count - 3));
    ISceneNode *node = item->gameObject->GetSceneNode();
    if (mode == 0) {
        ((CAnimObjectInterface *)object)->AttachObject((CStaticObject *)node, "JO_howdah", flags);
    }
    g_scene.Remove(*node);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AttachToHierObject(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CHierObject *hier = 0;
    BSObject *child = (BSObject *)*(*stack - (count - 1));
    BSObject *hierObject = (BSObject *)*(*stack - (count - 2));
    int index = *(*stack - (count - 3));
    int slot = *(*stack - (count - 4));
    if (hierObject && hierObject->gameObject && hierObject->gameObject->GetSceneNode())
        hier = hierObject->gameObject->GetSceneNode()->AsHierObject();
    CAttachableObject *sub = (CAttachableObject *)hier->GetSubObject(index);
    if (sub && child && child->gameObject && child->gameObject->GetSceneNode()) {
        ISceneNode *node = child->gameObject->GetSceneNode();
        bool isAnim = node->AsAnimObject() != 0;
        bool isPlayer = node->AsPlayerObject() != 0;
        if (isPlayer)
            sub->AttachObject(node->AsPlayerObject(), slot, true);
        else if (isAnim)
            sub->AttachObject(node->AsAnimObject(), slot);
        else
            sub->AttachObject(node->AsStaticObject(), slot);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SendEventToAllAttached(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *object = (BSObject *)*(*stack - (count - 1));
    int event = *(*stack - (count - 2));
    CStaticObject *parent = object->gameObject->GetSceneNode()->AsStaticObject();
    if (parent->GetObjectType() == 1) {
        CAttachableObject *attachable = (CAttachableObject *)parent;
        for (int handle = attachable->GetFirstChildHandle(); handle != -1; handle = attachable->GetNextChildHandle(handle)) {
            ISceneNode *child = attachable->GetChild(handle);
            if (child)
                BSObjectTriggerEvent((BSObject *)child->GetScriptObject(), event, 0, 0, true);
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetPropById(int **stack, void *) {
    CVector3 position;
    CVector3 delta;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int id = *(*stack - (count - 1));
    BSObject *self = (BSObject *)*(*stack - (count - 2));
    if (!self)
        self = g_pBSObject;
    if (self->gameObject)
        self->gameObject->GetSceneNode()->GetPosition(position);
    else
        self->nativeObject->GetPosition(position);
    BSObject *closest = 0;
    float best = 1000.0f;
    BSGO_Basic *user;
    for (user = g_pBoxList; user; user = user->next) {
        if (user->GetSceneNode() && user->GetSceneNode()->GetScriptObject() &&
            ((BSObject *)user->GetSceneNode()->GetScriptObject())->nativeObject->GetInt("ID") == id) {
            ISceneNode *node = user->GetSceneNode();
            BSObject *script = (BSObject *)user->GetSceneNode()->GetScriptObject();
            if (script != self) {
                node->GetPosition(delta);
                delta -= position;
                if (!(sqrtf(delta.LengthSquared()) >= best)) {
                    closest = script;
                    best = sqrtf(delta.LengthSquared());
                }
            }
        }
    }
    if (!closest) {
        for (user = g_pTankList; user; user = user->next) {
            if (user->GetSceneNode() && user->GetSceneNode()->GetScriptObject() &&
                ((BSObject *)user->GetSceneNode()->GetScriptObject())->nativeObject->GetInt("ID") == id) {
                ISceneNode *node = user->GetSceneNode();
                BSObject *script = (BSObject *)user->GetSceneNode()->GetScriptObject();
                if (script != self) {
                    node->GetPosition(delta);
                    delta -= position;
                    if (!(sqrtf(delta.LengthSquared()) >= best)) {
                        closest = script;
                        best = sqrtf(delta.LengthSquared());
                    }
                }
            }
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)closest;
}

void BIFunc_SetMood(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int mood = args[1];
    CSoldierObject *soldier = ((ISceneNode *)object)->AsSoldierObject();
    int chance;
    switch (mood) {
    case 6:
        soldier->SetExpression((EExpressionType)8, 1.0f);
        soldier->jaw.SetMotionType((EJawType)7);
        soldier->SetBlink(3);
        break;
    case 0:
        soldier->SetExpression((EExpressionType)4, 1.0f);
        chance = rand() % 100;
        if (chance < 50)
            soldier->jaw.SetMotionType((EJawType)5);
        else
            soldier->jaw.SetMotionType((EJawType)6);
        soldier->SetBlink(1);
        break;
    case 1:
        chance = rand() % 100;
        if (chance < 50) {
            soldier->SetExpression((EExpressionType)3, 1.0f);
            chance = rand() % 100;
            if (chance < 50)
                soldier->jaw.SetMotionType((EJawType)5);
            else
                soldier->jaw.SetMotionType((EJawType)6);
        } else {
            soldier->SetExpression((EExpressionType)1, 1.0f);
            chance = rand() % 100;
            if (chance < 30)
                soldier->jaw.SetMotionType((EJawType)6);
            else
                soldier->jaw.SetMotionType((EJawType)5);
        }
        soldier->SetBlink(3);
        break;
    case 2:
        soldier->SetExpression((EExpressionType)soldier->field_10e8, 1.0f);
        chance = rand() % 100;
        if (chance < 20)
            soldier->jaw.SetMotionType((EJawType)3);
        else if (chance < 60)
            soldier->jaw.SetMotionType((EJawType)2);
        else
            soldier->jaw.SetMotionType((EJawType)6);
        soldier->SetBlink(4);
        break;
    case 3:
        chance = rand() % 100;
        if (chance < 50)
            soldier->SetExpression((EExpressionType)11, 1.0f);
        else
            soldier->SetExpression((EExpressionType)8, 0.7f);
        soldier->jaw.SetMotionType((EJawType)1);
        soldier->SetBlink(0);
        break;
    case 4:
        soldier->SetExpression((EExpressionType)8, 0.7f);
        soldier->SetBlink(7);
        soldier->jaw.SetMotionType((EJawType)0);
        break;
    case 5:
        chance = rand() % 100;
        if (chance < 20) {
            soldier->SetExpression((EExpressionType)8, 0.7f);
            soldier->SetBlink(8);
            soldier->jaw.SetMotionType((EJawType)4);
        } else if (chance < 60) {
            soldier->SetExpression((EExpressionType)8, 0.7f);
            soldier->SetBlink(7);
            soldier->jaw.SetMotionType((EJawType)0);
        } else {
            soldier->SetExpression((EExpressionType)11, 0.8f);
            soldier->SetBlink(0);
            soldier->jaw.SetMotionType((EJawType)1);
        }
        break;
    default:
        soldier->SetExpression((EExpressionType)0, 1.0f);
        soldier->jaw.SetMotionType((EJawType)0);
        soldier->SetBlink(1);
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

static inline void SetExpression(CSoldierObject *soldier, int expression, float time) {
    if (soldier->expression.pending >= 0) {
        soldier->expression.currentTime = time;
        soldier->expression.currentRate = 0.0f;
        soldier->expression.currentBlend = time;
        soldier->expression.current = expression;
        soldier->expression.pendingTime = 0.0f;
        soldier->expression.pendingRate = 0.0f;
        soldier->expression.pendingBlend = 0.0f;
        soldier->expression.pending = -1;
    } else if (soldier->expression.current == -1) {
        soldier->expression.currentTime = time;
        soldier->expression.currentRate = time * 0.25f;
        soldier->expression.currentBlend = 0.0f;
        soldier->expression.current = expression;
    } else if (soldier->expression.current != expression) {
        soldier->expression.currentRate = -soldier->expression.currentBlend * 0.25f;
        soldier->expression.pendingTime = time;
        soldier->expression.pendingRate = time * 0.25f;
        soldier->expression.pendingBlend = 0.0f;
        soldier->expression.pending = expression;
    }
}

void BIFunc_SetExpression(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int expression = *(*stack - (count - 1));
    float time = *(float *)(*stack - (count - 2));
    CSoldierObject *soldier = ((ISceneNode *)object)->AsSoldierObject();
    SetExpression(soldier, expression, time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = -1;
}

// Same timing fields as CSoldierObject::SetBlink in SoldierExpression.cpp.
// GR8E69 inlines the stores in this wrapper.
static inline void SetBlink(CSoldierObject *soldier, int state) {
    switch (state) {
    case 0:
        soldier->blinkMinInterval = 0.0f;
        soldier->blinkMaxInterval = 0.0f;
        soldier->blinkCloseTime = 0.0f;
        soldier->blinkOpenTime = 0.0f;
        soldier->blinkHoldTime = 86400.0f;
        break;
    case 1:
        soldier->blinkMinInterval = 2.0f;
        soldier->blinkMaxInterval = 4.0f;
        soldier->blinkHoldTime = soldier->blinkOpenTime = soldier->blinkCloseTime = 0.1f;
        break;
    case 6:
        soldier->blinkMinInterval = 2.0f;
        soldier->blinkMaxInterval = 4.0f;
        soldier->blinkCloseTime = 1.5f;
        soldier->blinkOpenTime = 0.5f;
        soldier->blinkHoldTime = 0.5f;
        break;
    case 2:
    case 3:
        soldier->blinkMinInterval = 1.0f;
        soldier->blinkMaxInterval = 2.0f;
        soldier->blinkHoldTime = soldier->blinkOpenTime = soldier->blinkCloseTime = 0.017f;
        break;
    case 4:
        soldier->blinkMinInterval = 0.5f;
        soldier->blinkMaxInterval = 2.0f;
        soldier->blinkHoldTime = soldier->blinkOpenTime = soldier->blinkCloseTime = 0.017f;
        break;
    case 5:
        soldier->blinkMinInterval = 2.0f;
        soldier->blinkMaxInterval = 6.0f;
        soldier->blinkHoldTime = soldier->blinkOpenTime = soldier->blinkCloseTime = 0.017f;
        break;
    case 8:
        soldier->blinkMinInterval = 0.0f;
        soldier->blinkMaxInterval = 0.0f;
        soldier->blinkCloseTime = 0.0f;
        soldier->blinkOpenTime = 0.0f;
        soldier->blinkHoldTime = 86400.0f;
        break;
    case 7:
        soldier->blinkMinInterval = 0.0f;
        soldier->blinkMaxInterval = 0.0f;
        soldier->blinkCloseTime = 86400.0f;
        soldier->blinkOpenTime = 0.0f;
        soldier->blinkHoldTime = 0.5f;
        break;
    default:
        soldier->blinkMinInterval = 2.0f;
        soldier->blinkMaxInterval = 5.0f;
        soldier->blinkHoldTime = soldier->blinkOpenTime = soldier->blinkCloseTime = 0.017f;
        break;
    }
    soldier->blinkTimer = 0.0f;
}

void BIFunc_SetBlinkState(int **stack, void *object) {
    int state = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount - 1));
    CSoldierObject *soldier = ((ISceneNode *)object)->AsSoldierObject();
    SetBlink(soldier, state);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetJawMotion(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    EJawType type = (EJawType)args[1];
    ((ISceneNode *)object)->AsSoldierObject()->jaw.SetMotionType(type);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AmbientTrack_Select(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    AmbientTrack_Select(args[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AmbientTrack_Volume(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float volume = args[1] * 0.01f;
    if (!(volume >= 0.0f))
        volume = 0.0f;
    if (!(volume <= 1.0f))
        volume = 1.0f;
    AmbientTrack_Volume(volume);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetMuzzleFireForPlayer(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int enable = args[1];
    CPlayerObject *player = ((ISceneNode *)object)->AsPlayerObject();
    SetMuzzleStatusForPlayer(enable != 0, ((IMovingSceneNode *)player)->GetPlayerIndex());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AmbientTrack_Azimuth(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    if (args[1]) {
        CVector3 position;
        g_pBSObject->nativeObject->GetPosition(position);
        AmbientTrack_SetLocation(&position);
    } else {
        AmbientTrack_SetLocation(0);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CreateExplosion(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float radius = *(float *)(*stack - (count - 1));
    float damage = *(float *)(*stack - (count - 2));
    float x = *(float *)(*stack - (count - 3));
    float y = *(float *)(*stack - (count - 4));
    float z = *(float *)(*stack - (count - 5));
    float force = *(float *)(*stack - (count - 6));
    bool flag = *(bool *)(*stack - (count - 7));
    CVector3 position;
    CVector3 offset(x, y, z);
    if (object)
        ((ISceneNode *)object)->GetPosition(position);
    else
        g_pBSObject->nativeObject->GetPosition(position);
    position += offset;
    CExplosion explosion(g_scene, position, radius, damage, force, (EScriptBulletType)21, 0, true, flag);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

static inline AttachMesh::Node *FindExplosionAttachment(AttachMesh *mesh, int attachment) {
    AttachMesh::Node *node = mesh->nodes;
    int n = mesh->nodeCount;
    int i = 0;
    if (n > 0) {
        do {
            if (node->id == attachment)
                return node;
            ++i;
            ++node;
        } while (i < n && node->id != attachment);
    }
    return node;
}

void BIFunc_CreateExplosionAtAttachPoint(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int type = *(*stack - (count - 1));
    float radius = *(float *)(*stack - (count - 2));
    float damage = *(float *)(*stack - (count - 3));
    float force = *(float *)(*stack - (count - 4));
    int attachment = *(*stack - (count - 5));
    BSObject *source = (BSObject *)*(*stack - (count - 6));
    // The original still constructs the explosion if no position was filled in.
    CVector3 position;
    if (type < 0 && source && source->gameObject && source->gameObject->GetSceneNode()) {
        if (attachment) {
            CStaticObject *object = source->gameObject->GetSceneNode()->AsStaticObject();
            AttachMesh *mesh = *(AttachMesh **)object->model;
            AttachMesh::Node *node = FindExplosionAttachment(mesh, attachment);
            CMatrix matrix;
            source->gameObject->GetSceneNode()->GetTMLocalToWorld(matrix);
            CMatrix::s_TempMat = matrix;
            matrix.Multiply(node->matrix, CMatrix::s_TempMat);
            position = matrix.GetPos();
        }
    }
    CExplosion explosion(g_scene, position, radius, damage, force, (EScriptBulletType)21, 0, true, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CreateImpact(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float radius = *(float *)(*stack - (count - 1));
    float damage = *(float *)(*stack - (count - 2));
    float x = *(float *)(*stack - (count - 3));
    float y = *(float *)(*stack - (count - 4));
    float z = *(float *)(*stack - (count - 5));
    float force = *(float *)(*stack - (count - 6));
    float value = *(float *)(*stack - (count - 7));
    CVector3 position;
    CVector3 offset(x, y, z);
    if (object)
        ((ISceneNode *)object)->GetPosition(position);
    else
        g_pBSObject->nativeObject->GetPosition(position);
    position += offset;
    if (g_bInMultiplayerMode)
        radius *= 2.0f;
    CImpact impact(g_scene, position, radius, damage, force, value, (EScriptBulletType)21,
                   (ISceneNode *)object);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

static inline void GiveGrenade(CSoldierObject *soldier, unsigned int crc) {
    soldier->AddWeapon(3, crc, 999);
    if (soldier->weapons[soldier->currentWeaponSlot]->properties->field_62 == 0)
        soldier->SetCurrentWeapon(3, 0, false);
    else
        soldier->SetCurrentWeapon(3, 1, false);
}

void BIFunc_GiveEnemyGrenadeWeapon(int **stack, void *object) {
    static unsigned int CRCtype = GetStringCRC("Grenade");
    GiveGrenade((CSoldierObject *)object, CRCtype);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_GiveEnemyGrenadeWeapon(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)args[2];
    CSoldierObject *soldier = 0;
    if (target && target->gameObject && target->gameObject->GetSceneNode())
        soldier = (CSoldierObject *)target->gameObject->GetSceneNode();
    else
        // The original adjusts the stack here and still falls through.
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    static unsigned int CRCtype = GetStringCRC("Grenade");
    GiveGrenade(soldier, CRCtype);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// The caller supplies an existing path and a fraction within its segment range.
static void EvaluatePointOnPath(int id, float fraction, CVector3 &point) {
    CAISplinePathManager *manager = g_aigAIFilterGlobalObject.splineManager;
    unsigned int i;
    for (i = 0; i < manager->pathCount && manager->paths[i].id != id; ++i) {}
    CAISplinePath *path = &manager->paths[i];
    fraction *= path->lastSegment;
    int index = (int)fraction;
    path->segments[index].Expand(fraction - index, point);
}

void BIFunc_FireProjectileAtPath(int **stack, void *owner) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    char *name = (char *)*(*stack - (count - 1));
    float spread = *(float *)(*stack - (count - 2));
    BSObject *source = (BSObject *)*(*stack - (count - 3));
    int path = *(*stack - (count - 4));
    float fraction = *(float *)(*stack - (count - 5));
    int attachment = *(*stack - (count - 6));
    float scale = 1.0f;
    CVector3 position;
    CVector3 direction;
    int bullet = 0;
    float speed = 5.0f;
    bool projectile = true;
    ReadWeapon(name, bullet, speed, projectile);
    if (source && source->gameObject && source->gameObject->GetSceneNode()) {
        if (attachment) {
            CStaticObject *object = source->gameObject->GetSceneNode()->AsStaticObject();
            AttachMesh *mesh = *(AttachMesh **)object->model;
            AttachMesh::Node *node = FindAttachment(mesh, attachment);
            CMatrix matrix;
            source->gameObject->GetSceneNode()->GetTMLocalToWorld(matrix);
            CMatrix::s_TempMat = matrix;
            matrix.Multiply(node->matrix, CMatrix::s_TempMat);
            position = matrix.GetPos();
        } else {
            source->gameObject->GetSceneNode()->GetPosition(position);
        }
    } else if (source && source->nativeObject) {
        source->nativeObject->GetPosition(position);
    }
    EvaluatePointOnPath(path, fraction, direction);
    direction -= position;
    AdjustAim(direction, spread);
    g_pBulletFactory->CreateBullet(bullet, projectile, position, direction, speed, (EClsnId)4, scale,
                                  (ISceneNode *)owner);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_UpdatePlayerStats(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int stat = *(*stack - (count - 1));
    unsigned int value = *(*stack - (count - 2));
    switch (stat) {
    case 0:
        if (!g_bInMultiplayerMode) {
            CPlayerObject *player = g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject();
            if (player) {
                CWeapon *weapon = player->GetCurrentWeapon();
                if (weapon && weapon->crc == 0x4f5286c5)
                    break;
            }
            g_GameSettings.Set_shotsFired(value, false);
        }
        break;
    case 1:
        g_GameSettings.Set_hits(value, false);
        break;
    case 2:
        g_GameSettings.Set_hitsTaken(value, false);
        break;
    case 3:
        g_GameSettings.Set_enemiesKilled(value, false);
        break;
    case 4:
        g_GameSettings.Set_shotLocation(value, (EShotLocations)0, false);
        break;
    case 5:
        g_GameSettings.Set_shotLocation(value, (EShotLocations)1, false);
        break;
    case 6:
        g_GameSettings.Set_shotLocation(value, (EShotLocations)2, false);
        break;
    case 7:
        g_GameSettings.Set_shotLocation(value, (EShotLocations)3, false);
        break;
    case 8:
        g_GameSettings.Set_shotLocation(value, (EShotLocations)4, false);
        break;
    case 9:
        g_GameSettings.Set_shotLocation(value, (EShotLocations)5, false);
        break;
    case 10:
        g_GameSettings.Set_shotLocation(value, (EShotLocations)6, false);
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ModifyTotalKillableEnemyCount(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int change = args[1];
    if (g_pBSObject->nativeObject->GetNativeBindingType() == 3 &&
            g_pBSObject->nativeObject->GetInt("Team") == 2) {
        DebugMsg("-------------- Duplicate Creation:  Ignoring for total enemy count\n");
        g_iNumberOfEnemiesSpawned += change;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ChangePlayersTeam(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int team = args[1];
    CAIObject *ai = ((ISceneNode *)g_scene.GetPlayer(0))->GetAIObject();
    ai->status.GetVarValue(aistatus_var_team);
    ai->status.SetVarValue(aistatus_var_team, team);
    ai->team = team;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ChangeNPCTeam(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int team = args[1];
    CAIObject *ai = ((ISceneNode *)object)->GetAIObject();
    ai->status.GetVarValue(aistatus_var_team);
    ai->status.SetVarValue(aistatus_var_team, team);
    ai->team = team;
    ((ISceneNode *)object)->SetCollisionId(GetCollisionIDFromScriptCollisionType((EScriptCollisionType)1, (ETeam)team));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AISetTeam(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int team = *(*stack - (count - 2));
    soldier->gameObject->GetSceneNode()->GetAIObject()->team = team;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_UnhingeCameraPitch(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int unhinge = args[1];
    g_scene.GetPlayer(0)->cameraPitchUnhinged = unhinge != 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_TogglePlayerVsTriggerChecks(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ((CPlayerObject *)object)->flags.triggerChecks = args[1] != 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// In GR8E69 this built-in only pops its arguments.
void BIFunc_AddHint(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_EndLevel(int **stack, void *) {
    g_GameSettings.profile->saveData.levelWon = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount - 1));
    g_GameFlow.levelEnding = 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ScaleRel(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float scale = *(float *)(*stack - (count - 1));
    float time = *(float *)(*stack - (count - 2));
    EBSEventEnum event = (EBSEventEnum)*(*stack - (count - 3));
    ((ISceneNode *)object)->AsStaticObject()->ScaleFromScript(scale, time, event);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_MoveFromObjToObj(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *object = (BSObject *)*(*stack - (count - 1));
    BSObject *target = (BSObject *)*(*stack - (count - 2));
    EBSEventEnum event = (EBSEventEnum)*(*stack - (count - 3));
    CStaticObject *moving = object->gameObject->GetSceneNode()->AsStaticObject();

    CVector3 origin;
    const float z = 0.0f;
    ((ISceneNode *)g_scene.GetPlayer(0))->GetPosition(origin);
    CVector3 point;
    target->nativeObject->GetPosition(point);
    point.Distance(origin);
    point -= origin;
    float dx = point.x, dy = point.y;
    float x = 0.1f, y = 0.1f;
    if (!(dx >= z))
        x = -0.1f;
    if (!(dy >= z))
        y = -0.1f;
    CVector3 rate(x, y, z);
    CVector3 distance(dx, dy, z);
    moving->TranslateFromScript(rate, distance, event);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AttachPlayerToMountedMachineGun(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int linkCode = *(*stack - (count - 1));
    bool attach = *(bool *)(*stack - (count - 2));
    CStaticObject *gun = CMountedMachineGunBehavior::GetGunByLinkCode(linkCode);
    if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
        CPlayerObject *player = ((ISceneNode *)object)->AsPlayerObject();
        if (!player) {
            CVector3 position;
            ((ISceneNode *)object)->GetPosition(position);
            player = g_scene.FindClosestPlayer(position);
        }
        if (!player->pathBits.mmgBlocked)
            player->SetUsingMountedMachineGun(attach, gun);
    } else
        g_scene.GetPlayer(0)->SetUsingMountedMachineGun(attach, gun);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// In GR8E69 this built-in only pops its arguments.
void BIFunc_AttachTriggeringPlayerToMMG(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_RegisterMountedMachineGun(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int linkCode = args[1];
    CMountedMachineGunBehavior::RegisterGun(linkCode, ((ISceneNode *)object)->AsStaticObject());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DeregisterMountedMachineGun(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CMountedMachineGunBehavior::DeregisterGun(args[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetMountedMachineGunByLinkCode(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ISceneNode *gun = (ISceneNode *)CMountedMachineGunBehavior::GetGunByLinkCode(args[1]);
    int result = 0;
    if (gun)
        result = (int)gun->GetScriptObject();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_ArrivedAtMMG(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    ((CMountedMachineGunBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeMountedMachineGun))->Arrived();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CantReachMMG(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    ((CMountedMachineGunBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeMountedMachineGun))->CantReachMMG();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_HitFromBehindMMG(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    ((CMountedMachineGunBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeMountedMachineGun))->HitFromBehind();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_RegisterMMGFeeder(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CMountedMachineGunBehavior::RegisterFeeder(args[1], g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetMMGFeederByLinkCode(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int feeder = CMountedMachineGunBehavior::GetFeederByLinkCode(args[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = feeder;
}

void BIFunc_RegisterBuddyFollowObject(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CBuddyFollowBehavior::RegisterBuddyFollowObject(
        (BSObject *)*(*stack - (count - 1)), *(float *)(*stack - (count - 2)), *(float *)(*stack - (count - 3)),
        *(float *)(*stack - (count - 4)), *(float *)(*stack - (count - 5)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_BuddyCantReachTarget(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    ((CBuddyFollowBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeBuddyFollow))->CantReachTarget();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_BuddyFinishedMovingAway(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    ((CBuddyFollowBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeBuddyFollow))->FinishedMovingAway();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetDistances(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    float arg0 = *(float *)&*(*stack - (count - 2));
    float arg1 = *(float *)&*(*stack - (count - 3));
    float arg2 = *(float *)&*(*stack - (count - 4));
    float arg3 = *(float *)&*(*stack - (count - 5));
    ((CBuddyFollowBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeBuddyFollow))->SetDistances(arg0, arg1, arg2, arg3);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_RegisterGagAction(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CScriptedGag::RegisterGagAction(g_pBSObject, (const char *)*(*stack - (count - 1)), *(*stack - (count - 2)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StartGag(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    const char *gag = (const char *)*(*stack - (count - 1));
    int flags = *(*stack - (count - 2));
    BSObject *actor = (BSObject *)*(*stack - (count - 3));
    CScriptedGag::StartGag(actor, gag, flags);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StartGagCRC(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned int gag = (unsigned int)*(*stack - (count - 1));
    int flags = *(*stack - (count - 2));
    BSObject *actor = (BSObject *)*(*stack - (count - 3));
    CScriptedGag::StartGag(actor, gag, flags);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetBSObject(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int result = 0;
    if (!*(*stack - (count - 2)))
        result = (int)((ISceneNode *)*(*stack - (count - 1)))->GetScriptObject();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_SetMGWaypointFlag(int **stack, void *) {
    unsigned int *flags = (unsigned int *)&g_pBSObject->nativeObject->flags;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned int mask = *(*stack - (count - 1));
    int set = *(*stack - (count - 2));
    if (set)
        *flags |= mask;
    else
        *flags &= ~mask;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerForceToWeapon(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int weapon = args[1];
    ((ISceneNode *)object)->AsPlayerObject()->CycleWeapon(1, weapon);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

static inline void Raise(CVector3 &v, float amount) { v.z += amount; }

void BIFunc_ApplyForceToObject(int **stack, void *) {
    CVector3 direction;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *source = (BSObject *)*(*stack - (count - 1));
    int type = *(*stack - (count - 2));
    IMovingSceneNode *target = (IMovingSceneNode *)*(*stack - (count - 3));
    float amount = *(float *)(*stack - (count - 4));
    if (source && source->gameObject && source->gameObject->GetSceneNode() && target)
        source->gameObject->GetSceneNode()->GetForward(direction);
    else
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    // The failed lookup also falls through to this dispatch and the final pop.
    switch (type) {
    case 4:
        Normalize(direction);
        Raise(direction, (rand() % 100) * 0.002f + 0.5f);
        target->ApplyForceTo(direction, amount);
        break;
    case 0:
        if (!target)
            target = (IMovingSceneNode *)g_scene.GetPlayer(0);
        Normalize(direction);
        Raise(direction, MathFunRandomReal(0.5f, 0.65f));
        target->ApplyForceTo(direction, amount);
        break;
    case 2:
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_EjectPlayerFromObject(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *source = (BSObject *)*(*stack - (count - 1));
    float x = *(float *)(*stack - (count - 2));
    float y = *(float *)(*stack - (count - 3));
    float z = *(float *)(*stack - (count - 4));
    float amount = *(float *)(*stack - (count - 5));
    CMatrix matrix;
    CMatrix *m = &matrix;
    CVector3 local(x, y, z);
    CVector3 direction;
    source->gameObject->GetSceneNode()->GetTMLocalToWorld(*m);
    IMovingSceneNode *player = (IMovingSceneNode *)g_scene.GetPlayer(0);
    Normalize(local);
    CVector3 tmp;
    Transform(tmp, local, *m);
    direction = tmp;
    // This handler leaves the stack unchanged.
    player->ApplyForceTo(direction, amount);
}

void BIFunc_RegisterSavePoint(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    g_GameSettings.RegisterSavePoint(*(*stack - (count - 1)), *(bool *)(*stack - (count - 2)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PerformSavePointResponse(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    g_GameSettings.TriggerSavePointResponse(*(*stack - (count - 1)), *(bool *)(*stack - (count - 2)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SerializeValue(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned int value = *(*stack - (count - 1));
    g_GameSettings.SerializeValue(value, *(*stack - (count - 2)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = value;
}

void BIFunc_SerializingIn(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = g_GameSettings.SerializingIn();
}

void BIFunc_SerializingOut(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = g_GameSettings.SerializingOut();
}

void BIFunc_Serializable(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int result = 0;
    BSObject *object = (BSObject *)args[1];
    if (object && object->gameObject && object->gameObject->GetSceneNode())
        result = 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_SerializeData(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *object = (BSObject *)args[1];
    if (object->gameObject->GetSceneNode())
        object->gameObject->GetSceneNode()->SerializeSaveData();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SaveGagState(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *object = (BSObject *)args[1];
    ISceneNode *node = object->gameObject->GetSceneNode();
    if (node->AsSoldierObject())
        node->AsSoldierObject()->SaveGagState();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_MechFollowPath(int **stack, void *object) {
    CStaticObject *mech = ((ISceneNode *)object)->AsStaticObject();
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int path = *(*stack - (count - 1));
    bool flag1 = *(bool *)(*stack - (count - 2));
    bool flag2 = *(bool *)(*stack - (count - 3));
    int speed = *(*stack - (count - 4));
    bool reverse;
    if (speed > 1000) {
        speed -= 1000;
        reverse = true;
    } else {
        reverse = false;
    }
    float velocity = speed * 0.0166833512f;
    int accel = *(*stack - (count - 5));
    float acceleration = ((accel + 1) * (accel + 1)) * 0.001f;
    float yaw = *(float *)(*stack - (count - 6));
    float pitch = *(float *)(*stack - (count - 7));
    BSObject *target = (BSObject *)*(*stack - (count - 8));
    int value = *(*stack - (count - 9));
    mech->SetMovementPath(path, flag1, flag2, velocity, acceleration,
                          yaw * 0.000291179429f, pitch * 0.000291179429f,
                          target, value, reverse);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_MechSetPathFlag(int **stack, void *object) {
    CStaticObject *mech = ((ISceneNode *)object)->AsStaticObject();
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int flag = *(*stack - (count - 1));
    int value = *(*stack - (count - 2));
    switch (flag) {
    case 0:
    default:
        mech->pathTurnSlowdown = value * 0.01f;
        break;
    case 1:
        mech->flags.pathFlag1 = value != 0;
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_MovingMechForceUpdateTrigger(int **stack, void *) {
    ForceUpdateProximityTriggerStatus(g_pBSObject->gameObject.operator->(), false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_MechSetFlag(int **stack, void *object) {
    CStaticObject *mech = ((ISceneNode *)object)->AsStaticObject();
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int bit = *(*stack - (count - 1));
    bool set = *(*stack - (count - 2)) != 0;
    if (set)
        mech->mechFlags |= 1 << bit;
    else
        mech->mechFlags &= ~(1 << bit);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayVibrationEvent(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int effect = *(*stack - (count - 1));
    float duration = *(float *)(*stack - (count - 2));
    float strength = *(float *)(*stack - (count - 3));
    int flags = *(*stack - (count - 4));
    int player;
    IMovingSceneNode *object;
    if (g_bInMultiplayerMode) {
        if (!g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject()) {
            CVector3 position;
            g_pBSObject->gameObject->GetSceneNode()->GetPosition(position);
            object = (IMovingSceneNode *)g_scene.FindClosestPlayer(position);
            player = object->GetPlayerIndex();
        } else {
            object = (IMovingSceneNode *)g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject();
            player = object->GetPlayerIndex();
        }
    } else {
        player = ((IMovingSceneNode *)g_scene.GetPlayer(0))->GetPlayerIndex();
    }
    g_inputMgr.SetFeedback(player, effect, flags, strength, duration);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_BlockNewVibrations(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int player = 0;
    bool block = reinterpret_cast<bool *>(args)[1];
    if (g_bInMultiplayerMode || g_bCoopMultiplayer)
        player = ((IMovingSceneNode *)g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject())->GetPlayerIndex();
    g_inputMgr.SetBlockVibrations(block, player);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_FadeOut(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float time = *(float *)(*stack - (count - 1));
    switch (*(*stack - (count - 2))) {
    case 2:
        ((CAnimObjectInterface *)object)->FadeOut(time);
        break;
    case 5:
        ((CStaticObject *)object)->FadeOut(time);
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_FadeIn(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float time = *(float *)(*stack - (count - 1));
    switch (*(*stack - (count - 2))) {
    case 2:
        ((CAnimObjectInterface *)object)->FadeIn(time);
        break;
    case 5:
        ((CStaticObject *)object)->FadeIn(time);
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AttachMMGProp(int **stack, void *) {
    char *name = 0;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *object = (BSObject *)*(*stack - (count - 1));
    BSObject *item = (BSObject *)*(*stack - (count - 2));
    int hand = *(*stack - (count - 3));
    int flags = *(*stack - (count - 4));
    CAnimObjectInterface *owner = (CAnimObjectInterface *)object->gameObject->GetSceneNode()->AsSoldierObject();
    CStaticObject *prop = item->gameObject->GetSceneNode()->AsStaticObject();
    switch (hand) {
    case 0:
        name = (char *)"lt_hand";
        break;
    case 1:
        name = (char *)"rt_hand";
        break;
    }
    owner->AttachObject(prop, name, flags);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DetachMMGProp(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *object = (BSObject *)*(*stack - (count - 1));
    int hand = *(*stack - (count - 2));
    CAnimObjectInterface *owner = (CAnimObjectInterface *)object->gameObject->GetSceneNode()->AsSoldierObject();
    char *name = 0;
    switch (hand) {
    case 0:
        name = (char *)"lt_hand";
        break;
    case 1:
        name = (char *)"rt_hand";
        break;
    }
    owner->DetachObject(name);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AttachHierBaseToMMG(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = args[1];
    if (index >= 0) {
        CStaticObject *base = g_pBSObject->gameObject->GetSceneNode()->AsHierObject()->GetSubObject(index);
        g_scene.GetPlayer(0)->mmgBase = base;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetDetonationTime(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CThrownBullet *grenade = (CThrownBullet *)*(*stack - (count - 1));
    float seconds = *(float *)(*stack - (count - 2));
    grenade->SetDetonationTime(seconds * 60.0f);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetDetonationTimeForPlayerTurret(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float seconds = reinterpret_cast<float *>(args)[1];
    g_scene.GetPlayer(0)->SetDetonationTimeForPlayerTurret(seconds * 30.0f);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// In GR8E69 this built-in only pops its arguments.
void BIFunc_SetSingleAnimEndsEventDelivery(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetFogStart(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    float result;
    result = g_fog.start;
    **stack = *reinterpret_cast<int *>(&result);
}

void BIFunc_GetFogEnd(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    float result;
    result = g_fog.end;
    **stack = *reinterpret_cast<int *>(&result);
}

void BIFunc_GetFogRed(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    union { float value; int bits; } result;
    result.value = (g_fog.colour >> 24);
    **stack = result.bits;
}

void BIFunc_GetFogGreen(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    union { float value; int bits; } result;
    result.value = ((g_fog.colour >> 16) & 255);
    **stack = result.bits;
}

void BIFunc_GetFogBlue(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    union { float value; int bits; } result;
    result.value = ((g_fog.colour >> 8) & 255);
    **stack = result.bits;
}

void BIFunc_SetFogParams(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float start = *(float *)(*stack - (count - 1));
    float end = *(float *)(*stack - (count - 2));
    float r = *(float *)(*stack - (count - 3));
    float g = *(float *)(*stack - (count - 4));
    float b = *(float *)(*stack - (count - 5));
    FogChannels c;
    if (r < 0.0f || g < 0.0f || !(b >= 0.0f)) {
        LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)27, 0);
        if (resource) {
            ReadChannels(resource, c);
        } else {
            c.r = 255;
            c.g = 0;
            c.b = 255;
        }
    } else {
        c.r = (int)r;
        c.g = (int)g;
        c.b = (int)b;
    }
    ApplyFog(c, start, end);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetMotionBlur(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float amount = *(float *)(*stack - (count - 1));
    float decay = *(float *)(*stack - (count - 2));
    if (amount > 1.0f)
        amount = 1.0f;
    else if (!(amount >= 0.0f))
        amount = 0.0f;
    if (!(decay >= 0.0f))
        decay = 0.0f;
    MotionBlur::SetFrameBlur(amount, decay, 0.0f, 0.0f);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetMotionBlurDuration(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float amount = *(float *)(*stack - (count - 1));
    float fadeIn = *(float *)(*stack - (count - 2));
    float hold = *(float *)(*stack - (count - 3));
    float fadeOut = *(float *)(*stack - (count - 4));
    if (amount > 1.0f)
        amount = 1.0f;
    else if (!(amount >= 0.0f))
        amount = 0.0f;
    if (!(fadeIn >= 0.0f))
        fadeIn = 0.0f;
    if (!(hold >= 0.0f))
        hold = 0.0f;
    if (!(fadeOut >= 0.0f))
        fadeOut = 0.0f;
    MotionBlur::SetFrameBlur(amount, fadeIn, hold, fadeOut);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// Only the static member used here is declared.
class CDrawContext {
  public:
    static int b_ReverseParticleVsTranslucentSorting;
};
void BIFunc_ReverseParticleVsTranslucentSorting(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CDrawContext::b_ReverseParticleVsTranslucentSorting = args[1];
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetDefaultFogParams(int **stack, void *) {
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    if (resource) {
        FogChannels c;
        ReadChannels(resource, c);
        float start = *(float *)&resource->data[11]->value;
        float end = *(float *)&resource->data[12]->value;
        ApplyFog(c, start, end);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetFarClipPlane(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    g_camera.farClip = ((float *)args)[1];
    g_camera.worldToClipValid = g_camera.cameraToClipValid = 0;
    g_camera.field_160 = 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StopCorpseSearch(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSScheduleRegistrationRecord_struct *record = (BSScheduleRegistrationRecord_struct *)args[1];
    if (record)
        g_CorpseSearchSchedule.Unregister(record);
    else
        g_CorpseSearchSchedule.Unregister((BSObject *)((ISceneNode *)object)->GetScriptObject());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_HierObjectSetLookObject(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int look = args[1];
    ((ISceneNode *)object)->AsHierObject()->AsHierTankObject()->lookObject = look;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_HierObjectMapWeapon(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int weapon = *(*stack - (count - 1));
    int slot = *(*stack - (count - 2));
    ((ISceneNode *)object)->AsHierObject()->AsHierTankObject()->MapWeaponSlot(weapon, slot - 1);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_HierObjectGetAimAngle(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = *(*stack - (count - 1));
    bool tilt = *(bool *)(*stack - (count - 2));
    bool alternate = *(bool *)(*stack - (count - 3));
    float height = *(float *)(*stack - (count - 4));
    CTankObject *tank = ((ISceneNode *)object)->AsHierObject()->AsHierTankObject();
    CVector3 position;
    CVector3 target;
    CVector3 rightward;
    CVector3 forward;
    float angle;
    ISceneNode *sub = (ISceneNode *)tank->GetSubObject(index);
    sub->GetPosition(position);
    if (alternate)
        target = tank->field_be0;
    else
        target = tank->field_bd0;
    target.z += height;
    sub->GetRightward(rightward);
    if (tilt) {
        sub->GetForward(forward);
        angle = -MathFunGetTiltAngleDiffNoRoll(&position, &target, &rightward, &forward);
    } else {
        angle = MathFunGetPanAngleDiffNoRoll(&position, &target, &rightward);
    }
    angle *= 57.295776f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = angle;
    **stack = *(int *)&result;
}

void BIFunc_HierObjectFire(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int slot = args[1];
    CTankObject *tank = ((ISceneNode *)object)->AsHierObject()->AsHierTankObject();
    if (tank)
        tank->FireSubObject(slot);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_HierObjectRegisterBulletDamage(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int a = *(*stack - (count - 1));
    int b = *(*stack - (count - 2));
    int c = *(*stack - (count - 3));
    float scale = *(float *)(*stack - (count - 4));
    CHierObject *hier = ((ISceneNode *)object)->AsHierObject();
    if (!(scale >= 0.0f))
        scale = 1.0f / -scale;
    hier->RegisterBulletDamage(a, b, c, scale);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIFindTank(int **stack, void *) {
    int result = 0;
    CAITankObject *tank = CAITankObject::FindTank();
    if (tank)
        result = (int)tank->scriptObject;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_CanMeleeTarget(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)args[1];
    int result = 0;
    if (target && target->gameObject && target->gameObject->GetSceneNode() &&
        target->gameObject->GetSceneNode()->GetAIObject() &&
        (target->gameObject->GetSceneNode()->GetAIObject()->AsAISoldierObject() ||
         target->gameObject->GetSceneNode()->GetAIObject()->AsAIPlayerObject())) {
        CPlayerObject *player = target->gameObject->GetSceneNode()->AsPlayerObject();
        result = 1;
        if (player && (player->pathFlags & 0x8000))
            result = 0;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_GetConstrainedRotateAngle(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float angle = *(float *)(*stack - (count - 1));
    float current = *(float *)(*stack - (count - 2));
    float minimum = *(float *)(*stack - (count - 3));
    float maximum = *(float *)(*stack - (count - 4));
    if (!(current + angle <= maximum))
        angle = maximum - current;
    else if (!(current + angle >= minimum))
        angle = minimum - current;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = angle;
    **stack = *(int *)&result;
}

// Maps script bullet types to weapon classes. Cases are grouped by result in
// result order; types 26 and 27 return 0 explicitly, separate from the default.
int GetClassFromBulletType(EScriptBulletType type) {
    switch (type) {
    case 26: case 27:
        return 0;
    case 11: case 17: case 18: case 25:
        return 1;
    case 1: case 4: case 6: case 7: case 8: case 9:
        return 2;
    case 0: case 14: case 15: case 19: case 20:
        return 3;
    case 12:
        return 4;
    case 5: case 13: case 16:
        return 5;
    case 2:
        return 6;
    case 3: case 21: case 22: case 23: case 24:
        return 7;
    }
    return 0;
}

void BIFunc_DoDamageIfLocationMatches(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BS_STRUCT_HitByBulletInfo_struct *hit = (BS_STRUCT_HitByBulletInfo_struct *)*(*stack - (count - 1));
    int location = *(*stack - (count - 2));
    float remaining = *(float *)(*stack - (count - 3));
    if (hit->location == location) {
        CHierObject *hierarchy = ((ISceneNode *)object)->AsHierObject();
        if (hierarchy) {
            int bulletClass = GetClassFromBulletType((EScriptBulletType)hit->bulletType);
            float multiplier = hierarchy->GetBulletDamageMultiplierByClass(location, bulletClass);
            hit->damage *= multiplier;
        }
        remaining -= hit->damage;
        if (!(remaining > 0.001))
            remaining = 0.0f;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = remaining;
    **stack = *(int *)&result;
}

void BIFunc_ActivateAiming(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    bool enable = reinterpret_cast<bool *>(args)[1];
    ((CAnimObjectInterface *)((ISceneNode *)object)->AsSoldierObject())->EnableAimModifier(enable);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SuspendAiming(int **stack, void *object) {
    ((ISceneNode *)object)->AsSoldierObject()->aimSuspended = 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ResumeAiming(int **stack, void *object) {
    ((ISceneNode *)object)->AsSoldierObject()->ResumeAimModifier();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_ActivateAiming(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    bool enable = *(bool *)(*stack - (count - 2));
    ((CAnimObjectInterface *)soldier->gameObject->GetSceneNode()->AsSoldierObject())->EnableAimModifier(enable);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_SuspendAiming(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    soldier->gameObject->GetSceneNode()->AsSoldierObject()->aimSuspended = 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_ResumeAiming(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    soldier->gameObject->GetSceneNode()->AsSoldierObject()->ResumeAimModifier();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ActivatePropAiming(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    bool enable = reinterpret_cast<bool *>(args)[1];
    ((ISceneNode *)object)->AsSoldierObject()->EnablePropAimModifier(enable);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SuspendPropAiming(int **stack, void *object) {
    ((ISceneNode *)object)->AsSoldierObject()->propAimSuspended = 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ResumePropAiming(int **stack, void *object) {
    ((ISceneNode *)object)->AsSoldierObject()->ResumePropAimModifier();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_ActivatePropAiming(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    bool enable = *(bool *)(*stack - (count - 2));
    soldier->gameObject->GetSceneNode()->AsSoldierObject()->EnablePropAimModifier(enable);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_SuspendPropAiming(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    soldier->gameObject->GetSceneNode()->AsSoldierObject()->propAimSuspended = 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_ResumePropAiming(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    soldier->gameObject->GetSceneNode()->AsSoldierObject()->ResumePropAimModifier();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetHeadTrackPlayer(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    bool track = reinterpret_cast<bool *>(args)[1];
    ((ISceneNode *)object)->AsSoldierObject()->SetHeadTrackPlayer(track);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// Descriptive inline helper; the vector's fourth word is preserved.
static inline void ClearVector(CVector3 &v) {
    v.x = v.y = v.z = 0.0f;
}

void BIFunc_EjectHelmet(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CVector3 velocity;
    ClearVector(velocity);
    CVector3 *impulse = &velocity;
    impulse->z = *(float *)&args[1];
    ((ISceneNode *)object)->AsSoldierObject()->EjectHelmet(velocity);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ResetMMG(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    IMovingSceneNode *gun = (IMovingSceneNode *)CMountedMachineGunBehavior::GetGunByLinkCode(args[1]);
    CMatrix matrix;
    ((BSObject *)gun->GetScriptObject())->nativeObject->GetMatrix(matrix);
    gun->SetTMLocalToWorld(matrix);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetFlexProperty(int **stack, void *) {
    TriggerObject *trigger = g_pBSObject->nativeObject;
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int field = args[1];
    switch (trigger->properties.flex.GetFieldType(field)) {
    case 2:
    case 8:
    case 9:
    case 10: {
        int value = (int)trigger->properties.flex.GetString(field);
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        **stack = value;
        break;
    }
    case 7: {
        int value = trigger->properties.flex.GetEnum(field);
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        **stack = value;
        break;
    }
    case 1: {
        int value = trigger->properties.flex.GetInt(field);
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        **stack = value;
        break;
    }
    case 4: {
        float value = trigger->properties.flex.GetFloat(field);
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        volatile float result = value;
        **stack = *(int *)&result;
        break;
    }
    case 5: {
        int value = trigger->properties.flex.GetBool(field);
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        **stack = value;
        break;
    }
    case 6: {
        int value = (int)trigger->properties.flex.GetList(field);
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        **stack = value;
        break;
    }
    }
}

void BIFunc_LoadCompartment(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int first = *(*stack - (count - 1));
    int second = *(*stack - (count - 2));
    int third = *(*stack - (count - 3));
    int fourth = *(*stack - (count - 4));
    CWorldObject::SAcquireSet request;
    CWorldObject::SAcquireSet set = { { 0 } };
    set.compartments[0] = (short)first;
    set.compartments[1] = (short)second;
    set.compartments[2] = (short)third;
    set.compartments[3] = (short)fourth;
    request = set;
    g_scene.world->Acquire(request, true, false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_IsInAnyOtherCompartment(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int compartment = args[1];
    int result = ((ISceneNode *)object)->AsSoldierObject()->IsInAnyOtherCompartment(compartment);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AISetHighLevelState(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    EAIHighLevelState arg0 = (EAIHighLevelState)args[1];
    ((ISceneNode *)object)->GetAIObject()->SetHighLevelState(arg0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SoldierSetScriptHighLevelState(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    EAIHighLevelState arg0 = (EAIHighLevelState)*(*stack - (count - 2));
    ((CScriptedBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeScripted))->SetAllowedHighLevelState(arg0);
}

void BIFunc_AIChooseBehavior(int **stack, void *object) {
    int result = ((ISceneNode *)object)->GetAIObject()->ChooseBehavior();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AIChooseNewBehavior(int **stack, void *object) {
    int result = ((ISceneNode *)object)->GetAIObject()->ChooseNewBehavior();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AIStartBehavior(int **stack, void *object) {
    int result = ((ISceneNode *)object)->GetAIObject()->StartBehavior();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AIStopBehavior(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    bool immediate = reinterpret_cast<bool *>(args)[1];
    ((ISceneNode *)object)->GetAIObject()->StopBehavior(immediate);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIGetBehaviorCapability(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    ECapability arg0 = (ECapability)args[1];
    int result = ((ISceneNode *)object)->GetAIObject()->GetBehaviorCapability(arg0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AIClearBehavior(int **stack, void *object) {
    ((ISceneNode *)object)->GetAIObject()->ClearBehavior();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIEnableBehavior(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    EBehaviorType arg0 = (EBehaviorType)args[1];
    ((ISceneNode *)object)->GetAIObject()->EnableBehavior(arg0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIDisableBehavior(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    EBehaviorType arg0 = (EBehaviorType)args[1];
    ((ISceneNode *)object)->GetAIObject()->DisableBehavior(arg0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_AIDisableBehavior(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    EBehaviorType arg0 = (EBehaviorType)*(*stack - (count - 2));
    soldier->gameObject->GetSceneNode()->GetAIObject()->DisableBehavior(arg0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_AIEnableBehavior(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    EBehaviorType arg0 = (EBehaviorType)*(*stack - (count - 2));
    soldier->gameObject->GetSceneNode()->GetAIObject()->EnableBehavior(arg0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// In GR8E69 this built-in only pops its arguments.
void BIFunc_AIFinishedBehavior(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIIsBehaviorEnabled(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    EBehaviorType arg0 = (EBehaviorType)args[1];
    int result = ((ISceneNode *)object)->GetAIObject()->IsBehaviorEnabled(arg0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void FixTeleportLocation(CVector3 &point) {
    CVector3 below(point);
    CVector3 *b = &below;
    b->z -= 100.0f;
    float distance = CAIFilterGlobal::GetCollisionDistLineToEnvironment(point, below, 0, 100.0f);
    if (distance != -1.0f)
        point.z = point.z - distance + 0.5f;
}

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

static inline void Raise(CVector3 &v) { v.z += 10.0f; }

void BIFunc_EmergencyTeleportToPlayer(int **stack, void *object) {
    ISceneNode *player = (ISceneNode *)g_scene.GetPlayer(0);
    CVector3 position;
    player->GetPosition(position);
    Raise(position);
    CVector3 forward, right;
    player->GetForward(forward);
    forward *= 2.0f;
    player->GetRightward(right);
    right *= 2.0f;
    CVector3 point;
    Subtract(point, position, forward);
    FixTeleportLocation(point);
    if (!AIPathFinding::IsPointOnNetwork(point)) {
        Subtract(point, position, right);
        FixTeleportLocation(point);
        if (!AIPathFinding::IsPointOnNetwork(point)) {
            Add(point, position, right);
            FixTeleportLocation(point);
            if (!AIPathFinding::IsPointOnNetwork(point)) {
                Add(point, position, forward);
                FixTeleportLocation(point);
                if (!AIPathFinding::IsPointOnNetwork(point))
                    point = position;
            }
        }
    }
    ISceneNode *node = (ISceneNode *)object;
    ((CAnimObject *)node->AsSoldierObject())->SetAttached(false);
    ((IMovingSceneNode *)node->AsSoldierObject())->SetPosition(point);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

static inline void GetEuler(const TriggerObject &t, float &x, float &y, float &z) {
    CMatrix m;
    t.GetMatrix(m);
    m.ToEulerXYZ(x, y, z);
}
void BIFunc_TeleportToPlayerByNavPoint(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *marker = (BSObject *)*(*stack - (count - 1));
    BSObject *target = (BSObject *)*(*stack - (count - 2));
    CSoldierObject *soldier = target->gameObject->GetSceneNode()->AsSoldierObject();
    CVector3 position;
    marker->nativeObject->GetPosition(position);
    ((CAnimObject *)soldier)->SetAttached(false);
    ((IMovingSceneNode *)soldier)->SetPosition(position);
    TriggerObject *trigger = marker->nativeObject;
    float x, y, z;
    GetEuler(*trigger, x, y, z);
    ((IMovingSceneNode *)soldier)->Yaw(z);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_EnterBuddyTeleportArea(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int area = *(*stack - (count - 2));
    ISceneNode *node = (ISceneNode *)soldier->gameObject->GetSceneNode()->AsSoldierObject();
    if (node) {
        CAIObject *ai = node->GetAIObject();
        if (ai)
            ((CBuddyFollowBehavior *)ai->FindMatchingBehavior(BehaviorTypeBuddyFollow))->EnterBuddyTeleportArea(area);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ExitBuddyTeleportArea(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int area = *(*stack - (count - 2));
    ISceneNode *node = (ISceneNode *)soldier->gameObject->GetSceneNode()->AsSoldierObject();
    if (node) {
        CAIObject *ai = node->GetAIObject();
        if (ai)
            ((CBuddyFollowBehavior *)ai->FindMatchingBehavior(BehaviorTypeBuddyFollow))->ExitBuddyTeleportArea(area);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_IsBuddyInArea(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int arg0 = (int)*(*stack - (count - 2));
    int result = ((CBuddyFollowBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeBuddyFollow))->IsBuddyInArea(arg0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_StartScriptedBehavior(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    int result = 0;
    if (soldier && soldier->gameObject && soldier->gameObject->GetSceneNode() &&
        soldier->gameObject->GetSceneNode()->GetAIObject()) {
        CScriptedBehavior *scripted = (CScriptedBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeScripted);
        if (scripted) {
            result = 1;
            scripted->StartScript(g_pBSObject);
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_StopScriptedBehavior(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    if (soldier)
        ((CScriptedBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeScripted))->StopScript();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetScriptedBehaviorCapability(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    ECapability capability = (ECapability)*(*stack - (count - 2));
    bool enable = *(bool *)(*stack - (count - 3));
    if (soldier)
        ((CScriptedBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeScripted))->SetCapability(capability, enable);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetScriptedBehaviorType(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    int type = 0;
    if (soldier)
        type = ((CScriptedBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeScripted))->scriptedType;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = type;
}

void BIFunc_SetScriptedBehaviorType(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int type = *(*stack - (count - 2));
    if (soldier)
        ((CScriptedBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeScripted))->scriptedType = type;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CreateMPHealth(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int item = g_pMPWeaponSet->data->health->items[args[1] - 1];
    if (item) {
        CMatrix matrix;
        CMatrix *m = &matrix;
        g_pBSObject->nativeObject->GetMatrix(*m);
        CreateDumpObject(*m, item, true, g_pBSObject, 0, PowerupTypeHealth);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CreateMPRankedAmmoWeapon(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int weapon = *(*stack - (count - 1));
    int team = *(*stack - (count - 2));
    int ranked = *(*stack - (count - 3));
    int item;
    if (weapon == 0) {
        if (ranked)
            item = g_pMPWeaponSet->data->rankedAmmo->items[0];
        else
            item = g_pMPWeaponSet->data->defaultAmmo->items[0];
    } else {
        item = g_pMPWeaponSet->data->weapons->items[weapon - 1];
        ranked = 0;
    }
    if (item) {
        CMatrix matrix;
        CMatrix *m = &matrix;
        g_pBSObject->nativeObject->GetMatrix(*m);
        EPowerupType type = PowerupType3;
        if (ranked)
            type = PowerupType2;
        CreateDumpObject(*m, item, true, g_pBSObject, team, type);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_MPGetPlayerBody(int **stack, void *) {
    CPlayerObject *player = g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject();
    int body = player->body;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = body;
}

void BIFunc_MPGetPlayerVelocity(int **stack, void *) {
    float speed;
    int state;
    ((CAnimatedPlayer *)g_pBSObject->gameObject->GetSceneNode()->AsPlayerObject()->body)->GetFlocoParams(speed, state);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    float result = speed;
    **stack = *(volatile int *)&result;
}

void BIFunc_SetMMGLocation(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *location = (BSObject *)args[1];
    CPlayerObject *player = ((ISceneNode *)object)->AsPlayerObject();
    CVector3 position;
    location->nativeObject->GetPosition(position);
    CMatrix matrix;
    matrix.BuildTrans(position);
    ((IMovingSceneNode *)player->body)->SetTMLocalToWorld(matrix);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIGetPreviousBehaviorType(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    int result = 0;
    if (soldier)
        result = soldier->gameObject->GetSceneNode()->GetAIObject()->GetPreviousBehaviorType();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AIGetPreviousBehaviorScript(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    BSObject *script = 0;
    if (soldier)
        script = soldier->gameObject->GetSceneNode()->GetAIObject()->previousBehaviorScript;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)script;
}

void BIFunc_AISetPreviousBehaviorScript(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    BSObject *script = (BSObject *)*(*stack - (count - 2));
    if (soldier)
        soldier->gameObject->GetSceneNode()->GetAIObject()->previousBehaviorScript = script;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AIGetNextBehaviorType(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    int result = 0;
    if (soldier)
        result = soldier->gameObject->GetSceneNode()->GetAIObject()->GetNextBehaviorType();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AIGetNextBehaviorScript(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    int result = 0;
    if (soldier)
        result = (int)soldier->gameObject->GetSceneNode()->GetAIObject()->GetNextBehaviorScript();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_Soldier_SetCurrentWeapon(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int weapon = *(*stack - (count - 2));
    if (soldier)
        soldier->gameObject->GetSceneNode()->AsSoldierObject()->SetCurrentWeapon(weapon, 0, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_GetCurrentWeapon(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int type = -1;
    BSObject *target = (BSObject *)args[1];
    if (target) {
        CSoldierObject *soldier = target->gameObject->GetSceneNode()->AsSoldierObject();
        CWeapon *weapon = soldier->weapons[soldier->currentWeaponSlot];
        if (weapon)
            type = weapon->properties->weaponType;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = type;
}

void BIFunc_SetAccuracy(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int level = *(*stack - (count - 1));
    if (object) {
        ((ISceneNode *)object)->GetAIObject()->SetAccuracy(level);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_GetWeaponType(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int type = -1;
    BSObject *target = (BSObject *)*(*stack - (count - 1));
    int slot = *(*stack - (count - 2));
    CWeapon *weapon = target->gameObject->GetSceneNode()->AsSoldierObject()->weapons[slot];
    if (weapon)
        type = weapon->properties->weaponType;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = type;
}

void BIFunc_Soldier_GetLocomotionInfo(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    int *info = &soldier->gameObject->GetSceneNode()->AsSoldierObject()->locomotionInfo;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)info;
}

void BIFunc_Soldier_EnableSkeletalPartition(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int which = *(*stack - (count - 2));
    CSoldierObject *object = soldier->gameObject->GetSceneNode()->AsSoldierObject();
    CSoldierObject::Partition partition = CSoldierObject::PartitionNone;
    switch (which) {
    case 1:
        partition = CSoldierObject::Partition2;
        break;
    case 2:
        partition = CSoldierObject::Partition3;
        break;
    }
    object->EnableSkeletalPartition(partition);
}

void BIFunc_Soldier_DisableSkeletalPartition(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    int which = *(*stack - (count - 2));
    CSoldierObject *object = soldier->gameObject->GetSceneNode()->AsSoldierObject();
    CSoldierObject::Partition partition = CSoldierObject::PartitionNone;
    switch (which) {
    case 1:
        partition = CSoldierObject::Partition2;
        break;
    case 2:
        partition = CSoldierObject::Partition3;
        break;
    }
    object->DisableSkeletalPartition(partition);
}

void BIFunc_Soldier_CreateImpact(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    float radius = *(float *)(*stack - (count - 2));
    float damage = *(float *)(*stack - (count - 3));
    float x = *(float *)(*stack - (count - 4));
    float y = *(float *)(*stack - (count - 5));
    float z = *(float *)(*stack - (count - 6));
    float force = *(float *)(*stack - (count - 7));
    float value = *(float *)(*stack - (count - 8));
    CSoldierObject *node = soldier->gameObject->GetSceneNode()->AsSoldierObject();
    CVector3 position;
    CVector3 offset(x, y, z);
    ((ISceneNode *)node)->GetPosition(position);
    position += offset;
    CImpact impact(g_scene, position, radius, damage, force, value, (EScriptBulletType)21,
                   soldier->gameObject->GetSceneNode());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_Soldier_CreateExplosion(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    float radius = *(float *)(*stack - (count - 2));
    float damage = *(float *)(*stack - (count - 3));
    float x = *(float *)(*stack - (count - 4));
    float y = *(float *)(*stack - (count - 5));
    float z = *(float *)(*stack - (count - 6));
    float force = *(float *)(*stack - (count - 7));
    CSoldierObject *node = soldier->gameObject->GetSceneNode()->AsSoldierObject();
    CVector3 position;
    CVector3 offset(x, y, z);
    ((ISceneNode *)node)->GetPosition(position);
    position += offset;
    CExplosion explosion(g_scene, position, radius, damage, force, (EScriptBulletType)21, 0, true, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// Stand-in for a function the original linker removed. Proven: its message, stored between the constants of
// BIFunc_Soldier_CreateExplosion and BIFunc_ValidationBuild. Frontline has this function as a schedule check for a mounted
// gun, so it gets the signature of the schedule checks here. The body is a guess.
bool DoMMGPointCheck(BSObject *, int, int, int, int, int, int *, int *) {
    DebugMsg("DoMMGPointCheck is deprecated!\n");
    return false;
}

void BIFunc_AnimObject_SetAnimCallback(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *other = (BSObject *)*(*stack - (count - 1));
    EAnimCallback callback = (EAnimCallback)*(*stack - (count - 2));
    ((CAnimObjectInterface *)other->gameObject->GetSceneNode()->AsAnimObject())->SetAnimCallback(callback);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SignalBuddyLeadCheckpointReached(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int checkpoint = *(*stack - (count - 1));
    BSObject *buddy = (BSObject *)*(*stack - (count - 2));
    if (buddy && buddy->gameObject) {
        ISceneNode *node = buddy->gameObject->GetSceneNode();
        if (node) {
            CAIObject *ai = node->GetAIObject();
            if (ai) {
                CBuddyLeadBehavior *lead = (CBuddyLeadBehavior *)ai->FindMatchingBehavior(BehaviorTypeBuddyLead);
                if (lead)
                    lead->HandleCheckpointReachedByBuddy(checkpoint);
            }
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SignalBuddyLeadCheckpointReachedByPlayer(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    CBuddyLeadBehavior::HandleCheckpointReachedByPlayer(args[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetBuddyLeadCheckpointFromID(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    TriggerObject *checkpoint = CBuddyLeadBehavior::GetBuddyLeadCheckpointFromID(args[1]);
    if (checkpoint) {
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        **stack = (int)checkpoint->scriptObject;
    } else {
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        **stack = 0;
    }
}

void BIFunc_GetDistanceToPlayer(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *buddy = (BSObject *)args[1];
    float distance = ((CBuddyFollowBehavior *)buddy->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeBuddyFollow))->UpdateDistanceToPlayer();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = distance;
    **stack = *(int *)&result;
}

void BIFunc_ValidationBuild(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int stage = args[1];
    char text[56];
    if (stage < 0)
        sprintf(text, "ValidationFile.txt");
    else
        sprintf(text, "ValidationLog.txt");
    int handle = -1;
    if (FILESYS_opensync(text, 2, 100, &handle)) {
        sprintf(text, "Validation stage:%d\n", stage);
        int offset = FILESYS_sizesync(handle, 100);
        FILESYS_writesync(handle, offset, text, strlen(text), 100);
        FILESYS_closesync(handle, 100);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StartSlowMOH(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    SlowMOH_Start(*(*stack - (count - 1)), *(*stack - (count - 2)), *(*stack - (count - 3)),
                  *(float *)(*stack - (count - 4)), g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_StopSlowMOH(int **stack, void *) {
    SlowMOH_Stop();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetAnimatedTextureCRC(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    char buffer[1024];
    strncpy(buffer, (const char *)args[1], 1024);
    strlwr(buffer);
    CCRC *crc = new (DWI_alloc("source/system/crc.h:241", sizeof(CCRC), 1024)) CCRC;
    crc->width = 32;
    crc->polynomial = 0x04c11db7;
    crc->reflect = 1;
    crc->initial = 0xffffffff;
    crc->finalXor = 0xffffffff;
    crc->mask = 0xffffffff;
    crc->Reset();
    char *p = buffer;
    while (*p)
        *crc += (unsigned char)*p++;
    unsigned int value;
    if (crc->reflect)
        value = crc->finalXor ^ crc->u4Reflect(crc->value, crc->width);
    else
        value = crc->finalXor ^ crc->value;
    delete crc;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = value;
}

void BIFunc_InitializeAnimatedTexture(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int crc = *(*stack - (count - 1));
    int mode = *(*stack - (count - 2));
    float rate = *(float *)(*stack - (count - 3));
    if (crc) {
        AnimShape::EState state = AnimShape::StateDefault;
        switch (mode) {
        case 0:
            break;
        case 1:
            state = AnimShape::StateL;
            break;
        case 2:
            state = AnimShape::Statel;
            break;
        case 3:
            state = AnimShape::StateO;
            break;
        case 4:
            state = AnimShape::Stateo;
            break;
        case 5:
            state = AnimShape::StateP;
            break;
        case 6:
            state = AnimShape::Statep;
            break;
        default:
            state = AnimShape::StateDefault;
            break;
        }
        AnimShape::InitByCRC(crc, state, rate);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetAnimatedTextureState(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int crc = *(*stack - (count - 1));
    int mode = *(*stack - (count - 2));
    if (crc) {
        AnimShape::EState state = AnimShape::StateDefault;
        switch (mode) {
        case 0:
            break;
        case 1:
            state = AnimShape::StateL;
            break;
        case 2:
            state = AnimShape::Statel;
            break;
        case 3:
            state = AnimShape::StateO;
            break;
        case 4:
            state = AnimShape::Stateo;
            break;
        case 5:
            state = AnimShape::StateP;
            break;
        case 6:
            state = AnimShape::Statep;
            break;
        default:
            state = AnimShape::StateDefault;
            break;
        }
        AnimShape::SetStateByCRC(crc, state);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetAnimatedTextureFrame(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int crc = *(*stack - (count - 1));
    float frame = *(float *)(*stack - (count - 2));
    if (crc)
        AnimShape::SetFrameByCRC(crc, frame);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetAnimatedTextureFrameRate(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int crc = *(*stack - (count - 1));
    float rate = *(float *)(*stack - (count - 2));
    if (crc)
        AnimShape::SetFrameRateByCRC(crc, rate);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ResetAnimatedTexture(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int crc = args[1];
    if (crc)
        AnimShape::ResetByCRC(crc);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AdvanceAnimatedTexture(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int crc = args[1];
    if (crc)
        AnimShape::AdvanceByCRC(crc);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AddReplayItem(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].replayItems |= 1 << args[1];
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_HasReplayItem(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int result = 0;
    int item = args[1];
    if ((item == 7 ? g_GameSettings.HasMedal(g_GameSettings.profile->saveData.level)
                   : CurrentRecordHasReplayItem(item)) ||
        g_cheats.allReplayItems)
        result = 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AddFilmCanister(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int type = args[2];
    if (type == 0) {
        unsigned int level = g_GameSettings.profile->saveData.level;
        if (level <= 10)
            g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].filmCanisters[0] |= 1 << level;
    } else if (type != 1) {
        unsigned int level = g_GameSettings.profile->saveData.level;
        if (level <= 10)
            g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].filmCanisters[1] |= 1 << level;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_HasAnyFilmCanister(int **stack, void *) {
    int level = g_GameSettings.profile->saveData.level;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    int second = (g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].filmCanisters[1] >> level) & 1;
    int first = (g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].filmCanisters[0] >> level) & 1;
    **stack = (second != 0) | (first != 0);
}

void BIFunc_HasFilmCanister(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int level = *(*stack - (count - 1));
    int type = *(*stack - (count - 2));
    int has = 0;
    if (type == 0)
        has = (g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].filmCanisters[0] >> level) & 1;
    else if (type != 1)
        has = (g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].filmCanisters[1] >> level) & 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = has;
}

void BIFunc_GiveCheatNumber(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    g_GameSettings.AddCheat(args[1]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GrenadeResponseFinished(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    CThrownBullet *arg0 = (CThrownBullet *)*(*stack - (count - 2));
    ((CGrenadeResponseBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeGrenadeResponse))->FinishedResponse(arg0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_FinishedInvestigation(int **stack, void *object) {
    ((ISceneNode *)object)->GetAIObject()->AsAISoldierObject()->threatEvaluation.FinishedInvestigation();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SwordDrawn(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    int result = ((CSwordBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypeSword))->IsSwordDrawn();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_HasPistol(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)args[1];
    CPistolBehavior *pistol = (CPistolBehavior *)soldier->gameObject->GetSceneNode()->GetAIObject()->FindMatchingBehavior(BehaviorTypePistol);
    BSObject *script = pistol->GetScriptObject();
    int result = 0;
    if (pistol->enabled && script)
        result = 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}

void BIFunc_AIAddCorpseThreat(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *corpse = (BSObject *)args[1];
    ((ISceneNode *)object)->GetAIObject()->AsAISoldierObject()->threatEvaluation.AddCorpseThreat(corpse);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

bool DoDistanceToTarget(BSObject *object, int nearSquared, int farSquared, int, int, int, int *value, int *delay) {
    CAIObject *ai = object->gameObject->GetSceneNode()->GetAIObject();
    if (!ai->targeting.HasValidTarget()) {
        g_DistanceToTargetSchedule.Unregister(object);
        BSObjectTriggerEvent(object, 67, 0, object, true);
        return 0;
    }
    float squared = ai->targeting.GetDistanceToTargetSquaredXYZReal();
    if (!(squared <= nearSquared || squared >= farSquared))
        return 0;
    int distance = (int)sqrtf(squared);
    *delay = 0;
    *value = distance;
    return 1;
}

bool DoTargetSearch(BSObject *object, int mode, int, int, int, int, int *value, int *delay) {
    CAIObject *ai = object->gameObject->GetSceneNode()->GetAIObject();
    CAITarget target;
    int found = 0;
    switch (mode) {
    case 2:
        found = ai->CheckFieldOfViewModeList(target);
        break;
    case 3:
        found = ai->CheckLineOfSightModeList(target);
        break;
    }
    if (found) {
        BSObject *script = target.GetScriptObject();
        *delay = MathFunRandomI64(1, 9) * object->nativeObject->GetInt("ReactionDelay");
        *value = (int)script;
        return 1;
    }
    return 0;
}

bool DoTargetCheck(BSObject *object, int mode, int range, int target, int, int, int *, int *delay) {
    // The assignment returns a vector by value. Both copies are stored even
    // though the test below uses only the XY components of the original pair.
    CVector3 origin, position, copy;
    ISceneNode *node = object->gameObject->GetSceneNode();
    CAIObject *ai = node->GetAIObject();
    bool result = true;
    switch (mode) {
    case 1: {
        ISceneNode *other = ((BSObject *)target)->gameObject->GetSceneNode();
        if (other) {
            other->GetPosition(position);
            copy = position;
            node->GetPosition(origin);
            float x = origin.x - position.x;
            float y = origin.y - position.y;
            result = x * x + y * y > range * range;
        }
        break;
    }
    case 2:
        if (ai->CheckFieldOfViewModeObject())
            result = 0;
        break;
    case 3:
        if (ai->targeting.IsNonAITarget()) {
            CVector3 last = ai->targeting.lastSeenPosition;
            if (ai->IsObjectInLineOfSight(last, range, false, 0))
                result = 0;
        } else if (ai->CheckLineOfSightModeObject())
            result = 0;
        break;
    case 5:
        if (!ai->CheckLineOfSightModeObject())
            result = 0;
        break;
    }
    *delay = 0;
    return result;
}

bool DoCorpseSearch(BSObject *object, int, int, int, int, int, int *value, int *delay) {
    CAIObject *ai = object->gameObject->GetSceneNode()->GetAIObject();
    CAITarget target;
    if (ai->CheckFieldOfViewCorpse(target)) {
        BSObject *script = target.GetScriptObject();
        *delay = 0;
        *value = (int)script;
        return 1;
    }
    return 0;
}

static inline float DotProduct(const CVector3 &a, const CVector3 &b) {
    float result = a.x * b.x;
    result += a.y * b.y;
    result += a.z * b.z;
    return result;
}

bool DoCheckObjectsInsideRange(BSObject *, int first, int second, int inner, int outer, int,
                              int *value, int *delay) {
    CVector3 a, b;
    BSObject *left = (BSObject *)first;
    BSObject *right = (BSObject *)second;
    if (!left || !right)
        return 0;
    if (left->gameObject && left->gameObject->GetSceneNode())
        left->gameObject->GetSceneNode()->GetPosition(a);
    else if (left->nativeObject)
        left->nativeObject->GetPosition(a);
    else
        return 0;
    if (right->gameObject && right->gameObject->GetSceneNode())
        right->gameObject->GetSceneNode()->GetPosition(b);
    else if (right->nativeObject)
        right->nativeObject->GetPosition(b);
    else
        return 0;
    CVector3 delta = a;
    delta -= b;
    float squared = DotProduct(delta, delta);
    if (!(squared <= inner) && !(squared >= outer)) {
        *delay = 0;
        *value = (int)sqrtf(squared);
        return 1;
    }
    return 0;
}

bool DoCheckObjectsOutsideRange(BSObject *, int first, int second, int inner, int outer, int,
                              int *value, int *delay) {
    CVector3 a, b;
    BSObject *left = (BSObject *)first;
    BSObject *right = (BSObject *)second;
    if (!left || !right)
        return 0;
    if (left->gameObject && left->gameObject->GetSceneNode())
        left->gameObject->GetSceneNode()->GetPosition(a);
    else if (left->nativeObject)
        left->nativeObject->GetPosition(a);
    else
        return 0;
    if (right->gameObject && right->gameObject->GetSceneNode())
        right->gameObject->GetSceneNode()->GetPosition(b);
    else if (right->nativeObject)
        right->nativeObject->GetPosition(b);
    else
        return 0;
    CVector3 delta = a;
    delta -= b;
    float squared = delta.LengthSquared();
    if (squared < inner || !(squared <= outer)) {
        *delay = 0;
        *value = (int)sqrtf(squared);
        return 1;
    }
    return 0;
}

static inline void Flatten(CVector3 &v) { v.z = 0.0f; }

bool DoCheckObjectsInsideAngularRange(BSObject *, int first, int second, int degrees, int useZ, int,
                                     int *, int *) {
    BSObject *left = (BSObject *)first;
    BSObject *right = (BSObject *)second;
    ISceneNode *a = left->gameObject->GetSceneNode();
    ISceneNode *b = right->gameObject->GetSceneNode();
    float angle = degrees;
    if (a && b) {
        CVector3 forward;
        a->GetForward(forward);
        CVector3 origin;
        a->GetPosition(origin);
        CVector3 position;
        b->GetPosition(position);
        CVector3 delta;
        delta.x = position.x - origin.x;
        delta.y = position.y - origin.y;
        delta.z = position.z - origin.z;
        // The inside test normalizes in 3D even when it then drops Z.
        Normalize(delta);
        if (!useZ) {
            Flatten(forward);
            Flatten(delta);
        }
        float dot = DotProduct(delta, forward);
        if (dot >= cosf(angle * 0.017453294f))
            return 1;
    }
    return 0;
}

bool DoCheckObjectsOutsideAngularRange(BSObject *, int first, int second, int degrees, int useZ, int,
                                     int *, int *) {
    BSObject *left = (BSObject *)first;
    BSObject *right = (BSObject *)second;
    if (!left || !right || !left->gameObject.Get() || !right->gameObject.Get())
        return 0;
    ISceneNode *a = left->gameObject->GetSceneNode();
    ISceneNode *b = right->gameObject->GetSceneNode();
    float angle = degrees;
    if (a && b) {
        CVector3 forward;
        a->GetForward(forward);
        CVector3 origin;
        a->GetPosition(origin);
        CVector3 position;
        b->GetPosition(position);
        CVector3 delta;
        delta.x = position.x - origin.x;
        delta.y = position.y - origin.y;
        delta.z = position.z - origin.z;
        // The outside test flattens both vectors before normalization.
        if (!useZ) {
            Flatten(forward);
            Flatten(delta);
            Normalize(forward);
        }
        Normalize(delta);
        float dot = DotProduct(delta, forward);
        if (dot < cosf(angle * 0.017453294f))
            return 1;
    }
    return 0;
}

static inline float Height(const CVector3 &p) { return p.z; }

bool DoPositionCheck(BSObject *object, int mode, int limit, int, int, int, int *, int *) {
    float threshold = limit;
    CVector3 position;
    object->gameObject->GetSceneNode()->GetPosition(position);
    bool result = false;
    switch (mode) {
    case 0:
        if (!(position.x <= threshold))
            result = 1;
        break;
    case 1:
        if (!(position.x >= threshold))
            result = 1;
        break;
    case 2:
        if (!(position.y <= threshold))
            result = 1;
        break;
    case 3:
        if (!(position.y >= threshold))
            result = 1;
        break;
    case 4:
        if (!(Height(position) <= threshold))
            result = 1;
        break;
    case 5:
        if (!(Height(position) >= threshold))
            result = 1;
        break;
    }
    return result;
}

int GetWeaponInfoHelper(CWeapon *weapon, EWeaponInfo info) {
    switch (info) {
    case WeaponInfo0:
        return weapon->loadedAmmo;
    case WeaponInfo1:
        return weapon->properties->infoValue1;
    }
    return -1;
}

// Unrecognized event types leave all outputs untouched.
void GetAEMSStructureValues(int type, int *a, int *scaleIndex, int *c, int *size) {
    switch (type) {
    case 1:
        *a = 3;
        *scaleIndex = 5;
        *c = -1;
        *size = 32;
        break;
    case 3:
        *a = 3;
        *scaleIndex = 2;
        *c = -1;
        *size = 20;
        break;
    case 4:
        *a = 4;
        *scaleIndex = 5;
        *c = -1;
        *size = 28;
        break;
    case 6:
        *a = 2;
        *scaleIndex = 3;
        *c = -1;
        *size = 16;
        break;
    case 7:
        *a = 4;
        *scaleIndex = 5;
        *c = -1;
        *size = 40;
        break;
    case 8:
        *a = 3;
        *scaleIndex = 4;
        *c = -1;
        *size = 24;
        break;
    case 14:
        *a = 4;
        *scaleIndex = 5;
        *c = -1;
        *size = 40;
        break;
    case 15:
        *a = 3;
        *scaleIndex = 4;
        *c = -1;
        *size = 24;
        break;
    case 16:
        *a = 3;
        *scaleIndex = 2;
        *c = 1;
        *size = 24;
        break;
    }
}

EClsnId GetCollisionIDFromScriptCollisionType(EScriptCollisionType type, ETeam team) {
    int id = -1;
    switch (type) {
    case 0:
        break;
    case 1:
        if (team == 1)
            id = 5;
        else if (team == 2)
            id = 2;
        else
            id = 7;
        break;
    case 2:
        id = 0;
        break;
    case 3:
        id = 15;
        break;
    case 4:
        id = 17;
        break;
    case 5:
        id = 16;
        break;
    case 6:
        id = 19;
        break;
    case 7:
        id = 18;
        break;
    case 8:
        id = 20;
        break;
    case 9:
        id = 24;
        break;
    case 10:
        id = 26;
        break;
    case 11:
        id = 28;
        break;
    case 12:
        id = 27;
        break;
    case 13:
        id = 1;
        break;
    }
    return (EClsnId)id;
}

EClsnId GetCollisionIDFromScriptCollisionType(EPlayerCollisionType type) {
    int id = -1;
    switch (type) {
    case 0:
        id = 1;
        break;
    case 1:
        break;
    case 2:
        id = 21;
        break;
    }
    return (EClsnId)id;
}

void BIFunc_AddTriggeredHint(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int hint = args[1];
    if (hint) {
        if (g_numHints <= 19) {
            g_CurrentHintPrompts[g_numHints] = hint;
            g_numHints++;
        } else {
            g_CurrentHintPrompts[g_lastHintDisplayed] = hint;
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_RemoveTriggeredHint(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int hint = args[1];
    if (hint) {
        int found = 0;
        for (int i = 0; i < g_numHints; i++) {
            if (!found && g_CurrentHintPrompts[i] == hint)
                found = 1;
            if (found && i != g_numHints - 1)
                g_CurrentHintPrompts[i] = g_CurrentHintPrompts[i + 1];
        }
        if (found)
            g_numHints--;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

static inline void SetAlias(SoundAliasEvent &event, const char *name) { event.alias = GetStringCRC(name); }

int DisplayHint() {
    if (!g_numHints) {
        DisplayHintText(g_pPopUpMessageHandler->tables[0].GetString(273));
    } else {
        int index = g_lastHintDisplayed + 1;
        if (index >= g_numHints)
            index = 0;
        DisplayHintText(g_pPopUpMessageHandler->tables[0].GetString(g_CurrentHintPrompts[index]));
        g_lastHintDisplayed = index;
    }
    SoundAliasEvent event;
    SetAlias(event, "Typewriter");
    event.SendEvent();
    return 1;
}

int GetMPWeaponPrompt(EScriptBulletType type) {
    switch (type) {
    case 7: return 188;
    case 0: return 189;
    case 4: return 190;
    case 8: return 191;
    case 9: return 192;
    case 11: return 196;
    case 12: return 197;
    case 5: return 198;
    case 13: return 199;
    case 14: return 200;
    case 15: return 201;
    case 16: return 204;
    case 17: return 205;
    case 6: return 206;
    case 18: return 207;
    case 19: return 210;
    case 20: return 213;
    case 2: return 214;
    case 1: return 216;
    case 21: return 218;
    case 22: return 219;
    case 23: return 220;
    case 3: return 221;
    case 24: return 222;
    case 29: return 223;
    case 30: return 224;
    case 31: return 225;
    case 25: return 1068;
    }
    return -1;
}

void BIFunc_UpdateFragCount(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *attackerObject = (BSObject *)*(*stack - (count - 1));
    EScriptBulletType bullet = (EScriptBulletType)*(*stack - (count - 2));
    if (g_bInMultiplayerMode) {
        if (!attackerObject)
            attackerObject = g_pBSObject;
        int team = 0;
        IMovingSceneNode *attacker = attackerObject->gameObject->GetSceneNode()->AsMovingNode();
        IMovingSceneNode *victim = g_pBSObject->gameObject->GetSceneNode()->AsMovingNode();
        g_GameSettings.Add_MPPlayerKilled(attacker, victim);
        char attackerName[40] = "";
        char victimName[40] = "";
        if (attacker->AsHierObject())
            strcpy(attackerName, "Tank");
        else {
            team = attacker->GetTeam();
            strcpy(attackerName, attacker->GetName());
        }
        int victimTeam = victim->GetTeam();
        strcpy(victimName, victim->GetName());
        int weapon = GetMPWeaponPrompt(bullet);
        char text[128];
        if (g_bTeamDM && team == victimTeam) {
            if (victim == attacker)
                goto selfKill;
            if (attacker->AsPlayerObject()) {
                sprintf(text, "%s%s", g_pPopUpMessageHandler->tables[0].GetString(1069),
                        victimName);
                appendMessageToPrompt(text, attacker->AsPlayerObject()->viewWord);
                displayPromptBuffer(attacker->AsPlayerObject()->promptSlot, -1.0f);
            }
            if (victim->AsPlayerObject()) {
                if (weapon >= 0) {
                    const char *prefix = g_pPopUpMessageHandler->tables[0].GetString(1070);
                    const char *separator = g_pPopUpMessageHandler->tables[0].GetString(1071);
                    sprintf(text, "%s%s%s%s", prefix, attackerName, separator,
                            g_pPopUpMessageHandler->tables[0].GetString(weapon));
                } else {
                    const char *prefix = g_pPopUpMessageHandler->tables[0].GetString(1070);
                    sprintf(text, "%s%s", prefix, attackerName);
                }
                appendMessageToPrompt(text, victim->AsPlayerObject()->viewWord);
                displayPromptBuffer(victim->AsPlayerObject()->promptSlot, -1.0f);
            }
        } else if (victim != attacker) {
            if (attacker->AsPlayerObject()) {
                sprintf(text, "%s%s", g_pPopUpMessageHandler->tables[0].GetString(1065),
                        victimName);
                appendMessageToPrompt(text, attacker->AsPlayerObject()->viewWord);
                displayPromptBuffer(attacker->AsPlayerObject()->promptSlot, -1.0f);
            }
            if (victim->AsPlayerObject()) {
                if (weapon >= 0) {
                    const char *prefix = g_pPopUpMessageHandler->tables[0].GetString(1066);
                    const char *separator = g_pPopUpMessageHandler->tables[0].GetString(1067);
                    sprintf(text, "%s%s%s%s", prefix, attackerName, separator,
                            g_pPopUpMessageHandler->tables[0].GetString(weapon));
                } else {
                    const char *prefix = g_pPopUpMessageHandler->tables[0].GetString(1066);
                    sprintf(text, "%s%s", prefix, attackerName);
                }
                appendMessageToPrompt(text, victim->AsPlayerObject()->viewWord);
                displayPromptBuffer(victim->AsPlayerObject()->promptSlot, -1.0f);
            }
        } else {
selfKill:
            if (attacker->AsPlayerObject()) {
                const char *msg = g_pPopUpMessageHandler->tables[0].GetString(1072);
                appendMessageToPrompt(msg, attacker->AsPlayerObject()->viewWord);
                displayPromptBuffer(attacker->AsPlayerObject()->promptSlot, -1.0f);
            }
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// Co-op and split-screen built-ins. In this single-player build most only pop
// their arguments, and the queries return zero or -1.

void BIFunc_AttachPlayerToPropCoop2(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AttachPlayerToPropCoop(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AttachPlayerIDToPropCoop(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DetachPlayerFromPropCoop(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DetachTriggeringPlayer(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_IsPlayerAttached(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_IsPlayerUsingHierMMG(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_HowManyPlayersAttached(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_GetDistanceBetweenPlayers(int **stack, void *) {
    volatile float result = 0.0f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = *(int *)&result;
}

void BIFunc_SetParanoiaParameters(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_MPAddBotHealth(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_ForcePlayersApart(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ForceTriggeringPlayerCrouch(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ForceTriggeringPlayerStand(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ForcePlayersStand(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ForcePlayersCrouch(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetActionedPlayerID(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = -1;
}

void BIFunc_RegisterCompartmentTrigger(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_RegisterCompartmentWarpTrigger(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_RegisterCheckPointTrigger(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CreateParticleSystemAtPlayer(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_CreateLightAtPlayer(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_GetTriggeringPlayerID(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_UpdateFirePosition(int **stack, void *) {
    volatile float result = 0.0f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = *(int *)&result;
}

void BIFunc_SetSplitScreen(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AssignCptDistances(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ForcePlayerWarp(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_AttachPlayerToMountedMachineGunCoop(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_ForcePlayerWarpToStartPointID(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerActivateLookatTriggerCoop(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerDeactivateLookatTriggerCoop(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerStartLookAtCoop(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CoopTimedTaskTrigger(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_IsPlayerLooking(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_CoopTimedTaskTriggerDelay(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_HasTimedTaskFinished(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_ActivateEOWCheck(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DeactivateEOWCheck(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetForceWarpTriggerActiveStatus(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_RegisterMovie(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    g_Shell.SetMovieName(*(*stack - (count - 1)), (char *)*(*stack - (count - 2)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CoopChangePlayerSkin(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_BotDeath(int **stack, void *object) {
    BotDead(((ISceneNode *)object)->AsBotObject());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_CoopForcedCompartmentLoad(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerHolsterWeapon(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_LinkPlayerRespawnToPoint(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerLookAtMech(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_PlayerLockInPlace(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_LoadCompartmentAndWarpIfNecessary(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_InCoop(int **stack, void *) {
    int coop = g_bCoopMultiplayer;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = coop;
}

void BIFunc_IsVisibleToPlayers(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_PlayerExcludeCollision(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_SetAvatarMMGOffset(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DoCatchup(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_IsPlayerFiringWeapon(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_ArePlayersAttachedToHierMMG(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_ForcePlayerWarpToStartPoint(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_GetMMGPlayerID(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = -1;
}

void BIFunc_IsPlayerUsingMMG(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = 0;
}

void BIFunc_BotDoneReloading(int **stack, void *object) {
    CSoldierObject *bot = (CSoldierObject *)((ISceneNode *)object)->AsBotObject();
    bot->weapons[bot->currentWeaponSlot]->DoneReloading();
    bot->reloadTimer = -1.0f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

// Stand-in for a function the original linker removed. Proven: a 1.0f and a 0.0f follow the constant above, and no
// surviving function uses them. The name, signature and body are guesses.
static float RemovedFunction(bool one) { return one ? 1.0f : 0.0f; }
