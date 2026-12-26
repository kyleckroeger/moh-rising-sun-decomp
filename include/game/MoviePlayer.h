#ifndef GAME_MOVIE_PLAYER_H
#define GAME_MOVIE_PLAYER_H

// GR8E69 rcmpplayer.cpp, inferred layout. See docs/research/movie-playback.md.
struct FONT;
namespace RCMP {
class AV_PLAYER;
class AV_SUBTITLE;
class AV_SUBTITLE_ARRAY;
class FRAME;
class VD_SUBTITLE;
class VIDEO_DRIVER;
}

class CMoviePlayer {
public:
    CMoviePlayer();
    ~CMoviePlayer();
    static void InitClass();
    void SetMemory(void *memory, int size);
    void CleanMemory();
    int WhichLanguageColumn(int language);
    void SetSpeed(float speed);
    void SetupSubtitle(bool enable, char *textFile, char *fontFile, char *unknownFile, char *indexFile, int language);
    bool SetupSubtitle();
    RCMP::AV_SUBTITLE *GetSubtitle();
    bool Play(char *name, bool (*callback)(CMoviePlayer *));
    bool PlayMovie(void *memory, int size, char *name, bool (*callback)(CMoviePlayer *));

    int allowSkip; // +0: set by the constructor, cleared for the legal movies.
    int subtitlesRequested;
    bool subtitlesEnabled;
    char subtitleTextFile[64];
    char subtitleFontFile[64];
    char subtitleUnknownFile[64];
    char subtitleIndexFile[64];
    int language;
    int unknown10c;
    char *name;
    void *subtitleText;
    int unknown11c;
    void *subtitleFontData;
    FONT *subtitleFont;
    int unknown128;
    bool (*callback)(CMoviePlayer *);
    RCMP::AV_PLAYER *player;
    RCMP::VIDEO_DRIVER *display;
    RCMP::FRAME *frame;
    float time;
    RCMP::AV_SUBTITLE_ARRAY *subtitles;
    RCMP::VD_SUBTITLE *subtitleDisplay;
};

#endif
