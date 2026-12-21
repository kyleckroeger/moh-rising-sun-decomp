// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneCollisions.h"

bool CmpNodePairs(const CScene::UNodePair &a, const CScene::UNodePair &b) {
    return b > a;
}
