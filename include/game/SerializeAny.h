// AI-assisted GR8E69 interface. See docs/research/base-destructors.md.
#ifndef GAME_SERIALIZEANY_H
#define GAME_SERIALIZEANY_H
#ifndef GAME_WHOLE_FILE // A split unit leaves the table and the destructor to the unit that owns them.
#pragma interface
#endif
namespace Serialize {
class Any {
  public:
    virtual ~Any() {}
    virtual void serialize(void *data, unsigned int size, unsigned int count) = 0;
    virtual int serialize_ptr(void *pointer, void *data) = 0;
    virtual void start(void *data, unsigned int size, unsigned int align) = 0;
    virtual void finish(void *data) = 0;
    virtual int in() const = 0;
    virtual int out() const = 0;
};
} // namespace Serialize
#endif
