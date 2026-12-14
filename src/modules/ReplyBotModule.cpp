#include "configuration.h"
#if !MESHTASTIC_EXCLUDE_REPLYBOT

#include "EchoReply.h"
#include "MeshService.h"
#include "NodeDB.h"
#include "ReplyBotModule.h"
#include "mesh/MeshTypes.h"
#if LOCATION_ECHO || defined(MQTT_TEST_DEST)
#include "Channels.h"

#include <cstdio>
#endif
#ifdef MQTT_TEST_DEST
#include "MqttTestReply.h"
#include "Throttle.h"
#endif
#if LOCATION_ECHO
#include "GPSStatus.h"
#include "LocationReply.h"
#include "PowerStatus.h"
#include "RTC.h"
#include "gps/GPS.h"
#endif

#if LOCATION_ECHO || defined(MQTT_TEST_DEST)
static bool isPrivateChannel(ChannelIndex index)
{
    return channels.getByIndex(index).settings.psk.size > 1;
}

// Family: a favorite, anyone asking on a private channel (FamBam: having its key is the proof), or a DM from a node
// last heard on a private channel. A new family radio needs no reflash and no favorite.
static bool isFamily(const meshtastic_MeshPacket &mp)
{
    if (!mp.pki_encrypted && isPrivateChannel(mp.channel)) {
        return true;
    }
    const meshtastic_NodeInfoLite *node = nodeDB->getMeshNode(mp.from);
    return node && (node->is_favorite || isPrivateChannel(node->channel));
}

// "Mel 7BD8": short name and last four hex digits of the node number.
static void nodeName(NodeNum num, char *out, size_t capacity)
{
    const meshtastic_NodeInfoLite *node = nodeDB->getMeshNode(num);
    const char *shortName = node && node->has_user && node->user.short_name[0] ? node->user.short_name : "!";
    std::snprintf(out, capacity, "%s %04X", shortName, static_cast<unsigned>(num & 0xffff));
}
#endif

#if LOCATION_ECHO

// The firmware clears its own position when the GPS loses lock; this keeps the last locked fix for "Last fix ...".
static meshtastic_Position lastLocked = meshtastic_Position_init_default;
static uint32_t lastLockedMs = 0;
#endif

#include <cstring>

ReplyBotModule::ReplyBotModule() : SinglePortModule("replybot", meshtastic_PortNum_TEXT_MESSAGE_APP) {}

void ReplyBotModule::setup()
{
#if LOCATION_ECHO
    if (gps) {
        gpsObserver.observe(&gps->newStatus);
    }
#endif
}

#if LOCATION_ECHO
int ReplyBotModule::onGPSChanged(const meshtastic::GPSStatus *status)
{
    if (status->getHasLock() && gps && (gps->p.latitude_i != 0 || gps->p.longitude_i != 0)) {
        lastLocked = gps->p;
        lastLockedMs = millis();
    }
    return 0;
}
#endif

bool ReplyBotModule::wantPacket(const meshtastic_MeshPacket *p)
{
    return p && p->decoded.portnum == ourPortNum;
}

ProcessMessage ReplyBotModule::handleReceived(const meshtastic_MeshPacket &mp)
{
    if (isFromUs(&mp)) {
        return ProcessMessage::CONTINUE;
    }

    const bool isDirectMessage = mp.to == nodeDB->getNodeNum();
    if (!isDirectMessage && !isBroadcast(mp.to)) {
        return ProcessMessage::CONTINUE;
    }

#if LOCATION_ECHO
    if (answerLocation(mp)) {
        return ProcessMessage::CONTINUE;
    }
#endif
#ifdef MQTT_TEST_DEST
    if (answerMqttTest(mp)) {
        return ProcessMessage::CONTINUE;
    }
#endif

    uint8_t reply[sizeof(mp.decoded.payload.bytes)];
    size_t replyLength = 0;
    if (!EchoReply::build(mp.decoded.payload.bytes, mp.decoded.payload.size, reply, sizeof(reply), replyLength)) {
        return ProcessMessage::CONTINUE;
    }

    sendReply(mp, reply, replyLength);
    return ProcessMessage::CONTINUE;
}

