#ifndef __INCL_LYNTRA_RETURN_OBJECT_H__
#define __INCL_LYNTRA_RETURN_OBJECT_H__

#include <string>
#include <optional>
#include <utility>
#include <string_view>
#include <WinSock2.h>

#define RETOBJ_STATE_NONE					200
#define RETOBJ_STATE_PENDING				202

#define RETOBJ_STATE_INVALID_ARGUMENT		400
#define RETOBJ_STATE_ACCESS_DENIED			403
#define RETOBJ_STATE_NOT_FOUND				404
#define RETOBJ_STATE_TIMEOUT				408
#define RETOBJ_STATE_CONFLICT				409
#define RETOBJ_STATE_IM_TEAPOT				418

#define RETOBJ_STATE_INTERNAL_ERROR			500
#define RETOBJ_STATE_NOT_SUPPORTED			501
#define RETOBJ_STATE_UNAVAILABLE			503

#define RETOBJ_WHERE_WSASOCKET				0x0010001u
#define RETOBJ_WHERE_ACCEPT					0x0010002u
#define RETOBJ_WHERE_POSTACCEPT				0x0010003u
#define RETOBJ_WHERE_GETACCEPTEXSOCKADDRS	0x0010004u
#define RETOBJ_WHERE_LOAD_ACCEPT_EXTENSIONS	0x0010005u
#define RETOBJ_WHERE_BIND					0x0010006u
#define RETOBJ_WHERE_LISTEN					0x0010007u
#define RETOBJ_WHERE_STARTUP				0x0010008u
#define RETOBJ_WHERE_RESERVEACCEPT			0x0010009u
#define RETOBJ_WHERE_ADDLISTENER			0x001000Au
#define RETOBJ_WHERE_START					0x001000Bu
#define RETOBJ_WHERE_STARTRECV				0x001000Cu
#define RETOBJ_WHERE_STARTSEND				0x001000Du
#define RETOBJ_WHERE_CLOSE					0x001000Eu
#define RETOBJ_WHERE_ON_ACCEPT_COMPLETED	0x001000Fu

#define RETOBJ_RSN_SOCK						0x0020001u
#define RETOBJ_RSN_ACPT						0x0020002u
#define RETOBJ_RSN_ACPTEX					0x0020003u
#define RETOBJ_RSN_ACPTEXSOCKADDRS			0x0020004u
#define RETOBJ_RSN_LOAD						0x0020005u
#define RETOBJ_RSN_BIND						0x0020006u
#define RETOBJ_RSN_LISTEN					0x0020007u
#define RETOBJ_RSN_STARTUP					0x0020008u
#define RETOBJ_RSN_CICP						0x0020009u
#define RETOBJ_RSN_RECV						0x002000Au
#define RETOBJ_RSN_SEND						0x002000Bu
#define RETOBJ_RSN_CLOSE					0x002000Cu
#define RETOBJ_RSN_SETSOCKOPT				0x002000Du
#define RETOBJ_RSN_GQCS						0x002000Eu
#define RETOBJ_RSN_TRANSPORT				0x002000Fu
#define RETOBJ_RSN_LISTENER					0x0020010u

#define RETOBJ_ERR_TYPE_OS					0
#define RETOBJ_ERR_TYPE_LT					1

//상수값 수정필요

namespace LT
{

	class ReturnObject
	{
	protected:
		int32_t		m_statusCode;
		int32_t		m_where;
		int32_t		m_reason;
		std::string m_message;
	protected:
		const void ParseOSMessage() {
			WORD errorCode = WSAGetLastError(); //GetLastError추가

			char* buffer = nullptr;

			DWORD length = FormatMessageA(
				FORMAT_MESSAGE_ALLOCATE_BUFFER |
				FORMAT_MESSAGE_FROM_SYSTEM |
				FORMAT_MESSAGE_IGNORE_INSERTS,
				nullptr,
				errorCode,
				MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US),
				reinterpret_cast<char*>(&buffer),
				0,
				nullptr
			);

