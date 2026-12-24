# AI-assisted reconstruction of GR8E69 ProDG virtual tables.
# All method names resolve against verified function symbols. The header
# and each method entry contain a signed halfword adjustment followed by
# a zero halfword. Only the method entries have a function relocation.
# A final empty record is included in the original symbol size.

.macro begin_table symbol:req, adjustment=0
    .section .data.\symbol,"aw",@progbits
    .balign 8
    .globl \symbol
    .type \symbol, @object
\symbol:
    .short \adjustment, 0
    .long 0
.endm

.macro method target:req, adjustment=0
    .short \adjustment, 0
    .long \target
.endm

.macro end_table symbol:req
    .long 0, 0
    .size \symbol, . - \symbol
.endm

# Shared groups record common slot order. Each parameter names the class
# implementing a method, using the length-prefixed spelling in the ELF.
# Defaults refer to the matching base implementations. Grouping equal
# slots does not assert a full class declaration or source file boundary.

# Slots at table offsets +0x08 through +0x20.
.macro scene_lifetime mark=8ISubject, type:req, destroy=13IDestructible, event=9IObserver
    method MarkForDestruction__\mark\()i
    method _._\type
    method Destroy__\destroy
    method HandleEvent__\event\()P8ISubject13ESubjectEvent
.endm

# Slots at table offsets +0x28 through +0x38.
.macro scene_begin begin=10ISceneNode, ai=10ISceneNode, commit=10ISceneNode
    method BeginUpdate__\begin\()f
    method UpdateAI__\ai\()f
    method CommitAI__\commit
.endm

# Slots at table offsets +0x40 through +0x58.
.macro scene_collision attempt=10ISceneNode, volumes=10ISceneNode, contact=10ISceneNode, constrain=10ISceneNode
    method AttemptUpdate__\attempt\()f
    method UpdateCollisionVolumes__\volumes
    method OnCollision__\contact\()RC10CCollision
    method Constrain__\constrain\()f
.endm

# Slots at table offsets +0x60 through +0x80.
.macro scene_commit commit=10ISceneNode, post=10ISceneNode, draw=10ISceneNode, attach=10ISceneNode, detach=10ISceneNode
    method CommitUpdate__\commit
    method PostUpdate__\post\()f
    method Draw__\draw\()R12CDrawContext
    method Attach__\attach\()R10ISceneNodeP7CMatrixUi
    method Detach__\detach
.endm

# Slots at table offsets +0x88 through +0xa0.
.macro scene_bounds local=10ISceneNode, world=10ISceneNode, transform=10ISceneNode, velocity=10ISceneNode
    method GetLocalBoundingVolume__C\local\()Q210ISceneNode11EVolumeType
    method GetWorldBoundingVolume__C\world\()Q210ISceneNode11EVolumeType
    method GetTMLocalToWorld__C\transform\()R7CMatrix
    method GetWorldLinearVelocity__C\velocity
.endm

# Slots at table offsets +0xa8 through +0xc8.
.macro scene_axes position=10ISceneNode, center=10ISceneNode, right=10ISceneNode, forward=10ISceneNode, up=10ISceneNode
    method GetPosition__C\position\()R8CVector3
    method GetCentroid__C\center\()R8CVector3
    method GetRightward__C\right\()R8CVector3
    method GetForward__C\forward\()R8CVector3
    method GetUpward__C\up\()R8CVector3
.endm

# Slots at table offsets +0xd0 through +0xe0.
.macro scene_visibility visible=10ISceneNode, get=10ISceneNode, set=10ISceneNode
    method IsVisible__C\visible\()R12CDrawContext
    method IsDrawEnabled__C\get
    method SetDrawEnabled__\set\()b
.endm

# Slots at table offsets +0xe8 through +0x108.
.macro scene_script id=10ISceneNode, change=10ISceneNode, script=10ISceneNode, event=10ISceneNode, bullet=10ISceneNode
    method GetCollisionId__C\id
    method SetCollisionId__\change\()7EClsnId
    method GetScriptObject__C\script
    method TriggerScriptEvent__\event\()iPvb
    method HandleBulletCollision__\bullet\()P7CBulletRC10CCollision
.endm

# Slots at table offsets +0x110 through +0x148.
.macro scene_node_casts moving=10ISceneNode, static=10ISceneNode, hier=10ISceneNode, world=10ISceneNode
    method AsMovingNode__\moving
    method AsMovingNode__C\moving
    method AsStaticObject__\static
    method AsStaticObject__C\static
    method AsHierObject__\hier
    method AsHierObject__C\hier
    method AsWorldObject__\world
    method AsWorldObject__C\world
.endm

# Slots at table offsets +0x150 through +0x198.
.macro scene_player_casts anim=10ISceneNode, soldier=10ISceneNode, player=10ISceneNode, avatar=10ISceneNode, weapon=10ISceneNode
    method AsAnimObject__\anim
    method AsAnimObject__C\anim
    method AsSoldierObject__\soldier
    method AsSoldierObject__C\soldier
    method AsPlayerObject__\player
    method AsPlayerObject__C\player
    method AsAnimatedPlayerObject__\avatar
    method AsAnimatedPlayerObject__C\avatar
    method AsPlayerWeaponObject__\weapon
    method AsPlayerWeaponObject__C\weapon
.endm

# Slots at table offsets +0x1a0 through +0x1e8.
.macro scene_other_casts light=10ISceneNode, bullet=10ISceneNode, volume=10ISceneNode, bot=10ISceneNode
    method AsLight__\light
    method AsLight__C\light
    method AsProjector__10ISceneNode
    method AsProjector__C10ISceneNode
    method AsBullet__\bullet
    method AsBullet__C\bullet
    method AsCollisionVolume__\volume
    method AsCollisionVolume__C\volume
    method AsBotObject__\bot
    method AsBotObject__C\bot
.endm

# Slots at table offsets +0x1f0 through +0x218.
.macro scene_properties doodad=10ISceneNode, ai=10ISceneNode, setLight=10ISceneNode, getLight=10ISceneNode, save=10ISceneNode
    method GetAIDoodad__\doodad
    method GetAIDoodad__C\doodad
    method GetAIObject__\ai
    method SetAttachedLight__\setLight\()P6CLightRC8CVector3
    method GetAttachedLight__C\getLight
    method SerializeSaveData__\save
.endm

# Slots at table offsets +0x220 through +0x230.
.macro moving_forces reset=16IMovingSceneNode, halt=16IMovingSceneNode, force=16IMovingSceneNode
    method Reset__\reset
    method Halt__\halt
    method ApplyForceTo__\force\()RC8CVector3f
.endm

# Slots at table offsets +0x238 through +0x250.
.macro moving_transform set=16IMovingSceneNode, pre=16IMovingSceneNode, transform=16IMovingSceneNode, move=16IMovingSceneNode
    method SetTMLocalToWorld__\set\()RC7CMatrix
    method PreTransform__\pre\()RC7CMatrix
    method Transform__\transform\()RC7CMatrix
    method Move__\move\()RC8CVector3
.endm

# Slots at table offsets +0x258 through +0x270.
.macro moving_rotate rotate=16IMovingSceneNode, pitch=16IMovingSceneNode, roll=16IMovingSceneNode, yaw=16IMovingSceneNode
    method Rotate__\rotate\()RC8CVector3f
    method Pitch__\pitch\()f
    method Roll__\roll\()f
    method Yaw__\yaw\()f
.endm

# Slots at table offsets +0x278 through +0x288.
.macro moving_basis position=16IMovingSceneNode, basis=16IMovingSceneNode, normalize=16IMovingSceneNode
    method SetPosition__\position\()RC8CVector3
    method SetBasis__\basis\()RC8CVector3N21
    method Orthonormalize__\normalize
.endm

# Slots at table offsets +0x290 through +0x2a8.
.macro moving_light enter=16IMovingSceneNode, exit=16IMovingSceneNode, get=16IMovingSceneNode, duration=16IMovingSceneNode
    method EnterLightVolume__\enter\()P14BPDLightVolume
    method ExitLightVolume__\exit\()P14BPDLightVolume
    method GetLightVolume__\get
    method SetLightVolumeTransitionDuration__\duration\()f
.endm

# Slots at table offsets +0x2b0 through +0x2c0.
.macro moving_player name=16IMovingSceneNode, team=16IMovingSceneNode, index=16IMovingSceneNode
    method GetName__\name
    method GetTeam__\team
    method GetPlayerIndex__\index
.endm

# Slots at table offsets +0x2c8 through +0x2d8.
.macro static_init init=13CStaticObject, type=13CStaticObject
    method Init__\init
    method SetScript__13CStaticObjectP8BSObject
    method GetObjectType__C\type
.endm

# Slots at table offsets +0x2e0 through +0x2f8.
.macro static_script translate=13CStaticObject, rotate=13CStaticObject, scale=13CStaticObject, play=13CStaticObject
    method TranslateFromScript__\translate\()RC8CVector3T112EBSEventEnum
    method RotateFromScript__\rotate\()RC8CVector3T112EBSEventEnum
    method ScaleFromScript__\scale\()ff12EBSEventEnum
    method StartMotionPlayback__\play\()ii12EBSEventEnum
.endm

# Slots at table offsets +0x300 through +0x310.
.macro static_casts thrown=13CStaticObject, weapon=13CStaticObject, tank=13CStaticObject
    method AsThrownObject__\thrown
    method AsWeaponObject__\weapon
    method AsHierTankObject__\tank
.endm

# Slots at table offsets +0x318 through +0x340.
.macro static_motion script=13CStaticObject, anim=13CStaticObject
    method AttemptScriptMotionUpdate__\script\()f
    method AttemptAnimMotionUpdate__\anim\()f
    method AttemptPathMotionUpdate__13CStaticObjectf
    method CommitScriptMotionUpdate__\script
    method CommitAnimMotionUpdate__\anim
    method CommitPathMotionUpdate__13CStaticObject
.endm

# Slots at table offsets +0x2c8 through +0x2f0.
.macro anim_state init:req, shutdown=11CAnimObject, cleanup=11CAnimObject, set=11CAnimObject, state=11CAnimObject, update=11CAnimObject
    method Init__\init
    method Shutdown__\shutdown
    method CleanUp__\cleanup
    method SetAnimationState__\set\()PCci
    method SetAnimationState__\state\()PCcPQ24EALA4Task
    method UpdateAnimation__\update\()f
.endm

# Slots at table offsets +0x2f8 through +0x318.
.macro anim_collision move=11CAnimObject, script=11CAnimObject, volume=11CAnimObject, line=11CAnimObject
    method SetMoveTarget__\move\()RC8CVector3
    method SetScript__\script\()P8BSObject
    method UpdateLocalBoundingVolume__\volume\()Q210ISceneNode11EVolumeTypeRC8CVector3T2
    method LineAlmostCollided__C\line\()P7CBullet
    method GetTMLocalToWorld__C11CAnimObjectRQ24EAGL9Transform
.endm

# Slots at table offsets +0x320 through +0x350.
.macro anim_attachments attach=11CAnimObject, detach=11CAnimObject, matrix=11CAnimObject, sword=11CAnimObject, sheath=11CAnimObject
    method AttachObject__\attach\()P13CStaticObjectPci
    method DetachObject__\detach\()Pc
    method GetAttachPointMatrix__\matrix\()PcP7CMatrix
    method OnSwordDraw__\sword
    method OnSwordSheath__\sheath
    method AttachFloatingBone__11CAnimObject
    method DetachFloatingBone__11CAnimObject
.endm

# Slots at table offsets +0x358 through +0x370.
.macro anim_fade value=11CAnimObject, out=11CAnimObject
    method SetAnimCallback__11CAnimObject13EAnimCallback
    method FadeValue__C\value
    method FadeOut__\out\()f
    method FadeIn__11CAnimObjectf
.endm

# Slots at table offsets +0x2c8 through +0x300.
.macro bullet_identity shutdown=7CBullet, damage=7CBullet, type=7CBullet, owner=7CBullet, thrown=7CBullet, projectile=7CBullet
    method Init__7CBulletb
    method Shutdown__\shutdown
    method GetUp__C7CBulletR8CVector3
    method GetDamage__C\damage
    method GetScriptBulletType__C\type
    method GetFiredBy__C\owner
    method AsThrown__\thrown
    method AsProjectile__\projectile
.endm

# Slots at table offsets +0x308 through +0x330.
.macro bullet_impacts velocity=7CBullet, exclude=7CBullet, penetrate=7CBullet, damage=7CBullet, radius=7CBullet, effect=7CBullet
    method GetVelocity__\velocity\()R8CVector3
    method SetExclusionPair__\exclude\()P10ISceneNode
    method Penetrate__\penetrate\()RC10CCollision
    method SetDamage__\damage\()f
    method SetBlastRadius__\radius\()f
    method SetExplosionParticleSystem__\effect\()UlQ27CBullet23EXPLOSION_PARTICLE_TYPE
.endm

# Slots at table offsets +0x08 through +0x20.
.macro task_evaluate type:req, busy=4Task, pose:req
    method _._Q34EALA9Character\type
    method Busy__Q34EALA9Character\busy
    method Evaluate__Q34EALA9Character4TaskfPf
    method EvalPose__Q34EALA9Character\pose\()fPf
.endm

# Slots at table offsets +0x28 through +0x38.
.macro task_motion duration=4Task, translation=4Task, rotation=4Task
    method GetAnimDuration__Q34EALA9Character\duration
    method GetAnimTranslation__Q34EALA9Character\translation
    method GetTotalRootZAxisRotation__Q34EALA9Character\rotation
.endm

# Slots at table offsets +0x48 through +0x70.
.macro task_messages message=4Task, opcode=4Task, pose=4Task, rotation=4Task, cycle=4Task, duration=4Task
    method HandleMessage__Q34EALA9Character\message
    method HandleOpcode__Q34EALA9Character\opcode\()RQ34EALA9Character6Opcode
    method HandlePose__Q34EALA9Character\pose\()Ui
    method HandleRotation__Q34EALA9Character\rotation\()f
    method HandleCycleEnd__Q34EALA9Character\cycle
    method HandleAnimDuration__Q34EALA9Character\duration\()f
.endm

# Slots at table offsets +0x78 through +0x90.
.macro task_types promote=4Task, iterator=4Task, message=4Task, jump=4Task
    method Promote__Q34EALA9Character\promote\()RQ34EALA8Resourcet7Pointer1ZQ34EALA9Character4Task
    method AsIterator__Q34EALA9Character\iterator
    method AsMessage__Q34EALA9Character\message
    method AsJump__Q34EALA9Character\jump
.endm

# Slots at table offsets +0x08 through +0x18.
.macro channel_header type:req, checksum=6FnAnim, fps=6FnAnim
    method _._Q28EAGLAnim\type
    method GetTargetCheckSum__CQ28EAGLAnim\checksum
    method UseFPS__Q28EAGLAnim\fps\()b
