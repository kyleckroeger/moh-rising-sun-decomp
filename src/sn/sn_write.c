// AI-assisted GR8E69 reconstruction. See docs/research/sn-io.md.
int PCwrite(int, const void *, int);
int __sn_serialp(const void *, int);

int _write(int fd, const void *buffer, int length) {
    if (fd == 1 || fd == 2) return __sn_serialp(buffer, length);
    if (fd == 0) return -1;
    return PCwrite(fd, buffer, length);
}
