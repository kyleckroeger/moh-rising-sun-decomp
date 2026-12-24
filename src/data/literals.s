# Shared read-only literal patterns observed in GR8E69. The sections identify
# individual runs by address, without assigning them to translation units.
# Each occurrence has its own storage, even if two runs are identical.

.macro literal key, value
    .macro emit_\key
        .asciz "\value"
        .balign 4
    .endm
.endm

literal BadAlloc, "bad_alloc"
literal GCBuffer, "EAGL::GCBuffer::mbegin"
literal ModelView, "EAGL::ViewPort::gpModelViewMatrix"
literal PreMorph, "PreMorph"
literal Morph, "Morph"
literal ClearMorph, "ClearMorph"
literal Sphere, "source/volume/sphere.h:29"
literal Memory, "source/tl/dwi_memory.h:56"
literal Frustum, "source/volume/frustum.h:20"
literal FEStandard, "source/FEngine/FEngStandard.h:25"
literal RightHand, "rt_hand"
literal CRC250, "source/system/crc.h:250"
literal CRC259, "source/system/crc.h:259"
literal CRC268, "source/system/crc.h:268"
literal CRC241, "source/system/crc.h:241"
literal FEString, "source/FEngine/FEString.h:98"
literal FESimpleImage, "source/FEngine/FESimpleImage.h:30"
literal FEImage, "source/FEngine/FEImage.h:54"
literal Camera, "EAGL::ViewPort::gpViewMatrix"
literal Parameters, "Parameters"
literal MVMatrix, "MVMatrix"
literal Coordinates, "Coordinates"
literal State, "State"
literal CheckList, "ASSERT - Display List address is out of bounds\n"
literal CheckCoord, "ASSERT - Coordinate address is out of bounds\n"
literal ViewMatrix, "ViewMatrix"
literal Colours, "Colours"
literal CheckColour, "ASSERT - Colour address is out of bounds\n"
literal CheckUV0, "ASSERT - Texture0 UV address is out of bounds\n"
literal Normals, "Normals"
literal CheckNormal, "ASSERT - Normal address is out of bounds\n"
literal RenderFlags, "RenderFlags"
literal GeomMat0, "GeomName_MatAnim0"
literal FEGroup, "source/FEngine/FEGroup.h:31"
literal LightBlock, "g_pMOHLightBlock"
literal Texture, "Texture"
literal LightSources, "LightSources"
literal CompartmentLights, "Compartment::Lights"
literal Lights, "Lights"
literal Offset, "Offset"
literal GeomLights, "GeomName_ActiveLights"
literal GeomIndex, "GeomName_ComputationIndex"
literal ComputationIndex, "ComputationIndex"
literal GeomTexture, "GeomName_Texture"
literal UV1, "UV1"
literal GeomMat1, "GeomName_MatAnim1"
literal CheckUV1, "ASSERT - Texture1 UV address is out of bounds\n"
literal AnimationOperation, "EALA::Character::AnimationOperation"
literal MessageOperation, "EALA::Character::MessageOperation"
literal TransitionOperation, "EALA::Character::TransitionOperation"
literal CompoundOperation, "EALA::Character::CompoundOperation"
literal SequenceOperator, "EALA::Character::SequenceOperator"
literal RandomOperator, "EALA::Character::RandomOperator"
literal SelectionOperator, "EALA::Character::SelectionOperator"
literal MatrixBlendOperator, "EALA::Character::MatrixBlendOperator"
literal LinearBlendOperator, "EALA::Character::LinearBlendOperator"
literal TurnOperator, "EALA::Character::TurnOperator"
literal ScriptOperator, "EALA::Character::ScriptOperator"
literal AuthoredTransitionOperator, "EALA::Character::AuthoredTransitionOperator"
literal SimpleOperand, "EALA::Character::SimpleOperand"
literal WeightedOperand, "EALA::Character::WeightedOperand"
literal MatrixBlendOperand, "EALA::Character::MatrixBlendOperand"
literal TurnOperand, "EALA::Character::TurnOperand"
literal FEListBox, "source/FEngine/FEListBox.h:174"
literal GeomTexture1, "GeomName_Texture1"
literal BasicString, "basic_string"
literal Texture1, "Texture1"
literal ThreeStrings, "sss"
literal FourStrings, "ssss"
literal TwoStrings, "ssdd"
literal TwoStringsLong, "ssddsdd"
literal AnimationBuffer, "EAGLAnimationBuffer"

