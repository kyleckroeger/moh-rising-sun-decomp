// AI-assisted adaptation of Frontline MathFun.cpp (CC0) for GR8E69. Frontline references and changes in docs/research/frontline-schedules.md.
static const float invTurn[1] __attribute__((section(".rodata.inv_turn"), aligned(4))) = {1.0f / 6.2831855f};
static const float negativePi[1] __attribute__((section(".rodata.negative_pi"), aligned(4))) = {-3.1415927f};

float MathFunNormalizeAngleNegativePiToPi(float angle) {
    angle -= (float)((int)(angle * invTurn[0]) * 2) * 3.1415927f;
    if (!(angle <= 3.1415927f))
        angle -= 6.2831855f;
    else if (!(angle >= negativePi[0]))
        angle += 6.2831855f;
    return angle;
}
