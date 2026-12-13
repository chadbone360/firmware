#pragma once
#include "configuration.h"
#if !MESHTASTIC_EXCLUDE_REPLYBOT
#include "SinglePortModule.h"
#include "mesh/generated/meshtastic/mesh.pb.h"

#include <cstddef>
#include <cstdint>

#ifndef LOCATION_ECHO
#define LOCATION_ECHO 0
#endif

class ReplyBotModule : public SinglePortModule
{
  public:
    ReplyBotModule();
    void setup() override;
    bool wantPacket(const meshtastic_MeshPacket *p) override;
    ProcessMessage handleReceived(const meshtastic_MeshPacket &mp) override;

  protected:
#if LOCATION_ECHO
    /// True if the packet was a location request (answered or refused), so the echo check is skipped.
    bool answerLocation(const meshtastic_MeshPacket &mp);
#endif
    void sendReply(const meshtastic_MeshPacket &rx, const uint8_t *text, size_t textLength);
};
#endif // MESHTASTIC_EXCLUDE_REPLYBOT
