# AI-assisted reconstruction for GR8E69. See docs/Script.md and docs/FlexProp.md.
# One reflected CRC-32 byte step, shared by the lookup and dispatch tables.
.macro crc_step
    .rept 8
        .if .Lcrc & 1
            .set .Lcrc, (.Lcrc >> 1) ^ 0xedb88320
        .else
            .set .Lcrc, .Lcrc >> 1
        .endif
    .endr
.endm

# GetStringCRC indexes this table using the low eight bits of the accumulator.
.section .rodata.crcTable,"a",@progbits
.balign 4
.globl crcTable
.type crcTable,@object
crcTable:
    .set .Lindex, 0
    .rept 256
        .set .Lcrc, .Lindex
        crc_step
        .long .Lcrc
        .set .Lindex, .Lindex + 1
    .endr
.size crcTable, . - crcTable

# Map ASCII identifiers to upper case before the CRC update.
.macro alphabet chars, first
    .set .Lcode, \first
    .irpc ch, \chars
        .set .Lupper_\ch, .Lcode
        .set .Lcode, .Lcode + 1
    .endr
.endm
alphabet ABCDEFGHIJKLMNOPQRSTUVWXYZ, 'A
alphabet abcdefghijklmnopqrstuvwxyz, 'A
alphabet 0123456789, '0
.set .Lupper__, '_

# BSInitBIFuncs looks up the upper-case name CRC and installs the callback.
# The code address has a native ADDR32 relocation. Keep the registration order.
.macro builtin name
    .set .Lcrc, 0xffffffff
    .irpc ch, \name
        .set .Lcrc, .Lcrc ^ .Lupper_\ch
        crc_step
    .endr
    .long .Lcrc ^ 0xffffffff
    .long BIFunc_\name\()__FPPiPv
.endm

