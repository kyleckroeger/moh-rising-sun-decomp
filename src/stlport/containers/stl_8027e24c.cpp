// AI-assisted integration from GR8E69. See docs/GameContainers.md.
// STLport templates retain their upstream notices.
#include "profile.h"
#include <string>

template void _STL::_String_base<char, _STL::allocator<char> >::_M_throw_length_error() const;
template void _STL::_String_base<char, _STL::allocator<char> >::_M_allocate_block(unsigned int);
template _STL::string::basic_string(const char *, const _STL::allocator<char> &);
template _STL::string::basic_string(const _STL::string &);
