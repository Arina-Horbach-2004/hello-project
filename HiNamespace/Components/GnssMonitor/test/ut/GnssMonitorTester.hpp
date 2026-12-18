// ======================================================================
// \\title  GnssMonitorTester.hpp
// \\author arina_horbach
// \\brief  hpp file for GnssMonitor component test harness implementation class
// ======================================================================

#ifndef HiNamespace_GnssMonitorTester_HPP
#define HiNamespace_GnssMonitorTester_HPP

#include "HiNamespace/Components/GnssMonitor/GnssMonitor.hpp"
#include "HiNamespace/Components/GnssMonitor/GnssMonitorGTestBase.hpp"

namespace HiNamespace {

class GnssMonitorTester final : public GnssMonitorGTestBase {
  public:
    // ----------------------------------------------------------------------
    // Constants
    // ----------------------------------------------------------------------

    static const FwSizeType MAX_HISTORY_SIZE = 10;
    static const FwEnumStoreType TEST_INSTANCE_ID = 0;
    static const FwSizeType TEST_INSTANCE_QUEUE_DEPTH = 10;

    // ----------------------------------------------------------------------
    // Construction and destruction
    // ----------------------------------------------------------------------

    GnssMonitorTester();
    ~GnssMonitorTester();

    // ----------------------------------------------------------------------
    // Tests
    // ----------------------------------------------------------------------

    void testInitialTelemetry();
    void testNoFalseAlarm();
    void testJammingReducesSatellites();
    void testSetSpeedBoundaries();
    void testFixLostAndDeadReckoning();
    void testDrLimitStopsRover();
    void testResetAlarm();
    void testFixRestored();
    void testRestoreFromStopped();
    void testMinSatsParameter();
    void testUnloadedParamsUseDefaults();

  private:
    // ----------------------------------------------------------------------
    // Helper functions
    // ----------------------------------------------------------------------

    void connectPorts();
    void initComponents();

    void tick(U32 n);
    void tickNoClear(U32 n);
    void dispatchOne();
    void setParams(U32 minSats, F32 drLimit);

  private:
    // ----------------------------------------------------------------------
    // Member variables
    // ----------------------------------------------------------------------

    GnssMonitor component;
};

}  // namespace HiNamespace

#endif
