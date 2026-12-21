// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotEdgeGeometry.h"
#include "AIBot.h"

extern "C" float sqrtf(float);
void DebugMsg(const char *, ...);
int TeammateUsingCoverPoint(int, CBotObject *);
int IsPointVisible(const CVector3 &, const CVector3 &);
extern int s_nVisChecks;
extern sCoverData s_CoverData;
extern float s_BestScore;

static inline float PointX(const CVector3 *point) { return point->x; }
static inline float PointY(const CVector3 *point) { return point->y; }

int CAreaEdge::CalcCoverScore(int areaIndex, const CVector3 &target, const CVector3 &position, CBotObject *bot,
                              float minimum, float maximum, int last) {
    if ((!checkEndpoint[0] && !checkEndpoint[1]) || coverPoints <= 0)
        return 0;
    CVector3 middle, delta;
    int found = 0;
    GetMidPoint(middle);
    Subtract(delta, target, middle);
    float length = sqrtf(delta.LengthSquared());
    if (length != 0.0f)
        delta *= 1.0f / length;
    static float MinCosAngle = 0.17f;
    static float CosAngleFactor = 25.0f;
    float facing = delta.x * normal.x + delta.y * normal.y;
    if (!(facing <= MinCosAngle)) {
        CVector3 ends[2];
        GetEdgePoints(ends[0], ends[1]);
        for (int i = 0; i < 2; ++i) {
            int vertex = i == 0 ? vertex0 : vertex1;
            if (!checkEndpoint[i] || vertex == last)
                continue;
            float range = target.DistanceXY(ends[i]);
            float distance = position.DistanceXY(ends[i]);
            float score = distance;
            if (!(range >= minimum))
                score += minimum - range;
            else if (!(range <= maximum))
                score += range - maximum;
            score -= (range - distance) * 0.5f;
            score -= facing * CosAngleFactor;
            DebugMsg("CalcCoverScore ( %.2f, %.2f ) = %.2f", PointX(ends + i), PointY(ends + i), score);
            if (!(score >= s_BestScore) && !TeammateUsingCoverPoint(vertex, bot)) {
                int visible = IsPointVisible(ends[i], target);
                ++s_nVisChecks;
                if (visible) {
                    DebugMsg("\t = Best");
                    s_BestScore = score;
                    s_CoverData.pathNode = areaIndex;
                    s_CoverData.edge = this;
                    s_CoverData.index = i == 0 ? 1 : 3;
                    s_CoverData.pathStep = vertex;
                    found = 1;
                }
            }
            DebugMsg("\n");
        }
    }
    return found;
}
