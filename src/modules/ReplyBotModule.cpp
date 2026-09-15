#include "configuration.h"
#if !MESHTASTIC_EXCLUDE_REPLYBOT

#include "EchoReply.h"
#include "MeshService.h"
#include "NodeDB.h"
#include "ReplyBotModule.h"
#include "mesh/MeshTypes.h"

#include <cstring>

ReplyBotModule::ReplyBotModule() : SinglePortModule("replybot", meshtastic_PortNum_TEXT_MESSAGE_APP) {}

void ReplyBotModule::setup() {}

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

    uint8_t reply[sizeof(mp.decoded.payload.bytes)];
    size_t replyLength = 0;
    if (!EchoReply::build(mp.decoded.payload.bytes, mp.decoded.payload.size, reply, sizeof(reply), replyLength)) {
        return ProcessMessage::CONTINUE;
    }

    sendReply(mp, reply, replyLength);
    return ProcessMessage::CONTINUE;
}

void ReplyBotModule::sendReply(const meshtastic_MeshPacket &rx, const uint8_t *text, size_t textLength)
{
    meshtastic_MeshPacket *reply = allocDataPacket();
    reply->to = isBroadcast(rx.to) ? rx.to : rx.from;
    reply->channel = rx.channel;
    reply->want_ack = false;
    reply->decoded.want_response = false;
    reply->decoded.payload.size = textLength;
    std::memcpy(reply->decoded.payload.bytes, text, textLength);
    service->sendToMesh(reply);
}
#endif // MESHTASTIC_EXCLUDE_REPLYBOT
