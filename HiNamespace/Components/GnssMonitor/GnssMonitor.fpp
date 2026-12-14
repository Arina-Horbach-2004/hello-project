module HiNamespace {

    @ GNSS receiver state seen by the rover software
    enum GnssState {
        FIX             @< Valid GNSS fix, normal navigation
        DEAD_RECKONING  @< No fix, navigation by IMU and odometry (degraded mode)
        STOPPED         @< Dead-reckoning distance limit reached, rover stopped
    }

    @ Simulated GNSS monitor of the logistics rover (LR1: S-01, S-02, E-01, F-02, F-09)
    active component GnssMonitor {

        @ Periodic call from the 1 Hz rate group
        sync input port run: Svc.Sched

        @ Switch the jamming simulation on or off
        async command SET_JAMMING(
            jamming: bool @< true = GNSS is jammed
        )

        @ Set the rover speed used for dead-reckoning distance
        async command SET_SPEED(
            speed: F32 @< Rover speed, m/s (0..3)
        )

        @ Clear the dead-reckoning distance and release the stop
        async command RESET_ALARM()

        @ Minimum number of satellites for a valid fix
        param MIN_SATS: U32 default 6

        @ Maximum dead-reckoning distance before the rover stops, m
        param DR_LIMIT_M: F32 default 500.0

        @ Jamming simulation was switched
        event JammingChanged(jamming: bool) severity activity high format "GNSS jamming simulation set to {}"

        @ GNSS fix lost, dead reckoning started
        event FixLost(sats: U32, hdop: F32) severity warning high format "GNSS fix lost: {} satellites, HDOP {.1f}"

        @ GNSS fix restored after the stable period
        event FixRestored() severity activity high format "GNSS fix restored, back to normal navigation"

        @ Dead-reckoning distance limit reached
        event DeadReckoningLimit(distance: F32, limit: F32) severity warning high format "Dead-reckoning {.1f} m >= {.1f} m, rover stopped"

        @ Speed outside the allowed range
        event SpeedRejected(speed: F32) severity warning low format "Speed {.1f} m/s rejected: allowed 0..3 m/s"

        @ Alarm was reset by the operator
        event AlarmReset() severity activity low format "Dead-reckoning alarm reset"

        @ Number of satellites in view
        telemetry SatsInView: U32

        @ Horizontal dilution of precision
        telemetry Hdop: F32

        @ Current GNSS state
        telemetry State: GnssState

        @ Distance travelled without GNSS fix, m
        telemetry DrDistance: F32

        ###############################################################################
        # Standard AC Ports: Required for Channels, Events, Commands, and Parameters  #
        ###############################################################################
        @ Port for requesting the current time
        time get port timeCaller

        @ Enables command handling
        import Fw.Command

        @ Enables event handling
        import Fw.Event

        @ Enables telemetry channels handling
        import Fw.Channel

        @ Port to return the value of a parameter
        param get port prmGetOut

        @ Port to set the value of a parameter
        param set port prmSetOut
    }
}