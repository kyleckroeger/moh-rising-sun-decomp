// AI-assisted GR8E69 reconstruction. See docs/research/sn-io.md.
int _write(int, const void *, int);
int PCclose(int);
int PClseek(int, int, int);
int PCread(int, void *, int);

int write(int fd, const void *buffer, int length) {
    return _write(fd, buffer, length);
}

int close(int fd) {
    return PCclose(fd);
}

// Only the mode word at +4 is touched.
struct stat {
    unsigned int unknown;
    unsigned int st_mode;
};

int fstat(int fd, struct stat *status) {
    status->st_mode = 0020000; // S_IFCHR
    return 0;
}

int lseek(int fd, int offset, int origin) {
    return PClseek(fd, offset, origin);
}

int read(int fd, void *buffer, int length) {
    return PCread(fd, buffer, length);
}