.endm

# Slots at table offsets +0x20 through +0x48.
.macro channel_motion eval=6FnAnim, length=6FnAnim, sqt=6FnAnim, phase=6FnAnim, velocity=6FnAnim
    method Eval__Q28EAGLAnim\eval\()ffPf
    method GetLength__CQ28EAGLAnim\length\()Rf
    method FindMatchTime__CQ28EAGLAnim6FnAnimRCQ28EAGLAnim15MatchPhaseInputRf
    method EvalSQT__Q28EAGLAnim\sqt\()fPfPCQ28EAGLAnim8BoneMask
    method EvalPhase__Q28EAGLAnim\phase\()fRQ28EAGLAnim10PhaseValue
    method EvalVel2D__Q28EAGLAnim\velocity\()fPf
.endm

# Slots at table offsets +0x50 through +0x70.
.macro channel_events event=6FnAnim, weights=6FnAnim, state=6FnAnim, pose=6FnAnim, time=6FnAnim
    method EvalEvent__Q28EAGLAnim\event\()ffPPQ28EAGLAnim12EventHandlerPv
    method EvalWeights__Q28EAGLAnim\weights\()fPf
    method EvalState__Q28EAGLAnim\state\()fPQ28EAGLAnim5State
    method EvalPose__Q28EAGLAnim\pose\()fPCQ28EAGLAnim15PosePaletteBankPf
    method FindTime__Q28EAGLAnim\time\()RCQ28EAGLAnim9StateTestfRf
.endm

# Slots at table offsets +0x78 through +0x90.
.macro channel_attributes phase=6FnAnim, attr=6FnAnim, bones=6FnAnim, aux=6FnAnim
    method GetPhaseChan__Q28EAGLAnim\phase
    method GetAttributes__CQ28EAGLAnim\attr
    method GetAnimatedBones__Q28EAGLAnim\bones\()PQ28EAGLAnim8BoneMaskRiN22
    method GetAnimatedBonesAux__Q28EAGLAnim\aux\()PQ28EAGLAnim8BoneMaskRiN22
.endm

# Slots at table offsets +0x98 through +0xa8.
.macro channel_map set=15FnAnimMemoryMap
    method SetAnimMemoryMap__Q28EAGLAnim\set\()PQ28EAGLAnim13AnimMemoryMap
    method GetAnimMemoryMap__Q28EAGLAnim15FnAnimMemoryMap
    method GetAnimMemoryMap__CQ28EAGLAnim15FnAnimMemoryMap
.endm

# The first eight entries of all four ChoreographerClient secondary
# tables adjust the receiver back to the CAnimObject at offset zero.
.macro choreographer_motion
    method MoveTo__11CAnimObjectRC6COORD3f, -56
    method GetSkeleton__11CAnimObject, -56
    method GetPosition__11CAnimObject, -56
    method GetRotation__11CAnimObject, -56
    method SetPosition__11CAnimObjectRC6COORD3, -56
    method SetRotation__11CAnimObjectRCf, -56
    method StartAnimCallback__11CAnimObjectRCf, -56
    method UpdateAnimCallback__11CAnimObjectRCf, -56
.endm

# Front end and screen

begin_table _vt.13FECodeListBox
    method _._13FECodeListBox
    method Clone__13FECodeListBoxb
end_table _vt.13FECodeListBox

begin_table _vt.t10FEPoolNode2Z9FEKeyNodei256
    method _._t10FEPoolNode2Z9FEKeyNodei256
end_table _vt.t10FEPoolNode2Z9FEKeyNodei256

begin_table _vt.9FEKeyNode
    method _._9FEKeyNode
end_table _vt.9FEKeyNode

begin_table _vt.6FENode
    method _._6FENode
end_table _vt.6FENode

begin_table _vt.9FEListBox
    method _._9FEListBox
    method Clone__8FEObjectb
end_table _vt.9FEListBox

begin_table _vt.6FEList
    method _._6FEList
end_table _vt.6FEList

begin_table _vt.t10FEPoolNode2Z17FEMessageResponsei64
    method _._t10FEPoolNode2Z17FEMessageResponsei64
end_table _vt.t10FEPoolNode2Z17FEMessageResponsei64

begin_table _vt.17FEMessageResponse
    method _._17FEMessageResponse
end_table _vt.17FEMessageResponse

begin_table _vt.13FEMessageNode
    method _._13FEMessageNode
end_table _vt.13FEMessageNode

begin_table _vt.8FEObject
    method _._8FEObject
    method Clone__8FEObjectb
end_table _vt.8FEObject

begin_table _vt.17ResourceConnector
    method _._17ResourceConnector
    method Callback__17ResourceConnectorP8FEObject
end_table _vt.17ResourceConnector

begin_table _vt.12FEFindByGUID
    method _._12FEFindByGUID
    method Callback__12FEFindByGUIDP8FEObject
end_table _vt.12FEFindByGUID

begin_table _vt.12FEFindByHash
    method _._12FEFindByHash
    method Callback__12FEFindByHashP8FEObject
end_table _vt.12FEFindByHash

begin_table _vt.9FEPackage
    method _._9FEPackage
end_table _vt.9FEPackage

begin_table _vt.18PackageInitStateCB
    method _._18PackageInitStateCB
    method Callback__18PackageInitStateCBP8FEObject
end_table _vt.18PackageInitStateCB

begin_table _vt.13FESimpleImage
    method _._13FESimpleImage
    method Clone__13FESimpleImageb
end_table _vt.13FESimpleImage

begin_table _vt.7FEMovie
    method _._7FEMovie
    method Clone__7FEMovieb
end_table _vt.7FEMovie

begin_table _vt.8FEString
    method _._8FEString
    method Clone__8FEStringb
end_table _vt.8FEString

begin_table _vt.t10FEPoolNode2Z8FEScripti32
    method _._t10FEPoolNode2Z8FEScripti32
end_table _vt.t10FEPoolNode2Z8FEScripti32

begin_table _vt.8FEScript
    method _._8FEScript
end_table _vt.8FEScript

begin_table _vt.10FESlotNode
    method _._10FESlotNode
end_table _vt.10FESlotNode

begin_table _vt.11FEFieldNode
    method _._11FEFieldNode
end_table _vt.11FEFieldNode

begin_table _vt.15OnePassScanTask
    method _._15OnePassScanTask
    method Execute__15OnePassScanTaskPCcUi
end_table _vt.15OnePassScanTask

begin_table _vt.11CScreenEAGL
    method _._11CScreenEAGL
    method SetCurrent__11CScreenEAGL
    method Shutdown__11CScreenEAGL
    method Flip__7CScreen
    method Wait__11CScreenEAGL
    method SetClear__11CScreenEAGLb
    method SetClearColor__7CScreenRC6CColor
    method GetClear__C7CScreen
    method GetClearColor__C7CScreen
    method GetTMViewToScreen__C7CScreen
    method GetOrthographicDrawContext__C11CScreenEAGL
    method NewDrawContext__C11CScreenEAGLRC7CCameraRC9CViewport
    method DeleteDrawContext__C11CScreenEAGLP12CDrawContext
    method Clear__7CScreen
    method CaptureCB__7CScreen
end_table _vt.11CScreenEAGL

begin_table _vt.7CScreen
    method _._7CScreen
    method SetCurrent__7CScreen
    method __pure_virtual
    method Flip__7CScreen
    method Wait__7CScreen
    method SetClear__7CScreenb
    method SetClearColor__7CScreenRC6CColor
    method GetClear__C7CScreen
    method GetClearColor__C7CScreen
    method GetTMViewToScreen__C7CScreen
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method Clear__7CScreen
    method CaptureCB__7CScreen
end_table _vt.7CScreen

# Scene nodes and particles

begin_table _vt.10ISceneNode
    scene_lifetime type=10ISceneNode
    scene_begin
    scene_collision
    scene_commit
    scene_bounds
    scene_axes
    scene_visibility
    scene_script
    scene_node_casts
    scene_player_casts
    scene_other_casts
    scene_properties
end_table _vt.10ISceneNode

begin_table _vt.15CParticleSystem
    scene_lifetime mark=15CParticleSystem, type=15CParticleSystem, destroy=15CParticleSystem, event=15CParticleSystem
    scene_begin begin=15CParticleSystem
    scene_collision
    scene_commit draw=15CParticleSystem, attach=15CParticleSystem, detach=15CParticleSystem
    scene_bounds transform=15CParticleSystem
    scene_axes position=15CParticleSystem, right=15CParticleSystem, forward=15CParticleSystem, up=15CParticleSystem
    scene_visibility visible=15CParticleSystem, get=15CParticleSystem
    scene_script
    scene_node_casts moving=15CParticleSystem
    scene_player_casts
    scene_other_casts
    scene_properties
    moving_forces reset=15CParticleSystem, halt=15CParticleSystem
    moving_transform set=15CParticleSystem, pre=15CParticleSystem, transform=15CParticleSystem, move=15CParticleSystem
    moving_rotate rotate=15CParticleSystem, pitch=15CParticleSystem, roll=15CParticleSystem, yaw=15CParticleSystem
    moving_basis position=15CParticleSystem, basis=15CParticleSystem, normalize=15CParticleSystem
    moving_light
    moving_player
    method Init__15CParticleSystemP12CParticleDef
    method Reload__15CParticleSystem
    method DeActivate__15CParticleSystem
    method Terminate__15CParticleSystem
    method Stop__15CParticleSystem
    method Start__15CParticleSystem
    method IsEternal__C15CParticleSystem
    method IsActive__C15CParticleSystem
    method IsDying__C15CParticleSystem
    method IsMoving__C15CParticleSystem
    method IsRotating__C15CParticleSystem
    method IsDestroyable__C15CParticleSystem
    method SetDestroyable__15CParticleSystemb
    method GetDef__C15CParticleSystem
    method Profile__15CParticleSystemb
    method AsProceduralParticleSystem__15CParticleSystem
    method AsProceduralParticleSystem__C15CParticleSystem
    method AsMeshParticleSystem__15IParticleSystem
    method AsMeshParticleSystem__C15IParticleSystem
    method UseFade__C15CParticleSystem
end_table _vt.15CParticleSystem

begin_table _vt.18MeshParticleSystem
    scene_lifetime mark=18MeshParticleSystem, type=18MeshParticleSystem, destroy=18MeshParticleSystem, event=18MeshParticleSystem
    scene_begin begin=18MeshParticleSystem
    scene_collision
    scene_commit draw=18MeshParticleSystem, attach=18MeshParticleSystem, detach=18MeshParticleSystem
    scene_bounds
    scene_axes
    scene_visibility visible=18MeshParticleSystem, get=18MeshParticleSystem
    scene_script
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts
    scene_other_casts
    scene_properties
    moving_forces reset=15IParticleSystem
    moving_transform set=18MeshParticleSystem
    moving_rotate
    moving_basis
    moving_light
    moving_player
    method Init__18MeshParticleSystemP12CParticleDef
    method Reload__18MeshParticleSystem
    method DeActivate__18MeshParticleSystem
    method Terminate__18MeshParticleSystem
    method Stop__18MeshParticleSystem
    method Start__18MeshParticleSystem
    method IsEternal__C18MeshParticleSystem
    method IsActive__C18MeshParticleSystem
    method IsDying__C18MeshParticleSystem
    method IsMoving__C18MeshParticleSystem
    method IsRotating__C18MeshParticleSystem
    method IsDestroyable__C18MeshParticleSystem
    method SetDestroyable__18MeshParticleSystemb
    method GetDef__C18MeshParticleSystem
    method Profile__15IParticleSystemb
    method AsProceduralParticleSystem__15IParticleSystem
    method AsProceduralParticleSystem__C15IParticleSystem
    method AsMeshParticleSystem__18MeshParticleSystem
    method AsMeshParticleSystem__C18MeshParticleSystem
end_table _vt.18MeshParticleSystem

begin_table _vt.15IParticleSystem
    scene_lifetime type=15IParticleSystem, destroy=15IParticleSystem
    scene_begin
    scene_collision
    scene_commit
    scene_bounds
    scene_axes
    scene_visibility
    scene_script
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts
    scene_other_casts
    scene_properties
    moving_forces reset=15IParticleSystem
    moving_transform
    moving_rotate
    moving_basis
    moving_light
    moving_player
    method Init__15IParticleSystemP12CParticleDef
    method Reload__15IParticleSystem
    method DeActivate__15IParticleSystem
    method Terminate__15IParticleSystem
    method Stop__15IParticleSystem
    method Start__15IParticleSystem
    method IsEternal__C15IParticleSystem
    method IsActive__C15IParticleSystem
    method IsDying__C15IParticleSystem
    method IsMoving__C15IParticleSystem
    method IsRotating__C15IParticleSystem
    method IsDestroyable__C15IParticleSystem
    method SetDestroyable__15IParticleSystemb
    method GetDef__C15IParticleSystem
    method Profile__15IParticleSystemb
    method AsProceduralParticleSystem__15IParticleSystem
    method AsProceduralParticleSystem__C15IParticleSystem
    method AsMeshParticleSystem__15IParticleSystem
    method AsMeshParticleSystem__C15IParticleSystem
end_table _vt.15IParticleSystem

begin_table _vt.13CDecalManager
    scene_lifetime type=13CDecalManager
    scene_begin begin=13CDecalManager
    scene_collision
    scene_commit draw=13CDecalManager
    scene_bounds
    scene_axes
    scene_visibility visible=13CDecalManager, get=13CDecalManager
    scene_script
    scene_node_casts
    scene_player_casts
    scene_other_casts
    scene_properties
end_table _vt.13CDecalManager

begin_table _vt.6CGlare
    scene_lifetime type=6CGlare
    scene_begin
    scene_collision
    scene_commit draw=6CGlare
    scene_bounds
    scene_axes
    scene_visibility visible=6CGlare, get=6CGlare
    scene_script
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts
    scene_other_casts
    scene_properties
    moving_forces
    moving_transform
    moving_rotate
    moving_basis position=6CGlare
    moving_light
    moving_player
end_table _vt.6CGlare

begin_table _vt.12CCompartment
    scene_lifetime type=12CCompartment
    scene_begin begin=12CCompartment
    scene_collision
    scene_commit draw=12CCompartment
    scene_bounds local=12CCompartment, world=12CCompartment
    scene_axes
    scene_visibility visible=12CCompartment, get=12CCompartment
    scene_script
    scene_node_casts
    scene_player_casts
    scene_other_casts
    scene_properties
end_table _vt.12CCompartment

# Partitions and character animation

begin_table _vt.8LeafNode
    method Serialize__8LeafNodeRQ29Serialize3Any
    method SizeOf__C8LeafNode
    method ClassName__C8LeafNode
end_table _vt.8LeafNode

begin_table _vt.10BranchNode
    method Serialize__10BranchNodeRQ29Serialize3Any
    method SizeOf__C10BranchNode
    method ClassName__C10BranchNode
