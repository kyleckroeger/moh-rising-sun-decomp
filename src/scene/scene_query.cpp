// CScene: the player list and the node list's iterators.
#include "SceneNode.h"

CPlayerObject *CScene::GetPlayer(int index) const {
    return players[index];
}

CScene::NodeIterator CScene::GetNodesBegin() const {
    return NodeIterator(firstNode);
}

CScene::NodeIterator CScene::GetNodesEnd() const {
    return NodeIterator(0);
}

int CScene::IsNodeInScene(const ISceneNode *node) const {
    if (!node)
        return 0;
    if (firstNode == node)
        return 1;
    if (lastNode == node)
        return 1;
    if (node->nextNode)
        return 1;
    if (node->previousNode)
        return 1;
    return 0;
}
