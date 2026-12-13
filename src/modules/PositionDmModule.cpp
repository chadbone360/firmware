#include "PositionDmModule.h"
#ifdef POSITION_DM_DEST

#include "GPSStatus.h"
#include "MeshService.h"
#include "NodeDB.h"
#include "PositionDmPolicy.h"
#include "RTC.h"
#include "Throttle.h"
#include "gps/GeoCoord.h"

static constexpr int32_t CHECK_MS = 15 * 1000;

PositionDmModule::PositionDmModule()
    : ProtobufModule("positiondm", meshtastic_PortNum_PRIVATE_APP, &meshtastic_Position_msg), concurrency::OSThread("PositionDm")
{
}

int32_t PositionDmModule::runOnce()
{
    const NodeNum dest = POSITION_DM_DEST;
    const bool hasFix = !config.position.fixed_position && gpsStatus && gpsStatus->getHasLock() &&
                        (localPosition.latitude_i != 0 || localPosition.longitude_i != 0);
    const float moved = sentBefore ? GeoCoord::latLongToMeter(lastLat * 1e-7, lastLon * 1e-7, localPosition.latitude_i * 1e-7,
                                                              localPosition.longitude_i * 1e-7)
                                   : 0;
    if (!PositionDmPolicy::shouldSend(hasFix, sentBefore, Throttle::isWithinTimespanMs(lastSentMs, POSITION_DM_MIN_SECS * 1000),
                                      Throttle::isWithinTimespanMs(lastSentMs, POSITION_DM_MAX_SECS * 1000), moved,
                                      POSITION_DM_MIN_METERS)) {
        return CHECK_MS;
    }

    const meshtastic_NodeInfoLite *node = nodeDB->getMeshNode(dest);
    if (!node || node->user.public_key.size != 32) {
        if (!warnedNoKey) {
            LOG_WARN("PositionDm: no public key for 0x%08x yet, not sending", dest);
            warnedNoKey = true;
        }
        return CHECK_MS;
    }

    meshtastic_Position pos = meshtastic_Position_init_default;
    pos.has_latitude_i = pos.has_longitude_i = true;
    pos.latitude_i = localPosition.latitude_i;
    pos.longitude_i = localPosition.longitude_i;
    pos.has_altitude = localPosition.has_altitude;
    pos.altitude = localPosition.altitude;
    pos.has_ground_speed = localPosition.has_ground_speed;
    pos.ground_speed = localPosition.ground_speed;
    pos.has_ground_track = localPosition.has_ground_track;
    pos.ground_track = localPosition.ground_track;
    pos.sats_in_view = localPosition.sats_in_view;
    pos.location_source = localPosition.location_source;
    pos.time = getValidTime(RTCQualityNTP);
    pos.timestamp = localPosition.timestamp;

    meshtastic_MeshPacket *p = allocDataProtobuf(pos);
    p->to = dest;
    p->pki_encrypted = true; // PKI or nothing: a channel-encrypted copy would never reach MQTT
    p->want_ack = false;
    p->priority = meshtastic_MeshPacket_Priority_BACKGROUND;
    service->sendToMesh(p);

    LOG_INFO("PositionDm: sent position to 0x%08x (moved %.0f m)", dest, moved);
    lastSentMs = millis();
    sentBefore = true;
    lastLat = localPosition.latitude_i;
    lastLon = localPosition.longitude_i;
    return CHECK_MS;
}
#endif // POSITION_DM_DEST