end_table _vt.10BranchNode

begin_table _vt.13PartitionNode
    method Serialize__13PartitionNodeRQ29Serialize3Any
    method SizeOf__C13PartitionNode
    method ClassName__C13PartitionNode
end_table _vt.13PartitionNode

begin_table _vt.Q24EALA8Resource
    method _._Q24EALA8Resource
end_table _vt.Q24EALA8Resource

begin_table _vt.Q44EALA9Character9Animation9Allocator
    method _._Q44EALA9Character9Animation9Allocator
    method InitAux__Q44EALA9Character9Animation9AllocatorUi
    method CleanupAux__Q44EALA9Character9Animation9Allocator
    method GetMemoryPoolUsageAux__Q44EALA9Character9Animation9Allocator
    method GetFreePoolSizeAux__Q44EALA9Character9Animation9Allocator
    method NewBlockAux__Q44EALA9Character9Animation9AllocatorUi
    method DeleteBlockAux__Q44EALA9Character9Animation9AllocatorPv
    method NewBlockByIdxAux__Q44EALA9Character9Animation9AllocatorUs
    method DeleteBlockByIdxAux__Q44EALA9Character9Animation9AllocatorUsPv
    method NewFnAnimAux__Q28EAGLAnim17MemoryPoolManagerQ38EAGLAnim10AnimTypeId4Type
    method NewFnAnimAux__Q28EAGLAnim17MemoryPoolManagerPQ28EAGLAnim13AnimMemoryMap
    method DeleteFnAnimAux__Q28EAGLAnim17MemoryPoolManagerPQ28EAGLAnim6FnAnim
    method InitAnimMemoryMapAux__Q28EAGLAnim17MemoryPoolManagerPQ28EAGLAnim13AnimMemoryMap
    method ResetPoolAux__Q44EALA9Character9Animation9Allocator
end_table _vt.Q44EALA9Character9Animation9Allocator

begin_table _vt.Q256_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa4Pool
    method _._Q256_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa4Pool
end_table _vt.Q256_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa4Pool

begin_table _vt.Q34EALA9Character4Mesh
    method _._Q34EALA9Character4Mesh
end_table _vt.Q34EALA9Character4Mesh

begin_table _vt.Q44EALA9Character8Skeleton9Partition
    method _._Q44EALA9Character8Skeleton9Partition
end_table _vt.Q44EALA9Character8Skeleton9Partition

begin_table _vt.Q34EALA9Character8Skeleton
    method _._Q34EALA9Character8Skeleton
end_table _vt.Q34EALA9Character8Skeleton

begin_table _vt.Q34EALA9Character12SkeletonData
    method _._Q34EALA9Character12SkeletonData
end_table _vt.Q34EALA9Character12SkeletonData

begin_table _vt.Q34EALA9Character13StateIterator.8ISubject, -8
    method MarkForDestruction__8ISubjecti
    method _._Q34EALA9Character13StateIterator, -8
    method Destroy__13IDestructible
end_table _vt.Q34EALA9Character13StateIterator.8ISubject

begin_table _vt.Q34EALA9Character13StateIterator
    task_evaluate type=13StateIterator, pose=13StateIterator
    task_motion
    method Dump__Q34EALA9Character13StateIteratorUi
    task_messages message=13StateIterator, opcode=13StateIterator, pose=13StateIterator, rotation=13StateIterator, cycle=13StateIterator, duration=13StateIterator
    task_types promote=13StateIterator, iterator=13StateIterator
end_table _vt.Q34EALA9Character13StateIterator

begin_table _vt.Q34EALA9Character11LinearBlend.8ISubject, -8
    method MarkForDestruction__8ISubjecti
    method _._Q34EALA9Character11LinearBlend, -8
    method Destroy__13IDestructible
end_table _vt.Q34EALA9Character11LinearBlend.8ISubject

begin_table _vt.Q34EALA9Character11LinearBlend
    task_evaluate type=11LinearBlend, busy=11LinearBlend, pose=11LinearBlend
    task_motion
    method Dump__Q34EALA9Character11LinearBlendUi
    task_messages
    task_types
end_table _vt.Q34EALA9Character11LinearBlend

begin_table _vt.Q34EALA9Character4Jump.8ISubject, -8
    method MarkForDestruction__8ISubjecti
    method _._Q34EALA9Character4Jump, -8
    method Destroy__13IDestructible
end_table _vt.Q34EALA9Character4Jump.8ISubject

begin_table _vt.Q34EALA9Character4Jump
    task_evaluate type=4Jump, busy=4Jump, pose=4Jump
    task_motion
    method Dump__Q34EALA9Character4JumpUi
    task_messages
    task_types jump=4Jump
end_table _vt.Q34EALA9Character4Jump

begin_table _vt.Q34EALA9Character11MatrixBlend.8ISubject, -8
    method MarkForDestruction__8ISubjecti
    method _._Q34EALA9Character11MatrixBlend, -8
    method Destroy__13IDestructible
end_table _vt.Q34EALA9Character11MatrixBlend.8ISubject

begin_table _vt.Q34EALA9Character11MatrixBlend
    task_evaluate type=11MatrixBlend, busy=11MatrixBlend, pose=11MatrixBlend
    task_motion
    method Dump__Q34EALA9Character11MatrixBlendUi
    task_messages
    task_types
end_table _vt.Q34EALA9Character11MatrixBlend

begin_table _vt.Q34EALA9Character7Message.8ISubject, -8
    method MarkForDestruction__8ISubjecti
    method _._Q34EALA9Character7Message, -8
    method Destroy__13IDestructible
end_table _vt.Q34EALA9Character7Message.8ISubject

begin_table _vt.Q34EALA9Character7Message
    task_evaluate type=7Message, busy=7Message, pose=7Message
    task_motion
    method Dump__Q34EALA9Character7MessageUi
    task_messages
    task_types message=7Message
end_table _vt.Q34EALA9Character7Message

begin_table _vt.Q34EALA9Character8Playback.8ISubject, -8
    method MarkForDestruction__8ISubjecti
    method _._Q34EALA9Character8Playback, -8
    method Destroy__13IDestructible
end_table _vt.Q34EALA9Character8Playback.8ISubject

begin_table _vt.Q34EALA9Character8Playback
    task_evaluate type=8Playback, busy=8Playback, pose=8Playback
    task_motion duration=8Playback, translation=8Playback, rotation=8Playback
    method Dump__Q34EALA9Character8PlaybackUi
    task_messages
    task_types
end_table _vt.Q34EALA9Character8Playback

begin_table _vt.Q34EALA9Character13PoolAllocator
    method _._Q34EALA9Character13PoolAllocator
end_table _vt.Q34EALA9Character13PoolAllocator

begin_table _vt.Q34EALA9Character17CompoundOperation
    method Serialize__Q34EALA9Character17CompoundOperationRQ29Serialize3Any
    method SizeOf__CQ34EALA9Character17CompoundOperation
    method ClassName__CQ34EALA9Character17CompoundOperation
    method _._Q34EALA9Character17CompoundOperation
    method Eval__Q34EALA9Character17CompoundOperationRQ34EALA8Resourcet7Pointer1ZQ34EALA9Character5StateUiPQ34EALA9Character4Task
    method GetDefaultPose__Q34EALA9Character9Operation
    method IsAuthoredTransition__Q34EALA9Character17CompoundOperationUiUi
end_table _vt.Q34EALA9Character17CompoundOperation

begin_table _vt.Q44EALA9Character9Operation7Operand
    method Serialize__Q44EALA9Character9Operation7OperandRQ29Serialize3Any
    method __pure_virtual
    method __pure_virtual
    method _._Q44EALA9Character9Operation7Operand
    method AsSimpleOperand__Q44EALA9Character9Operation7Operand
    method AsWeightedOperand__Q44EALA9Character9Operation7Operand
    method AsMatrixBlendOperand__Q44EALA9Character9Operation7Operand
    method AsTurnOperand__Q44EALA9Character9Operation7Operand
end_table _vt.Q44EALA9Character9Operation7Operand

begin_table _vt.Q44EALA9Character9Operation8Operator
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method _._Q44EALA9Character9Operation8Operator
    method __pure_virtual
    method IsAuthoredTransition__Q44EALA9Character9Operation8OperatorUiUi
end_table _vt.Q44EALA9Character9Operation8Operator

begin_table _vt.Q34EALA9Character8Sequence.8ISubject, -8
    method MarkForDestruction__8ISubjecti
    method _._Q34EALA9Character8Sequence, -8
    method Destroy__13IDestructible
end_table _vt.Q34EALA9Character8Sequence.8ISubject

begin_table _vt.Q34EALA9Character8Sequence
    task_evaluate type=8Sequence, busy=8Sequence, pose=8Sequence
    task_motion
    method Dump__Q34EALA9Character8SequenceUi
    task_messages
    task_types promote=8Sequence
end_table _vt.Q34EALA9Character8Sequence

begin_table _vt.Q34EALA9Character8Sentinel.8ISubject, -8
    method MarkForDestruction__8ISubjecti
    method _._Q34EALA9Character8Sentinel, -8
    method Destroy__13IDestructible
end_table _vt.Q34EALA9Character8Sentinel.8ISubject

begin_table _vt.Q34EALA9Character8Sentinel
    task_evaluate type=8Sentinel, busy=8Sentinel, pose=8Sentinel
    task_motion
    method Dump__Q34EALA9Character8SentinelUi
    task_messages
    task_types
end_table _vt.Q34EALA9Character8Sentinel

begin_table _vt.Q34EALA9Character10Transition.8ISubject, -8
    method MarkForDestruction__8ISubjecti
    method _._Q34EALA9Character10Transition, -8
    method Destroy__13IDestructible
end_table _vt.Q34EALA9Character10Transition.8ISubject

begin_table _vt.Q34EALA9Character10Transition
    task_evaluate type=10Transition, busy=10Transition, pose=10Transition
    task_motion
    method Dump__Q34EALA9Character10TransitionUi
    task_messages message=10Transition, pose=10Transition, rotation=10Transition, cycle=10Transition, duration=10Transition
    task_types promote=10Transition
end_table _vt.Q34EALA9Character10Transition

begin_table _vt.Q34EALA9Character4Turn.8ISubject, -8
    method MarkForDestruction__8ISubjecti
    method _._Q34EALA9Character4Turn, -8
    method Destroy__13IDestructible
end_table _vt.Q34EALA9Character4Turn.8ISubject

begin_table _vt.Q34EALA9Character4Turn
    task_evaluate type=4Turn, busy=4Turn, pose=4Turn
    task_motion
    method Dump__Q34EALA9Character4TurnUi
    task_messages
    task_types
end_table _vt.Q34EALA9Character4Turn

begin_table _vt.Q34EALA9Character4Task.8ISubject, -8
    method MarkForDestruction__8ISubjecti
    method _._Q34EALA9Character4Task, -8
    method Destroy__13IDestructible
end_table _vt.Q34EALA9Character4Task.8ISubject

begin_table _vt.Q34EALA9Character4Task
    task_evaluate type=4Task, pose=4Task
    task_motion
    method __pure_virtual
    task_messages
    task_types
end_table _vt.Q34EALA9Character4Task

# Game objects and their secondary interfaces

begin_table _vt.10CBotObject.11IGameObject, -60
    method _._10CBotObject, -60
    method IGO_Recycle__11IGameObject
end_table _vt.10CBotObject.11IGameObject

begin_table _vt.10CBotObject.Q34EALA9Character19ChoreographerClient, -56
    choreographer_motion
    method GetValue__10CBotObjectPCc, -56
    method EvaluateScript__14CSoldierObjectPCcUiT1, -56
    method OnLocomotionEnd__14CSoldierObject, -56
    method OnCycleEnd__11CAnimObject, -56
    method IsLoopingDisabled__CQ34EALA9Character19ChoreographerClient
end_table _vt.10CBotObject.Q34EALA9Character19ChoreographerClient

begin_table _vt.10CBotObject
    scene_lifetime mark=11CAnimObject, type=10CBotObject, destroy=14CSoldierObject
    scene_begin begin=10CBotObject, ai=10CBotObject
    scene_collision attempt=10CBotObject, volumes=14CSoldierObject, contact=10CBotObject, constrain=14CSoldierObject
    scene_commit commit=14CSoldierObject, draw=14CSoldierObject
    scene_bounds local=10CBotObject, world=10CBotObject, transform=11CAnimObject, velocity=11CAnimObject
    scene_axes position=11CAnimObject, right=11CAnimObject, forward=11CAnimObject, up=11CAnimObject
    scene_visibility visible=11CAnimObject, get=11CAnimObject
    scene_script id=11CAnimObject, change=11CAnimObject, script=11CAnimObject, event=11CAnimObject, bullet=10CBotObject
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts anim=11CAnimObject, soldier=14CSoldierObject
    scene_other_casts bot=10CBotObject
    scene_properties doodad=14CSoldierObject, ai=14CSoldierObject, setLight=14CSoldierObject, save=14CSoldierObject
    moving_forces reset=11CAnimObject, halt=11CAnimObject, force=11CAnimObject
    moving_transform set=11CAnimObject, pre=11CAnimObject, transform=11CAnimObject, move=11CAnimObject
    moving_rotate rotate=11CAnimObject, pitch=11CAnimObject, roll=11CAnimObject, yaw=11CAnimObject
    moving_basis position=11CAnimObject, basis=11CAnimObject, normalize=11CAnimObject
    moving_light enter=11CAnimObject, exit=11CAnimObject, get=11CAnimObject, duration=11CAnimObject
    moving_player name=10CBotObject, team=10CBotObject, index=10CBotObject
    anim_state init=10CBotObject, cleanup=14CSoldierObject, set=14CSoldierObject, state=14CSoldierObject, update=14CSoldierObject
    anim_collision move=10CBotObject, volume=14CSoldierObject, line=14CSoldierObject
    anim_attachments attach=14CSoldierObject, detach=14CSoldierObject, matrix=14CSoldierObject, sword=14CSoldierObject, sheath=14CSoldierObject
    anim_fade value=14CSoldierObject, out=14CSoldierObject
    method AttachObject__14CSoldierObjectiPci
    method GetAimTarget__C14CSoldierObjectR8CVector3
    method EnableAimModifier__14CSoldierObjectb
end_table _vt.10CBotObject

begin_table _vt.11CAnimObject.Q34EALA9Character19ChoreographerClient, -56
    choreographer_motion
    method GetValue__11CAnimObjectPCc, -56
    method EvaluateScript__11CAnimObjectPCcUiT1, -56
    method OnLocomotionEnd__Q34EALA9Character19ChoreographerClient
    method OnCycleEnd__11CAnimObject, -56
    method IsLoopingDisabled__CQ34EALA9Character19ChoreographerClient
