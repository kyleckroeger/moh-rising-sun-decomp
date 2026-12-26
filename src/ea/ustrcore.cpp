// AI-assisted target-derived UTF-16 helpers; see docs/research/card-interface-lifecycle.md.
extern "C" {
int USTR_length(const unsigned short *text) {
    int length=0;
    while (*text) { text++; length++; }
    return length;
}
void USTR_ncopy(unsigned short *, const unsigned short *, int);
void USTR_copy(unsigned short *to, const unsigned short *from) {
    USTR_ncopy(to,from,0x7fffffff);
}
void USTR_ncopy(unsigned short *to, const unsigned short *from, int length) {
    int i=0;
    while (i<length && from[i]) { to[i]=from[i]; i++; }
    to[i]=0;
}
}
