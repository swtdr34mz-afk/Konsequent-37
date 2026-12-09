/* KONSEQUENT 73's parameters as tests/hwlink_test.cpp asks for them */
#pragma once
#include "../dsp/konsequent.h"
inline int nparams() { return KS_NPARAM; }
inline bool isChoice(int p) { return KS_PARAMS[p].kind == PK_CHOICE; }
inline bool isSwitch(int p) { return KS_PARAMS[p].kind == PK_SWITCH; }
inline int choices(int p) { return isSwitch(p) ? 2 : KS_PARAMS[p].count; }
