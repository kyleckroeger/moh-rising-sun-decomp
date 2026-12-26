// AI-assisted scoped reconstruction from GR8E69; see docs/Collision.md. The data of a collision database, and the surface
// types read from it. The header name is a project choice.
#ifndef GAME_CDB_H
#define GAME_CDB_H

struct CDBVector {
    float x, y, z;
};

// A triangle: vertex pointers, then surface and flag words read for the pass-through test.
struct CDBTri {
    CDBVector *vertex[3];
    short flags;
    unsigned short surface;
};

struct CDBMaterial;
class CDB;

class CSurfaceType {
  public:
    static void InitClass(const CDB *, const CDB *);
    static unsigned int GetDecalCRC(unsigned short, bool);
    static unsigned int GetParticleCRC(unsigned short, bool);
    static int GetSoundIndex(unsigned short, bool);
    static bool IsShootThru(unsigned short, bool);
    static bool IsPassThru(unsigned short, bool);
    static bool IsSeeThru(unsigned short, bool);
    static bool IsClimbable(unsigned short, bool);
};

// A plane (a three-float normal and a distance); the mark at +16 is negated once a group
// has been gathered; the triangle pointers follow from +20.
struct CDBTriGroup;

// Half sizes and four three-float rows, as the CCDBVolBox constructor reads them.
struct CDBBox {
    CDBVector halfSize;
    CDBVector row[4];
};

// A node's type is 1 for a branch.
struct CDBNode {
    int type;
};

struct CDBLeafNode : CDBNode {
    CDBBox box;
    int groupCount;
    CDBTriGroup *groups[1];
};

struct CDBBranchNode : CDBNode {
    const CDBBranchNode *front;
    const CDBBranchNode *back;
    CDBVector normal;
    float distance;
};

struct CDBTriGroup {
    CDBVector normal;
    float distance;
    int mark;
    CDBTri *tris[1];
};

// The collision database: the fields here are read by the CCDBObject tests. Their
// names are descriptive.
class CDB {
  public:
    unsigned int unknown00, byteSize;
    unsigned char unknown08[12];
    int groupCount, leafCount;
    int branchCount;
    int surfaceTypeCount;
    CDBTri *triangles;
    CDBTriGroup *groups;
    CDBLeafNode *leafRoot;
    CDBBranchNode *branchRoot;
    CDBMaterial *surfaceTypes;
    CDBBox bounds;
};
#endif
