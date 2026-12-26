// AI-assisted reconstruction from GR8E69. See docs/Paths.md.
#ifndef GAME_PATH_FINDING_NETWORK_H
#define GAME_PATH_FINDING_NETWORK_H
#include <list>
class TriggerObject;
// A link between path networks. Members are from the Register and GetLink methods; names are inferred.
struct PathFindingNetworkLink {
    unsigned char network;        // +0x00; the other network.
    TriggerObject *fromTrigger;   // +0x04
    unsigned char pointIndex;     // +0x08
    TriggerObject *toTrigger;     // +0x0c
    int linkIndex;                // +0x10
    PathFindingNetworkLink() {
        linkIndex = 0;
        pointIndex = 0;
        network = 0;
        toTrigger = 0;
        fromTrigger = 0;
    }
};
class PathFindingNetwork {
public:
    unsigned char id; // +0x00; the visited-table index in GetLinkGoingTo.
    _STL::list<PathFindingNetworkLink> links; // +0x04
    PathFindingNetwork() : id(0) {}
    PathFindingNetwork(int network) : id(network) {}
    PathFindingNetwork(const PathFindingNetwork&);
    void RegisterLinkTo(TriggerObject *, int, int, int);
    void RegisterLinkFrom(TriggerObject *, int, int, int);
    int GetLinkGoingTo(const class CVector3 &, unsigned char, unsigned char *, TriggerObject **, TriggerObject **);
};

#endif
