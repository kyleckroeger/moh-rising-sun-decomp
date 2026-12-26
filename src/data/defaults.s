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
storage _Q34EALA9Character9Animation.m_pHead
storage _49_GLOBAL_.N.__Q44EALA9Character8Skeleton9Partition.g_pCurrentPartition
storage _Q34EALA9Character13PoolAllocator.m_pHead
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
storage _9CAIStatus.s_paioAttacker
storage _9CAIStatus.s_pTarget
storage g_bMathFunRandomSeeded
storage _16CDestructorQueue.sm_pSingleton
storage g_bIsRubberGrenadeCheatEnabled
storage g_pDirectHitNode
storage g_pMCInstance
storage comment2.3246, 1
storage _12EAGLInternal.CurrentVariation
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


# Zero in .sdata
small FONTstand
small MEM_allocfailcallback
small mb_default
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
