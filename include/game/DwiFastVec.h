// AI-assisted reconstruction from GR8E69. dwi::fast_vec, apart from the list in DwiContainers.h: AimModifier.cpp uses
// it and its constant pool lacks the list's allocation label. The class name comes from the symbols, the header's is a
// project choice.
#ifndef GAME_DWI_FAST_VEC_H
#define GAME_DWI_FAST_VEC_H
extern "C" int DWI_free(void *);

namespace dwi {

// A vector over caller storage; the destructor frees the storage only when owned.
template <class T> class fast_vec {
  public:
    fast_vec(int grow = -1) : data(0), unknown_04(0), count(0), capacity(0), owned(1), growth(grow) {}
    void UseBuffer(T *storage, int size) {
        if (owned && data)
            DWI_free(data);
        data = storage;
        capacity = size;
        owned = 0;
    }
    fast_vec(T *storage, int size, int grow = 12) : data(storage), unknown_04(0), count(0), capacity(size), owned(0), growth(grow) {}
    ~fast_vec() {
        if (owned && data)
            DWI_free(data);
    }

    void push_back(const T &value) { data[count++] = value; }
    int size() const { return count; }
    T &operator[](int index) { return data[index]; }
    T &back() { return data[count - 1]; }
    void pop_back() { count--; }
    void clear() { count = 0; }
    T *begin() const { return data; }
    T *end() const { return data + count; }

    T *data;
    int unknown_04;
    int count;
    int capacity;
    int owned;
    int growth;
};

} // namespace dwi
#endif
