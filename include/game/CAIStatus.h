// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#ifndef GAME_CAISTATUS_H
#define GAME_CAISTATUS_H
// Original enum tag; selector names are descriptive.
enum aistatus_var { aistatus_var_team = 4 };
// Original enum tag; its members are unknown.
enum aistatus_comparison { aistatus_comparison_equal = 0 };
struct aistatus_match {
    aistatus_var var;
    int value;
    aistatus_comparison comparison;
};
// The embedded AI status block. Variables 0-4, 6 and 11 read the array directly;
// the rest are computed between s_paioAttacker and s_pTarget.
class CAIObject;
class CAITarget;
class CAIStatus {
  public:
    CAIStatus();
    ~CAIStatus();
    int GetVarValue(aistatus_var) const;
    void SetVarValue(aistatus_var, int);
    int MatchStatus(aistatus_var, int, aistatus_comparison);
    int MatchStatus(aistatus_match *);
    int MatchStatusList(aistatus_match *, int);
    int values[12];
    static CAIObject *s_paioAttacker;
    static CAITarget *s_pTarget;
};

#endif
