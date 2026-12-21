// Shared GR8E69 model storage, included after the scoped CCompartment declaration.
// Both vectors are identified by the original reserve instantiations.
#ifndef GAME_COMPARTMENT_INSTANCE_MODEL_H
#define GAME_COMPARTMENT_INSTANCE_MODEL_H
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
