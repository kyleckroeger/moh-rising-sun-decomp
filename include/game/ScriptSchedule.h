// AI-assisted scoped reconstruction from GR8E69; see docs/Script.md.
#ifndef GAME_SCRIPT_SCHEDULE_H
#define GAME_SCRIPT_SCHEDULE_H
struct BSObject;
struct BSScheduleRegistrationRecord_struct;

// Inferred 28-byte scheduler view. See docs/research/frontline-schedules.md.
class BSSchedule {
  public:
    typedef bool (*Check)(BSObject *, int, int, int, int, int, int *, int *);
    BSSchedule();
    BSScheduleRegistrationRecord_struct *GetRegistration(const BSObject *) const;
    void Init(Check, int, int);
    void Reset(Check, int, int);
    void Shutdown();
    void Update();
    void Unregister(BSScheduleRegistrationRecord_struct *);
    void Unregister(BSObject *);
    BSScheduleRegistrationRecord_struct *Register(BSObject *, unsigned short, bool, int, int, int, int, int);

  private:
    bool active;
    int count;
    BSScheduleRegistrationRecord_struct *head;
    Check callback;
    int frame;
    int interval;
    int maxPerUpdate;
};
typedef char BSScheduleSizeCheck[sizeof(BSSchedule) == 28 ? 1 : -1];

// Original schedulers; these declarations do not allocate them.
extern BSSchedule g_TargetSearchSchedule;
extern BSSchedule g_TargetCheckSchedule;
extern BSSchedule g_DistanceToTargetSchedule;
extern BSSchedule g_CorpseSearchSchedule;
extern BSSchedule g_CheckObjectsInsideRangeSchedule;
extern BSSchedule g_CheckObjectsOutsideRangeSchedule;
extern BSSchedule g_CheckObjectsInsideAngularRangeSchedule;
extern BSSchedule g_CheckObjectsOutsideAngularRangeSchedule;
extern BSSchedule g_CheckObjectsInsideRangeSchedule_Secondary;
extern BSSchedule g_CheckObjectsOutsideRangeSchedule_Secondary;
extern BSSchedule g_PositionSchedule;

// Callback types follow the Init and Reset symbols.
bool DoDistanceToTarget(BSObject *, int, int, int, int, int, int *, int *);
bool DoTargetSearch(BSObject *, int, int, int, int, int, int *, int *);
bool DoTargetCheck(BSObject *, int, int, int, int, int, int *, int *);
bool DoCorpseSearch(BSObject *, int, int, int, int, int, int *, int *);
bool DoCheckObjectsInsideRange(BSObject *, int, int, int, int, int, int *, int *);
bool DoCheckObjectsOutsideRange(BSObject *, int, int, int, int, int, int *, int *);
bool DoCheckObjectsInsideAngularRange(BSObject *, int, int, int, int, int, int *, int *);
bool DoCheckObjectsOutsideAngularRange(BSObject *, int, int, int, int, int, int *, int *);
bool DoPositionCheck(BSObject *, int, int, int, int, int, int *, int *);

#endif
