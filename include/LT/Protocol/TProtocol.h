// SPDX-License-Identifier: MPL-2.0
#ifndef __INCL_LYNTRA_PROTOCOL_H__
#define __INCL_LYNTRA_PROTOCOL_H__

#include <cstdint>
#include <string_view>

enum class ProtocolType : uint8_t {
	TCP, UDP, KCP, QUIC, RTP, SRTP
};
class Protocol {
   static constexpr std::string_view GetName(ProtocolType _protocol) noexcept
    {
        switch (_protocol) {
        case ProtocolType::TCP:  return "TCP";
        case ProtocolType::UDP:  return "UDP";
        case ProtocolType::QUIC: return "QUIC";
        case ProtocolType::KCP:  return "KCP";
        case ProtocolType::RTP:  return "RTP";
        case ProtocolType::SRTP: return "SRTP";
        default:                return "Unknown";
        }
    }
};
#endif