.macro emit_CharacterTypes
    emit_AnimationOperation
    emit_MessageOperation
    emit_TransitionOperation
    emit_CompoundOperation
    emit_SequenceOperator
    emit_RandomOperator
    emit_SelectionOperator
    emit_MatrixBlendOperator
    emit_LinearBlendOperator
    emit_TurnOperator
    emit_ScriptOperator
    emit_AuthoredTransitionOperator
    emit_SimpleOperand
    emit_WeightedOperand
    emit_MatrixBlendOperand
    emit_TurnOperand
.endm

.macro emit_Volume
    emit_Sphere
    emit_Frustum
    emit_RightHand
.endm

.macro emit_MorphOps
    emit_PreMorph
    emit_Morph
    emit_ClearMorph
.endm

.macro emit_CrcHeader
    emit_CRC241
    emit_CRC250
    emit_CRC259
    emit_CRC268
.endm

.macro emit_Buffer
    emit_GCBuffer
    emit_ModelView
.endm

.macro emit_FrontEnd
    emit_FEStandard
    emit_FEString
.endm

.macro emit_VertexChecks
    emit_CheckCoord
    emit_CheckColour
    emit_CheckNormal
    emit_CheckUV0
.endm

.macro emit_Formats
    emit_ThreeStrings
    emit_FourStrings
    emit_TwoStrings
    emit_TwoStringsLong
.endm

.macro pool address, parts:vararg
    .section .rodata.pool_\address,"a",@progbits
    .balign 4
    .globl pool_\address
    .type pool_\address, @object
pool_\address:
    .irp part,\parts
        emit_\part
    .endr
    .size pool_\address, . - pool_\address
.endm


.irp addr, 8029e308, 8029eaa8, 802a0b08, 802a13a8, 802a14d8, 802a1648, 802a23d0, 802a29d8
    pool \addr, BadAlloc, Memory, Buffer, MorphOps, Volume
.endr
.irp addr, 802a2af0, 802a2cd4, 802a2da4, 802a2f5c, 802a30ac, 802a3264, 802a33d8, 802a35b4
    pool \addr, BadAlloc, Memory, Buffer, MorphOps, Volume
.endr
.irp addr, 802a36a0, 802a3fd4, 802a4200, 802a46d8, 802a48a8, 802a4afc, 802a4cd8, 802a4f90
    pool \addr, BadAlloc, Memory, Buffer, MorphOps, Volume
.endr
.irp addr, 802a50c8, 802a51b0, 802a60a8, 802a6170, 802a6250, 802a7588, 802a9f00, 802a9ff0
    pool \addr, BadAlloc, Memory, Buffer, MorphOps, Volume
.endr
.irp addr, 802aa0c8, 802aa360, 802aa614, 802ab748, 802ab810, 802ac470, 802b6f60
    pool \addr, BadAlloc, Memory, Buffer, MorphOps, Volume
.endr


.irp addr, 80299154, 802993f0, 8029a008, 8029aa78, 8029b154, 8029b264, 8029c870, 8029cae8
    pool \addr, BadAlloc
.endr
.irp addr, 8029cb18, 8029d068, 8029e260, 802a0180, 802a207c, 802a4998, 802a7a58, 802a9e30
    pool \addr, BadAlloc
.endr
.irp addr, 802aa1b8, 802aa458, 802ab900, 802ac684, 802acf70, 802acfd8, 802ad4e8, 802b5e30
    pool \addr, BadAlloc