end_table _vt.11CAnimObject.Q34EALA9Character19ChoreographerClient

begin_table _vt.11CAnimObject.11IGameObject, -60
    method _._11CAnimObject, -60
    method IGO_Recycle__11IGameObject
end_table _vt.11CAnimObject.11IGameObject

begin_table _vt.11CAnimObject
    scene_lifetime mark=11CAnimObject, type=11CAnimObject, destroy=11CAnimObject
    scene_begin begin=11CAnimObject
    scene_collision attempt=11CAnimObject, contact=11CAnimObject
    scene_commit commit=11CAnimObject, draw=11CAnimObject
    scene_bounds local=11CAnimObject, world=11CAnimObject, transform=11CAnimObject, velocity=11CAnimObject
    scene_axes position=11CAnimObject, right=11CAnimObject, forward=11CAnimObject, up=11CAnimObject
    scene_visibility visible=11CAnimObject, get=11CAnimObject
    scene_script id=11CAnimObject, change=11CAnimObject, script=11CAnimObject, event=11CAnimObject, bullet=11CAnimObject
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts anim=11CAnimObject
    scene_other_casts
    scene_properties
    moving_forces reset=11CAnimObject, halt=11CAnimObject, force=11CAnimObject
    moving_transform set=11CAnimObject, pre=11CAnimObject, transform=11CAnimObject, move=11CAnimObject
    moving_rotate rotate=11CAnimObject, pitch=11CAnimObject, roll=11CAnimObject, yaw=11CAnimObject
    moving_basis position=11CAnimObject, basis=11CAnimObject, normalize=11CAnimObject
    moving_light enter=11CAnimObject, exit=11CAnimObject, get=11CAnimObject, duration=11CAnimObject
    moving_player
    anim_state init=11CAnimObject
    anim_collision
    anim_attachments
    anim_fade
end_table _vt.11CAnimObject

begin_table _vt.13CStaticObject.11IGameObject, -56
    method _._13CStaticObject, -56
    method IGO_Recycle__11IGameObject
end_table _vt.13CStaticObject.11IGameObject

begin_table _vt.13CStaticObject
    scene_lifetime mark=13CStaticObject, type=13CStaticObject, destroy=13CStaticObject
    scene_begin begin=13CStaticObject
    scene_collision attempt=13CStaticObject, contact=13CStaticObject
    scene_commit commit=13CStaticObject, draw=13CStaticObject
    scene_bounds local=13CStaticObject, world=13CStaticObject, transform=13CStaticObject, velocity=13CStaticObject
    scene_axes position=13CStaticObject, right=13CStaticObject, forward=13CStaticObject, up=13CStaticObject
    scene_visibility visible=13CStaticObject, get=13CStaticObject, set=13CStaticObject
    scene_script id=13CStaticObject, change=13CStaticObject, script=13CStaticObject, bullet=13CStaticObject
    scene_node_casts moving=16IMovingSceneNode, static=13CStaticObject
    scene_player_casts
    scene_other_casts
    scene_properties setLight=13CStaticObject, getLight=13CStaticObject, save=13CStaticObject
    moving_forces
    moving_transform set=13CStaticObject
    moving_rotate
    moving_basis position=13CStaticObject, basis=13CStaticObject
    moving_light enter=13CStaticObject, exit=13CStaticObject, get=13CStaticObject, duration=13CStaticObject
    moving_player
    static_init
    static_script
    static_casts
    static_motion
end_table _vt.13CStaticObject

begin_table _vt.13CPlayerObject
    scene_lifetime type=13CPlayerObject, destroy=13CPlayerObject
    scene_begin begin=13CPlayerObject, ai=13CPlayerObject
    scene_collision attempt=13CPlayerObject, volumes=13CPlayerObject, contact=13CPlayerObject, constrain=13CPlayerObject
    scene_commit commit=13CPlayerObject, post=13CPlayerObject, draw=13CPlayerObject
    scene_bounds local=13CPlayerObject, world=13CPlayerObject, transform=13CPlayerObject, velocity=13CPlayerObject
    scene_axes position=13CPlayerObject, center=13CPlayerObject, right=13CPlayerObject, forward=13CPlayerObject, up=13CPlayerObject
    scene_visibility visible=13CPlayerObject, get=13CPlayerObject
    scene_script id=13CPlayerObject, change=13CPlayerObject, script=13CPlayerObject, event=13CPlayerObject, bullet=13CPlayerObject
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts player=13CPlayerObject
    scene_other_casts
    scene_properties doodad=13CPlayerObject, ai=13CPlayerObject
    moving_forces reset=13CPlayerObject, halt=13CPlayerObject, force=13CPlayerObject
    moving_transform set=13CPlayerObject, pre=13CPlayerObject, transform=13CPlayerObject, move=13CPlayerObject
    moving_rotate rotate=13CPlayerObject, pitch=13CPlayerObject, roll=13CPlayerObject, yaw=13CPlayerObject
    moving_basis position=13CPlayerObject, basis=13CPlayerObject, normalize=13CPlayerObject
    moving_light enter=13CPlayerObject, exit=13CPlayerObject, duration=13CPlayerObject
    moving_player name=13CPlayerObject, team=13CPlayerObject, index=13CPlayerObject
    method SetScript__13CPlayerObjectP8BSObject
end_table _vt.13CPlayerObject

begin_table _vt.Q213CPlayerObject12CCameraShake
    method _._Q213CPlayerObject12CCameraShake
end_table _vt.Q213CPlayerObject12CCameraShake

begin_table _vt.17CAttachableObject.11IGameObject, -56
    method _._17CAttachableObject, -56
    method IGO_Recycle__11IGameObject
end_table _vt.17CAttachableObject.11IGameObject

begin_table _vt.17CAttachableObject
    scene_lifetime mark=13CStaticObject, type=17CAttachableObject, destroy=13CStaticObject
    scene_begin begin=17CAttachableObject, ai=17CAttachableObject, commit=17CAttachableObject
    scene_collision attempt=17CAttachableObject, contact=13CStaticObject
    scene_commit commit=17CAttachableObject, draw=17CAttachableObject
    scene_bounds local=13CStaticObject, world=13CStaticObject, transform=13CStaticObject, velocity=13CStaticObject
    scene_axes position=13CStaticObject, right=13CStaticObject, forward=13CStaticObject, up=13CStaticObject
    scene_visibility visible=17CAttachableObject, get=13CStaticObject, set=13CStaticObject
    scene_script id=13CStaticObject, change=13CStaticObject, script=13CStaticObject, bullet=13CStaticObject
    scene_node_casts moving=16IMovingSceneNode, static=13CStaticObject
    scene_player_casts
    scene_other_casts
    scene_properties setLight=13CStaticObject, getLight=13CStaticObject, save=13CStaticObject
    moving_forces
    moving_transform set=13CStaticObject
    moving_rotate
    moving_basis position=13CStaticObject, basis=13CStaticObject
    moving_light enter=13CStaticObject, exit=13CStaticObject, get=13CStaticObject, duration=13CStaticObject
    moving_player
    static_init type=17CAttachableObject
    static_script
    static_casts
    static_motion
    method FindAttachNode__17CAttachableObjectiP7CMatrix
end_table _vt.17CAttachableObject

begin_table _vt.14CSoldierObject.Q34EALA9Character19ChoreographerClient, -56
    choreographer_motion
    method GetValue__14CSoldierObjectPCc, -56
    method EvaluateScript__14CSoldierObjectPCcUiT1, -56
    method OnLocomotionEnd__14CSoldierObject, -56
    method OnCycleEnd__11CAnimObject, -56
    method IsLoopingDisabled__CQ34EALA9Character19ChoreographerClient
end_table _vt.14CSoldierObject.Q34EALA9Character19ChoreographerClient

begin_table _vt.14CSoldierObject.11IGameObject, -60
    method _._14CSoldierObject, -60
    method IGO_Recycle__11IGameObject
end_table _vt.14CSoldierObject.11IGameObject

begin_table _vt.14CSoldierObject
    scene_lifetime mark=11CAnimObject, type=14CSoldierObject, destroy=14CSoldierObject
    scene_begin begin=14CSoldierObject, ai=14CSoldierObject
    scene_collision attempt=14CSoldierObject, volumes=14CSoldierObject, contact=14CSoldierObject, constrain=14CSoldierObject
    scene_commit commit=14CSoldierObject, draw=14CSoldierObject
    scene_bounds local=14CSoldierObject, world=14CSoldierObject, transform=11CAnimObject, velocity=11CAnimObject
    scene_axes position=11CAnimObject, right=11CAnimObject, forward=11CAnimObject, up=11CAnimObject
    scene_visibility visible=11CAnimObject, get=11CAnimObject
    scene_script id=11CAnimObject, change=11CAnimObject, script=11CAnimObject, event=11CAnimObject, bullet=14CSoldierObject
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts anim=11CAnimObject, soldier=14CSoldierObject
    scene_other_casts
    scene_properties doodad=14CSoldierObject, ai=14CSoldierObject, setLight=14CSoldierObject, save=14CSoldierObject
    moving_forces reset=11CAnimObject, halt=11CAnimObject, force=11CAnimObject
    moving_transform set=11CAnimObject, pre=11CAnimObject, transform=11CAnimObject, move=11CAnimObject
    moving_rotate rotate=11CAnimObject, pitch=11CAnimObject, roll=11CAnimObject, yaw=11CAnimObject
    moving_basis position=11CAnimObject, basis=11CAnimObject, normalize=11CAnimObject
    moving_light enter=11CAnimObject, exit=11CAnimObject, get=11CAnimObject, duration=11CAnimObject
    moving_player
    anim_state init=14CSoldierObject, cleanup=14CSoldierObject, set=14CSoldierObject, state=14CSoldierObject, update=14CSoldierObject
    anim_collision volume=14CSoldierObject, line=14CSoldierObject
    anim_attachments attach=14CSoldierObject, detach=14CSoldierObject, matrix=14CSoldierObject, sword=14CSoldierObject, sheath=14CSoldierObject
    anim_fade value=14CSoldierObject, out=14CSoldierObject
    method AttachObject__14CSoldierObjectiPci
    method GetAimTarget__C14CSoldierObjectR8CVector3
    method EnableAimModifier__14CSoldierObjectb
end_table _vt.14CSoldierObject

begin_table _vt.Q214CSoldierObject12LookAtClient
    method GetTMLocalToWorld__CQ214CSoldierObject17AimModifierClientRQ24EAGL9Transform
    method GetTarget__CQ214CSoldierObject12LookAtClientR6COORD3
end_table _vt.Q214CSoldierObject12LookAtClient

begin_table _vt.Q214CSoldierObject9AimClient
    method GetTMLocalToWorld__CQ214CSoldierObject17AimModifierClientRQ24EAGL9Transform
    method GetTarget__CQ214CSoldierObject9AimClientR6COORD3
end_table _vt.Q214CSoldierObject9AimClient

begin_table _vt.Q214CSoldierObject17AimModifierClient
    method GetTMLocalToWorld__CQ214CSoldierObject17AimModifierClientRQ24EAGL9Transform
    method __pure_virtual
end_table _vt.Q214CSoldierObject17AimModifierClient

begin_table _vt.11CTankObject.11IGameObject, -56
    method _._11CTankObject, -56
    method IGO_Recycle__11IGameObject
end_table _vt.11CTankObject.11IGameObject

begin_table _vt.11CTankObject
    scene_lifetime mark=13CStaticObject, type=11CTankObject, destroy=13CStaticObject
    scene_begin begin=11CTankObject, ai=11CTankObject, commit=17CAttachableObject
    scene_collision attempt=11CTankObject, contact=11CHierObject
    scene_commit commit=11CTankObject, draw=11CTankObject
    scene_bounds local=13CStaticObject, world=11CHierObject, transform=13CStaticObject, velocity=11CHierObject
    scene_axes position=13CStaticObject, right=13CStaticObject, forward=13CStaticObject, up=13CStaticObject
    scene_visibility visible=11CHierObject, get=13CStaticObject, set=13CStaticObject
    scene_script id=13CStaticObject, change=13CStaticObject, script=13CStaticObject, bullet=11CTankObject
    scene_node_casts moving=16IMovingSceneNode, static=13CStaticObject, hier=11CHierObject
    scene_player_casts
    scene_other_casts
    scene_properties doodad=11CTankObject, ai=11CTankObject, setLight=13CStaticObject, getLight=13CStaticObject, save=11CHierObject
    moving_forces
    moving_transform set=13CStaticObject
    moving_rotate
    moving_basis position=13CStaticObject, basis=13CStaticObject
    moving_light enter=13CStaticObject, exit=13CStaticObject, get=11CHierObject, duration=13CStaticObject
    moving_player
    static_init type=11CHierObject
    static_script play=11CHierObject
    static_casts tank=11CTankObject
    static_motion script=11CHierObject, anim=11CHierObject
    method FindAttachNode__17CAttachableObjectiP7CMatrix
    method CleanUp__11CTankObject
    method SetAnimationState__11CHierObjectPCci
    method BeginScriptMotionUpdate__11CHierObjectf
    method BeginAnimMotionUpdate__11CHierObjectf
    method InitAI__11CTankObject
end_table _vt.11CTankObject

begin_table _vt.12CWorldObject
    scene_lifetime type=12CWorldObject
    scene_begin begin=12CWorldObject
    scene_collision
    scene_commit draw=12CWorldObject
    scene_bounds local=12CWorldObject, world=12CWorldObject
    scene_axes
    scene_visibility visible=12CWorldObject, get=12CWorldObject
    scene_script id=12CWorldObject, bullet=12CWorldObject
    scene_node_casts world=12CWorldObject
    scene_player_casts
    scene_other_casts
    scene_properties
end_table _vt.12CWorldObject

begin_table _vt.14CHearingVolume
    scene_lifetime type=14CHearingVolume
    scene_begin begin=14CHearingVolume
    scene_collision attempt=14CHearingVolume
    scene_commit commit=14CHearingVolume
    scene_bounds local=14CHearingVolume, world=14CHearingVolume, transform=14CHearingVolume
    scene_axes position=14CHearingVolume, right=14CHearingVolume, forward=14CHearingVolume, up=14CHearingVolume
    scene_visibility
    scene_script id=14CHearingVolume, change=14CHearingVolume, bullet=14CHearingVolume
    scene_node_casts
    scene_player_casts
    scene_other_casts
    scene_properties
end_table _vt.14CHearingVolume

begin_table _vt.19CPlayerWeaponObject.11IGameObject, -60
    method _._19CPlayerWeaponObject, -60
    method IGO_Recycle__11IGameObject
end_table _vt.19CPlayerWeaponObject.11IGameObject

