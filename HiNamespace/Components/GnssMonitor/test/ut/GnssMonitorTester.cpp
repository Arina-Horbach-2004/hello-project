// ======================================================================
// \title  GnssMonitorTester.cpp
// \author arina_horbach
// \brief  cpp file for GnssMonitor component test harness implementation class
// ======================================================================

#include "GnssMonitorTester.hpp"

namespace HiNamespace {

// ----------------------------------------------------------------------
// Construction and destruction
// ----------------------------------------------------------------------

GnssMonitorTester ::GnssMonitorTester()
    : GnssMonitorGTestBase("GnssMonitorTester", GnssMonitorTester::MAX_HISTORY_SIZE), component("GnssMonitor") {
    this->initComponents();
    this->connectPorts();
}

GnssMonitorTester ::~GnssMonitorTester() {
    this->component.deinit();
}

// ----------------------------------------------------------------------
// Tests
// ----------------------------------------------------------------------

//! REQ-01: after one cycle the four channels have their initial values, no events
void GnssMonitorTester ::testInitialTelemetry() {
    this->setParams(6, 500.0f);
    this->tick(1);

    ASSERT_TLM_SIZE(4);
    ASSERT_TLM_SatsInView(0, 12);
    ASSERT_TLM_Hdop(0, 1.0f);
    ASSERT_TLM_State(0, GnssState::FIX);
    ASSERT_TLM_DrDistance(0, 0.0f);
    ASSERT_EVENTS_SIZE(0);
}

//! REQ-01, REQ-03: 30 cycles without jamming -> no events at all, state stays FIX
//! (checked after every cycle, so the test history never overflows)
void GnssMonitorTester ::testNoFalseAlarm() {
    this->setParams(6, 500.0f);
    for (U32 i = 0; i < 30; i++) {
        this->tick(1);
        ASSERT_EVENTS_SIZE(0);
        ASSERT_TLM_State(0, GnssState::FIX);
        ASSERT_TLM_SatsInView(0, 12);
        ASSERT_TLM_DrDistance(0, 0.0f);
    }
}

//! REQ-02: jamming removes 2 satellites per cycle (down to 0), recovery adds 1 per cycle
void GnssMonitorTester ::testJammingReducesSatellites() {
    this->setParams(6, 500.0f);

    this->sendCmd_SET_JAMMING(0, 1, true);
    this->dispatchOne();
    ASSERT_CMD_RESPONSE_SIZE(1);
    ASSERT_CMD_RESPONSE(0, GnssMonitor::OPCODE_SET_JAMMING, 1, Fw::CmdResponse::OK);
    ASSERT_EVENTS_JammingChanged_SIZE(1);
    ASSERT_EVENTS_JammingChanged(0, true);

    const U32 expected[] = {10, 8, 6, 4, 2, 0, 0};
    for (U32 i = 0; i < 7; i++) {
        this->tick(1);
        ASSERT_TLM_SatsInView(0, expected[i]);
    }
    // no satellites: HDOP is the "no fix" value
    ASSERT_TLM_Hdop(0, 99.0f);

    this->sendCmd_SET_JAMMING(0, 2, false);
    this->dispatchOne();
    ASSERT_EVENTS_JammingChanged_SIZE(1);
    ASSERT_EVENTS_JammingChanged(0, false);

    this->tick(1);
    ASSERT_TLM_SatsInView(0, 1);
    this->tick(1);
    ASSERT_TLM_SatsInView(0, 2);
}

//! REQ-05: SET_SPEED accepts 0 and 3, rejects -0.1 and 3.1 with a warning
void GnssMonitorTester ::testSetSpeedBoundaries() {
    this->setParams(6, 500.0f);

    // Boundary values are accepted (no event on success)
    this->sendCmd_SET_SPEED(0, 1, 0.0f);
    this->dispatchOne();
    this->sendCmd_SET_SPEED(0, 2, 3.0f);
    this->dispatchOne();
    ASSERT_CMD_RESPONSE_SIZE(2);
    ASSERT_CMD_RESPONSE(0, GnssMonitor::OPCODE_SET_SPEED, 1, Fw::CmdResponse::OK);
    ASSERT_CMD_RESPONSE(1, GnssMonitor::OPCODE_SET_SPEED, 2, Fw::CmdResponse::OK);
    ASSERT_EVENTS_SIZE(0);

    // Values just outside the range are rejected with a warning
    this->clearHistory();
    this->sendCmd_SET_SPEED(0, 3, 3.1f);
    this->dispatchOne();
    this->sendCmd_SET_SPEED(0, 4, -0.1f);
    this->dispatchOne();
    ASSERT_CMD_RESPONSE_SIZE(2);
    ASSERT_CMD_RESPONSE(0, GnssMonitor::OPCODE_SET_SPEED, 3, Fw::CmdResponse::VALIDATION_ERROR);
    ASSERT_CMD_RESPONSE(1, GnssMonitor::OPCODE_SET_SPEED, 4, Fw::CmdResponse::VALIDATION_ERROR);
    ASSERT_EVENTS_SpeedRejected_SIZE(2);
    ASSERT_EVENTS_SpeedRejected(0, 3.1f);
    ASSERT_EVENTS_SpeedRejected(1, -0.1f);
    ASSERT_EVENTS_SIZE(2);

    // The rejected values did not change the speed (it is still 3.0 m/s)
    this->sendCmd_SET_JAMMING(0, 5, true);
    this->dispatchOne();
    this->tick(4);  // fix lost in the 4th cycle
    this->tick(1);
    ASSERT_TLM_DrDistance(0, 3.0f);
}

//! REQ-03: fix is lost exactly at 4 satellites (< MIN_SATS = 6), warning is not repeated
void GnssMonitorTester ::testFixLostAndDeadReckoning() {
    this->setParams(6, 500.0f);
    this->sendCmd_SET_JAMMING(0, 1, true);
    this->dispatchOne();

    // 10, 8, 6 satellites: the fix is still valid (6 is not below MIN_SATS)
    this->tick(3);
    ASSERT_TLM_SatsInView(0, 6);
    ASSERT_TLM_Hdop(0, 2.0f);
    ASSERT_TLM_State(0, GnssState::FIX);
    ASSERT_EVENTS_FixLost_SIZE(0);

    // 4 satellites: fix lost in this very cycle
    this->tick(1);
    ASSERT_EVENTS_FixLost_SIZE(1);
    ASSERT_EVENTS_FixLost(0, 4, 3.0f);
    ASSERT_TLM_State(0, GnssState::DEAD_RECKONING);
    ASSERT_TLM_DrDistance(0, 0.0f);

    // Next cycle: distance grows by the speed (1 m/s), the warning is not repeated
    this->tick(1);
    ASSERT_EVENTS_FixLost_SIZE(0);
    ASSERT_TLM_DrDistance(0, 1.0f);
    ASSERT_TLM_Hdop(0, 6.0f);
}

//! REQ-04: at 2 m/s and a 20 m limit the rover stops exactly at 20 m
void GnssMonitorTester ::testDrLimitStopsRover() {
    this->setParams(6, 20.0f);
    this->sendCmd_SET_SPEED(0, 1, 2.0f);
    this->dispatchOne();
    this->sendCmd_SET_JAMMING(0, 2, true);
    this->dispatchOne();

    this->tick(4);  // fix lost, distance 0
    this->tick(9);  // 9 cycles * 2 m = 18 m
    ASSERT_TLM_State(0, GnssState::DEAD_RECKONING);
    ASSERT_TLM_DrDistance(0, 18.0f);
    ASSERT_EVENTS_DeadReckoningLimit_SIZE(0);

    // 20 m is exactly the limit -> STOPPED with one warning
    this->tick(1);
    ASSERT_TLM_State(0, GnssState::STOPPED);
    ASSERT_TLM_DrDistance(0, 20.0f);
    ASSERT_EVENTS_DeadReckoningLimit_SIZE(1);
    ASSERT_EVENTS_DeadReckoningLimit(0, 20.0f, 20.0f);

    // While stopped the distance does not grow and the warning is not repeated
    this->tick(5);
    ASSERT_TLM_State(0, GnssState::STOPPED);
    ASSERT_TLM_DrDistance(0, 20.0f);
    ASSERT_EVENTS_DeadReckoningLimit_SIZE(0);
}

//! REQ-08: RESET_ALARM clears the distance and releases the stop
void GnssMonitorTester ::testResetAlarm() {
    this->setParams(6, 20.0f);
    this->sendCmd_SET_SPEED(0, 1, 2.0f);
    this->dispatchOne();
    this->sendCmd_SET_JAMMING(0, 2, true);
    this->dispatchOne();
    this->tick(14);
    ASSERT_TLM_State(0, GnssState::STOPPED);

    this->clearHistory();
    this->sendCmd_RESET_ALARM(0, 3);
    this->dispatchOne();
    ASSERT_CMD_RESPONSE_SIZE(1);
    ASSERT_CMD_RESPONSE(0, GnssMonitor::OPCODE_RESET_ALARM, 3, Fw::CmdResponse::OK);
    ASSERT_EVENTS_AlarmReset_SIZE(1);

    // Distance restarts from zero in DEAD_RECKONING
    this->tick(1);
    ASSERT_TLM_State(0, GnssState::DEAD_RECKONING);
    ASSERT_TLM_DrDistance(0, 2.0f);
    ASSERT_EVENTS_DeadReckoningLimit_SIZE(0);

    // ... and the rover stops again after 18 m more
    this->tick(8);
    ASSERT_TLM_DrDistance(0, 18.0f);
    this->tick(1);
    ASSERT_TLM_State(0, GnssState::STOPPED);
    ASSERT_EVENTS_DeadReckoningLimit_SIZE(1);
}

//! REQ-06: fix is restored on the 15th cycle after jamming is switched off
void GnssMonitorTester ::testFixRestored() {
    this->setParams(6, 500.0f);
    this->sendCmd_SET_JAMMING(0, 1, true);
    this->dispatchOne();
    this->tick(6);  // satellites 10, 8, 6, 4, 2, 0 -> fix lost, dead reckoning
    ASSERT_TLM_State(0, GnssState::DEAD_RECKONING);
    ASSERT_TLM_SatsInView(0, 0);

    this->sendCmd_SET_JAMMING(0, 2, false);
    this->dispatchOne();

    // 14 cycles: satellites 1..12, the fix is valid from the 6th cycle,
    // 9 stable cycles are not enough (10 are required)
    this->tick(14);
    ASSERT_TLM_SatsInView(0, 12);
    ASSERT_TLM_State(0, GnssState::DEAD_RECKONING);
    ASSERT_EVENTS_FixRestored_SIZE(0);

    // 10th stable cycle: restored, distance cleared
    this->tick(1);
    ASSERT_EVENTS_FixRestored_SIZE(1);
    ASSERT_TLM_State(0, GnssState::FIX);
    ASSERT_TLM_DrDistance(0, 0.0f);
}

//! REQ-06: the fix is also restored from the STOPPED state
void GnssMonitorTester ::testRestoreFromStopped() {
    this->setParams(6, 20.0f);
    this->sendCmd_SET_SPEED(0, 1, 2.0f);
    this->dispatchOne();
    this->sendCmd_SET_JAMMING(0, 2, true);
    this->dispatchOne();
    this->tick(14);
    ASSERT_TLM_State(0, GnssState::STOPPED);

    this->sendCmd_SET_JAMMING(0, 3, false);
    this->dispatchOne();
    this->tick(14);
    ASSERT_TLM_State(0, GnssState::STOPPED);
    ASSERT_EVENTS_FixRestored_SIZE(0);

    this->tick(1);
    ASSERT_EVENTS_FixRestored_SIZE(1);
    ASSERT_TLM_State(0, GnssState::FIX);
    ASSERT_TLM_DrDistance(0, 0.0f);
}

//! REQ-07: with MIN_SATS = 3 the fix is lost at 2 satellites, not at 4
void GnssMonitorTester ::testMinSatsParameter() {
    this->setParams(3, 500.0f);
    this->sendCmd_SET_JAMMING(0, 1, true);
    this->dispatchOne();

    this->tick(4);  // 10, 8, 6, 4 satellites: 4 >= 3, still a valid fix
    ASSERT_TLM_SatsInView(0, 4);
    ASSERT_TLM_State(0, GnssState::FIX);
    ASSERT_EVENTS_FixLost_SIZE(0);

    this->tick(1);  // 2 satellites < 3, HDOP 6.0
    ASSERT_EVENTS_FixLost_SIZE(1);
    ASSERT_EVENTS_FixLost(0, 2, 6.0f);
    ASSERT_TLM_State(0, GnssState::DEAD_RECKONING);
}

//! Regression DEF-01: parameters are NOT loaded -> built-in defaults (6 satellites, 500 m)
void GnssMonitorTester ::testUnloadedParamsUseDefaults() {
    // No setParams(): the parameter values are not available to the component
    this->sendCmd_SET_JAMMING(0, 1, true);
    this->dispatchOne();

    this->tick(3);
    ASSERT_EVENTS_FixLost_SIZE(0);

    // With the default MIN_SATS = 6 the fix is lost at 4 satellites
    this->tick(1);
    ASSERT_EVENTS_FixLost_SIZE(1);
    ASSERT_EVENTS_FixLost(0, 4, 3.0f);

    // With the default limit of 500 m the rover does not stop after 1 m
    this->tick(1);
    ASSERT_TLM_State(0, GnssState::DEAD_RECKONING);
    ASSERT_TLM_DrDistance(0, 1.0f);
    ASSERT_EVENTS_DeadReckoningLimit_SIZE(0);
}

// ----------------------------------------------------------------------
// Helper functions
// ----------------------------------------------------------------------

void GnssMonitorTester ::tick(U32 n) {
    for (U32 i = 0; i < n; i++) {
        this->clearHistory();
        this->invoke_to_run(0, 0);
    }
}

void GnssMonitorTester ::tickNoClear(U32 n) {
    this->clearHistory();
    for (U32 i = 0; i < n; i++) {
        this->invoke_to_run(0, 0);
    }
}

void GnssMonitorTester ::dispatchOne() {
    ASSERT_EQ(this->component.doDispatch(), Fw::QueuedComponentBase::MSG_DISPATCH_OK);
}

void GnssMonitorTester ::setParams(U32 minSats, F32 drLimit) {
    this->paramSet_MIN_SATS(minSats, Fw::ParamValid::VALID);
    this->paramSet_DR_LIMIT_M(drLimit, Fw::ParamValid::VALID);
    this->component.loadParameters();
}

}  // namespace HiNamespace

