// ======================================================================
// \title  GnssMonitor.hpp
// \author Horbach A.A.
// \brief  hpp file for GnssMonitor component implementation class
// ======================================================================

#ifndef HiNamespace_GnssMonitor_HPP
#define HiNamespace_GnssMonitor_HPP

#include "HiNamespace/Components/GnssMonitor/GnssMonitorComponentAc.hpp"

namespace HiNamespace {

class GnssMonitor final : public GnssMonitorComponentBase {
  public:
    // ----------------------------------------------------------------------
    // Component construction and destruction
    // ----------------------------------------------------------------------

    //! Construct GnssMonitor object
    GnssMonitor(const char* const compName  //!< The component name
    );

    //! Destroy GnssMonitor object
    ~GnssMonitor();

  private:
    // ----------------------------------------------------------------------
    // Handler implementations for typed input ports
    // ----------------------------------------------------------------------

    //! Handler implementation for run
    void run_handler(FwIndexType portNum,  //!< The port number
                     U32 context           //!< The call order
                     ) override;

  private:
    // ----------------------------------------------------------------------
    // Handler implementations for commands
    // ----------------------------------------------------------------------

    //! Handler implementation for command SET_JAMMING
    void SET_JAMMING_cmdHandler(FwOpcodeType opCode,  //!< The opcode
                                U32 cmdSeq,           //!< The command sequence number
                                bool jamming          //!< true = GNSS is jammed
                                ) override;

    //! Handler implementation for command SET_SPEED
    void SET_SPEED_cmdHandler(FwOpcodeType opCode,  //!< The opcode
                              U32 cmdSeq,           //!< The command sequence number
                              F32 speed             //!< Rover speed, m/s (0..3)
                              ) override;

    //! Handler implementation for command RESET_ALARM
    void RESET_ALARM_cmdHandler(FwOpcodeType opCode,  //!< The opcode
                                U32 cmdSeq            //!< The command sequence number
                                ) override;

  private:
    // ----------------------------------------------------------------------
    // Private helper methods and state
    // ----------------------------------------------------------------------

    //! Move the simulated satellite count toward nominal or toward zero
    void updateSatellites();

    //! HDOP derived from the number of satellites
    F32 computeHdop() const;

    //! Evaluate the fix, switch the state and raise events
    void updateState(U32 minSats, F32 drLimit);

    //! Return to normal navigation
    void restoreFix();
   //! A parameter value may be used if it was loaded or has its default
    bool isUsable(Fw::ParamValid valid) const;

    static constexpr U32 DEFAULT_MIN_SATS = 6;         //!< fallback if MIN_SATS is unavailable
    static constexpr F32 DEFAULT_DR_LIMIT_M = 500.0f;  //!< fallback if DR_LIMIT_M is unavailable
    static constexpr U32 SATS_NOMINAL = 12;       //!< satellites with clear sky
    static constexpr U32 SAT_GAIN_PER_S = 1;      //!< satellites acquired per cycle
    static constexpr U32 SAT_LOSS_PER_S = 2;      //!< satellites lost per cycle when jammed
    static constexpr U32 RECOVER_S = 10;          //!< stable seconds needed to restore the fix
    static constexpr F32 HDOP_K = 12.0f;          //!< HDOP = HDOP_K / satellites
    static constexpr F32 HDOP_NO_FIX = 99.0f;     //!< HDOP with zero satellites
    static constexpr F32 HDOP_MAX = 5.0f;         //!< highest HDOP of a valid fix
    static constexpr F32 SPEED_MIN = 0.0f;        //!< lowest allowed speed, m/s
    static constexpr F32 SPEED_MAX = 3.0f;        //!< highest allowed speed, m/s

    GnssState m_state = GnssState::FIX;  //!< current GNSS state
    U32 m_sats = SATS_NOMINAL;           //!< satellites in view
    F32 m_hdop = 1.0f;                   //!< current HDOP
    bool m_jamming = false;              //!< jamming simulation switch
    F32 m_speed = 1.0f;                  //!< rover speed, m/s
    F32 m_drDistance = 0.0f;             //!< distance without fix, m
    U32 m_goodSeconds = 0;               //!< consecutive seconds with good GNSS
};

}  // namespace HiNamespace

#endif