			if (length > 0 && buffer != nullptr)
				m_message.append(buffer, length);
		}
	public:
		ReturnObject(
			_In_ int32_t _returnObjectState,
			_In_ int32_t _returnObjectWhere,
			_In_ int32_t _returnObjectReason) :
			m_statusCode(_returnObjectState),
			m_where(_returnObjectWhere),
			m_reason(_returnObjectReason) {}
		const bool IsSuccess() const noexcept { return m_statusCode == RETOBJ_STATE_NONE; } //임시
		const int32_t StatusCode() const noexcept { return m_statusCode; }
		const std::string_view Message() const { return m_message; }
		const void Print() noexcept {
			std::cout << "[INFO] ";
			std::cout << "\tState:\t" << ToString(m_statusCode) << "\n"
				<< "\tWhat:\t" << ToString(m_where) << "\n";
			if (m_statusCode != RETOBJ_STATE_NONE &&
				m_statusCode != RETOBJ_STATE_PENDING) {
				std::cerr << "\tReason:\t" << ToString(m_reason) << '\n'
					<< "\tMessage:\t" << m_message << '\n';
				return;
			}
			std::cout << "\n";
		}
	private:
#define LT_REASON_CASE(name) case name: return #name;
		constexpr std::string_view ToString(std::uint32_t value) noexcept {
			switch (value) {
			case 0: return "None";

				// STATE
				LT_REASON_CASE(RETOBJ_STATE_NONE)
				LT_REASON_CASE(RETOBJ_STATE_PENDING)
				LT_REASON_CASE(RETOBJ_STATE_INVALID_ARGUMENT)
				LT_REASON_CASE(RETOBJ_STATE_ACCESS_DENIED)
				LT_REASON_CASE(RETOBJ_STATE_NOT_FOUND)
				LT_REASON_CASE(RETOBJ_STATE_TIMEOUT)
				LT_REASON_CASE(RETOBJ_STATE_CONFLICT)
				LT_REASON_CASE(RETOBJ_STATE_IM_TEAPOT)
				LT_REASON_CASE(RETOBJ_STATE_INTERNAL_ERROR)
				LT_REASON_CASE(RETOBJ_STATE_NOT_SUPPORTED)
				LT_REASON_CASE(RETOBJ_STATE_UNAVAILABLE)

				LT_REASON_CASE(RETOBJ_WHERE_WSASOCKET)
				LT_REASON_CASE(RETOBJ_WHERE_ACCEPT)
				LT_REASON_CASE(RETOBJ_WHERE_POSTACCEPT)
				LT_REASON_CASE(RETOBJ_WHERE_GETACCEPTEXSOCKADDRS)
				LT_REASON_CASE(RETOBJ_WHERE_LOAD_ACCEPT_EXTENSIONS)
				LT_REASON_CASE(RETOBJ_WHERE_BIND)
				LT_REASON_CASE(RETOBJ_WHERE_LISTEN)
				LT_REASON_CASE(RETOBJ_WHERE_STARTUP)
				LT_REASON_CASE(RETOBJ_WHERE_RESERVEACCEPT)
				LT_REASON_CASE(RETOBJ_WHERE_ADDLISTENER)
				LT_REASON_CASE(RETOBJ_WHERE_START)
				LT_REASON_CASE(RETOBJ_WHERE_STARTRECV)
				LT_REASON_CASE(RETOBJ_WHERE_STARTSEND)
				LT_REASON_CASE(RETOBJ_WHERE_CLOSE)

				LT_REASON_CASE(RETOBJ_RSN_SOCK)
				LT_REASON_CASE(RETOBJ_RSN_ACPT)
				LT_REASON_CASE(RETOBJ_RSN_ACPTEX)
				LT_REASON_CASE(RETOBJ_RSN_ACPTEXSOCKADDRS)
				LT_REASON_CASE(RETOBJ_RSN_LOAD)
				LT_REASON_CASE(RETOBJ_RSN_BIND)
				LT_REASON_CASE(RETOBJ_RSN_LISTEN)
				LT_REASON_CASE(RETOBJ_RSN_STARTUP)
				LT_REASON_CASE(RETOBJ_RSN_CICP)
				LT_REASON_CASE(RETOBJ_RSN_RECV)
				LT_REASON_CASE(RETOBJ_RSN_SEND)
				LT_REASON_CASE(RETOBJ_RSN_CLOSE)
				LT_REASON_CASE(RETOBJ_RSN_SETSOCKOPT)
				LT_REASON_CASE(RETOBJ_RSN_GQCS)

			default: return "Unknown";
			}
		}
#undef LT_REASON_CASE
	};

	class LTReturnObject : public ReturnObject
	{
	public:
		LTReturnObject() :
			ReturnObject(RETOBJ_STATE_NONE, 0, 0) {}
		LTReturnObject(_In_ int32_t _returnObjectWhere) :
			ReturnObject(RETOBJ_STATE_NONE, _returnObjectWhere, 0) {
#ifdef LT_PRINT_RETURN_ALLWAYS
			Print();
#endif
		}
		LTReturnObject(
			_In_ int32_t _returnObjectState,
			_In_ int32_t _returnObjectWhere,
			_In_ int32_t _returnObjectReason = 0,
			_In_ int32_t _returnObjectErrorType = 0,
			_In_ const char* _returnObjectMessage = "") :
			ReturnObject(
				_returnObjectState,
				_returnObjectWhere,
				_returnObjectReason) {
			switch (_returnObjectErrorType) {
			case RETOBJ_ERR_TYPE_OS:
				ParseOSMessage();
				break;
			case RETOBJ_ERR_TYPE_LT:
				m_message = _returnObjectMessage;
			}
#ifdef LT_PRINT_RETURN_ALLWAYS
			Print();
#endif
		}
	};

	template<typename T>
	class LTReturnValue : public LTReturnObject
	{
	private:
		T m_value;
	public:
		LTReturnValue() {}
		LTReturnValue(
			_In_ int32_t _returnObjectState,
			_In_ int32_t _returnObjectWhere,
			_In_ int32_t _returnObjectReason = 0,
			_In_ int32_t _returnObjectErrorType = 0,
			_In_ const char* _returnObjectMessage = "",
			_In_ T _returnObjectValue = T{}) :
			m_value(std::move(_returnObjectValue)) {
			m_statusCode = _returnObjectState;
			m_where = _returnObjectWhere;
			m_reason = _returnObjectReason;
			switch (_returnObjectErrorType) {
			case RETOBJ_ERR_TYPE_OS:
				ParseOSMessage();
				break;
			case RETOBJ_ERR_TYPE_LT:
				m_message = _returnObjectMessage;
			}
#ifdef LT_PRINT_RETURN_ALLWAYS
			Print();
#endif
		}
		LTReturnValue(
			_In_ const LTReturnObject& _ReturnObject,
			_In_ T _returnObjectValue = T{}) :
			m_value(_returnObjectValue) {}
		const T& Value() const { return m_value; }
	};
}

#endif