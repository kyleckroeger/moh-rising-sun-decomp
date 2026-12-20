// AI-assisted reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#include "AIBot.h"

CBotObject *CBotObject::AsBotObject() { return this; }
const CBotObject *CBotObject::AsBotObject() const { return this; }
