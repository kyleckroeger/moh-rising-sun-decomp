// AI-assisted adaptation of CC0 Frontline research, verified against GR8E69.
// See docs/research/frontline-gameplay.md and docs/research/cdb-setup.md.
#include "CDBObject.h"
#include "OffsetPtr.h"

extern "C" double fabs(double);

void CCDBObject::Init(CDB *db) {
    database = db;
    if (database) {
        int base = (int)database;
        offsetPtr(database->triangles, base);
        offsetPtr(database->groups, base);
        offsetPtr(database->leafRoot, base);
        offsetPtr(database->branchRoot, base);
        offsetPtr(database->surfaceTypes, base);

        CDBTriGroup *group = database->groups;
        for (int i = 0; i < database->groupCount; i++) {
            for (int j = 0; j < group->mark; j++) {
                offsetPtr(group->tris[j], base);
                CDBTri *tri = group->tris[j];
                offsetPtr(tri->vertex[0], base);
                offsetPtr(tri->vertex[1], base);
                offsetPtr(tri->vertex[2], base);
            }
            group = (CDBTriGroup *)(group->tris + group->mark);
        }
        CDBLeafNode *leaf = database->leafRoot;
        for (int i = 0; i < database->leafCount; i++) {
            for (int j = 0; j < leaf->groupCount; j++)
                offsetPtr(leaf->groups[j], base);
            leaf = (CDBLeafNode *)(leaf->groups + leaf->groupCount);
        }
        CDBBranchNode *branch = database->branchRoot;
        for (int i = 0; i < database->branchCount; i++, branch++) {
            // The serialized children can be leaves as well as branches.
            offsetPtr((CDBNode *&)branch->front, base);
            offsetPtr((CDBNode *&)branch->back, base);
        }
        if (database->leafCount > 0) {
            const CDBBox &box = database->bounds;
            float dx = (float)fabs(box.row[0].x) * (box.halfSize.x * 0.5f) +
                       (float)fabs(box.row[1].x) * (box.halfSize.y * 0.5f) +
                       (float)fabs(box.row[2].x) * (box.halfSize.z * 0.5f);
            float dy = (float)fabs(box.row[0].y) * (box.halfSize.x * 0.5f) +
                       (float)fabs(box.row[1].y) * (box.halfSize.y * 0.5f) +
                       (float)fabs(box.row[2].y) * (box.halfSize.z * 0.5f);
            float dz = (float)fabs(box.row[0].z) * (box.halfSize.x * 0.5f) +
                       (float)fabs(box.row[1].z) * (box.halfSize.y * 0.5f) +
                       (float)fabs(box.row[2].z) * (box.halfSize.z * 0.5f);
            extentLow.Set(box.row[3].x - dx, box.row[3].y - dy, box.row[3].z - dz);
            extentHigh.Set(box.row[3].x + dx, box.row[3].y + dy, box.row[3].z + dz);
        } else {
            extentLow.Zero();
            extentHigh.Zero();
        }
    } else {
        extentLow.Zero();
        extentHigh.Zero();
    }
}