.section .data.g_BIFCRCArray,"aw",@progbits
.balign 4
.globl g_BIFCRCArray
.type g_BIFCRCArray,@object
g_BIFCRCArray:
    # Slots 0 through 31
    builtin AIGetSoldierMatchListStruct
    builtin AISetupTargetMatchList
    builtin RegisterDistanceToTarget
    builtin RegisterCheckObjectsInsideRange
    builtin RegisterCheckObjectsOutsideRange
    builtin RegisterCheckObjectsInsideAngularRange
    builtin RegisterCheckObjectsOutsideAngularRange
    builtin RegisterCheckObjectsInsideRange_Secondary
    builtin RegisterCheckObjectsOutsideRange_Secondary
    builtin StopCheckObjectsInsideRange_Secondary
    builtin StopCheckObjectsOutsideRange_Secondary
    builtin SetGameFOV
    builtin ChangeClipPlane
    builtin ChangeLetterboxWidth
    builtin RegisterTargetSearch
    builtin RegisterTargetCheck
    builtin RegisterCorpseSearch
    builtin RegisterPositionCheck
    builtin RegisterForPropertyMessage
    builtin StopDistanceToTarget
    builtin StopTargetSearch
    builtin StopTargetCheck
    builtin StopCorpseSearch
    builtin StopCheckObjectsInsideRange
    builtin StopCheckObjectsOutsideRange
    builtin StopCheckObjectsInsideAngularRange
    builtin StopCheckObjectsOutsideAngularRange
    builtin StopPositionCheck
    builtin StopPropertyMessage
    builtin AIChooseTarget
    builtin AIChooseTargetByID
    builtin Soldier_AIChooseTargetByID
    # Slots 32 through 63
    builtin AISetHearingRadius
    builtin RegisterLocationTarget
    builtin DeRegisterLocationTarget
    builtin SetLocationTarget
    builtin AIGetDistanceToTargetXY
    builtin AIGetDistanceToTargetXYZ
    builtin AIFireAtCurrentTarget
    builtin Soldier_AIFireAtCurrentTarget
    builtin AIFireMMGAtCurrentTarget
    builtin FireProjectile
    builtin FireProjectileAtPath
    builtin FireAllGuns
    builtin FireAllTurret01s
    builtin AllowFakeBullets
    builtin HierObjectSetLookObject
    builtin HierObjectMapWeapon
    builtin HierObjectGetAimAngle
    builtin HierObjectFire
    builtin HierObjectRegisterBulletDamage
    builtin AIFindTank
    builtin CanMeleeTarget
    builtin GetConstrainedRotateAngle
    builtin DoDamageIfLocationMatches
    builtin ActivateAiming
    builtin SuspendAiming
    builtin ResumeAiming
    builtin Soldier_ActivateAiming
    builtin Soldier_SuspendAiming
    builtin Soldier_ResumeAiming
    builtin ActivatePropAiming
    builtin SuspendPropAiming
    builtin ResumePropAiming
    # Slots 64 through 95
    builtin Soldier_ActivatePropAiming
    builtin Soldier_SuspendPropAiming
    builtin Soldier_ResumePropAiming
    builtin AIStartSplinePathWalk
    builtin AIStopSplinePathWalk
    builtin AIContinueSplinePathWalk
    builtin AILoopSplinePathWalk
    builtin Soldier_AIStartSplinePathWalk
    builtin Soldier_AIStopSplinePathWalk
    builtin Soldier_AIContinueSplinePathWalk
    builtin IsOnAStarMesh
    builtin IsNearbyPositionOnAStarMesh
    builtin AIStartAStarPathWalk
    builtin AIStartAStarPathWalkToLastPositionOnNetwork
    builtin AIStopAStarPathWalk
    builtin AtClosestPointToPlayerOffNetwork
    builtin AIFindTacticalPosition
    builtin EnterAStarVolume
    builtin ExitAStarVolume
    builtin RegisterAStarLinkPoint
    builtin RegisterAStarVolume
    builtin AIAddCorpseThreat
    builtin FinishedInvestigation
    builtin GetWayPointInfo
    builtin GetWayPointOrienatationAngle
    builtin RegisterCoverpoint
    builtin AIForceToClosestCoverPoint
    builtin AIForceToClosestMMG
    builtin AIForceToMMGFeeder
    builtin AIStartCoverPointWalk
    builtin AIStopCoverPointWalk
    builtin ArrivedAtCoverpoint
    # Slots 96 through 127
    builtin EndCoverpoint
    builtin AIInvalidateCoverPointByID
    builtin AIInvalidateCoverPoint
    builtin AIMatchObjectID
    builtin AISetMovePoint
    builtin AISetMovePointOnOther
    builtin AIStartMovePointWalk
    builtin AIStopMovePointWalk
    builtin AIContinueMovePointWalk
    builtin AISnapToMovePoint
    builtin AISnapToMovePointAndAngle
    builtin AIGetDistanceToMovePoint
    builtin AIGetPanAngleToMovePoint
    builtin AIStartAStarPathWalkToMovePoint
    builtin AISetRunAwayMovepoint
    builtin RegisterNavPoint
    builtin GetNavPoint
    builtin Soldier_AISetMovePoint
    builtin Soldier_AIGetDistanceToMovePoint
    builtin SetAnimationState
    builtin MPSetAiming
    builtin SetAnimationStatePartitionOnOther
    builtin SetAnimationStateOnPartition
    builtin EnablePartition
    builtin EnablePartitionOnOther
    builtin SetAnimationStateOnOther
    builtin SetAnimationOnHierObject
    builtin PlayWeaponAnimation
    builtin PlayFacialAnimation
    builtin PlayTurnAnimation
    builtin SetAnimCallback
    builtin SetAnimCallbackOnOther
    # Slots 128 through 159
    builtin SetAnimAdjust
    builtin SetAllowAnimationTranslation
    builtin AICollisionTest
    builtin Soldier_AICollisionTest
    builtin SetGravity
    builtin SetGroundCheck
    builtin InduceGroundCheck
    builtin SetHDCollision
    builtin DisableCollision
    builtin SetCollision
    builtin SetCanBePushed
    builtin PathMechAllowCollisionDamage
    builtin SetHeadAsRoot
    builtin SetCollisionToPlayer
    builtin SendEvent
    builtin SendEventSelf
    builtin SendEventParent
    builtin SendEventParentImmediate
    builtin SendEventImmediate
    builtin SendEventWeaponImmediate
    builtin SendEventDelayed
    builtin SendMessage
    builtin SendMessageViaProxy
    builtin SendMessages
    builtin GetEventSystemMemBlock
    builtin RegisterTimerEvent
    builtin RegisterMultipleTimerEvent
    builtin CancelTimerEvent
    builtin EnableNonVisDestruct
    builtin MatchGroup
    builtin SetCookie
    builtin GetCookie
    # Slots 160 through 191
    builtin GetCurrentFrameNumber
    builtin GetMyInstanceData
    builtin GetInstanceDataFor
    builtin GetObjInfo
    builtin Soldier_GetObjInfo
    builtin SetObjInfo
    builtin Soldier_SetObjInfo
    builtin GetDistanceToObjectFromTrigger
    builtin GetTargetFor
    builtin GetTargetRangeFor
    builtin GetTargetRelativeBearingFor
    builtin GetRelativeBearingBetween
    builtin GetSpeedRelativeToPlayer
    builtin GetCurrentWeaponClass
    builtin GetCurrentNPCWeaponClass
    builtin SetWeaponEnable
    builtin GetRandomInteger
    builtin GetRandomFloat
    builtin TranslateRel
    builtin RotateRel
    builtin ScaleRel
    builtin MoveFromObjToObj
    builtin InitToInvalid
    builtin DisplayPrompt
    builtin DisplayLetterbox
    builtin LetterboxTransition
    builtin AddObjective
    builtin ShowObjective
    builtin ChangeObjectivePrompt
    builtin SetObjective
    builtin GetObjective
    builtin CheckMainObjectiveStatus
    # Slots 192 through 223
    builtin AddHint
    builtin AddTriggeredHint
    builtin RemoveTriggeredHint
    builtin FloatToInt
    builtin CreateChild
    builtin DestroyChild
    builtin DestroyObject
    builtin DestroyScript
    builtin CanICreateChild
    builtin Attach
    builtin AttachChild
    builtin AttachParent
    builtin CreateChildRootHierObject
    builtin CreateChildSubHierObject
    builtin CreateChildSubHierAnimObject
    builtin SwapHierObject
    builtin DestroySubHierObject
    builtin CreateParticleSystemByType
    builtin CreateParticleSystemByName
    builtin CreateParticleSystemByNameAtAttachPoint
    builtin CreateParticleSystemByNameAtWeaponsAttachPoint
    builtin ResetParticleSystemRotation
    builtin BSObject_AsSceneNode
    builtin SetParticleSystemVelocity
    builtin DestroyParticleSystem
    builtin ClearDecals
    builtin ProjectorCreateByType
    builtin ProjectorCreateByName
    builtin ProjectorDestroy
    builtin GlareCreateByType
    builtin GlareCreateByName
    builtin GlareDestroy
    # Slots 224 through 255
    builtin CreateLightByType
    builtin DestroyLight
    builtin SetLightVolumeTransitionDuration
    builtin SetMaxLightPriority
    builtin ActivateAnimatedLightByID
    builtin DeactivateAnimatedLightByID
    builtin CreateMPDumpObject
    builtin CreateDumpObject
    builtin DestroyDumpObject
    builtin AddPlayerAmmo
    builtin PlayerEjectShell
    builtin DisablePlayerShoot
    builtin SetPlayerCollision
    builtin SetWeaponDraw
    builtin SetPropDraw
    builtin SetDrawEnabled
    builtin IsDrawEnabled
    builtin PlayerIsMyWeaponAProjectile
    builtin PlayerFireMyWeapon
    builtin PlayerStartReloading
    builtin PlayerReloadSingle
    builtin PlayerClearReloading
    builtin PlayerFinishedReloading
    builtin PlayerSwitchWeapons
    builtin PlayerDeath
    builtin PlayerGetWeaponRefireRate
    builtin PlayerAddHitDirection
    builtin PlayerCanSwitchWeapon
    builtin PlayerHasMeleeWeapon
    builtin PlayerWeaponInfo
    builtin PlayerHasGrenade
    builtin PlayerThrowGrenade
    # Slots 256 through 287
    builtin PlayerResetGrenadeCount
    builtin IsPlayerAiming
    builtin IsPlayerDisguised
    builtin IsPlayerCrouching
    builtin IsPlayerInvincible
    builtin SetPlayerWielding
    builtin SetPlayerFallingDamage
    builtin MakePlayerInvincible
    builtin PlayerRespawn
    builtin PlayerGetWeaponClass
    builtin PlayerGeneratedTrigger
    builtin SetFullscreenMode
    builtin PlayerToggleDuckForShoulderClimb
    builtin PlayerJumpOverShoulderClimb
    builtin PlayerInsideCrouchAction
    builtin PlayerOutsideCrouchAction
    builtin ToggleCoopMechanicIcon
    builtin GetRotateRel
    builtin GetTranslateRel
    builtin PlayerActivateLookatTrigger
    builtin PlayerDeactivateLookatTrigger
    builtin PlayerStartLookAt
    builtin PlayerStopLookAt
    builtin GetGenericSoundStructureMemory
    builtin GetSoundInfo
    builtin PlaySound
    builtin EndSound
    builtin PlaySoundAtOffset
    builtin PlaySoundFromInputTrigger
    builtin PlayAliasSound
    builtin PlayAliasSoundOnOther
    builtin PlayVocal
    # Slots 288 through 319
    builtin RemoveVocal
    builtin Soldier_RemoveVocal
    builtin PlaySoundAtOffset2
    builtin ActivateSoundBuss
    builtin IsAliasSoundLooping
    builtin PlaySoundFromInputTrigger2
    builtin PlayWeaponBringInSound
    builtin SEDEvent
    builtin AEMSEvent
    builtin PathfinderSetLevel
    builtin PathfinderEvent
    builtin PathfinderFadeVolume
    builtin PathfinderSetLatency
    builtin MakeNoise
    builtin MakeNoiseFromInputTrigger
    builtin GetVoiceHandle
    builtin StopCurrentVoice
    builtin DebugTTYPrint
    builtin AILog
    builtin ScriptError
    builtin DoSomethingInteresting
    builtin BreakPoint
    builtin PlayerSetCameraShake
    builtin PlayerStartCameraShake
    builtin PlayerStopCameraShake
    builtin PlayerStartBackgroundCameraShake
    builtin PlayerStopBackgroundCameraShake
    builtin PlayerSuperAimMode
    builtin PlayerCanCrouch
    builtin PlayerMotionShake
    builtin PlayerScreenFlash
    builtin PlayerScreenFadeIn
    # Slots 320 through 351
    builtin PlayerScreenFadeOut
    builtin PlayerTextureFadeIn
    builtin PlayerTextureFadeOut
    builtin PlayerStartPath
    builtin PlayerStopPath
    builtin DisplayPromptText
    builtin DisplayPromptInteger
    builtin AISendFlag
    builtin AISetStatusVar
    builtin LoadOneShotSoundBank
    builtin SetSoundZone
    builtin GetWeaponInfo
    builtin AttachToProp
    builtin AttachAndAlignToProp
    builtin DetachFromProp
    builtin DetachAllFromProp
    builtin AttachPlayerToProp
    builtin DetachPlayerFromProp
    builtin AttachToSoldier
    builtin DetachFromSoldier
    builtin Soldier_DetachFromSoldier
    builtin AttachToWaypoint
    builtin DetachFromWaypoint
    builtin AttachToAnimObject
    builtin AttachToHierObject
    builtin SendEventToAllAttached
    builtin AttachToSoldierEmptyHand
    builtin GetPropById
    builtin AmbientTrack_Select
    builtin AmbientTrack_Volume
    builtin AmbientTrack_Azimuth
    builtin UseBinoculars
    # Slots 352 through 383
    builtin Soldier_SetupGrenadeShot
    builtin CatchGrenade
    builtin GetGrenadeTimer
    builtin SetGrenadeTimer
    builtin GiveEnemyGrenadeWeapon
    builtin Soldier_GiveEnemyGrenadeWeapon
    builtin SetMood
    builtin SetExpression
    builtin SetBlinkState
    builtin SetJawMotion
    builtin SetMuzzleFireForPlayer
    builtin UpdateFragCount
    builtin UpdatePlayerStats
    builtin HierObjectPlayAnimation
    builtin StaticObjectPlayAnimation
    builtin StartMotionPlayback
    builtin StopMotionPlayback
    builtin ResumeMotionPlayback
    builtin ModifyMotionData
    builtin EndLevel
    builtin AttachPlayerToMountedMachineGun
    builtin SetGrenadeSlot
    builtin CreateExplosion
    builtin CreateExplosionAtAttachPoint
    builtin CreateImpact
    builtin GetBSObject
    builtin ApplyForceToObject
    builtin EjectPlayerFromObject
    builtin MechFollowPath
    builtin MechSetPathFlag
    builtin MovingMechForceUpdateTrigger
    builtin MechSetFlag
    # Slots 384 through 415
    builtin DebugInitFromTrigger
    builtin PlayVibrationEvent
    builtin BlockNewVibrations
    builtin FadeOut
    builtin FadeIn
    builtin AttachMMGProp
    builtin DetachMMGProp
    builtin AttachHierBaseToMMG
    builtin SetDetonationTime
    builtin SetDetonationTimeForPlayerTurret
    builtin SetSingleAnimEndsEventDelivery
    builtin GetFogStart
    builtin GetFogEnd
    builtin GetFogRed
    builtin GetFogGreen
    builtin GetFogBlue
    builtin SetFogParams
    builtin SetDefaultFogParams
    builtin SetMotionBlur
    builtin SetMotionBlurDuration
    builtin ReverseParticleVsTranslucentSorting
    builtin SetFarClipPlane
    builtin SetHeadTrackPlayer
    builtin SetMGWaypointFlag
    builtin PlayerForceToWeapon
    builtin RegisterAlarm
    builtin UnregisterAlarm
    builtin GetClosestAlarm
    builtin AlarmIsAvailable
    builtin SetAlarmOccupy
    builtin IsAlarmActivated
    builtin SetAlarmActivated
    # Slots 416 through 447
    builtin EjectHelmet
    builtin SetInShadow
    builtin ResetMMG
    builtin RegisterMountedMachineGun
    builtin DeregisterMountedMachineGun
    builtin GetMountedMachineGunByLinkCode
    builtin ArrivedAtMMG
    builtin CantReachMMG
    builtin RegisterMMGFeeder
    builtin GetMMGFeederByLinkCode
    builtin HitFromBehindMMG
    builtin ModifyTotalKillableEnemyCount
    builtin ChangePlayersTeam
    builtin ChangeNPCTeam
    builtin AISetTeam
    builtin UnhingeCameraPitch
    builtin TogglePlayerVsTriggerChecks
    builtin GetFlexProperty
    builtin LoadCompartment
    builtin IsInAnyOtherCompartment
    builtin AISetHighLevelState
    builtin SoldierSetScriptHighLevelState
    builtin AIChooseBehavior
    builtin AIChooseNewBehavior
    builtin AIStartBehavior
    builtin AIStopBehavior
    builtin AIClearBehavior
    builtin AIGetBehaviorCapability
    builtin AIGetPreviousBehaviorType
    builtin AIGetPreviousBehaviorScript
    builtin AISetPreviousBehaviorScript
    builtin AIGetNextBehaviorType
    # Slots 448 through 479
    builtin AIGetNextBehaviorScript
    builtin AIFinishedBehavior
    builtin AIIsBehaviorEnabled
    builtin AIEnableBehavior
    builtin AIDisableBehavior
    builtin Soldier_AIEnableBehavior
    builtin Soldier_AIDisableBehavior
    builtin EmergencyTeleportToPlayer
    builtin TeleportToPlayerByNavPoint
    builtin EnterBuddyTeleportArea
    builtin ExitBuddyTeleportArea
    builtin IsBuddyInArea
    builtin Soldier_SetCurrentWeapon
    builtin Soldier_GetCurrentWeapon
    builtin Soldier_GetWeaponType
    builtin Soldier_GetLocomotionInfo
    builtin Soldier_EnableSkeletalPartition
    builtin Soldier_DisableSkeletalPartition
    builtin Soldier_CreateImpact
    builtin Soldier_CreateExplosion
    builtin SetAccuracy
    builtin AnimObject_SetAnimCallback
    builtin SignalBuddyLeadCheckpointReached
    builtin SignalBuddyLeadCheckpointReachedByPlayer
    builtin GetBuddyLeadCheckpointFromID
    builtin RegisterBuddyFollowObject
    builtin BuddyCantReachTarget
    builtin BuddyFinishedMovingAway
    builtin SetDistances
    builtin GetDistanceToPlayer
    builtin RegisterGagAction
    builtin StartGag
    # Slots 480 through 511
    builtin StartGagCRC
    builtin StartScriptedBehavior
    builtin StopScriptedBehavior
    builtin SetScriptedBehaviorCapability
    builtin SetScriptedBehaviorType
    builtin GetScriptedBehaviorType
    builtin GrenadeResponseFinished
    builtin HasPistol
    builtin SwordDrawn
    builtin ValidationBuild
    builtin StartSlowMOH
    builtin StopSlowMOH
    builtin GetAnimatedTextureCRC
    builtin InitializeAnimatedTexture
    builtin SetAnimatedTextureState
    builtin SetAnimatedTextureFrame
    builtin SetAnimatedTextureFrameRate
    builtin ResetAnimatedTexture
    builtin AdvanceAnimatedTexture
    builtin AddFilmCanister
    builtin HasFilmCanister
    builtin HasAnyFilmCanister
    builtin AddReplayItem
    builtin HasReplayItem
    builtin GiveCheatNumber
    builtin RegisterSavePoint
    builtin PerformSavePointResponse
    builtin SerializeValue
    builtin SerializingIn
    builtin SerializingOut
    builtin Serializable
    builtin SerializeData
    # Slots 512 through 543
    builtin SaveGagState
    builtin SetJapanese
    builtin RegisterMovie
    builtin CreateMPRankedAmmoWeapon
    builtin CreateMPHealth
    builtin MPGetPlayerBody
    builtin MPGetPlayerVelocity
    builtin SetMMGLocation
    builtin AttachPlayerToPropCoop
    builtin AttachPlayerToPropCoop2
    builtin AttachPlayerIDToPropCoop
    builtin DetachPlayerFromPropCoop
    builtin IsPlayerAttached
    builtin GetDistanceBetweenPlayers
    builtin ForcePlayersApart
    builtin ForcePlayersCrouch
    builtin ForcePlayersStand
    builtin ForceTriggeringPlayerCrouch
    builtin ForceTriggeringPlayerStand
    builtin GetActionedPlayerID
    builtin GetTriggeringPlayerID
    builtin CreateParticleSystemAtPlayer
    builtin CreateLightAtPlayer
    builtin UpdateFirePosition
    builtin AttachPlayerToMountedMachineGunCoop
    builtin PlayerActivateLookatTriggerCoop
    builtin PlayerDeactivateLookatTriggerCoop
    builtin PlayerStartLookAtCoop
    builtin AttachTriggeringPlayerToMMG
    builtin DetachTriggeringPlayer
    builtin IsPlayerUsingHierMMG
    builtin IsPlayerFiringWeapon
    # Slots 544 through 575
    builtin ArePlayersAttachedToHierMMG
    builtin ForcePlayerWarpToStartPoint
    builtin GetMMGPlayerID
    builtin SetParanoiaParameters
    builtin RegisterCompartmentTrigger
    builtin MPAddBotHealth
    builtin SetSplitScreen
    builtin AssignCptDistances
    builtin ForcePlayerWarp
    builtin SetForceWarpTriggerActiveStatus
    builtin ForcePlayerWarpToStartPointID
    builtin ActivateEOWCheck
    builtin DeactivateEOWCheck
    builtin CoopForcedCompartmentLoad
    builtin LoadCompartmentAndWarpIfNecessary
    builtin DoCatchup
    builtin RegisterCompartmentWarpTrigger
    builtin RegisterCheckPointTrigger
    builtin DisplayTutorialText
    builtin KillTutorialText
    builtin DisplayBIGPromptText
    builtin ToggleTutorialIcon
    builtin CoopTimedTaskTrigger
    builtin HasTimedTaskFinished
    builtin CoopTimedTaskTriggerDelay
    builtin IsPlayerLooking
    builtin HowManyPlayersAttached
    builtin BotDeath
    builtin CoopChangePlayerSkin
    builtin PlayerHolsterWeapon
    builtin LinkPlayerRespawnToPoint
    builtin PlayerLookAtMech
    # Slots 576 through 582
    builtin PlayerLockInPlace
    builtin InCoop
    builtin IsVisibleToPlayers
    builtin PlayerExcludeCollision
    builtin SetAvatarMMGOffset
    builtin IsPlayerUsingMMG
    builtin BotDoneReloading
