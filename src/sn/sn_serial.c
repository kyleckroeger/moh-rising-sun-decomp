// AI-assisted GR8E69 reconstruction. See docs/research/sn-io.md.
int InitializeUART(unsigned long);
int WriteUARTN(const void *, unsigned long);

int __sn_serialp(const void *buffer, int length) {
    static int first = 1;
    if (first) {
        first = 0;
        InitializeUART(0);
    }
    WriteUARTN(buffer, length);
    return length;
}
