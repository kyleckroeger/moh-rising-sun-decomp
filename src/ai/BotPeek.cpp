// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "AISplinePath.h"

int CBotObject::MoveToPeekPosition() {
    int left = cover.index <= 1;
    static CVector3 LastPeekPoint;
    static float ftPeekUpdateClock = 0.0f;
    CVector3 height;
    int index = cover.index;
    height.Set(0.0f, 0.0f, 1.0f);
    if (ftPeekUpdateClock == 0.0f) {
        if (EnemyInView()) {
            ftPeekUpdateClock = GetClock() + 1.0f;
            int i;
            CVector3 a, b, point, target;
            if (left) {
                a = cover.positions[index];
                b = cover.positions[index + 1];
                a -= b;
                point = a;
            } else {
                a = cover.positions[index - 1];
                b = cover.positions[index];
                b -= a;
                point = b;
            }
            float step = 0.25f;
            for (i = 4; i >= 0; --i) {
                if (left)
                    point = a;
                else
                    point = b;
                target = enemyInView->position;
                point *= step * i;
                if (left)
                    point += cover.positions[index + 1];
                else
                    point += cover.positions[index - 1];
                target += height;
                point += height;
                if (IsPointVisible(&point, &target) && AIPathFinding::IsPointOnNetwork(point)) {
                    LastPeekPoint = point;
                } else if (i != 4) {
                    SetMoveState((eBotMoveState)1);
                    LastPeekPoint -= height;
                    CalcAStarPath(LastPeekPoint, 0);
                    return 1;
                }
            }
        } else if (index != 4 && index != 0) {
            ftPeekUpdateClock = GetClock() + 1.0f;
            int i;
            CVector3 a, b, point, target;
            if (left) {
                a = cover.positions[index - 1];
                b = cover.positions[index];
                a -= b;
                point = a;
            } else {
                a = cover.positions[index];
                b = cover.positions[index + 1];
                b -= a;
                point = b;
            }
            float step = 0.25f;
            for (i = 0; i <= 4; ++i) {
                if (left)
                    point = a;
                else
                    point = b;
                target = enemyInView->position;
                point *= step * i + 1.0f;
                if (left)
                    point += cover.positions[index];
                else
                    point += cover.positions[index];
                target += height;
                point += height;
                if (IsPointVisible(&point, &target) && AIPathFinding::IsPointOnNetwork(point)) {
                    if (i != 0) {
                        SetMoveState((eBotMoveState)1);
                        CalcAStarPath(point, 0);
                        return 1;
                    }
                } else {
                    LastPeekPoint = point;
                }
            }
        }
        return 0;
    } else if (!(GetClock() <= ftPeekUpdateClock)) {
        ftPeekUpdateClock = 0.0f;
    }
    return 1;
}
