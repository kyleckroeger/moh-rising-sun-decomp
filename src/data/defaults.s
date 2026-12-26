# AI-assisted storage declarations. These file-backed objects have
# uniform initializers and an exact sized symbol for each extent.
# Keep identical locals separate. Their suffix identifies the address.
.macro storage name, length=4, octet=0
    .section .data.\name,"aw",@progbits
    .globl \name
    .type \name,@object
\name:
    .fill \length, 1, \octet
    .size \name,.-\name
.endm

.macro small name, length=4, octet=0
    .section .sdata.\name,"aw",@progbits
    .globl \name
    .type \name,@object
\name:
    .fill \length, 1, \octet
    .size \name,.-\name
.endm

# Zero in .data
storage pfstate
storage songprogress
storage inited, 1
storage paused, 1
storage pfactive
storage milliseconds
storage g_shotsToSend
storage g_curShot
storage g_curSamplesPerPixel
storage g_poissonDiscSamples
storage g_poissonNumSamples
storage g_pCDB1
storage g_pCDB2
storage g_CurrentSeed
storage g_pStateObj
storage g_bReady_802c1c08
storage g_pScreen_802c1c0c
storage g_pScene
storage g_pContext
storage g_bThrottleParticles.6061
storage missedFramesAverage.6063
storage g_pSingleton
storage _12CCompartment.ms_pLights
storage g_pScreen_802c1cc0
storage g_pFrustum
storage g_SharedCompartmentSize
storage _11CLightCache.ms_iCurrSlot
storage _11CLightCache.ms_iLastSlot
storage g_pGeomExtMap
storage bReady.4954
storage _Q34EALA9Character9Animation.m_pHead
storage _Q251_GLOBAL_.N.source_Character_Choreographer.cppMLaaaa13ChoreoContext.m_uChoreoStackCount
storage _49_GLOBAL_.N.__Q44EALA9Character8Skeleton9Partition.g_pCurrentPartition
storage _Q34EALA9Character13PoolAllocator.m_pHead
storage g_ForceBotTargetLoc
storage g_TargetSet
storage g_ftX
storage g_ftY
storage g_ftZ
storage s_bRepeatingLastAStar
storage g_bBotsStartWithOneWeapon
storage s_Damage
storage bLookBehind
storage s_BestScore
storage RESPAWN_FIRE_DELAY
storage ACCUM_PUSH
storage g_pScreen_802c2604
storage g_cScreenWidth
storage g_cScreenHeight
storage g_pCamera
storage angVelX
storage angVelZ
storage g_bHulkArms
storage g_nextLipSyncSoldier
storage _12CWorldObject.m_sCompartmentSize
storage _19CPlayerWeaponObject.m_pPlayerWeaponFirst
storage g_staticObjCount
storage g_pStaticObjectGrenade
storage g_pStaticObjectBazooka
storage g_pStaticObjectStickGrenade
storage g_pStaticObjectKnife
storage g_pStaticObjectWrench
storage g_pStaticObjectTemplates
storage g_numTemplates
storage _9CAIStatus.s_paioAttacker
storage _9CAIStatus.s_pTarget
storage g_iGermanCreationQueueHeadIndex
storage g_iGermanCreationQueueTailIndex
storage g_iNumGermansQueuedThisFrame
storage _12CDrawContext.b_ReverseParticleVsTranslucentSorting
storage sParamBlock, 16
storage sVertices, 32
storage initialized
storage g_bReady_802c4b50
storage g_bMathFunRandomSeeded
storage _16CDestructorQueue.sm_pSingleton
storage g_bIsRubberGrenadeCheatEnabled
storage g_pDirectHitNode
storage MusicPaused
storage g_pUbr
storage g_pMpf
storage g_OneShotMemOffset
storage g_OneShotLoadState
storage gMusicBuf
storage gMusicMap
storage gMusicCurEvent
storage SoundHasBeenInitialized
storage g_bDisableSound
storage pathabortmsg
storage pathprintf
storage pathService
storage pathTimer
storage pathCleanup
storage _14Moh3SoundEvent.s_paused
storage g_numTicks
storage g_StopSimulation
storage g_LoopState
storage g_bGameLoopDrawNeedsWait
storage g_pDrawContext
storage g_logicalFrameNum
storage g_bCoopFullscreen
storage g_autoPlayDemoMovie
storage g_slowMohTimer
storage g_pSlowMohBSObject
storage g_pAlliedIcon
storage g_pJapaneseIcon
storage g_pSmallAlliedIcon
storage g_pSmallJapaneseIcon
storage _15CHeadsUpDisplay.healthSprite
storage _15CHeadsUpDisplay.compassSprite
storage _15CHeadsUpDisplay.compassEdgeSprite
storage _15CHeadsUpDisplay.hitMeterSprite
storage _15CHeadsUpDisplay.blackSprite
storage _15CHeadsUpDisplay.dotSprite
storage _15CHeadsUpDisplay.greySprite
storage _15CHeadsUpDisplay.starSprite
storage _15CHeadsUpDisplay.circleSprite
storage _15CHeadsUpDisplay.bulletText
storage _15CHeadsUpDisplay.bulletTextCount
storage timestampFont
storage bReady
storage LocalCoopVerticalSplit
storage g_subtitle_queue_initialized
storage g_iWaitCount
storage g_NearClip
storage g_pScreen_802c5d28
storage _11CStaticMesh.m_shapesRegistered
storage _11CStaticMesh.m_pSingleFrameTextures
storage bReady.5256
storage g_pMoviePlayer
storage g_uInstanceCount
storage g_pAssets
storage g_bBackgroundEnabled
storage g_bMinimalInteraction
storage g_pTextDatabase
storage g_pMiscTextDatabase
storage g_bWaitingForReply
storage g_bIsBusy
storage wasAlreadyHere.4236
storage g_eResponse_802c5d88
storage g_pMCInstance
storage comment2.3246, 1
storage gs_bChangeOfState
storage g_hDVD
storage _12EAGLInternal.CurrentVariation
storage _Q212EAGLInternal13DevicePrivate.gpCurrentDevice
storage _Q212EAGLInternal13DevicePrivate.gpCurrentRenderContext
storage _Q212EAGLInternal13DevicePrivate.gpCurrentTextureRenderContext
storage _Q212EAGLInternal13DevicePrivate.gpCurrentContext
storage _12EAGLInternal.gpRenderMethodList
storage _Q24EAGL15DeviceExtension.sVerbosityControl, 12
storage _Q212EAGLInternal20RenderContextPrivate.gBeginEndNestLevel
storage _Q212EAGLInternal20RenderContextPrivate.gBreakToken, 2
storage _Q212EAGLInternal20RenderContextPrivate.gLastToken, 2
storage _Q212EAGLInternal20RenderContextPrivate.gDrawsDone
storage _Q212EAGLInternal20RenderContextPrivate.gUseVSyncCallback
storage _Q212EAGLInternal20RenderContextPrivate.gVSyncCallbackRefCount
storage _Q212EAGLInternal20RenderContextPrivate.gLastCycleCount
storage _Q212EAGLInternal20RenderContextPrivate.gRenderMode
storage _Q212EAGLInternal20RenderContextPrivate.gOverScanYAdjust, 2
storage _Q212EAGLInternal20RenderContextPrivate.gFrameBuffersInitialized
storage _Q212EAGLInternal20RenderContextPrivate.gWaitingForEndFrameToken
storage _Q24EAGL22RenderContextExtension.gIsDebugTokenEnabled
storage _Q24EAGL22RenderContextExtension.gVolatileBuffers, 8
storage _Q24EAGL22RenderContextExtension.gCurrentVolatileBuffer
storage _Q24EAGL22RenderContextExtension.gDataStuffing
storage _Q24EAGL26RenderContextExtensionBase.gEnableDestinationAlpha
storage _Q24EAGL26RenderContextExtensionBase.gOverrideMipmapLODBias
storage _Q212EAGLInternal20RenderContextPrivate.gGPBreakPointHead
storage _Q212EAGLInternal20RenderContextPrivate.gGPBreakPointTail
storage _Q312EAGLInternal20RenderContextPrivate7GPBreak.gBreakSet
storage _Q24EAGL26RenderContextExtensionBase.sVerbosityControl, 12
storage _Q24EAGL22RenderContextExtension.sVerbosityControl, 12
storage _Q24EAGL13RenderContext.gCurrentFrameNumber
storage _Q24EAGL7GeoPrim.gLastIdentifier
storage _Q24EAGL12RenderMethod.gCleanUpFunction
storage _Q24EAGL21GeoPrimStateExtension.gStateInitialized
storage _Q24EAGL21GeoPrimStateExtension.gCullClockwise
storage _Q24EAGL21GeoPrimStateExtension.gVertexFormat
storage _Q24EAGL21GeoPrimStateExtension.gVertexDataType
storage _Q24EAGL21GeoPrimStateExtension.sVerbosityControl, 12
storage _Q24EAGL12TARExtension.sVerbosityControl, 12
storage _Q24EAGL17ViewPortExtension.gpFirstViewPort
storage _Q212EAGLInternal15ViewPortPrivate.gScreenColour
storage _Q24EAGL17ViewPortExtension.sVerbosityControl, 12
storage _Q24EAGL14ProfilerRegion.gBufferHead
storage _Q24EAGL14ProfilerRegion.gDrawGouraud
storage _Q24EAGL14ProfilerRegion.gTimerTicks
storage _Q24EAGL14ProfilerRegion.gHighlightPos
storage _Q24EAGL14ProfilerRegion.gScreenWidth
storage _Q24EAGL14ProfilerRegion.gFirstRegion
storage _Q24EAGL14ProfilerRegion.gViewport
storage _Q24EAGL8Profiler.gDrawProfile
storage _Q24EAGL8Profiler.gAverageMode
storage _Q24EAGL8Profiler.gStartFrameCycleCount
storage _Q24EAGL8Profiler.gRoot, 20
storage gpDisplayList
storage gDisplayListSize
storage gPrintHandler
storage _4EAGL.hashhead
storage _Q24EAGL29TextureRenderContextExtension.sVerbosityControl, 12
storage _Q28EAGLAnim17MemoryPoolManager.gDefaultMemoryManager
storage _Q28EAGLAnim17MemoryPoolManager.gMemoryManager
storage _Q28EAGLAnim17MemoryPoolManager.gMemoryPool
storage _Q28EAGLAnim17MemoryPoolManager.gMemoryPoolFree
storage _Q28EAGLAnim17MemoryPoolManager.gMemoryPoolSize
storage _Q28EAGLAnim17MemoryPoolManager.gMaxIdx, 2
storage _Q28EAGLAnim13FnAnimFactory.mpFactory
storage FONTcurrentdriverext, 28
storage vbltmrsub, 32
storage tmrsub, 32
storage _ctors, 8
storage _dtors, 8

