// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

CAreaSearchNodeList::CAreaSearchNodeList() {}
CAreaSearchNodeList::~CAreaSearchNodeList() {}

void CAreaSearchNodeList::DeleteOptimizedNodes() {
    CAreaSearchNode *node = (CAreaSearchNode *)head;
    while (node) {
        if (node->optimized) {
            CAreaSearchNode *next = (CAreaSearchNode *)node->next;
            RemoveElement(node);
            CAreaSearchNode::DeleteNode(node);
            node = next;
        } else {
            node = (CAreaSearchNode *)node->next;
        }
    }
}

// A queued node reuses its linked-list word for the heap index.
void CAreaSearchNodeQueue::Insert(CAreaSearchNode *node) {
    int i = end++;
    int parent = i >> 1;
    while (i > 1 && node->priority < nodes[parent]->priority) {
        nodes[i] = nodes[parent];
        nodes[i]->next = (CLinkedListElement *)i;
        i = parent;
        parent = i >> 1;
    }
    nodes[i] = node;
    node->next = (CLinkedListElement *)i;
}

void CAreaSearchNodeQueue::ReplaceElement(CAreaSearchNode *oldNode, CAreaSearchNode *node) {
    ReplaceElement((int)oldNode->next, node);
    oldNode->next = 0;
}

void CAreaSearchNodeQueue::ReplaceElement(int index, CAreaSearchNode *node) {
    RemoveElement(index);
    Insert(node);
}

void CAreaSearchNodeQueue::RemoveElement(int i) {
    CAreaSearchNode *last = nodes[--end];
    while ((i << 1) < end) {
        int child = i << 1;
        if (child + 1 < end && !(nodes[child + 1]->priority >= nodes[child]->priority))
            ++child;
        if (!(last->priority >= nodes[child]->priority))
            break;
        nodes[i] = nodes[child];
        nodes[i]->next = (CLinkedListElement *)i;
        i = child;
    }
    nodes[i] = last;
    last->next = (CLinkedListElement *)i;
}

CAreaSearchNode *CAreaSearchNodeQueue::PopFirst() {
    if (end <= 1)
        return 0;
    CAreaSearchNode *first = nodes[1];
    RemoveElement(1);
    first->next = 0;
    return first;
}

void CAreaSearchNodeQueue::Clear() {
    for (int i = 1; i < end; ++i) {
        nodes[i]->next = 0;
        CAreaSearchNode::DeleteNode(nodes[i]);
    }
    end = 1;
}
