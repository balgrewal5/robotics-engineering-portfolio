#pragma once

namespace mission_logic
{
    inline bool timed_out(double elapsed, double limit)
    {
        return elapsed >= limit;
    }

    inline bool navigation_terminated(
        bool active_goal, bool pending_goal)
    {
        return !active_goal && !pending_goal;
    }

    inline bool reset_allowed(
        bool healthy, bool stopped, bool nav_ready)
    {
        return healthy && stopped && nav_ready;
    }
}