# All bits set in .data
storage _11CLightCache.ms_iCurrFrame, 4, -1
storage g_ForceBotRespawn, 4, -1
storage s_nRepeatLastAStar, 4, -1
storage g_OneShotBankID, 4, -1
storage g_OneShotBankHandle, 4, -1
storage g_OneShotBankPendingID, 4, -1
storage gMusicProjectID, 4, -1
storage lastUsedSlotOnTop.8031, 4, -1
storage _Q212EAGLInternal20RenderContextPrivate.gFrameCycles, 4, -1
storage _Q24EAGL26RenderContextExtensionBase.gOverrideFilterMode, 4, -1
storage _Q24EAGL26RenderContextExtensionBase.gOverrideAlphaWrites, 4, -1
storage _Q24EAGL26RenderContextExtensionBase.gOverrideMipMapMode, 4, -1
storage _Q24EAGL7GeoPrim.gLastCompBlockIdx, 4, -1

# Zero in .sdata
small FONTstand
small MEM_allocfailcallback
small mb_default
small _6Realmc.ROOT_DIRECTORY_NAME
small _Q26Realmc11GCInterface.mReadFailed
small _Q26Realmc11GCInterface.mWriteFailed
small _Q26Realmc11GCInterface.mNoCheckingCardWarning
small _Q26Realmc11GCInterface.mpDriver
small _Q26Realmc11GCInterface.mUserMsg
small _Q26Realmc11GCInterface.mpLocale
small _Q26Realmc11GCInterface.mStackBuffer
small _Q26Realmc11GCInterface.mStackSize
small _Q26Realmc11GCInterface.mExitThread
small _Q26Realmc11GCInterface.mpNewTaskMsg
small _Q26Realmc8GCDriver.mMounted
small _Q26Realmc8GCDriver.mIsCardPresent
small _6Realmc.gpMemAlloc
small _6Realmc.gpMemFree
small _6Realmc.gInterface
small _6Realmc.gTrcMsgBufferIndex
small giPADStarted
small OldCallBack
small vblticks
small debugexit
small TIMERhz
small ticks
small libticks
small bIsAlarmInited, 1
small bIsTimerInited, 1
small tickval
small REALabortfilename
small REALabortlinenum
small PRINTinitialized
small zero_80451388, 1

# All bits set in .sdata
small HwBroadcastAddr_804514dc, 6, -1
small HwBroadcastAddr_80451650, 6, -1
small broadcastheader, 6, -1
