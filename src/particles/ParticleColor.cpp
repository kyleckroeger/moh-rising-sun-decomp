#include "ParticleRecipe.h"
// Scoped packing view, not a complete historical CColor definition.
union ColorPrefix {
    unsigned int word;
    struct {
        unsigned char r, g, b;
        // -1 supplies the observed all-ones alpha byte.
        signed char a;
    } rgba;
    ColorPrefix(unsigned char r, unsigned char g, unsigned char b) {
        rgba.r = r;
        rgba.g = g;
        rgba.b = b;
        rgba.a = -1;
    }
};
void CParticleSystem::GetParticleColor(CColor &a, CColor &b, CColor &c, CColor &d) const {
    *reinterpret_cast<unsigned int *>(&a) = ColorPrefix(definition->contents->data[22]->value,
                                                        definition->contents->data[23]->value,
                                                        definition->contents->data[24]->value)
                                                .word;
    *reinterpret_cast<unsigned int *>(&b) = ColorPrefix(definition->contents->data[39]->value,
                                                        definition->contents->data[40]->value,
                                                        definition->contents->data[41]->value)
                                                .word;
    *reinterpret_cast<unsigned int *>(&c) = ColorPrefix(definition->contents->data[26]->value,
                                                        definition->contents->data[27]->value,
                                                        definition->contents->data[28]->value)
                                                .word;
    *reinterpret_cast<unsigned int *>(&d) = ColorPrefix(definition->contents->data[42]->value,
                                                        definition->contents->data[43]->value,
                                                        definition->contents->data[44]->value)
                                                .word;
}
