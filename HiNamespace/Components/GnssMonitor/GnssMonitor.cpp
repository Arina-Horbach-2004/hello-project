// ======================================================================
// \title  GnssMonitor.cpp
// \author Horbach A.A.
// \brief  cpp file for GnssMonitor component implementation class
// ======================================================================

#include "HiNamespace/Components/GnssMonitor/GnssMonitor.hpp"

namespace HiNamespace {

// ----------------------------------------------------------------------
// Component construction and destruction
// ----------------------------------------------------------------------

GnssMonitor ::GnssMonitor(const char* const compName) : GnssMonitorComponentBase(compName) {}

GnssMonitor ::~GnssMonitor() {}

// ----------------------------------------------------------------------
// Handler implementations for typed input ports
// ----------------------------------------------------------------------

void GnssMonitor ::run_handler(FwIndexType portNum, U32 context) {
        // Parameters may be unavailable (e.g. parameter database not loaded):
    // fall back to safe built-in defaults instead of using 0
    Fw::ParamValid valid;
    U32 minSats = this->paramGet_MIN_SATS(valid);
    if (!this->isUsable(valid)) {
        minSats = DEFAULT_MIN_SATS;
    }
    F32 drLimit = this->paramGet_DR_LIMIT_M(valid);
    if (!this->isUsable(valid)) {
        drLimit = DEFAULT_DR_LIMIT_M;
    }

    // 1. Simulate the receiver, 2. evaluate the fix, 3. react
    this->updateSatellites();
    this->m_hdop = this->computeHdop();
    this->updateState(minSats, drLimit);

    // 4. Downlink telemetry every cycle
    this->tlmWrite_SatsInView(this->m_sats);
    this->tlmWrite_Hdop(this->m_hdop);
    this->tlmWrite_State(this->m_state);
    this->tlmWrite_DrDistance(this->m_drDistance);
}

// ----------------------------------------------------------------------
// Private helper methods
// ----------------------------------------------------------------------

void GnssMonitor ::updateSatellites() {
    if (this->m_jamming) {
        if (this->m_sats > SAT_LOSS_PER_S) {
            this->m_sats -= SAT_LOSS_PER_S;
        } else {
            this->m_sats = 0;
        }
    } else if (this->m_sats < SATS_NOMINAL) {
        this->m_sats += SAT_GAIN_PER_S;
    }
}

F32 GnssMonitor ::computeHdop() const {
    if (this->m_sats == 0) {
        return HDOP_NO_FIX;
    }
    return HDOP_K / static_cast<F32>(this->m_sats);
}

bool GnssMonitor ::isUsable(Fw::ParamValid valid) const {
    return (valid == Fw::ParamValid::VALID) || (valid == Fw::ParamValid::DEFAULT);
}

void GnssMonitor ::restoreFix() {
    this->m_state = GnssState::FIX;
    this->m_drDistance = 0.0f;
    this->log_ACTIVITY_HI_FixRestored();
}

void GnssMonitor ::updateState(U32 minSats, F32 drLimit) {
    const bool good = (this->m_sats >= minSats) && (this->m_hdop <= HDOP_MAX);

    if (good) {
        if (this->m_goodSeconds < RECOVER_S) {
            this->m_goodSeconds++;
        }
    } else {
        this->m_goodSeconds = 0;
    }
    const bool stable = good && (this->m_goodSeconds >= RECOVER_S);

    switch (this->m_state.e) {
        case GnssState::FIX:
            if (!good) {
                this->m_state = GnssState::DEAD_RECKONING;
                this->m_drDistance = 0.0f;
                this->log_WARNING_HI_FixLost(this->m_sats, this->m_hdop);
            }
            break;
        case GnssState::DEAD_RECKONING:
            if (stable) {
                this->restoreFix();
            } else {
                this->m_drDistance += this->m_speed;  // one cycle = 1 s
                if (this->m_drDistance >= drLimit) {
                    this->m_state = GnssState::STOPPED;
                    this->log_WARNING_HI_DeadReckoningLimit(this->m_drDistance, drLimit);
                }
            }
            break;
        case GnssState::STOPPED:
            if (stable) {
                this->restoreFix();
            }
            break;
        default:
            FW_ASSERT(0, this->m_state.e);
    }
}

// ----------------------------------------------------------------------
// Handler implementations for commands
// ----------------------------------------------------------------------

void GnssMonitor ::SET_JAMMING_cmdHandler(FwOpcodeType opCode, U32 cmdSeq, bool jamming) {
    this->m_jamming = jamming;
    this->log_ACTIVITY_HI_JammingChanged(jamming);
    this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::OK);
}

void GnssMonitor ::SET_SPEED_cmdHandler(FwOpcodeType opCode, U32 cmdSeq, F32 speed) {
    if (speed < SPEED_MIN || speed > SPEED_MAX) {
        this->log_WARNING_LO_SpeedRejected(speed);
        this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::VALIDATION_ERROR);
        return;
    }
    this->m_speed = speed;
    this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::OK);
}

void GnssMonitor ::RESET_ALARM_cmdHandler(FwOpcodeType opCode, U32 cmdSeq) {
    this->m_drDistance = 0.0f;
    if (this->m_state == GnssState::STOPPED) {
        this->m_state = GnssState::DEAD_RECKONING;
    }
    this->log_ACTIVITY_LO_AlarmReset();
    this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::OK);
}

}  // namespace HiNamespace