// AI-assisted reconstruction; see docs/Animation.md. What a choreographer needs of the object it drives. The classes
// stay apart from ResourceTypes.h so that an animated object can derive from them without the containers.
#ifndef MOH_CHOREOGRAPHER_CLIENT_H
#define MOH_CHOREOGRAPHER_CLIENT_H
struct COORD3;
namespace EALA {
namespace Character {
class Skeleton;
class Opcode {
  public:
    unsigned short frame;     // +0x00; compared with the frames a playback passes.
    unsigned short kind;      // +0x02; 51217 sets the core pose.
    unsigned short argument;  // +0x04
    unsigned short field_06;  // +0x06
    unsigned char unknown_08[4];
    class Handler {
      public:
        virtual int Execute(Opcode &) = 0;
    };
};
// Only the two functions with a body have symbols of their own; the others have none, so they are pure.
class ChoreographerClient {
  public:
    virtual void MoveTo(const COORD3 &position, float time) = 0;
    virtual Skeleton *GetSkeleton() = 0;
    virtual COORD3 GetPosition() = 0;
    virtual float GetRotation() = 0;
    virtual void SetPosition(const COORD3 &position) = 0;
    virtual void SetRotation(const float &rotation) = 0;
    virtual void StartAnimCallback(const float &duration) = 0;
    virtual void UpdateAnimCallback(const float &time) = 0;
    virtual float GetValue(const char *name) = 0;
    virtual int EvaluateScript(const char *script, unsigned int size, const char *name) = 0;
    virtual void OnLocomotionEnd() {}
    virtual void OnCycleEnd() = 0;
    virtual bool IsLoopingDisabled() const { return false; }
};
} // namespace Character
} // namespace EALA
#endif