.endr
.irp addr, 802b6170, 802b7354, 802b7888, 802b83e4
    pool \addr, BadAlloc
.endr


.irp addr, 8029dd10, 802a18a0, 802a2150, 802a3780, 802a38bc, 802a39f4, 802a3b2c, 802a3c68
    pool \addr, BadAlloc, Memory, Buffer, MorphOps, Volume, CrcHeader
.endr
.irp addr, 802a3da4, 802a527c, 802a6318, 802a6ad0, 802a6e40, 802a92a0
    pool \addr, BadAlloc, Memory, Buffer, MorphOps, Volume, CrcHeader
.endr


.irp addr, 80299500, 8029b194, 8029b2d0, 802a6c60, 802a7730, 802a7ec4
    pool \addr, BadAlloc, CrcHeader
.endr


.irp addr, 8029bbdc, 8029be58, 8029c0e0, 8029c3bc, 8029cb48, 8029cdec
    pool \addr, BadAlloc, CharacterTypes
.endr


.irp addr, 8029ffe8, 802a96c8, 802a99b8, 802ac558
    pool \addr, BadAlloc, Memory, Sphere, Buffer, MorphOps, Frustum, RightHand, CrcHeader
.endr

pool 80299978, BadAlloc, Buffer
pool 8029a1a8, BadAlloc, Buffer
pool 8029f5b8, BadAlloc, Buffer, MorphOps, Memory, Volume
pool 802a0fd0, BadAlloc, Buffer, MorphOps, Memory, Volume
pool 8029b3ac, BadAlloc, Buffer, MorphOps, CrcHeader
pool 8029c638, BadAlloc, Buffer, MorphOps, CrcHeader
pool 8029d088, BadAlloc, Memory
pool 802a8be8, BadAlloc, Memory
pool 8029d480, BadAlloc, Memory, Buffer, MorphOps, Sphere, Frustum
pool 8029f680, BadAlloc, Memory, Buffer, MorphOps, Sphere, Frustum
pool 802a28e8, BadAlloc, Memory, Sphere, Buffer, MorphOps, Frustum, RightHand
pool 802a8ea8, BadAlloc, Memory, Sphere, Buffer, MorphOps, Frustum, RightHand
pool 802a8980, BadAlloc, BadAlloc
pool 8029b494, BadAlloc, BadAlloc, Buffer
pool 802a2be0, BadAlloc, BadAlloc, Memory, Buffer, MorphOps, Volume
pool 802b739c, BadAlloc, Buffer, BadAlloc, CrcHeader, BadAlloc
pool 802a04a8, BadAlloc, Buffer, MorphOps
pool 802a87f4, BadAlloc, Buffer, MorphOps, Volume, CrcHeader
pool 80299d60, BadAlloc, Buffer, MorphOps, Memory, Sphere
pool 802a7abc, BadAlloc, Buffer, MorphOps, Memory, Sphere, Frustum
pool 802a0740, BadAlloc, Buffer, MorphOps, Memory, Volume, CrcHeader, FrontEnd, FESimpleImage, FEImage
pool 80299b28, BadAlloc, Buffer, MorphOps, Memory, CrcHeader
pool 8029a890, BadAlloc, Buffer, MorphOps, Memory, CrcHeader, Sphere
pool 8029e6b8, BadAlloc, Buffer, MorphOps, Memory, CrcHeader, Volume, AnimationBuffer, Camera, LightBlock
pool 80299ea0, BadAlloc, Buffer, MorphOps, CrcHeader, Memory
pool 802b5c58, BadAlloc, Buffer, MorphOps, CrcHeader, Camera, LightBlock
pool 8029a290, BadAlloc, Buffer, Memory, CrcHeader
pool 802a54e0, BadAlloc, Memory, Buffer, MorphOps
pool 802a1d28, BadAlloc, Memory, Buffer, MorphOps, Volume, Memory, BadAlloc, Buffer, MorphOps, Volume
pool 802adc78, BadAlloc, Memory, Buffer, MorphOps, Volume, FrontEnd, FESimpleImage, FEImage, FEGroup
pool 802a40a0, BadAlloc, Memory, Buffer, MorphOps, CrcHeader
pool 802a811c, BadAlloc, Memory, Sphere, Buffer, MorphOps
pool 8029ed38, BadAlloc, Memory, Sphere, Buffer, MorphOps, Frustum
pool 802ac6a0, BadAlloc, Memory, Sphere, Buffer, MorphOps, Frustum, RightHand, FrontEnd, FESimpleImage, FEImage, CrcHeader
pool 80299198, BadAlloc, Memory, Sphere, Buffer, MorphOps, Frustum, RightHand, CrcHeader, FrontEnd, FESimpleImage, FEImage
pool 802ae580, BadAlloc, FEStandard
pool 802ad428, BadAlloc, FrontEnd
pool 802a1c88, BadAlloc, FrontEnd, FESimpleImage
pool 802a1b58, BadAlloc, FrontEnd, FESimpleImage, FEImage
pool 802aa894, BadAlloc, CrcHeader, Buffer, MorphOps, Volume
pool 802a7d14, BadAlloc, CrcHeader, Sphere, Buffer, MorphOps, Frustum, RightHand
pool 8029a7a0, BadAlloc, CrcHeader, Memory
pool 802a78a0, BadAlloc, CrcHeader, Memory, Sphere
pool 8029b634, BadAlloc, CharacterTypes, CrcHeader