begin_table _vt.19CPlayerWeaponObject
    scene_lifetime mark=11CAnimObject, type=19CPlayerWeaponObject, destroy=19CPlayerWeaponObject
    scene_begin begin=19CPlayerWeaponObject
    scene_collision attempt=19CPlayerWeaponObject, contact=11CAnimObject
    scene_commit commit=19CPlayerWeaponObject, draw=19CPlayerWeaponObject
    scene_bounds local=11CAnimObject, world=11CAnimObject, transform=11CAnimObject, velocity=11CAnimObject
    scene_axes position=11CAnimObject, right=11CAnimObject, forward=11CAnimObject, up=11CAnimObject
    scene_visibility visible=11CAnimObject, get=19CPlayerWeaponObject
    scene_script id=11CAnimObject, change=11CAnimObject, script=11CAnimObject, event=11CAnimObject, bullet=11CAnimObject
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts anim=11CAnimObject, weapon=19CPlayerWeaponObject
    scene_other_casts
    scene_properties
    moving_forces reset=11CAnimObject, halt=11CAnimObject, force=11CAnimObject
    moving_transform set=11CAnimObject, pre=11CAnimObject, transform=11CAnimObject, move=11CAnimObject
    moving_rotate rotate=11CAnimObject, pitch=11CAnimObject, roll=11CAnimObject, yaw=11CAnimObject
    moving_basis position=11CAnimObject, basis=11CAnimObject, normalize=11CAnimObject
    moving_light enter=11CAnimObject, exit=11CAnimObject, get=11CAnimObject, duration=11CAnimObject
    moving_player
    anim_state init=19CPlayerWeaponObject, shutdown=19CPlayerWeaponObject, set=19CPlayerWeaponObject, state=19CPlayerWeaponObject
    anim_collision
    anim_attachments
    anim_fade
end_table _vt.19CPlayerWeaponObject

begin_table _vt.16CCollisionVolume
    scene_lifetime mark=16CCollisionVolume, type=16CCollisionVolume, destroy=16CCollisionVolume
    scene_begin begin=16CCollisionVolume
    scene_collision
    scene_commit
    scene_bounds local=16CCollisionVolume, world=16CCollisionVolume, transform=16CCollisionVolume
    scene_axes position=16CCollisionVolume, right=16CCollisionVolume, forward=16CCollisionVolume, up=16CCollisionVolume
    scene_visibility
    scene_script id=16CCollisionVolume, change=16CCollisionVolume, script=16CCollisionVolume, bullet=16CCollisionVolume
    scene_node_casts
    scene_player_casts
    scene_other_casts volume=16CCollisionVolume
    scene_properties
    method SetScript__16CCollisionVolumeP8BSObject
end_table _vt.16CCollisionVolume

begin_table _vt.13CThrownObject
    scene_lifetime mark=13CThrownObject, type=13CThrownObject, destroy=13CThrownObject
    scene_begin begin=13CThrownObject
    scene_collision attempt=13CThrownObject, volumes=13CThrownObject, contact=13CThrownObject, constrain=13CThrownObject
    scene_commit commit=13CThrownObject, draw=13CThrownObject
    scene_bounds local=13CStaticObject, world=13CStaticObject, transform=13CStaticObject, velocity=13CStaticObject
    scene_axes position=13CStaticObject, right=13CStaticObject, forward=13CStaticObject, up=13CStaticObject
    scene_visibility visible=13CStaticObject, get=13CStaticObject, set=13CStaticObject
    scene_script id=13CStaticObject, change=13CStaticObject, script=13CStaticObject, bullet=13CThrownObject
    scene_node_casts moving=16IMovingSceneNode, static=13CStaticObject
    scene_player_casts
    scene_other_casts
    scene_properties setLight=13CStaticObject, getLight=13CStaticObject, save=13CStaticObject
    moving_forces
    moving_transform set=13CStaticObject
    moving_rotate
    moving_basis position=13CStaticObject, basis=13CStaticObject
    moving_light enter=13CStaticObject, exit=13CStaticObject, get=13CStaticObject, duration=13CStaticObject
    moving_player
    static_init init=13CThrownObject, type=13CThrownObject
    static_script translate=13CThrownObject, rotate=13CThrownObject, scale=13CThrownObject
    static_casts thrown=13CThrownObject
    static_motion
    method CleanUp__13CThrownObject
end_table _vt.13CThrownObject

begin_table _vt.13CThrownObject.11IGameObject, -56
    method _._13CThrownObject, -56
    method IGO_Recycle__13CThrownObject, -56
end_table _vt.13CThrownObject.11IGameObject

begin_table _vt.11CHierObject.11IGameObject, -56
    method _._11CHierObject, -56
    method IGO_Recycle__11IGameObject
end_table _vt.11CHierObject.11IGameObject

begin_table _vt.11CHierObject
    scene_lifetime mark=13CStaticObject, type=11CHierObject, destroy=13CStaticObject
    scene_begin begin=11CHierObject, ai=17CAttachableObject, commit=17CAttachableObject
    scene_collision attempt=11CHierObject, contact=11CHierObject
    scene_commit commit=11CHierObject, draw=11CHierObject
    scene_bounds local=13CStaticObject, world=11CHierObject, transform=13CStaticObject, velocity=11CHierObject
    scene_axes position=13CStaticObject, right=13CStaticObject, forward=13CStaticObject, up=13CStaticObject
    scene_visibility visible=11CHierObject, get=13CStaticObject, set=13CStaticObject
    scene_script id=13CStaticObject, change=13CStaticObject, script=13CStaticObject, bullet=13CStaticObject
    scene_node_casts moving=16IMovingSceneNode, static=13CStaticObject, hier=11CHierObject
    scene_player_casts
    scene_other_casts
    scene_properties setLight=13CStaticObject, getLight=13CStaticObject, save=11CHierObject
    moving_forces
    moving_transform set=13CStaticObject
    moving_rotate
    moving_basis position=13CStaticObject, basis=13CStaticObject
    moving_light enter=13CStaticObject, exit=13CStaticObject, get=11CHierObject, duration=13CStaticObject
    moving_player
    static_init type=11CHierObject
    static_script play=11CHierObject
    static_casts
    static_motion script=11CHierObject, anim=11CHierObject
    method FindAttachNode__17CAttachableObjectiP7CMatrix
    method CleanUp__11CHierObject
    method SetAnimationState__11CHierObjectPCci
    method BeginScriptMotionUpdate__11CHierObjectf
    method BeginAnimMotionUpdate__11CHierObjectf
end_table _vt.11CHierObject

begin_table _vt.15CHierAnimObject.11IGameObject, -56
    method _._15CHierAnimObject, -56
    method IGO_Recycle__11IGameObject
end_table _vt.15CHierAnimObject.11IGameObject

begin_table _vt.15CHierAnimObject
    scene_lifetime mark=13CStaticObject, type=15CHierAnimObject, destroy=13CStaticObject
    scene_begin begin=11CHierObject, ai=17CAttachableObject, commit=17CAttachableObject
    scene_collision attempt=15CHierAnimObject, contact=15CHierAnimObject
    scene_commit commit=15CHierAnimObject, draw=15CHierAnimObject
    scene_bounds local=13CStaticObject, world=15CHierAnimObject, transform=13CStaticObject, velocity=15CHierAnimObject
    scene_axes position=13CStaticObject, right=13CStaticObject, forward=13CStaticObject, up=13CStaticObject
    scene_visibility visible=11CHierObject, get=13CStaticObject, set=13CStaticObject
    scene_script id=13CStaticObject, change=13CStaticObject, script=13CStaticObject, bullet=13CStaticObject
    scene_node_casts moving=16IMovingSceneNode, static=13CStaticObject, hier=11CHierObject
    scene_player_casts anim=15CHierAnimObject
    scene_other_casts
    scene_properties setLight=13CStaticObject, getLight=13CStaticObject, save=11CHierObject
    moving_forces
    moving_transform set=13CStaticObject
    moving_rotate
    moving_basis position=13CStaticObject, basis=13CStaticObject
    moving_light enter=13CStaticObject, exit=13CStaticObject, get=11CHierObject, duration=13CStaticObject
    moving_player
    static_init type=11CHierObject
    static_script play=11CHierObject
    static_casts
    static_motion script=11CHierObject, anim=11CHierObject
    method FindAttachNode__15CHierAnimObjectiP7CMatrix
    method CleanUp__15CHierAnimObject
    method SetAnimationState__15CHierAnimObjectPCci
    method BeginScriptMotionUpdate__11CHierObjectf
    method BeginAnimMotionUpdate__11CHierObjectf
end_table _vt.15CHierAnimObject

begin_table _vt.15CAnimatedPlayer.Q34EALA9Character19ChoreographerClient, -56
    choreographer_motion
    method GetValue__15CAnimatedPlayerPCc, -56
    method EvaluateScript__14CSoldierObjectPCcUiT1, -56
    method OnLocomotionEnd__14CSoldierObject, -56
    method OnCycleEnd__11CAnimObject, -56
    method IsLoopingDisabled__CQ34EALA9Character19ChoreographerClient
end_table _vt.15CAnimatedPlayer.Q34EALA9Character19ChoreographerClient

begin_table _vt.15CAnimatedPlayer.11IGameObject, -60
    method _._15CAnimatedPlayer, -60
    method IGO_Recycle__11IGameObject
end_table _vt.15CAnimatedPlayer.11IGameObject

begin_table _vt.15CAnimatedPlayer
    scene_lifetime mark=11CAnimObject, type=15CAnimatedPlayer, destroy=14CSoldierObject
    scene_begin begin=15CAnimatedPlayer, ai=15CAnimatedPlayer
    scene_collision attempt=15CAnimatedPlayer, volumes=14CSoldierObject, contact=14CSoldierObject, constrain=14CSoldierObject
    scene_commit commit=15CAnimatedPlayer, post=15CAnimatedPlayer, draw=15CAnimatedPlayer
    scene_bounds local=15CAnimatedPlayer, world=15CAnimatedPlayer, transform=11CAnimObject, velocity=11CAnimObject
    scene_axes position=11CAnimObject, right=11CAnimObject, forward=11CAnimObject, up=11CAnimObject
    scene_visibility visible=11CAnimObject, get=11CAnimObject
    scene_script id=11CAnimObject, change=11CAnimObject, script=11CAnimObject, event=11CAnimObject, bullet=15CAnimatedPlayer
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts anim=11CAnimObject, soldier=14CSoldierObject, avatar=15CAnimatedPlayer
    scene_other_casts
    scene_properties doodad=14CSoldierObject, ai=14CSoldierObject, setLight=14CSoldierObject, save=14CSoldierObject
    moving_forces reset=11CAnimObject, halt=11CAnimObject, force=11CAnimObject
    moving_transform set=11CAnimObject, pre=11CAnimObject, transform=11CAnimObject, move=11CAnimObject
    moving_rotate rotate=11CAnimObject, pitch=11CAnimObject, roll=11CAnimObject, yaw=11CAnimObject
    moving_basis position=11CAnimObject, basis=11CAnimObject, normalize=11CAnimObject
    moving_light enter=11CAnimObject, exit=11CAnimObject, get=11CAnimObject, duration=11CAnimObject
    moving_player
    anim_state init=15CAnimatedPlayer, cleanup=15CAnimatedPlayer, set=14CSoldierObject, state=14CSoldierObject, update=15CAnimatedPlayer
    anim_collision script=15CAnimatedPlayer, volume=15CAnimatedPlayer, line=15CAnimatedPlayer
    anim_attachments attach=14CSoldierObject, detach=14CSoldierObject, matrix=14CSoldierObject, sword=14CSoldierObject, sheath=14CSoldierObject
    anim_fade value=14CSoldierObject, out=14CSoldierObject
    method AttachObject__14CSoldierObjectiPci
    method GetAimTarget__C15CAnimatedPlayerR8CVector3
    method EnableAimModifier__15CAnimatedPlayerb
    method InitAI__15CAnimatedPlayer
end_table _vt.15CAnimatedPlayer

# AI, cameras and lighting

begin_table _vt.9CAIObject
    method _._9CAIObject
    method AsAISoldierObject__9CAIObject
    method AsAIPlayerObject__9CAIObject
    method AsAITankObject__9CAIObject
    method PreUpdate__9CAIObject
    method Update__9CAIObjectf
    method UpdateFromGameObject__9CAIObjectP16IMovingSceneNode
    method OnStateChange__9CAIObject17EAIHighLevelStateT1
    method OnDeath__9CAIObject
    method SetupTargetMatchList__9CAIObjectP14aistatus_matchi
    method ChooseTarget__9CAIObjectf
    method IsCrouching__C9CAIObject
    method IsPlayer__C9CAIObject
    method __pure_virtual
    method GetAIValueByName__9CAIObjectPCc
    method IsObjectInLineOfSight__9CAIObjectRC8CVector3fbPC9CAITarget
    method __pure_virtual
end_table _vt.9CAIObject

begin_table _vt.15CAIPlayerObject
    method _._15CAIPlayerObject
    method AsAISoldierObject__9CAIObject
    method AsAIPlayerObject__15CAIPlayerObject
    method AsAITankObject__9CAIObject
    method PreUpdate__15CAIPlayerObject
    method Update__15CAIPlayerObjectf
    method UpdateFromGameObject__15CAIPlayerObjectP16IMovingSceneNode
    method OnStateChange__9CAIObject17EAIHighLevelStateT1
    method OnDeath__9CAIObject
    method SetupTargetMatchList__9CAIObjectP14aistatus_matchi
    method ChooseTarget__9CAIObjectf
    method IsCrouching__C15CAIPlayerObject
    method IsPlayer__C15CAIPlayerObject
    method GetLookDirection__15CAIPlayerObjectR8CVector3T1
    method GetAIValueByName__9CAIObjectPCc
    method IsObjectInLineOfSight__9CAIObjectRC8CVector3fbPC9CAITarget
    method GetSceneNode__15CAIPlayerObject
end_table _vt.15CAIPlayerObject

begin_table _vt.16CAISoldierObject
    method _._16CAISoldierObject
    method AsAISoldierObject__16CAISoldierObject
    method AsAIPlayerObject__9CAIObject
    method AsAITankObject__9CAIObject
    method PreUpdate__16CAISoldierObject
    method Update__16CAISoldierObjectf
    method UpdateFromGameObject__16CAISoldierObjectP16IMovingSceneNode
    method OnStateChange__16CAISoldierObject17EAIHighLevelStateT1
    method OnDeath__16CAISoldierObject
    method SetupTargetMatchList__16CAISoldierObjectP14aistatus_matchi
    method ChooseTarget__16CAISoldierObjectf
    method IsCrouching__C9CAIObject
    method IsPlayer__C9CAIObject
    method GetLookDirection__16CAISoldierObjectR8CVector3T1
    method GetAIValueByName__16CAISoldierObjectPCc
    method IsObjectInLineOfSight__16CAISoldierObjectRC8CVector3fbPC9CAITarget
    method GetSceneNode__16CAISoldierObject
end_table _vt.16CAISoldierObject

