// AI-assisted reconstruction from GR8E69 BitBuffer.cpp; class and method names from symbols.
#ifndef GAME_BIT_BUFFER_H
#define GAME_BIT_BUFFER_H
// Bit-packed store for CGameSettings::SerializeValue; 0x800 bytes per its position in SSaveData.
class BitBuffer {
  public:
    void SaveBegin();
    void SaveEnd();
    void LoadBegin();
    void LoadEnd();
    unsigned int Load(unsigned int bits);
    int Save(unsigned int value, unsigned int bits);
    int Used() const;
    char data[2048];
};
#endif