.irp addr, 802ba128, 802ba344, 802ba5bc, 802ba82c, 802baaf8, 802bad18, 802baf38, 802bb154
    pool \addr, Buffer, Camera, LightBlock, Parameters, MVMatrix, ViewMatrix, LightSources, Coordinates, Colours, Normals
.endr
.irp addr, 802bb3c4
    pool \addr, Buffer, Camera, LightBlock, Parameters, MVMatrix, ViewMatrix, LightSources, Coordinates, Colours, Normals
.endr


.irp addr, 802b8898, 802b8ae4, 802b8d94, 802b9004, 802b92ac, 802b95b8, 802b9864, 802b9aac
    pool \addr, Buffer, Camera, CompartmentLights, Parameters, MVMatrix, ViewMatrix, Lights, Coordinates, Colours, Normals
.endr
.irp addr, 802b9d50
    pool \addr, Buffer, Camera, CompartmentLights, Parameters, MVMatrix, ViewMatrix, Lights, Coordinates, Colours, Normals
.endr


.irp addr, 802a20a4, 802a49c0, 802a9e58, 802aa480, 802b78b0
    pool \addr, Buffer, MorphOps, Volume
.endr


.irp addr, 802b6130, 802b8594, 802bd928, 802bdc20
    pool \addr, Buffer
.endr


.irp addr, 802a7820, 802bd868, 802beae0
    pool \addr, GCBuffer
.endr


.irp addr, 802bbd90, 802bbe90, 802be210
    pool \addr, Buffer, MorphOps
.endr