begin_table _vt.13CAITankObject
    method _._13CAITankObject
    method AsAISoldierObject__9CAIObject
    method AsAIPlayerObject__9CAIObject
    method AsAITankObject__13CAITankObject
    method PreUpdate__13CAITankObject
    method Update__13CAITankObjectf
    method UpdateFromGameObject__13CAITankObjectP16IMovingSceneNode
    method OnStateChange__9CAIObject17EAIHighLevelStateT1
    method OnDeath__9CAIObject
    method SetupTargetMatchList__13CAITankObjectP14aistatus_matchi
    method ChooseTarget__13CAITankObjectf
    method IsCrouching__C9CAIObject
    method IsPlayer__C9CAIObject
    method GetLookDirection__13CAITankObjectR8CVector3T1
    method GetAIValueByName__9CAIObjectPCc
    method IsObjectInLineOfSight__9CAIObjectRC8CVector3fbPC9CAITarget
    method GetSceneNode__13CAITankObject
end_table _vt.13CAITankObject

begin_table _vt.10CAIPhysics
    method _._10CAIPhysics
end_table _vt.10CAIPhysics

begin_table _vt.7CAISnap
    method _._7CAISnap
end_table _vt.7CAISnap

begin_table _vt.15CAIActivityZone
    method _._15CAIActivityZone
end_table _vt.15CAIActivityZone

begin_table _vt.12CAITargeting
    method _._12CAITargeting
end_table _vt.12CAITargeting

begin_table _vt.13CAILocomotion
    method _._13CAILocomotion
end_table _vt.13CAILocomotion

begin_table _vt.10CAITactics
    method _._10CAITactics
end_table _vt.10CAITactics

begin_table _vt.19CAIThreatEvaluation
    method _._19CAIThreatEvaluation
end_table _vt.19CAIThreatEvaluation

begin_table _vt.7CCamera
    scene_lifetime type=7CCamera
    scene_begin begin=7CCamera
    scene_collision attempt=7CCamera
    scene_commit commit=7CCamera, draw=7CCamera
    scene_bounds transform=7CCamera
    scene_axes position=7CCamera, right=7CCamera, forward=7CCamera, up=7CCamera
    scene_visibility visible=7CCamera, get=7CCamera
    scene_script
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts
    scene_other_casts
    scene_properties
    moving_forces reset=7CCamera
    moving_transform set=7CCamera, pre=7CCamera, transform=7CCamera, move=7CCamera
    moving_rotate rotate=7CCamera, pitch=7CCamera, roll=7CCamera, yaw=7CCamera
    moving_basis position=7CCamera, basis=7CCamera, normalize=7CCamera
    moving_light
    moving_player
end_table _vt.7CCamera

begin_table _vt.16CDrawContextEAGL
    method _._16CDrawContextEAGL
    method BeginDraw__16CDrawContextEAGLb
    method EndDraw__16CDrawContextEAGL
    method ClearZBuffer__16CDrawContextEAGL
    method IsSphereInView__16CDrawContextEAGLRC8CVector3f
end_table _vt.16CDrawContextEAGL

begin_table _vt.12CDrawContext
    method _._12CDrawContext
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
end_table _vt.12CDrawContext

begin_table _vt.17CAnimLightManager
    scene_lifetime type=17CAnimLightManager
    scene_begin
    scene_collision
    scene_commit
    scene_bounds
    scene_axes
    scene_visibility
    scene_script
    scene_node_casts
    scene_player_casts
    scene_other_casts
    scene_properties
end_table _vt.17CAnimLightManager

begin_table _vt.18CPropertyAnimLight
    scene_lifetime mark=6CLight, type=18CPropertyAnimLight, destroy=18CPropertyAnimLight, event=6CLight
    scene_begin begin=18CPropertyAnimLight
    scene_collision attempt=6CLight
    scene_commit commit=6CLight, attach=6CLight, detach=6CLight
    scene_bounds transform=6CLight
    scene_axes position=6CLight, right=6CLight, forward=6CLight, up=6CLight
    scene_visibility visible=6CLight
    scene_script
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts
    scene_other_casts light=6CLight
    scene_properties
    moving_forces reset=6CLight
    moving_transform set=6CLight, pre=6CLight, transform=6CLight, move=6CLight
    moving_rotate rotate=6CLight, pitch=6CLight, roll=6CLight, yaw=6CLight
    moving_basis position=6CLight, basis=6CLight, normalize=6CLight
    moving_light
    moving_player
    method GetPropertyID__18CPropertyAnimLight
end_table _vt.18CPropertyAnimLight

begin_table _vt.6CLight
    scene_lifetime mark=6CLight, type=6CLight, destroy=6CLight, event=6CLight
    scene_begin begin=6CLight
    scene_collision attempt=6CLight
    scene_commit commit=6CLight, attach=6CLight, detach=6CLight
    scene_bounds transform=6CLight
    scene_axes position=6CLight, right=6CLight, forward=6CLight, up=6CLight
    scene_visibility visible=6CLight
    scene_script
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts
    scene_other_casts light=6CLight
    scene_properties
    moving_forces reset=6CLight
    moving_transform set=6CLight, pre=6CLight, transform=6CLight, move=6CLight
    moving_rotate rotate=6CLight, pitch=6CLight, roll=6CLight, yaw=6CLight
    moving_basis position=6CLight, basis=6CLight, normalize=6CLight
    moving_light
    moving_player
    method GetPropertyID__6CLight
end_table _vt.6CLight

begin_table _vt.11CVolFrustum
    method _._11CVolFrustum
    method Create__C11CVolFrustum
    method TransformedCopy__11CVolFrustumRC7IVolumeRC7CMatrix
    method TestCollision__C11CVolFrustumRC7IVolumeR10CCollisionb
    method TestCollision__C11CVolFrustumRC7CVolBoxR10CCollisionb
    method TestCollision__C11CVolFrustumRC10CVolSphereR10CCollisionb
    method TestCollision__C11CVolFrustumRC11CVolCapsuleR10CCollisionb
    method TestCollision__C11CVolFrustumRC10CCDBObjectR10CCollisionb
    method TestCollision__C11CVolFrustumRC9CVolFiberR10CCollisionb
    method TestCollision__C11CVolFrustumRC15CAnimatedVolumeR10CCollisionb
    method TestCollision__C11CVolFrustumRC12CWorldVolumeR10CCollisionb
    method TestCollision__C11CVolFrustumRC8CVector3R10CCollisionb
    method TestCollision__C11CVolFrustumRC6CLine3R10CCollisionb
    method TestCollision__C11CVolFrustumRC6CPlaneR10CCollisionb
    method TestCollision__C11CVolFrustumRC9CTriangleR10CCollisionb
    method TestVisibility__C11CVolFrustumR12CDrawContext
    method GetExtents__C11CVolFrustumR8CVector3T1
    method GetRadius__C7IVolume
    method SetRadius__7IVolumef
    method TestCollision__C11CVolFrustumRC10CCSGVolumeR10CCollisionb
end_table _vt.11CVolFrustum

# Observers, weapons and effects

begin_table _vt.9IObserver
    method MarkForDestruction__8ISubjecti
    method _._9IObserver
    method Destroy__13IDestructible
    method HandleEvent__9IObserverP8ISubject13ESubjectEvent
end_table _vt.9IObserver

begin_table _vt.8ISubject
    method MarkForDestruction__8ISubjecti
    method _._8ISubject
    method Destroy__13IDestructible
end_table _vt.8ISubject

begin_table _vt.13IDestructible
    method MarkForDestruction__13IDestructiblei
    method _._13IDestructible
    method Destroy__13IDestructible
end_table _vt.13IDestructible

begin_table _vt.7CWeapon.11IGameObject, -56
    method _._7CWeapon, -56
    method IGO_Recycle__11IGameObject
end_table _vt.7CWeapon.11IGameObject

begin_table _vt.7CWeapon
    scene_lifetime mark=13CStaticObject, type=7CWeapon, destroy=13CStaticObject
    scene_begin begin=7CWeapon
    scene_collision attempt=13CStaticObject, contact=13CStaticObject
    scene_commit commit=13CStaticObject, draw=7CWeapon
    scene_bounds local=13CStaticObject, world=13CStaticObject, transform=13CStaticObject, velocity=13CStaticObject
    scene_axes position=7CWeapon, right=13CStaticObject, forward=13CStaticObject, up=13CStaticObject
    scene_visibility visible=13CStaticObject, get=13CStaticObject, set=13CStaticObject
    scene_script id=13CStaticObject, change=13CStaticObject, script=13CStaticObject, bullet=13CStaticObject
    scene_node_casts moving=16IMovingSceneNode, static=13CStaticObject
    scene_player_casts
    scene_other_casts
    scene_properties setLight=13CStaticObject, getLight=13CStaticObject, save=13CStaticObject
    moving_forces
    moving_transform set=13CStaticObject
    moving_rotate
    moving_basis position=13CStaticObject, basis=13CStaticObject
    moving_light enter=13CStaticObject, exit=13CStaticObject, get=13CStaticObject, duration=13CStaticObject
    moving_player
    static_init
    static_script
    static_casts weapon=7CWeapon
    static_motion
end_table _vt.7CWeapon

begin_table _vt.7CBullet.11IGameObject, -56
    method _._7CBullet, -56
    method IGO_Recycle__11IGameObject
end_table _vt.7CBullet.11IGameObject

begin_table _vt.7CBullet
    scene_lifetime type=7CBullet
    scene_begin
    scene_collision
    scene_commit draw=7CBullet
    scene_bounds transform=7CBullet
    scene_axes position=7CBullet, right=7CBullet, forward=7CBullet
    scene_visibility get=7CBullet
    scene_script
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts
    scene_other_casts bullet=7CBullet
    scene_properties
    moving_forces
    moving_transform
    moving_rotate
    moving_basis
    moving_light
    moving_player
    bullet_identity
    bullet_impacts
end_table _vt.7CBullet

begin_table _vt.17CProjectileBullet.11IGameObject, -56
    method _._17CProjectileBullet, -56
    method IGO_Recycle__11IGameObject
end_table _vt.17CProjectileBullet.11IGameObject

begin_table _vt.17CProjectileBullet
    scene_lifetime mark=17CProjectileBullet, type=17CProjectileBullet, destroy=17CProjectileBullet
    scene_begin begin=17CProjectileBullet
    scene_collision attempt=17CProjectileBullet, contact=17CProjectileBullet
    scene_commit commit=17CProjectileBullet, draw=17CProjectileBullet
    scene_bounds local=17CProjectileBullet, world=17CProjectileBullet, transform=7CBullet
    scene_axes position=7CBullet, right=7CBullet, forward=7CBullet
    scene_visibility visible=17CProjectileBullet, get=7CBullet
    scene_script id=17CProjectileBullet
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts
    scene_other_casts bullet=7CBullet
    scene_properties
    moving_forces
    moving_transform
    moving_rotate
    moving_basis
    moving_light
    moving_player
    bullet_identity shutdown=17CProjectileBullet, damage=17CProjectileBullet, type=17CProjectileBullet, owner=17CProjectileBullet, projectile=17CProjectileBullet
    bullet_impacts velocity=17CProjectileBullet, exclude=17CProjectileBullet, penetrate=17CProjectileBullet, damage=17CProjectileBullet
    method SetDrawForward__17CProjectileBulletb
end_table _vt.17CProjectileBullet

begin_table _vt.13CThrownBullet.11IGameObject, -56
    method _._13CThrownBullet, -56
    method IGO_Recycle__11IGameObject
end_table _vt.13CThrownBullet.11IGameObject

begin_table _vt.13CThrownBullet
    scene_lifetime mark=13CThrownBullet, type=13CThrownBullet, destroy=13CThrownBullet
    scene_begin begin=13CThrownBullet
    scene_collision attempt=13CThrownBullet, contact=13CThrownBullet, constrain=13CThrownBullet
    scene_commit commit=13CThrownBullet, draw=13CThrownBullet
    scene_bounds local=13CThrownBullet, world=13CThrownBullet, transform=7CBullet
    scene_axes position=7CBullet, right=7CBullet, forward=7CBullet
    scene_visibility visible=13CThrownBullet, get=7CBullet
    scene_script id=13CThrownBullet, bullet=13CThrownBullet
    scene_node_casts moving=16IMovingSceneNode
    scene_player_casts
    scene_other_casts bullet=7CBullet
    scene_properties getLight=13CThrownBullet
    moving_forces halt=13CThrownBullet, force=13CThrownBullet
    moving_transform
    moving_rotate
    moving_basis
    moving_light enter=13CThrownBullet, exit=13CThrownBullet, get=13CThrownBullet, duration=13CThrownBullet
    moving_player
    bullet_identity shutdown=13CThrownBullet, damage=13CThrownBullet, type=13CThrownBullet, owner=13CThrownBullet, thrown=13CThrownBullet
    bullet_impacts velocity=13CThrownBullet, penetrate=13CThrownBullet, damage=13CThrownBullet, radius=13CThrownBullet, effect=13CThrownBullet
    method IsCollisionEnabled__C13CThrownBullet
end_table _vt.13CThrownBullet

begin_table _vt.10CExplosion
    method _._10CExplosion
    method Visit__10CExplosionR10ISceneNode
end_table _vt.10CExplosion

begin_table _vt.7CImpact
    method _._7CImpact
    method Visit__7CImpactR10ISceneNode
end_table _vt.7CImpact

# Sound and game

begin_table _vt.10SoundEntry
    method _._10SoundEntry
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
end_table _vt.10SoundEntry

begin_table _vt.14SoundEntryBank
    method _._14SoundEntryBank
    method GetTypeID__C14SoundEntryBank
    method Play__14SoundEntryBank
    method Clone__C14SoundEntryBankP10SoundEntry
    method UpdatePlayStatus__14SoundEntryBank
    method IsFinished__14SoundEntryBank
    method SetFade__14SoundEntryBankffb
    method CheckFade__14SoundEntryBank
    method Stop__14SoundEntryBank
    method SetNormSndVol__14SoundEntryBankf
    method SetSndPitch__14SoundEntryBanki
end_table _vt.14SoundEntryBank

begin_table _vt.16SoundEntryStream
    method _._16SoundEntryStream
    method GetTypeID__C16SoundEntryStream
    method Play__16SoundEntryStream
    method Clone__C16SoundEntryStreamP10SoundEntry
    method UpdatePlayStatus__16SoundEntryStream
    method IsFinished__16SoundEntryStream
    method SetFade__16SoundEntryStreamffb
    method CheckFade__16SoundEntryStream
    method Stop__16SoundEntryStream
    method SetNormSndVol__16SoundEntryStreamf
    method SetSndPitch__16SoundEntryStreami
end_table _vt.16SoundEntryStream

begin_table _vt.14SoundEntryPool
    method _._14SoundEntryPool
end_table _vt.14SoundEntryPool

