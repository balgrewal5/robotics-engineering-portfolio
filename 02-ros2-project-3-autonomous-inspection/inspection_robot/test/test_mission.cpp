#include <gtest/gtest.h>
#include "inspection_robot/mission_logic.hpp"

TEST(WatchdogTest, HealthySensor)
{
    EXPECT_FALSE(mission_logic::timed_out(0.5, 2.0));
}

TEST(WatchdogTest, SensorTimeout)
{
    EXPECT_TRUE(mission_logic::timed_out(2.1, 2.0));
}

TEST(WatchdogTest, TimeoutBoundary)
{
    EXPECT_TRUE(mission_logic::timed_out(2.0, 2.0));
}

TEST(NavigationTest, NavigationTimeout)
{
    EXPECT_TRUE(mission_logic::timed_out(181.0, 180.0));
}

TEST(NavigationTest, ActiveGoalPreventsReset)
{
    EXPECT_FALSE(
        mission_logic::navigation_terminated(true, false));
}

TEST(NavigationTest, PendingGoalPreventsReset)
{
    EXPECT_FALSE(
        mission_logic::navigation_terminated(false, true));
}

TEST(NavigationTest, NavigationTerminated)
{
    EXPECT_TRUE(
        mission_logic::navigation_terminated(false, false));
}

TEST(FaultResetTest, UnhealthySensor)
{
    EXPECT_FALSE(
        mission_logic::reset_allowed(false, true, true));
}

TEST(FaultResetTest, RobotMoving)
{
    EXPECT_FALSE(
        mission_logic::reset_allowed(true, false, true));
}

TEST(FaultResetTest, Nav2Unavailable)
{
    EXPECT_FALSE(
        mission_logic::reset_allowed(true, true, false));
}

TEST(FaultResetTest, SuccessfulRecovery)
{
    EXPECT_TRUE(
        mission_logic::reset_allowed(true, true, true));
}
