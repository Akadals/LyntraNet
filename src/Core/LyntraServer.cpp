#include <LT/Windows/Core/LyntraServer.h>

namespace LT {
	template<ProtocolType TProtocol>
	LTReturnObject LyntraServer::AddListener(const IPEndPoint& _endpoint) {
		for (auto& listener : m_listeners) {
			if (_endpoint.Port() == listener->LocalEndPoint().Port())
				return {
					RETOBJ_STATE_CONFLICT,
					RETOBJ_WHERE_ADDLISTENER,
					RETOBJ_RSN_LISTENER,
					RETOBJ_ERR_TYPE_LT,
					(std::to_string(_endpoint.Port()) + " port is already assigned.").c_str() };
		}
		auto listener = std::make_unique<Listener<TProtocol>>(_endpoint);
		m_listeners.emplace_back(std::move(listener));

		return {
			RETOBJ_STATE_NONE,
			RETOBJ_WHERE_ADDLISTENER };
	}
	template<ProtocolType TProtocol>
	LTReturnObject LyntraServer::AddListener(UINT16 _port) {
		for (auto& listener : m_listeners) {
			if (_port == listener->LocalEndPoint().Port())
				return {
					RETOBJ_STATE_CONFLICT,
					RETOBJ_WHERE_ADDLISTENER,
					RETOBJ_RSN_LISTENER,
					RETOBJ_ERR_TYPE_LT,
					(std::to_string(_port) + " port is already assigned.").c_str() };
		}
		auto listener = std::make_unique<Listener<TProtocol>>(
			IPEndPoint(IPAddress::AnyIPv4(), _port));
		m_listeners.emplace_back(std::move(listener));

		return {
			RETOBJ_STATE_NONE,
			RETOBJ_WHERE_ADDLISTENER };
	}
	template<ProtocolType TProtocol>
	LTReturnObject LyntraServer::AddListener(const IPAddress& _address, UINT16 _port) {
		for (auto& listener : m_listeners) {
			if (_port == listener->LocalEndPoint().Port())
				return {
					RETOBJ_STATE_CONFLICT,
					RETOBJ_WHERE_ADDLISTENER,
					RETOBJ_RSN_LISTENER,
					RETOBJ_ERR_TYPE_LT,
					(std::to_string(_port) + " port is already assigned.").c_str() };
		}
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
				//юс╫ц Transport
				Transport<ProtocolType::TCP> transport;
				auto tcpListner = dynamic_cast<Listener<ProtocolType::TCP>*>(listener.get());
				tcpListner->SetBackend(m_backend.get());
				tcpListner->Bind();
				tcpListner->Listen();
				tcpListner->ReserveAccept(&transport);
				break;
			}
			case ProtocolType::UDP: {
				auto udpListner = dynamic_cast<Listener<ProtocolType::UDP>*>(listener.get());
				udpListner->SetBackend(m_backend.get());
				udpListner->Bind();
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

	template LTReturnObject LyntraServer::AddListener<ProtocolType::TCP>(UINT16 _port);
	template LTReturnObject LyntraServer::AddListener<ProtocolType::UDP>(UINT16 _port);
	template LTReturnObject LyntraServer::AddListener<ProtocolType::QUIC>(UINT16 _port);
	template LTReturnObject LyntraServer::AddListener<ProtocolType::KCP>(UINT16 _port);
}