pool 802a0ca8, Buffer, MorphOps, BadAlloc
pool 802a1780, Buffer, MorphOps, BadAlloc
pool 802a01a8, Buffer, MorphOps, Volume, CrcHeader
pool 802aa1e0, Buffer, MorphOps, Volume, CrcHeader
pool 802bb5ec, GCBuffer, AnimationBuffer, ModelView, Camera, LightBlock, Parameters
pool 802bb7d0, GCBuffer, AnimationBuffer, ModelView, Camera, LightBlock, Parameters
pool 802bdaa8, GCBuffer, GCBuffer
pool 802a8c68, Buffer, BadAlloc, Memory, Sphere, MorphOps, Frustum, RightHand, CrcHeader
pool 8029a5d0, Buffer, MorphOps, BadAlloc, Memory, Sphere
pool 802ab928, Buffer, MorphOps, Volume, BadAlloc, Memory, Buffer, MorphOps, Volume, BadAlloc, Memory, Sphere, Buffer, MorphOps, Frustum, RightHand, CrcHeader, FrontEnd, FESimpleImage, FEImage
pool 802bbc14, Buffer, Camera, Parameters, MVMatrix, ViewMatrix, Coordinates, Normals
pool 802b9fa8, Buffer, Camera, LightBlock, Parameters, MVMatrix, ViewMatrix, LightSources, Coordinates, Colours, State, ComputationIndex, CheckList
pool 802b86f8, Buffer, Camera, CompartmentLights, Parameters, MVMatrix, ViewMatrix, Lights, Coordinates, Colours, State, Offset, GeomLights, GeomIndex, CheckList
pool 802bbac8, Buffer, Parameters, MVMatrix, Coordinates, Colours
pool 802bb9b8, Buffer, Parameters, MVMatrix, Coordinates, Colours, State, CheckList, CheckCoord, CheckColour
pool 802bdafc, MorphOps
pool 802ad000, Sphere, Buffer, MorphOps, Frustum, RightHand, CrcHeader, FrontEnd, FESimpleImage, FEImage
pool 802a0d2c, Volume, CrcHeader

.irp addr, 802a1eec, 802a1fb4, 802a4dec
    pool \addr, Memory, BadAlloc, Buffer, MorphOps, Volume
.endr


.irp addr, 8029ad90, 802a7f8c, 802a83e0
    pool \addr, Memory, Sphere, BadAlloc, CrcHeader
.endr

pool 802a4f14, Memory
pool 802a7e8c, Memory
pool 8029aeb8, Memory, Sphere, BadAlloc
pool 802a85f8, Memory, Sphere, BadAlloc
pool 802a0598, Memory, Sphere, BadAlloc, Buffer, MorphOps, Frustum, RightHand, CrcHeader
pool 802a8a08, Memory, Sphere, BadAlloc, Buffer, MorphOps, Frustum, RightHand, CrcHeader
pool 802a469c, Memory, BadAlloc
pool 8029d0c0, Memory, BadAlloc, Buffer, MorphOps, Volume, CrcHeader
pool 80299790, Memory, BadAlloc, Sphere, Buffer, MorphOps
pool 802abed0, Memory, BadAlloc, Sphere, Buffer, MorphOps, Frustum, RightHand
pool 802a9850, Memory, BadAlloc, Sphere, Buffer, MorphOps, Frustum, RightHand, CrcHeader
pool 8029a030, Memory, BadAlloc, Sphere, Frustum, Buffer, MorphOps, CrcHeader
pool 802a84e4, Memory, BadAlloc, Sphere, CrcHeader
pool 8029aaac, Memory, Buffer, MorphOps, Sphere, Frustum, CrcHeader, Camera
pool 802a8720, Memory, Sphere, BadAlloc, Buffer, MorphOps
pool 8029d390, Memory, Sphere, BadAlloc, Buffer, MorphOps, Frustum, RightHand
pool 802b4d34, Memory, Sphere, Buffer, MorphOps, Frustum, RightHand

.irp addr, 80297100, 802972e8, 8029736c, 802974f0, 80297530, 80297824, 802979b4, 80297ab0
    pool \addr, FEStandard
.endr
.irp addr, 80297cb8, 802983c0, 80298868, 802988f8, 802ad910
    pool \addr, FEStandard
.endr


.irp addr, 802b10f8, 802b18f8, 802b2528, 802b2774, 802b2dc8, 802b2f08, 802b368c, 802b3ca8
    pool \addr, FrontEnd, BadAlloc, FESimpleImage
.endr
.irp addr, 802b3dd0, 802b41b0, 802b4468, 802b4f44, 802b58c0
    pool \addr, FrontEnd, BadAlloc, FESimpleImage
.endr