begin_table _vt.7MohGame
    method _._7MohGame
    method Init__7MohGame
    method DeInit__7MohGame
    method GetBackgroundThread__7MohGame
end_table _vt.7MohGame

begin_table _vt.4Game
    method _._4Game
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
end_table _vt.4Game

# User interface and memory card

begin_table _vt.14CFengInterface
    method GetPackageData__14CFengInterfacePCcPPUcRb
    method LocalizePackage__14CFengInterfaceP9FEPackage
    method LoadResources__14CFengInterfaceP9FEPackagelP17FEResourceRequest
    method UnloadResources__14CFengInterfaceP9FEPackagelP17FEResourceRequest
    method PackageWasLoaded__14CFengInterfaceP9FEPackage
    method PackageWillUnload__14CFengInterfaceP9FEPackage
    method UnloadUnreferencedLibrary__15FEGameInterfaceP9FEPackage
    method NotificationMessage__14CFengInterfaceUlP8FEObjectUlUl
    method NotifySoundMessage__14CFengInterfaceUlP8FEObjectUlUl
    method BeginPackageRendering__14CFengInterfaceP9FEPackage
    method EndPackageRendering__14CFengInterfaceP9FEPackage
    method GenerateRenderContext__14CFengInterfaceUsP8FEObject
    method GetContextTransform__14CFengInterfaceUsR9FEMatrix4
    method RenderObjectList__15FEGameInterfaceP17FEObjectListEntryUl
    method RenderObject__14CFengInterfaceP8FEObject
    method DrawMousePointer__15FEGameInterfaceR7FEMouse
    method GetViewTransformation__14CFengInterfaceP9FEMatrix4
    method GetJoyPadMask__14CFengInterfaceUc
    method GetMouseInfo__14CFengInterfaceR11FEMouseInfo
    method DoesPointTouchObject__15FEGameInterfaceffP8FEObject
    method SetCellData__15FEGameInterfaceP13FECodeListBoxUlUl
    method OutputWarning__15FEGameInterfacePCc17FEng_WarningLevel
    method DebugMessageQueued__14CFengInterfaceUlP8FEObjectP9FEPackageT2Ul
    method DebugMessageProcessed__14CFengInterfaceUlP8FEObjectT2P9FEPackageUl
    method DebugMessageBeginUpdate__15FEGameInterface
    method DebugMessageEndUpdate__15FEGameInterface
    method _._14CFengInterface
end_table _vt.14CFengInterface

begin_table _vt.10CPauseMenu
    method _._10CPauseMenu
    method Update__10CPauseMenuf
    method Draw__10CPauseMenu
    method ProcessUIEvent__10CPauseMenuUiUiP8FEObjectP9FEPackage
    method ProcessSoundEvent__10CPauseMenuUiUiP8FEObjectP9FEPackage
end_table _vt.10CPauseMenu

begin_table _vt.12ShellManager
    method GetPackageData__12ShellManagerPCcPPUcRb
    method LocalizePackage__12ShellManagerP9FEPackage
    method LoadResources__12ShellManagerP9FEPackagelP17FEResourceRequest
    method UnloadResources__12ShellManagerP9FEPackagelP17FEResourceRequest
    method PackageWasLoaded__12ShellManagerP9FEPackage
    method PackageWillUnload__12ShellManagerP9FEPackage
    method UnloadUnreferencedLibrary__15FEGameInterfaceP9FEPackage
    method NotificationMessage__12ShellManagerUlP8FEObjectUlUl
    method NotifySoundMessage__12ShellManagerUlP8FEObjectUlUl
    method BeginPackageRendering__12ShellManagerP9FEPackage
    method EndPackageRendering__12ShellManagerP9FEPackage
    method GenerateRenderContext__12ShellManagerUsP8FEObject
    method GetContextTransform__12ShellManagerUsR9FEMatrix4
    method RenderObjectList__12ShellManagerP17FEObjectListEntryUl
    method RenderObject__12ShellManagerP8FEObject
    method DrawMousePointer__15FEGameInterfaceR7FEMouse
    method GetViewTransformation__12ShellManagerP9FEMatrix4
    method GetJoyPadMask__12ShellManagerUc
    method GetMouseInfo__12ShellManagerR11FEMouseInfo
    method DoesPointTouchObject__15FEGameInterfaceffP8FEObject
    method SetCellData__15FEGameInterfaceP13FECodeListBoxUlUl
    method OutputWarning__15FEGameInterfacePCc17FEng_WarningLevel
    method DebugMessageQueued__12ShellManagerUlP8FEObjectP9FEPackageT2Ul
    method DebugMessageProcessed__12ShellManagerUlP8FEObjectT2P9FEPackageUl
    method DebugMessageBeginUpdate__15FEGameInterface
    method DebugMessageEndUpdate__15FEGameInterface
    method _._12ShellManager
end_table _vt.12ShellManager

begin_table _vt.18HandlerSplitScreen
    method _._18HandlerSplitScreen
    method Init__18HandlerSplitScreenPCc
    method HandleTick__14PackageHandler
    method HandleEvent__18HandlerSplitScreenUiP8FEObjectUl
    method HandleSoundEvent__14PackageHandlerUiP8FEObject
    method GotoNextScreen__18HandlerSplitScreen
end_table _vt.18HandlerSplitScreen

begin_table _vt.16HandlerMPProfile.Q211CMemoryCard8ScanTask, -80
    method _._16HandlerMPProfile, -80
    method Execute__16HandlerMPProfilePCcUi, -80
end_table _vt.16HandlerMPProfile.Q211CMemoryCard8ScanTask

begin_table _vt.16HandlerMPProfile
    method _._16HandlerMPProfile
    method Init__16HandlerMPProfilePCc
    method HandleTick__16HandlerMPProfile
    method HandleEvent__16HandlerMPProfileUiP8FEObjectUl
    method HandleSoundEvent__14PackageHandlerUiP8FEObject
end_table _vt.16HandlerMPProfile

begin_table _vt.20HandlerProfileSelect.Q211CMemoryCard8ScanTask, -80
    method _._20HandlerProfileSelect, -80
    method Execute__20HandlerProfileSelectPCcUi, -80
end_table _vt.20HandlerProfileSelect.Q211CMemoryCard8ScanTask

begin_table _vt.20HandlerProfileSelect
    method _._20HandlerProfileSelect
    method Init__14PackageHandlerPCc
    method HandleTick__20HandlerProfileSelect
    method HandleEvent__20HandlerProfileSelectUiP8FEObjectUl
    method HandleSoundEvent__14PackageHandlerUiP8FEObject
end_table _vt.20HandlerProfileSelect

begin_table _vt.18HandlerCoopProfile.Q211CMemoryCard8ScanTask, -80
    method _._18HandlerCoopProfile, -80
    method Execute__18HandlerCoopProfilePCcUi, -80
end_table _vt.18HandlerCoopProfile.Q211CMemoryCard8ScanTask

begin_table _vt.18HandlerCoopProfile
    method _._18HandlerCoopProfile
    method Init__18HandlerCoopProfilePCc
    method HandleTick__18HandlerCoopProfile
    method HandleEvent__18HandlerCoopProfileUiP8FEObjectUl
    method HandleSoundEvent__14PackageHandlerUiP8FEObject
end_table _vt.18HandlerCoopProfile

begin_table _vt.15HandlerLoadGame
    method _._15HandlerLoadGame
    method Init__14PackageHandlerPCc
    method HandleTick__14PackageHandler
    method HandleEvent__15HandlerLoadGameUiP8FEObjectUl
    method HandleSoundEvent__19HandlerSaveSlotBaseUiP8FEObject
    method OnCancel__19HandlerSaveSlotBase
    method OnAccept__15HandlerLoadGame
    method OnPush__19HandlerSaveSlotBase
    method OnPop__19HandlerSaveSlotBase
end_table _vt.15HandlerLoadGame

begin_table _vt.19HandlerSaveSlotBase
    method _._19HandlerSaveSlotBase
    method Init__14PackageHandlerPCc
    method HandleTick__14PackageHandler
    method HandleEvent__19HandlerSaveSlotBaseUiP8FEObjectUl
    method HandleSoundEvent__19HandlerSaveSlotBaseUiP8FEObject
    method OnCancel__19HandlerSaveSlotBase
    method OnAccept__19HandlerSaveSlotBase
    method OnPush__19HandlerSaveSlotBase
    method OnPop__19HandlerSaveSlotBase
end_table _vt.19HandlerSaveSlotBase

begin_table _vt.21HandlerSaveSlotSelect
    method _._21HandlerSaveSlotSelect
    method Init__14PackageHandlerPCc
    method HandleTick__14PackageHandler
    method HandleEvent__19HandlerSaveSlotBaseUiP8FEObjectUl
    method HandleSoundEvent__19HandlerSaveSlotBaseUiP8FEObject
    method OnCancel__21HandlerSaveSlotSelect
    method OnAccept__21HandlerSaveSlotSelect
    method OnPush__19HandlerSaveSlotBase
    method OnPop__21HandlerSaveSlotSelect
end_table _vt.21HandlerSaveSlotSelect

begin_table _vt.21HandlerLoadSlotSelect
    method _._21HandlerLoadSlotSelect
    method Init__14PackageHandlerPCc
    method HandleTick__14PackageHandler
    method HandleEvent__19HandlerSaveSlotBaseUiP8FEObjectUl
    method HandleSoundEvent__19HandlerSaveSlotBaseUiP8FEObject
    method OnCancel__21HandlerLoadSlotSelect
    method OnAccept__21HandlerLoadSlotSelect
    method OnPush__19HandlerSaveSlotBase
    method OnPop__19HandlerSaveSlotBase
end_table _vt.21HandlerLoadSlotSelect

begin_table _vt.18HandlerSaveProfile
    method _._18HandlerSaveProfile
    method Init__14PackageHandlerPCc
    method HandleTick__18HandlerSaveProfile
    method HandleEvent__18HandlerSaveProfileUiP8FEObjectUl
    method HandleSoundEvent__14PackageHandlerUiP8FEObject
end_table _vt.18HandlerSaveProfile

begin_table _vt.22HandlerOnlineFavorites
    method _._22HandlerOnlineFavorites
    method Init__14PackageHandlerPCc
    method HandleTick__14PackageHandler
    method HandleEvent__22HandlerOnlineFavoritesUiP8FEObjectUl
    method HandleSoundEvent__14PackageHandlerUiP8FEObject
end_table _vt.22HandlerOnlineFavorites

begin_table _vt.14CSaveGamePopup
    method _._14CSaveGamePopup
    method Update__14CSaveGamePopupf
    method Draw__14CSaveGamePopup
    method ProcessUIEvent__14CSaveGamePopupUiUiP8FEObjectP9FEPackage
    method ProcessSoundEvent__14CSaveGamePopupUiUiP8FEObjectP9FEPackage
    method OnUIEvent__14CSaveGamePopupUiP8FEObject
    method OnSoundEvent__14CSaveGamePopupUiP8FEObject
    method OnPush__14CSaveGamePopup
end_table _vt.14CSaveGamePopup

begin_table _vt.11CMemoryCard
    method _._11CMemoryCard
    method TellTheGamecubeToShutUp__11CMemoryCardb
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method IssueTRCScan__11CMemoryCardRQ211CMemoryCard8ScanTaskPCQ211CMemoryCard6Device
    method CheckTRCScan__11CMemoryCard
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method WasDataWritten__C11CMemoryCard
end_table _vt.11CMemoryCard

begin_table _vt.16CMemoryCardPopup
    method _._16CMemoryCardPopup
    method Update__14CSaveGamePopupf
    method Draw__14CSaveGamePopup
    method ProcessUIEvent__14CSaveGamePopupUiUiP8FEObjectP9FEPackage
    method ProcessSoundEvent__14CSaveGamePopupUiUiP8FEObjectP9FEPackage
    method OnUIEvent__16CMemoryCardPopupUiP8FEObject
    method OnSoundEvent__16CMemoryCardPopupUiP8FEObject
    method OnPush__16CMemoryCardPopup
end_table _vt.16CMemoryCardPopup

begin_table _vt.22CSaveGameKeyboardPopup
    method _._22CSaveGameKeyboardPopup
    method Update__14CSaveGamePopupf
    method Draw__14CSaveGamePopup
    method ProcessUIEvent__14CSaveGamePopupUiUiP8FEObjectP9FEPackage
    method ProcessSoundEvent__14CSaveGamePopupUiUiP8FEObjectP9FEPackage
    method OnUIEvent__22CSaveGameKeyboardPopupUiP8FEObject
    method OnSoundEvent__22CSaveGameKeyboardPopupUiP8FEObject
    method OnPush__14CSaveGamePopup
end_table _vt.22CSaveGameKeyboardPopup

begin_table _vt.23CSaveGameLanguageScreen
    method _._23CSaveGameLanguageScreen
    method Update__14CSaveGamePopupf
    method Draw__14CSaveGamePopup
    method ProcessUIEvent__14CSaveGamePopupUiUiP8FEObjectP9FEPackage
    method ProcessSoundEvent__14CSaveGamePopupUiUiP8FEObjectP9FEPackage
    method OnUIEvent__23CSaveGameLanguageScreenUiP8FEObject
    method OnSoundEvent__23CSaveGameLanguageScreenUiP8FEObject
    method OnPush__14CSaveGamePopup
end_table _vt.23CSaveGameLanguageScreen

begin_table _vt.13CMemoryCardGC
    method _._13CMemoryCardGC
    method TellTheGamecubeToShutUp__13CMemoryCardGCb
    method IssueStart__13CMemoryCardGC
    method CheckStart__13CMemoryCardGC
    method IssueSave__13CMemoryCardGCPCcUi
    method CheckSave__13CMemoryCardGC
    method SaveSuccessful__C13CMemoryCardGC
    method IssueLoad__13CMemoryCardGCPCcUi
    method CheckLoad__13CMemoryCardGC
    method LoadSuccessful__C13CMemoryCardGC
    method IssueScan__13CMemoryCardGCRQ211CMemoryCard8ScanTaskPCQ211CMemoryCard6Device
    method CheckScan__13CMemoryCardGC
    method IssueTRCScan__11CMemoryCardRQ211CMemoryCard8ScanTaskPCQ211CMemoryCard6Device
    method CheckTRCScan__11CMemoryCard
    method ProcessReply__13CMemoryCardGCUi
    method DefaultReply__C13CMemoryCardGC
    method DeclinedToSave__C13CMemoryCardGC
    method WasDataWritten__C11CMemoryCard
end_table _vt.13CMemoryCardGC

begin_table _vt.9CMCDevice
    method GetName__C9CMCDevice
    method GetIndex__C9CMCDevice
    method IsAvailable__C9CMCDevice
    method WasJustInserted__C9CMCDevice
    method WasJustRemoved__C9CMCDevice
    method GetStats__C9CMCDeviceRUiT1
    method GetStatus__C9CMCDevice
    method GetStatusText__C9CMCDevice
    method IssueCache__9CMCDevice
    method CheckCache__9CMCDevice
    method IsSelectable__C9CMCDevice
    method _._9CMCDevice