#if LOCATION_ECHO
bool ReplyBotModule::answerLocation(const meshtastic_MeshPacket &mp)
{
    char idHex[5];
    std::snprintf(idHex, sizeof(idHex), "%04x", static_cast<unsigned>(nodeDB->getNodeNum() & 0xffff));
    if (!LocationReply::matches(mp.decoded.payload.bytes, mp.decoded.payload.size, owner.short_name, idHex)) {
        return false;
    }

    // Never on LongFast or any channel with a well-known key (0 or 1 byte PSK): that would broadcast where we are.
    if (!mp.pki_encrypted && !isPrivateChannel(mp.channel)) {
        LOG_INFO("Location echo: ignored on non-private channel %u", mp.channel);
        return true;
    }
    if (!isFamily(mp)) {
        LOG_INFO("Location echo: 0x%08x is not family (favorite or heard on a private channel), ignored", mp.from);
        return true;
    }

    // Lock lost since the last fix: localPosition has been cleared, so use the copy kept by onGPSChanged.
    const bool useLastLocked = localPosition.latitude_i == 0 && localPosition.longitude_i == 0 && lastLockedMs;
    const meshtastic_Position &pos = useLastLocked ? lastLocked : localPosition;

    LocationReply::Fix fix;
    fix.hasPosition = pos.latitude_i != 0 || pos.longitude_i != 0;
    fix.latitudeI = pos.latitude_i;
    fix.longitudeI = pos.longitude_i;
    fix.hasAltitude = pos.has_altitude;
    fix.altitude = pos.altitude;
    fix.hasGps = gpsStatus && gpsStatus->getIsConnected();
    fix.hasLock = gpsStatus && gpsStatus->getHasLock();
    fix.fixType = pos.fix_type;
    fix.satsInView = gpsStatus ? gpsStatus->getNumSatellites() : pos.sats_in_view;
    fix.hdop = pos.HDOP;
    const uint32_t stamp = pos.timestamp ? pos.timestamp : pos.time;
    const uint32_t now = getValidTime(RTCQualityDevice);
    fix.ageKnown = stamp && now && now >= stamp;
    fix.ageSecs = fix.ageKnown ? now - stamp : 0;
    if (useLastLocked) {
        fix.ageKnown = true;
        fix.ageSecs = (millis() - lastLockedMs) / 1000;
    }
    fix.hasSpeed = pos.has_ground_speed;
    fix.speedKmh = pos.ground_speed;
    fix.hasTrack = pos.has_ground_track;
    fix.track = pos.ground_track;
    switch (pos.location_source) {
    case meshtastic_Position_LocSource_LOC_MANUAL:
        fix.source = LocationReply::Source::Manual;
        break;
    case meshtastic_Position_LocSource_LOC_INTERNAL:
        fix.source = LocationReply::Source::Internal;
        break;
    case meshtastic_Position_LocSource_LOC_EXTERNAL:
        fix.source = LocationReply::Source::External;
        break;
    default:
        fix.source = LocationReply::Source::Unset;
        break;
    }
    fix.fixedPosition = config.position.fixed_position;
    if (powerStatus) {
        fix.battery = powerStatus->getHasBattery() ? powerStatus->getBatteryChargePercent() : -1;
        fix.usb = powerStatus->getHasUSB();
    }

    char name[24];
    std::snprintf(name, sizeof(name), "%s %04X", owner.short_name, static_cast<unsigned>(nodeDB->getNodeNum() & 0xffff));
    char text[sizeof(mp.decoded.payload.bytes)];
    const size_t length = LocationReply::build(name, fix, text, sizeof(text));
    sendReply(mp, reinterpret_cast<const uint8_t *>(text), length);
    LOG_INFO("Location echo: answered 0x%08x on channel %u", mp.from, mp.channel);
    return true;
}
#endif

#ifdef MQTT_TEST_DEST
bool ReplyBotModule::answerMqttTest(const meshtastic_MeshPacket &mp)
{
    char idHex[5];
    std::snprintf(idHex, sizeof(idHex), "%04x", static_cast<unsigned>(nodeDB->getNodeNum() & 0xffff));
    if (!MqttTestReply::matches(mp.decoded.payload.bytes, mp.decoded.payload.size, owner.short_name, idHex)) {
        return false;
    }
    if (!mp.pki_encrypted && !isPrivateChannel(mp.channel)) {
        LOG_INFO("MQTT test: ignored on non-private channel %u", mp.channel);
        return true;
    }
    if (!isFamily(mp)) {
        LOG_INFO("MQTT test: 0x%08x is not family, ignored", mp.from);
        return true;
    }

    char self[24];
    nodeName(nodeDB->getNodeNum(), self, sizeof(self));
    char text[sizeof(mp.decoded.payload.bytes)];
    size_t length;
    const NodeNum dest = MQTT_TEST_DEST;
    const meshtastic_NodeInfoLite *node = nodeDB->getMeshNode(dest);
    if (mqttTestedBefore && Throttle::isWithinTimespanMs(lastMqttTestMs, MQTT_TEST_MIN_SECS * 1000)) {
        const uint32_t wait = MQTT_TEST_MIN_SECS - (millis() - lastMqttTestMs) / 1000;
        length =
            MqttTestReply::buildReply(text, sizeof(text), self, MqttTestReply::Result::TooSoon, 0, MQTT_TEST_DEST_NAME, wait);
    } else if (!node || node->user.public_key.size != 32) {
        length = MqttTestReply::buildReply(text, sizeof(text), self, MqttTestReply::Result::NoKey, 0, MQTT_TEST_DEST_NAME, 0);
    } else {
        meshtastic_MeshPacket *p = allocDataPacket();
        p->to = dest;
        p->pki_encrypted = true; // MQTT gateways without our channel keys upload only PKI DMs
        p->want_ack = false;
        char asker[24];
        nodeName(mp.from, asker, sizeof(asker));
        p->decoded.payload.size = MqttTestReply::buildTestText(reinterpret_cast<char *>(p->decoded.payload.bytes),
                                                               sizeof(p->decoded.payload.bytes), p->id, self, asker);
        const uint32_t packetId = p->id;
        service->sendToMesh(p);
        lastMqttTestMs = millis();
        mqttTestedBefore = true;
        LOG_INFO("MQTT test: sent 0x%08x to 0x%08x for 0x%08x", packetId, dest, mp.from);
        length =
            MqttTestReply::buildReply(text, sizeof(text), self, MqttTestReply::Result::Sent, packetId, MQTT_TEST_DEST_NAME, 0);
    }
    sendReply(mp, reinterpret_cast<const uint8_t *>(text), length);
    return true;
}
#endif

void ReplyBotModule::sendReply(const meshtastic_MeshPacket &rx, const uint8_t *text, size_t textLength)
{
    meshtastic_MeshPacket *reply = allocDataPacket();
    reply->to = isBroadcast(rx.to) ? rx.to : rx.from;
    reply->channel = rx.channel;
    reply->pki_encrypted = rx.pki_encrypted; // a PKI DM is answered by PKI or not at all
    reply->want_ack = false;
    reply->decoded.want_response = false;
    reply->decoded.payload.size = textLength;
    std::memcpy(reply->decoded.payload.bytes, text, textLength);
    service->sendToMesh(reply);
}
#endif // MESHTASTIC_EXCLUDE_REPLYBOT
