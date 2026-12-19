// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "Rcmp.h"

namespace RCMP {
int DECODER::ChooseCodec(CODEC *chosen, CHUNK *chunk) {
    pending = chunk;
    codec = chosen;
    return codec->Init(this, chunk);
}
} // namespace RCMP
