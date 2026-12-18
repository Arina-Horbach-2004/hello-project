// ======================================================================
// \title  GnssMonitorTester.hpp
// \author Horbach A.A.
// \brief  hpp file for GnssMonitor component test harness implementation class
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

    // Maximum size of histories storing events, telemetry, and port outputs
    static const FwSizeType MAX_HISTORY_SIZE = 50;

    // Instance ID supplied to the component instance under test
    static const FwEnumStoreType TEST_INSTANCE_ID = 0;

    // Queue depth supplied to the component instance under test
    static const FwSizeType TEST_INSTANCE_QUEUE_DEPTH = 10;

  public:
    // ----------------------------------------------------------------------
    // Construction and destruction
    // ----------------------------------------------------------------------

    //! Construct object GnssMonitorTester
    GnssMonitorTester();

    //! Destroy object GnssMonitorTester
    ~GnssMonitorTester();

  public:
    // ----------------------------------------------------------------------
    // Tests
    // ----------------------------------------------------------------------

    //! REQ-01: initial state and telemetry after one cycle
    void testInitialTelemetry();

    //! REQ-01, REQ-03: no jamming for 30 cycles -> no events, state stays FIX
    void testNoFalseAlarm();

    //! REQ-02: jamming removes 2 satellites per cycle, recovery adds 1
    void testJammingReducesSatellites();

    //! REQ-05: SET_SPEED accepts 0..3 m/s and rejects values outside
    void testSetSpeedBoundaries();

    //! REQ-03: fix lost exactly when satellites < MIN_SATS, warning not repeated
    void testFixLostAndDeadReckoning();

    //! REQ-04: dead-reckoning distance limit stops the rover exactly at the limit
    void testDrLimitStopsRover();

    //! REQ-08: RESET_ALARM clears the distance and releases the stop
    void testResetAlarm();

    //! REQ-06: fix restored after 10 stable cycles (from DEAD_RECKONING)
    void testFixRestored();

    //! REQ-06: fix restored from STOPPED
    void testRestoreFromStopped();

    //! REQ-07: MIN_SATS parameter moves the threshold
    void testMinSatsParameter();

    //! Regression DEF-01: parameters not loaded -> safe defaults
    void testUnloadedParamsUseDefaults();

  private:
    // ----------------------------------------------------------------------
    // Helper functions
    // ----------------------------------------------------------------------

    //! Connect ports
    void connectPorts();

    //! Initialize components
    void initComponents();

    //! Call the rate-group port n times; history keeps only the last cycle
    void tick(U32 n);

    //! Call the rate-group port n times; history keeps all cycles
    void tickNoClear(U32 n);

    //! Let the active component process one queued message (command)
    void dispatchOne();

    //! Set both parameters and load them into the component
    void setParams(U32 minSats, F32 drLimit);

  private:
    // ----------------------------------------------------------------------
    // Member variables
    // ----------------------------------------------------------------------

    //! The component under test
    GnssMonitor component;
};

}  // namespace HiNamespace

#endif