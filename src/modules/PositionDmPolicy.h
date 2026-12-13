#pragma once

namespace PositionDmPolicy
{
// Send when there is a fix and the minimum gap has passed, and either the node
// moved far enough or the heartbeat is due.
inline bool shouldSend(bool hasFix, bool sentBefore, bool withinMinGap, bool withinHeartbeat, float metersMoved, float minMeters)
{
    if (!hasFix) {
        return false;
    }
    if (!sentBefore) {
        return true;
    }
    if (withinMinGap) {
        return false;
    }
    return metersMoved >= minMeters || !withinHeartbeat;
}
} // namespace PositionDmPolicy
