// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.

extern float g_autoPlayDemoMovie;
extern float g_countTickPlayDemoMovie;

void PlayDemoMovie_Reset() {
    if (g_autoPlayDemoMovie != 0.0f)
        g_countTickPlayDemoMovie = 1800.0f;
    else
        g_countTickPlayDemoMovie = 0.0f;
    g_autoPlayDemoMovie = 0.0f;
}
