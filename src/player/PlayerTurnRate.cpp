// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
float TurnRateToTurnRateMultiplier(float rate) {
    if (!(rate >= 0.5f)) {
        rate *= 2.0f;
        rate = rate * 0.5f + 0.5f;
    } else {
        rate = (rate - 0.5f) * 2.0f;
        rate = rate * 1.5f + 1.0f;
    }
    return rate;
}
