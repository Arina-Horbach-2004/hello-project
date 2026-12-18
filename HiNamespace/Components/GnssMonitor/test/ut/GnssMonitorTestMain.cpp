// ======================================================================
// \title  GnssMonitorTestMain.cpp
// \author Horbach A.A.
// \brief  cpp file for GnssMonitor component test main function
// ======================================================================

#include "GnssMonitorTester.hpp"

TEST(Nominal, InitialTelemetry) {
    HiNamespace::GnssMonitorTester tester;
    tester.testInitialTelemetry();
}

TEST(Nominal, NoFalseAlarm) {
    HiNamespace::GnssMonitorTester tester;
    tester.testNoFalseAlarm();
}

TEST(Commands, JammingReducesSatellites) {
    HiNamespace::GnssMonitorTester tester;
    tester.testJammingReducesSatellites();
}

TEST(Commands, SetSpeedBoundaries) {
    HiNamespace::GnssMonitorTester tester;
    tester.testSetSpeedBoundaries();
}

TEST(Behavior, FixLostAndDeadReckoning) {
    HiNamespace::GnssMonitorTester tester;
    tester.testFixLostAndDeadReckoning();
}

TEST(Behavior, DrLimitStopsRover) {
    HiNamespace::GnssMonitorTester tester;
    tester.testDrLimitStopsRover();
}

TEST(Commands, ResetAlarm) {
    HiNamespace::GnssMonitorTester tester;
    tester.testResetAlarm();
}

TEST(Behavior, FixRestored) {
    HiNamespace::GnssMonitorTester tester;
    tester.testFixRestored();
}

TEST(Behavior, RestoreFromStopped) {
    HiNamespace::GnssMonitorTester tester;
    tester.testRestoreFromStopped();
}

TEST(Behavior, MinSatsParameter) {
    HiNamespace::GnssMonitorTester tester;
    tester.testMinSatsParameter();
}

TEST(OffNominal, UnloadedParamsUseDefaults) {
    HiNamespace::GnssMonitorTester tester;
    tester.testUnloadedParamsUseDefaults();
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}