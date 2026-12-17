#ifndef GAME_MOVIE_LOAD_H
#define GAME_MOVIE_LOAD_H
// Same storage as src/shell/MoviePlayerTail.cpp.
class CMoviePlayer {
  public:
    CMoviePlayer();
    ~CMoviePlayer();
    void SetupSubtitle(bool, char *, char *, char *, char *, int);
    bool PlayMovie(void *, int, char *, bool (*)(CMoviePlayer *));
    int allowSkip; // +0, the word set by the constructor and cleared for legal movies.
    unsigned char unknown04[0x148 - 4];
};
#endif
