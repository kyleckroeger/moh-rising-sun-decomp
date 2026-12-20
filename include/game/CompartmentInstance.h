// CCompartment::CInstanceModel with its real vectors, kept apart from Compartment.h: the STL headers'
// inlines own .rodata strings that fragments with no literals must not emit, and the placement new in
// Compartment.h's includes conflicts with <new>. The class name comes from the symbol table and the
// two vectors from their reserve instantiations; other names are inferred.
#ifndef GAME_COMPARTMENT_INSTANCE_H
#define GAME_COMPARTMENT_INSTANCE_H
#include "profile.h"
#include <vector>
#include "EAGLModel.h"
#include "ResourceTypes.h"

class CPTHeader;
class CRtcFile;
struct InstanceDef;
class CCompartment {
  public:
    class CInstanceModel;
    void InitInstances(CRtcFile *);
    unsigned char unknown00[0xa8];
    CPTHeader *primerTable;
    unsigned char unknownac[0xfc - 0xac];
    _STL::vector<CInstanceModel> instanceModels; // +0xfc
};
class CCompartment::CInstanceModel {
  public:
    EAGL::Model *GetVariation(int);
    void ReserveModelSpace(int);
    void DeleteLoaders();
    void SetModelMatrix(const MATRIX4 &);
    void GetBoundingSphere(COORD3 &, float &);
    void LoadInstDef(InstanceDef *, int, CRtcFile *, CPTHeader *);
    CInstanceModel() {}
    CInstanceModel(const CInstanceModel &);
    ~CInstanceModel();
    _STL::vector<EAGL::Model *> models;
    _STL::vector<EALA::Resource::Pointer<EALA::EAGLLoader> > loaders; // +0x10
};
#endif
