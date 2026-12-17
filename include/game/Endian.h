#ifndef GAME_ENDIAN_H
#define GAME_ENDIAN_H

// Target-specific scalar and template conversions. See docs/BPD.md.
void ChangeEndian(unsigned int &);
void ChangeEndian(float &);
void ChangeEndian(int &);
void ChangeEndian(unsigned short &);
void ChangeEndian(short &);
template <class T> void ChangeEndian(T &);
#endif
