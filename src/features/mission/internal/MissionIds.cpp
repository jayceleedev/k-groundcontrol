// [0.7.0 4.3 T4] specs/features/0.7.0-mission-code.md
#include "MissionIds.h"
namespace kgc::mission {
int nextMissionId()
{
    static int last = 0;
    return ++last;
}
}
