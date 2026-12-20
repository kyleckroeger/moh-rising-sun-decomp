// Nested class of EALA::Character::Choreographer. See docs/Animation.md.
#pragma interface
    class PoseModifier {
      public:
        PoseModifier *next; // +0x00; the table pointer follows it.
        PoseModifier() : next(0) {}
        virtual ~PoseModifier() {}
        virtual void ModifyPose(float time, float *pose) = 0;
    };
