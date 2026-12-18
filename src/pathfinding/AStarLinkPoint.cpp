// AI-assisted reconstruction from GR8E69. See docs/Paths.md.
#include "profile.h"
#include <list>
#include <map>
#include "AISplinePath.h"
#include "ContainerTypes.h"
#include "TriggerObject.h"

typedef _STL::map<unsigned char, PathFindingNetwork> NetworkMap;
extern NetworkMap g_networks;

void CAIAreaPathFinding::RegisterAStarLinkPoint(TriggerObject *trigger, int from, int to, int link) {
    NetworkMap::iterator it;
    it = g_networks.find(from);
    if (it == g_networks.end()) {
        PathFindingNetwork network(from);
        network.RegisterLinkFrom(trigger, from, to, link);
        g_networks[from] = network;
    } else {
        (*it).second.RegisterLinkFrom(trigger, from, to, link);
    }
    it = g_networks.find(to);
    if (it == g_networks.end()) {
        PathFindingNetwork network(to);
        network.RegisterLinkTo(trigger, from, to, link);
        g_networks[to] = network;
    } else {
        (*it).second.RegisterLinkTo(trigger, from, to, link);
    }
}
