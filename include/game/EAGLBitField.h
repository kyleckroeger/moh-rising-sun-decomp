// GR8E69 packed model flags. The payload follows the 16-bit count.
#ifndef GAME_EAGL_BIT_FIELD_H
#define GAME_EAGL_BIT_FIELD_H
namespace EAGLInternal {
class BitField {
  public:
    bool GetBit(int index) const;
    int GetMemoryImageSize() const;
    static int GetMemoryImageSize(int bits);
    unsigned short count;
    unsigned char bytes[1];
};
}
#endif
