// [0.7.0 4.1 6.2] specs/features/0.7.0-mission-code.md
#include <kgc/mission/Errors.h>
#include "MissionText.h"
namespace kgc::mission {
QString errorText(kgc::app::errors::ErrorCode error)
{
    return failureText(error, 0);
}
}