.size g_BIFCRCArray, . - g_BIFCRCArray

# CGcDevice::Reset copies 181 records with the CInputEvent layout in Shell.h.
# Only flags and deadZone have nonzero initial values.
.macro events count, flags, deadZone=0
    .rept \count
        .byte \flags, \deadZone
        .short 0
        .long 0, 0
    .endr
.endm

.section .data.masterEventTable,"aw",@progbits
.balign 4
.globl masterEventTable
.type masterEventTable,@object
masterEventTable:
    events 1, 0x12       # 0
    events 5, 0x02       # 1..5
    events 2, 0x05, 2    # 6..7
    events 2, 0x0d, 2    # 8..9
    events 3, 0x02       # 10..12
    events 1, 0x01       # 13
    events 1, 0x02       # 14
    events 1, 0x01       # 15
    events 2, 0x05, 2    # 16..17
    events 3, 0x02       # 18..20
    events 2, 0x00       # 21..22
    events 6, 0x0d, 2    # 23..28
    events 10, 0x02      # 29..38
    events 12, 0x01, 2   # 39..50
    events 1, 0x02       # 51
    events 3, 0x00       # 52..54
    events 30, 0x02      # 55..84
    events 6, 0x05       # 85..90
    events 9, 0x02       # 91..99
    events 1, 0x00       # 100
    events 28, 0x02      # 101..128
    events 5, 0x05, 2    # 129..133
    events 8, 0x02       # 134..141
    events 4, 0x05, 2    # 142..145
    events 1, 0x02       # 146
    events 3, 0x00       # 147..149
    events 1, 0x02       # 150
    events 2, 0x01       # 151..152
    events 5, 0x02       # 153..157
    events 2, 0x01, 2    # 158..159
    events 7, 0x02       # 160..166
    events 1, 0x01, 2    # 167
    events 10, 0x02      # 168..177
    events 3, 0x00       # 178..180
.size masterEventTable, . - masterEventTable