end_table _vt.9CMCDevice

# EAGL and video

begin_table _vt.Q24EALA10EAGLLoader
    method _._Q24EALA10EAGLLoader
end_table _vt.Q24EALA10EAGLLoader

begin_table _vt.Q24RCMP12VIDEO_DRIVER
    method _._Q24RCMP12VIDEO_DRIVER
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method CompleteDraw__Q24RCMP12VIDEO_DRIVER
end_table _vt.Q24RCMP12VIDEO_DRIVER

begin_table _vt.Q28EAGLAnim7FnCycle
    channel_header type=7FnCycle
    channel_motion eval=7FnCycle, sqt=7FnCycle, phase=7FnCycle
    channel_events event=7FnCycle
    channel_attributes
end_table _vt.Q28EAGLAnim7FnCycle

begin_table _vt.Q28EAGLAnim18FnRawLinearChannel
    channel_header type=18FnRawLinearChannel, checksum=15FnAnimMemoryMap
    channel_motion eval=18FnRawLinearChannel, length=18FnRawLinearChannel
    channel_events
    channel_attributes
    channel_map
end_table _vt.Q28EAGLAnim18FnRawLinearChannel

begin_table _vt.Q28EAGLAnim18FnCsisEventChannel
    channel_header type=18FnCsisEventChannel, checksum=15FnAnimMemoryMap
    channel_motion eval=18FnCsisEventChannel
    channel_events event=18FnCsisEventChannel
    channel_attributes
    channel_map set=18FnCsisEventChannel
end_table _vt.Q28EAGLAnim18FnCsisEventChannel

begin_table _vt.Q28EAGLAnim17FnRawEventChannel
    channel_header type=17FnRawEventChannel, checksum=15FnAnimMemoryMap
    channel_motion eval=17FnRawEventChannel
    channel_events event=17FnRawEventChannel
    channel_attributes
    channel_map set=17FnRawEventChannel
end_table _vt.Q28EAGLAnim17FnRawEventChannel

begin_table _vt.Q28EAGLAnim17MemoryPoolManager
    method _._Q28EAGLAnim17MemoryPoolManager
    method InitAux__Q28EAGLAnim17MemoryPoolManagerUi
    method CleanupAux__Q28EAGLAnim17MemoryPoolManager
    method GetMemoryPoolUsageAux__Q28EAGLAnim17MemoryPoolManager
    method GetFreePoolSizeAux__Q28EAGLAnim17MemoryPoolManager
    method NewBlockAux__Q28EAGLAnim17MemoryPoolManagerUi
    method DeleteBlockAux__Q28EAGLAnim17MemoryPoolManagerPv
    method NewBlockByIdxAux__Q28EAGLAnim17MemoryPoolManagerUs
    method DeleteBlockByIdxAux__Q28EAGLAnim17MemoryPoolManagerUsPv
    method NewFnAnimAux__Q28EAGLAnim17MemoryPoolManagerQ38EAGLAnim10AnimTypeId4Type
    method NewFnAnimAux__Q28EAGLAnim17MemoryPoolManagerPQ28EAGLAnim13AnimMemoryMap
    method DeleteFnAnimAux__Q28EAGLAnim17MemoryPoolManagerPQ28EAGLAnim6FnAnim
    method InitAnimMemoryMapAux__Q28EAGLAnim17MemoryPoolManagerPQ28EAGLAnim13AnimMemoryMap
    method ResetPoolAux__Q28EAGLAnim17MemoryPoolManager
end_table _vt.Q28EAGLAnim17MemoryPoolManager

begin_table _vt.Q28EAGLAnim11FnAnimSuper
    method _._Q28EAGLAnim11FnAnimSuper
end_table _vt.Q28EAGLAnim11FnAnimSuper

begin_table _vt.Q28EAGLAnim15FnAnimMemoryMap
    channel_header type=15FnAnimMemoryMap, checksum=15FnAnimMemoryMap
    channel_motion
    channel_events
    channel_attributes
    channel_map
end_table _vt.Q28EAGLAnim15FnAnimMemoryMap

begin_table _vt.Q28EAGLAnim17FnCompoundChannel
    channel_header type=17FnCompoundChannel, checksum=17FnCompoundChannel, fps=17FnCompoundChannel
    channel_motion eval=17FnCompoundChannel, length=17FnCompoundChannel, sqt=17FnCompoundChannel, phase=17FnCompoundChannel, velocity=17FnCompoundChannel
    channel_events event=17FnCompoundChannel, weights=17FnCompoundChannel, state=17FnCompoundChannel, pose=17FnCompoundChannel, time=17FnCompoundChannel
    channel_attributes phase=17FnCompoundChannel, attr=17FnCompoundChannel, bones=17FnCompoundChannel, aux=17FnCompoundChannel
    channel_map set=17FnCompoundChannel
end_table _vt.Q28EAGLAnim17FnCompoundChannel

begin_table _vt.Q28EAGLAnim13FnKeyQuatChan
    channel_header type=13FnKeyQuatChan, checksum=15FnAnimMemoryMap
    channel_motion eval=13FnKeyQuatChan, length=14FnKeyDeltaChan, sqt=13FnKeyQuatChan
    channel_events
    channel_attributes aux=13FnKeyQuatChan
    channel_map set=14FnKeyDeltaChan
end_table _vt.Q28EAGLAnim13FnKeyQuatChan

begin_table _vt.Q28EAGLAnim13FnKeyLerpChan
    channel_header type=13FnKeyLerpChan, checksum=15FnAnimMemoryMap
    channel_motion eval=13FnKeyLerpChan, length=14FnKeyDeltaChan, sqt=13FnKeyLerpChan
    channel_events
    channel_attributes aux=13FnKeyLerpChan
    channel_map set=14FnKeyDeltaChan
end_table _vt.Q28EAGLAnim13FnKeyLerpChan

begin_table _vt.Q28EAGLAnim14FnKeyDeltaChan
    channel_header type=14FnKeyDeltaChan, checksum=15FnAnimMemoryMap
    channel_motion length=14FnKeyDeltaChan
    channel_events
    channel_attributes
    channel_map set=14FnKeyDeltaChan
end_table _vt.Q28EAGLAnim14FnKeyDeltaChan

begin_table _vt.Q28EAGLAnim15FnDeltaQuatChan
    channel_header type=15FnDeltaQuatChan, checksum=15FnAnimMemoryMap
    channel_motion eval=15FnDeltaQuatChan, length=11FnDeltaChan, sqt=15FnDeltaQuatChan
    channel_events
    channel_attributes aux=15FnDeltaQuatChan
    channel_map set=11FnDeltaChan
end_table _vt.Q28EAGLAnim15FnDeltaQuatChan

begin_table _vt.Q28EAGLAnim15FnDeltaLerpChan
    channel_header type=15FnDeltaLerpChan, checksum=15FnAnimMemoryMap
    channel_motion eval=15FnDeltaLerpChan, length=11FnDeltaChan, sqt=15FnDeltaLerpChan, velocity=15FnDeltaLerpChan
    channel_events weights=15FnDeltaLerpChan
    channel_attributes aux=15FnDeltaLerpChan
    channel_map set=11FnDeltaChan
end_table _vt.Q28EAGLAnim15FnDeltaLerpChan

begin_table _vt.Q28EAGLAnim11FnDeltaChan
    channel_header type=11FnDeltaChan, checksum=15FnAnimMemoryMap
    channel_motion length=11FnDeltaChan
    channel_events
    channel_attributes
    channel_map set=11FnDeltaChan
end_table _vt.Q28EAGLAnim11FnDeltaChan

begin_table _vt.Q28EAGLAnim16FnRawPoseChannel
    channel_header type=16FnRawPoseChannel, checksum=15FnAnimMemoryMap
    channel_motion eval=16FnRawPoseChannel, length=16FnRawPoseChannel, sqt=16FnRawPoseChannel
    channel_events
    channel_attributes
    channel_map
end_table _vt.Q28EAGLAnim16FnRawPoseChannel

begin_table _vt.Q28EAGLAnim13FnPoseBlender
    channel_header type=13FnPoseBlender
    channel_motion eval=13FnPoseBlender, sqt=13FnPoseBlender
    channel_events
    channel_attributes
end_table _vt.Q28EAGLAnim13FnPoseBlender

# Realmc

begin_table _vt.Q26Realmc11GCInterface
    method AddRef__Q26Realmc12InterfaceImp
    method Release__Q26Realmc12InterfaceImp
    method TrcStartGame__Q26Realmc11GCInterfaceRCQ26Realmc13StartGameInfo
    method TrcCardExists__Q26Realmc11GCInterfaceRCQ26Realmc6CardID
    method TrcGetCardInfo__Q26Realmc11GCInterfaceRCQ26Realmc6CardID
    method TrcLoadFile__Q26Realmc11GCInterfaceRCQ26Realmc6CardIDRCQ26Realmc8FileInfo
    method TrcSaveFile__Q26Realmc11GCInterfaceRCQ26Realmc6CardIDRCQ26Realmc8FileInfo
    method TrcDeleteFile__Q26Realmc11GCInterfaceRCQ26Realmc6CardIDRCQ26Realmc8FileInfo
    method TrcListFiles__Q26Realmc11GCInterfaceRCQ26Realmc6CardIDRCQ26Realmc8FileInfo
    method CardExists__Q26Realmc11GCInterfaceRCQ26Realmc6CardID
    method GetCardInfo__Q26Realmc11GCInterfaceRCQ26Realmc6CardID
    method OpenFile__Q26Realmc11GCInterfaceRCQ26Realmc6CardIDRCQ26Realmc8FileInfoQ26Realmc12FileOpenMode
    method CloseFile__Q26Realmc11GCInterfacePQ26Realmc18OpenFileDescriptor
    method DeleteFile__Q26Realmc11GCInterfaceRCQ26Realmc6CardIDPCcT2
    method Read__Q26Realmc11GCInterfacePQ26Realmc18OpenFileDescriptorPvi
    method Write__Q26Realmc11GCInterfacePQ26Realmc18OpenFileDescriptorPvi
    method Seek__Q26Realmc11GCInterfacePQ26Realmc18OpenFileDescriptoriQ26Realmc8SeekFrom
    method Flush__Q26Realmc11GCInterfacePQ26Realmc18OpenFileDescriptor
    method SetFileAttribute__Q26Realmc11GCInterfaceRCQ26Realmc6CardIDPCcT2Q26Realmc13FileAttribute
    method FindFile__Q26Realmc11GCInterfaceRCQ26Realmc6CardIDPCcT2
    method GetMessage__Q26Realmc11GCInterfacei
    method SendMessage__Q26Realmc11GCInterfaceQ26Realmc11UserMessagei
    method SetTrcMessageFile__Q26Realmc11GCInterfacePCv
    method IsBusy__Q26Realmc11GCInterface
    method GetCardName__Q26Realmc11GCInterfaceRCQ26Realmc6CardID
    method GetBlockSize__Q26Realmc11GCInterfaceRCQ26Realmc6CardID
    method GetBlockCalculator__Q26Realmc11GCInterface
    method _._Q26Realmc11GCInterface
    method Mount__Q26Realmc11GCInterfaceRCQ26Realmc6CardID
    method Unmount__Q26Realmc11GCInterfaceRCQ26Realmc6CardID
    method ClearTask__Q26Realmc11GCInterface
end_table _vt.Q26Realmc11GCInterface

begin_table _vt.Q26Realmc17TaskTrcDeleteFile
    method Init__Q26Realmc7TaskTrcb
    method Clear__Q26Realmc17TaskTrcDeleteFile
end_table _vt.Q26Realmc17TaskTrcDeleteFile

begin_table _vt.Q26Realmc15TaskTrcLoadFile
    method Init__Q26Realmc7TaskTrcb
    method Clear__Q26Realmc15TaskTrcLoadFile
end_table _vt.Q26Realmc15TaskTrcLoadFile

begin_table _vt.Q26Realmc16TaskTrcListFiles
    method Init__Q26Realmc7TaskTrcb
    method Clear__Q26Realmc16TaskTrcListFiles
end_table _vt.Q26Realmc16TaskTrcListFiles

begin_table _vt.Q26Realmc15TaskTrcSaveFile
    method Init__Q26Realmc7TaskTrcb
    method Clear__Q26Realmc15TaskTrcSaveFile
end_table _vt.Q26Realmc15TaskTrcSaveFile

begin_table _vt.Q26Realmc18TaskTrcGetCardInfo
    method Init__Q26Realmc7TaskTrcb
    method Clear__Q26Realmc18TaskTrcGetCardInfo
end_table _vt.Q26Realmc18TaskTrcGetCardInfo

begin_table _vt.Q26Realmc16TaskTrcStartGame
    method Init__Q26Realmc7TaskTrcb
    method Clear__Q26Realmc16TaskTrcStartGame
end_table _vt.Q26Realmc16TaskTrcStartGame

begin_table _vt.Q26Realmc7TaskTrc
    method Init__Q26Realmc7TaskTrcb
    method Clear__Q26Realmc7TaskTrc
end_table _vt.Q26Realmc7TaskTrc

begin_table _vt.Q26Realmc6GcTask
    method Init__Q26Realmc6GcTaskb
end_table _vt.Q26Realmc6GcTask

begin_table _vt.Q26Realmc11TaskManager
    method StartTask__Q26Realmc11TaskManagerPQ26Realmc4Task
    method EndTask__Q26Realmc11TaskManagerPQ26Realmc4Task
    method UpdateCurrentTask__Q26Realmc11TaskManager
end_table _vt.Q26Realmc11TaskManager

begin_table _vt.Q26Realmc16GcFileDescriptor
    method Clear__Q26Realmc16GcFileDescriptor
    method Init__Q26Realmc16GcFileDescriptorRCQ26Realmc6CardIDRCQ26Realmc8FileInfoQ26Realmc12FileOpenMode
end_table _vt.Q26Realmc16GcFileDescriptor

begin_table _vt.Q26Realmc17CmnFileDescriptor
    method Clear__Q26Realmc17CmnFileDescriptor
    method Init__Q26Realmc17CmnFileDescriptorRCQ26Realmc6CardIDRCQ26Realmc8FileInfoQ26Realmc12FileOpenMode
end_table _vt.Q26Realmc17CmnFileDescriptor

begin_table _vt.Q26Realmc12InterfaceImp
    method AddRef__Q26Realmc12InterfaceImp
    method Release__Q26Realmc12InterfaceImp
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
    method _._Q26Realmc12InterfaceImp
    method __pure_virtual
    method __pure_virtual
    method __pure_virtual
end_table _vt.Q26Realmc12InterfaceImp
