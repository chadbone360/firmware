#pragma once
#include "configuration.h"
#ifdef POSITION_DM_DEST
#include "ProtobufModule.h"
#include "concurrency/OSThread.h"
#include "mesh/generated/meshtastic/mesh.pb.h"

#ifndef POSITION_DM_MIN_SECS
#define POSITION_DM_MIN_SECS 120
#endif
#ifndef POSITION_DM_MAX_SECS
#define POSITION_DM_MAX_SECS 1800
#endif
#ifndef POSITION_DM_MIN_METERS
#define POSITION_DM_MIN_METERS 200
#endif

// Sends our GPS position as a PKI direct message to POSITION_DM_DEST on
// PRIVATE_APP. POSITION_APP is never PKI-encrypted (Router::perhapsEncode), and
// MQTT gateways that cannot decrypt a packet upload it only when it is PKI.
class PositionDmModule : public ProtobufModule<meshtastic_Position>, private concurrency::OSThread
{
  public:
    PositionDmModule();

  protected:
    bool handleReceivedProtobuf(const meshtastic_MeshPacket &mp, meshtastic_Position *p) override { return false; }
    int32_t runOnce() override;

  private:
    uint32_t lastSentMs = 0;
    bool sentBefore = false;
    bool warnedNoKey = false;
    int32_t lastLat = 0;
    int32_t lastLon = 0;
};
#endif // POSITION_DM_DEST