.irp addr, 802ad93c, 802b0f9c, 802b16a0, 802b1c00, 802b2054, 802b3474, 802b3540, 802b5038
    pool \addr, FrontEnd, FESimpleImage, BadAlloc
.endr
.irp addr, 802b50e0, 802b5764, 802b5968
    pool \addr, FrontEnd, FESimpleImage, BadAlloc
.endr


.irp addr, 802b1e1c, 802b2258, 802b2894, 802b317c, 802b3bc8, 802b48a8, 802b4a74, 802b5570
    pool \addr, FrontEnd, BadAlloc, FESimpleImage, FEImage
.endr


.irp addr, 802b5394, 802b6448, 802b65f8, 802b6c90, 802b6d94, 802b6ecc
    pool \addr, FrontEnd, FESimpleImage, BadAlloc, FEImage
.endr


.irp addr, 802b11f0, 802b1464, 802b35d4, 802b3890
    pool \addr, FrontEnd, FEGroup, BadAlloc, FESimpleImage
.endr


.irp addr, 802973ac, 802979f4, 802982e4
    pool \addr, FEStandard, FEStandard
.endr

pool 8029844c, FrontEnd
pool 802984b0, FrontEnd
pool 80297438, FEStandard, FEStandard, FEStandard
pool 80297f70, FEStandard, FEStandard, FEListBox, FEGroup
pool 802b43d8, FrontEnd, BadAlloc
pool 802b4638, FrontEnd, BadAlloc, Memory, Sphere, Buffer, MorphOps, Frustum, RightHand, FESimpleImage, FEImage
pool 802b32e0, FrontEnd, BadAlloc, FrontEnd, FESimpleImage, BadAlloc
pool 802b5448, FrontEnd, BadAlloc, FESimpleImage, FEImage, FrontEnd, BadAlloc, FESimpleImage
pool 802a5604, FrontEnd, FESimpleImage
pool 802b5aa0, FrontEnd, FESimpleImage, BadAlloc, Memory, Buffer, MorphOps, Volume, CrcHeader
pool 802b6208, FrontEnd, FESimpleImage, BadAlloc, FEImage, Memory, Buffer, MorphOps, Volume
pool 802ad9c0, FrontEnd, FESimpleImage, BadAlloc, FEImage, Memory, Sphere, Buffer, MorphOps, Frustum, RightHand
pool 802b6720, FrontEnd, FESimpleImage, BadAlloc, FEImage, CrcHeader
pool 802ad4f8, FrontEnd, FESimpleImage, BadAlloc, FEImage, FEGroup
pool 802b6954, FrontEnd, FESimpleImage, BadAlloc, FEImage, FEGroup, CrcHeader
pool 802b1768, FrontEnd, FESimpleImage, BadAlloc, FEGroup
pool 802b1388, FrontEnd, FEGroup, FESimpleImage, BadAlloc
pool 802b0700, FrontEnd, FEGroup, FESimpleImage, BadAlloc, FEImage
pool 802b05d0, FrontEnd, FEGroup, FEImage, BadAlloc, FESimpleImage
pool 80297db0, FEStandard, FEImage, FEGroup, FEString, FEListBox
pool 80297614, FEStandard, FEListBox
pool 80297190, FEStandard, FEListBox, FEString
pool 80297b50, FEStandard, FEListBox, FEGroup
pool 802b66a0, CRC250, CRC259, CRC268
pool 802a557c, CRC250, CRC259, CRC268, Sphere, Frustum
pool 802abfac, CRC250, CRC259, CRC268, FrontEnd, FESimpleImage, FEImage

.irp addr, 8029edfc, 8029f744, 802a7c10, 802adb0c, 802adde0
    pool \addr, CrcHeader
.endr

