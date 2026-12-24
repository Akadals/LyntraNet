// SPDX-License-Identifier: MPL-2.0
#include <LT/Platform/Windows/Core/LyntraServer.h>

namespace LT {
	template<ProtocolType TProtocol>
	LTReturnObject LyntraServer::AddListener(const IPEndPoint& _endpoint) {
		auto listener = std::make_unique<Listener<TProtocol>>(_endpoint);
		m_listeners.emplace_back(std::move(listener));

		return {
			RETOBJ_STATE_NONE,
			RETOBJ_WHERE_ADDLISTENER };
	}
	template<ProtocolType TProtocol>
	LTReturnObject LyntraServer::AddListener(const IPAddress& _address, UINT16 _port) {
		auto listener = std::make_unique<Listener<TProtocol>>(
			IPEndPoint(_address, _port));
		m_listeners.emplace_back(std::move(listener));

		return {
			RETOBJ_STATE_NONE,
			RETOBJ_WHERE_ADDLISTENER };
	}

	LTReturnObject LyntraServer::Start() {

		auto ret = m_backend->Startup();
		if (ret.StatusCode() != RETOBJ_STATE_NONE)
			return ret;
		for (auto& listener : m_listeners) {
			switch (listener->Protocol()) {
			case ProtocolType::TCP: {
				//임시 Transport
				//에러 추가
				Transport<ProtocolType::TCP> transport;
				auto tcpListner = dynamic_cast<Listener<ProtocolType::TCP>*>(listener.get());
				tcpListner->SetBackend(m_backend.get());
				if (!tcpListner->Bind().IsSuccess()) break;
				if (!tcpListner->Listen().IsSuccess()) break;
				if (!tcpListner->ReserveAccept().IsSuccess()) break;
				break;
			}
			case ProtocolType::UDP: {
				auto udpListner = dynamic_cast<Listener<ProtocolType::UDP>*>(listener.get());
				udpListner->SetBackend(m_backend.get());
				if(!udpListner->Bind().IsSuccess()) break;
				break;
			}
			case ProtocolType::QUIC:
				break;
			case ProtocolType::KCP:
				break;
			case ProtocolType::RTP:
				break;
			case ProtocolType::SRTP:
				break;
			}
		}

		return {
			RETOBJ_STATE_NONE,
			RETOBJ_WHERE_START };
	}

	template LTReturnObject LyntraServer::AddListener<ProtocolType::TCP>(const IPEndPoint& _endpoint);
	template LTReturnObject LyntraServer::AddListener<ProtocolType::UDP>(const IPEndPoint& _endpoint);
	template LTReturnObject LyntraServer::AddListener<ProtocolType::QUIC>(const IPEndPoint& _endpoint);
	template LTReturnObject LyntraServer::AddListener<ProtocolType::KCP>(const IPEndPoint& _endpoint);


	template LTReturnObject LyntraServer::AddListener<ProtocolType::TCP>(const IPAddress& _address, UINT16 _port);
	template LTReturnObject LyntraServer::AddListener<ProtocolType::UDP>(const IPAddress& _address, UINT16 _port);
	template LTReturnObject LyntraServer::AddListener<ProtocolType::QUIC>(const IPAddress& _address, UINT16 _port);
	template LTReturnObject LyntraServer::AddListener<ProtocolType::KCP>(const IPAddress& _address, UINT16 _port);
}