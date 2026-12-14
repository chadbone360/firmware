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
#ifdef MQTT_TEST_DEST
#ifndef MQTT_TEST_DEST_NAME
#define MQTT_TEST_DEST_NAME "Gate"
#endif
#ifndef MQTT_TEST_MIN_SECS
#define MQTT_TEST_MIN_SECS 30
#endif
#endif
#if LOCATION_ECHO
#include "GPSStatus.h"
#include "Observer.h"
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
    int onGPSChanged(const meshtastic::GPSStatus *status);
    CallbackObserver<ReplyBotModule, const meshtastic::GPSStatus *> gpsObserver =
        CallbackObserver<ReplyBotModule, const meshtastic::GPSStatus *>(this, &ReplyBotModule::onGPSChanged);
#endif
    void sendReply(const meshtastic_MeshPacket &rx, const uint8_t *text, size_t textLength);
#ifdef MQTT_TEST_DEST
    /// True if the packet was an MQTT test request (answered or refused).
    bool answerMqttTest(const meshtastic_MeshPacket &mp);
    uint32_t lastMqttTestMs = 0;
    bool mqttTestedBefore = false;
#endif
};
#endif // MESHTASTIC_EXCLUDE_REPLYBOT
