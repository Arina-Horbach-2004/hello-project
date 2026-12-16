"""Smoke test for the GnssMonitor component in FirstDeployment.

Run (with the deployment already started by `fprime-gds` in another terminal):
    cd ~/hello-project/HiNamespace/FirstDeployment
    pytest test/int/test_gnssmonitor_smoke.py -v

The fprime_test_api fixture comes from the fprime-gds pytest plugin. It connects
to the running GDS using the settings in ./fprime-gds.yml.
"""

COMP = "HiNamespace.gnssMonitor"  # instance name in the topology
CMD_DISP = "CdhCore.cmdDisp"      # command dispatcher in F´ v4 deployments


def test_deployment_is_alive(fprime_test_api):
    """The deployment runs and the component sends telemetry every second."""
    fprime_test_api.await_telemetry(f"{COMP}.SatsInView", timeout=5)
    fprime_test_api.await_telemetry(f"{COMP}.Hdop", timeout=5)


def test_command_round_trip(fprime_test_api):
    """A valid command is dispatched, completed and confirmed by an event."""
    fprime_test_api.send_and_assert_command(
        f"{COMP}.SET_JAMMING", [False], commander=CMD_DISP, timeout=5
    )
    fprime_test_api.assert_event(f"{COMP}.JammingChanged", timeout=3)


def test_invalid_command_is_rejected(fprime_test_api):
    """An out-of-range speed produces a warning and a command error."""
    fprime_test_api.send_command(f"{COMP}.SET_SPEED", [9.0])
    fprime_test_api.assert_event(f"{COMP}.SpeedRejected", timeout=3)
    fprime_test_api.assert_event(f"{CMD_DISP}.OpCodeError", timeout=3)


def test_jamming_changes_telemetry(fprime_test_api):
    """Uplink (command) changes downlink (telemetry): jamming drains the satellites,
    then the fix is lost and restored."""
    fprime_test_api.send_and_assert_command(
        f"{COMP}.SET_JAMMING", [True], commander=CMD_DISP, timeout=5
    )
    fprime_test_api.await_telemetry(f"{COMP}.SatsInView", 0, timeout=12)
    fprime_test_api.assert_event(f"{COMP}.FixLost", timeout=3)

    # Leave the system in a normal state for the next test
    fprime_test_api.send_and_assert_command(
        f"{COMP}.SET_JAMMING", [False], commander=CMD_DISP, timeout=5
    )
    fprime_test_api.await_telemetry(f"{COMP}.SatsInView", 12, timeout=25)
    fprime_test_api.assert_event(f"{COMP}.FixRestored", timeout=25)


def test_parameter_can_be_set(fprime_test_api):
    """A parameter is accepted from the ground."""
    fprime_test_api.send_and_assert_command(
        f"{COMP}.DR_LIMIT_M_PRM_SET", [500.0], commander=CMD_DISP, timeout=5
    )