pool 802998a8, CrcHeader, BadAlloc
pool 802b7df8, CrcHeader, BadAlloc
pool 8029b4ec, CrcHeader, BadAlloc, Buffer
pool 802a2498, CrcHeader, BadAlloc, Memory, Buffer, MorphOps, Volume
pool 80298984, CrcHeader, BadAlloc, Memory, Sphere, Buffer, MorphOps, Frustum, RightHand
pool 802b75f4, CrcHeader, BadAlloc, FrontEnd, FESimpleImage, FEImage, Buffer, BadAlloc
pool 8029a400, CrcHeader, Buffer, MorphOps, BadAlloc, CrcHeader
pool 802a8200, CrcHeader, Memory, BadAlloc, Sphere
pool 80297cfc, FEImage
pool 80298568, FEImage
pool 802bb694, MVMatrix, ViewMatrix, LightSources, Coordinates, Normals
pool 802bb878, MVMatrix, ViewMatrix, LightSources, Coordinates, Normals

.irp addr, 802ba1ec, 802babbc, 802baddc, 802baffc, 802bb488
    pool \addr, State, Texture, RenderFlags, ComputationIndex, GeomMat0, CheckList
.endr


.irp addr, 802b8954, 802b9920, 802b9e0c
    pool \addr, State, GeomTexture, Offset, RenderFlags, GeomLights, GeomMat0, GeomIndex, CheckList
.endr

pool 802ba8f8, State, Texture, Texture1
pool 802b9370, State, GeomTexture, GeomTexture1
pool 802b8e50, State, GeomTexture, GeomTexture1, Offset, RenderFlags, GeomLights, GeomMat0, GeomIndex, CheckList
pool 802ba97c, CheckList

.irp addr, 802b8a18, 802b8f34, 802b99d8, 802b9ed0, 802ba278, 802bac48, 802bae68, 802bb080
    pool \addr, VertexChecks
.endr
.irp addr, 802bb514
    pool \addr, VertexChecks
.endr


.irp addr, 802b8c90, 802b91b0, 802b9484, 802b9764, 802b9c4c, 802ba4b8, 802ba730, 802ba9c4
    pool \addr, VertexChecks, CheckUV1
.endr
.irp addr, 802bb2c0
    pool \addr, VertexChecks, CheckUV1
.endr

pool 802b882c, CheckCoord, CheckColour
pool 802ba0bc, CheckCoord, CheckColour
pool 802bb724, CheckCoord, CheckNormal, CheckUV0
pool 802bb908, CheckCoord, CheckNormal, CheckUV0
pool 802ba920, RenderFlags, ComputationIndex, GeomMat0, GeomMat1
pool 80298510, FEGroup, FEListBox
pool 802bb6d4, Texture, State, CheckList
pool 802bb8b8, Texture, State, CheckList
pool 802bbb34, Texture, State, CheckList, CheckCoord, CheckColour, CheckUV0
pool 802bbcac, Texture, State, CheckList, CheckCoord, CheckNormal, CheckUV0
pool 802b93b4, Offset, RenderFlags, GeomLights, GeomMat0, GeomMat1
pool 802b941c, GeomIndex, CheckList

.irp addr, 802b8ba0, 802b90c0, 802b9674, 802b9b68
    pool \addr, UV1, State, GeomTexture, GeomTexture1, Offset, RenderFlags, GeomLights, GeomMat0, GeomMat1, GeomIndex, CheckList
.endr


.irp addr, 802ba408, 802ba680, 802bb218
    pool \addr, UV1, State, Texture, Texture1, RenderFlags, ComputationIndex, GeomMat0, GeomMat1, CheckList
.endr

pool 802b9368, UV1
pool 802ba8f0, UV1
pool 802a6e28, BasicString
pool 802a9084, BasicString, BadAlloc, Memory, Sphere, Buffer, MorphOps, Frustum, RightHand
pool 802b7f44, BasicString, BadAlloc, CrcHeader
pool 8029b95c, BasicString, BadAlloc, CharacterTypes
pool 802ae6a8, BasicString, FrontEnd, BadAlloc, FESimpleImage

.irp addr, 802bf530, 802bf5b8, 802bf600, 802bf624
    pool \addr, Formats
.endr
