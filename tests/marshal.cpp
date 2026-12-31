#include <com/marshal.h>

#include <cstdint>
#include <string>
#include <thread>
#include <vector>

namespace marshal_test
{
	struct __declspec(uuid("89ABCDEF-0123-4567-89AB-CDEF01234567")) IValue
		: cw32::com::IUnknown
	{
		virtual cw32::HRESULT __stdcall Value(cw32::INT* result) noexcept = 0;
	};

	class ValueObject : public cw32::com::Implement<ValueObject, IValue>
	{
		cw32::INT value_ = 0;
	public:
		void SetValue(cw32::INT value) noexcept { value_ = value; }
		[[nodiscard]] cw32::INT State() const noexcept { return value_; }
		cw32::HRESULT __stdcall Value(cw32::INT* result) noexcept override
		{
			if (!result)
				return cw32::com::E_POINTER;
			*result = value_;
			return cw32::com::S_OK;
		}
	};

	class MemoryStream final : public cw32::com::IStream
	{
		std::atomic<cw32::ULONG> references_{1};
		std::vector<std::byte> bytes_;
		std::size_t position_ = 0;
	public:
		cw32::HRESULT __stdcall QueryInterface(cw32::com::REFIID iid, void** result) noexcept override
		{
			if (!result) return cw32::com::E_POINTER;
			*result = nullptr;
			if (!cw32::com::guid_equal(iid, __uuidof(cw32::com::IUnknown)) &&
				!cw32::com::guid_equal(iid, __uuidof(cw32::com::IStream)))
				return cw32::com::E_NOINTERFACE;
			*result = cw32::com::guid_equal(iid, __uuidof(cw32::com::IUnknown))
				? static_cast<void*>(static_cast<cw32::com::IUnknown*>(static_cast<cw32::com::IStream*>(this)))
				: static_cast<void*>(static_cast<cw32::com::IStream*>(this));
			AddRef();
			return cw32::com::S_OK;
		}
		cw32::ULONG __stdcall AddRef() noexcept override
			{ return references_.fetch_add(1, std::memory_order_relaxed) + 1; }
		cw32::ULONG __stdcall Release() noexcept override
			{ return references_.fetch_sub(1, std::memory_order_acq_rel) - 1; }
		cw32::HRESULT __stdcall Read(void* buffer, cw32::ULONG requested, cw32::ULONG* read) noexcept override
		{
			if (!read || (!buffer && requested != 0)) return cw32::com::E_POINTER;
			const auto count = (std::min)(static_cast<std::size_t>(requested), bytes_.size() - position_);
			if (count) std::memcpy(buffer, bytes_.data() + position_, count);
			position_ += count;
			*read = static_cast<cw32::ULONG>(count);
			return count == requested ? cw32::com::S_OK : cw32::com::S_FALSE;
		}
		cw32::HRESULT __stdcall Write(const void* buffer, cw32::ULONG requested, cw32::ULONG* written) noexcept override
		{
			if (!written || (!buffer && requested != 0)) return cw32::com::E_POINTER;
			try
			{
				if (position_ + requested > bytes_.size()) bytes_.resize(position_ + requested);
				if (requested) std::memcpy(bytes_.data() + position_, buffer, requested);
			}
			catch (...) { return cw32::com::E_OUTOFMEMORY; }
			position_ += requested;
			*written = requested;
			return cw32::com::S_OK;
		}
		cw32::HRESULT __stdcall Seek(cw32::LARGE_INTEGER move, cw32::DWORD origin, cw32::com::ULARGE_INTEGER* position) noexcept override
		{
			const auto base = origin == 0 ? 0ll : origin == 1 ? static_cast<long long>(position_) :
				origin == 2 ? static_cast<long long>(bytes_.size()) : -1ll;
			if (base < 0 || move.quadPart < -base || static_cast<unsigned long long>(base + move.quadPart) > bytes_.size())
				return cw32::com::E_FAIL;
			position_ = static_cast<std::size_t>(base + move.quadPart);
			if (position) position->quadPart = position_;
			return cw32::com::S_OK;
		}
		cw32::HRESULT __stdcall SetSize(cw32::com::ULARGE_INTEGER size) noexcept override
		{
			if (size.quadPart > cw32::com::marshal::maximum_payload_size + 40) return cw32::com::E_FAIL;
			try { bytes_.resize(static_cast<std::size_t>(size.quadPart)); }
			catch (...) { return cw32::com::E_OUTOFMEMORY; }
			return cw32::com::S_OK;
		}
		cw32::HRESULT __stdcall CopyTo(cw32::com::IStream*, cw32::com::ULARGE_INTEGER, cw32::com::ULARGE_INTEGER*, cw32::com::ULARGE_INTEGER*) noexcept override { return cw32::com::E_FAIL; }
		cw32::HRESULT __stdcall Commit(cw32::DWORD) noexcept override { return cw32::com::S_OK; }
		cw32::HRESULT __stdcall Revert() noexcept override { return cw32::com::E_FAIL; }
		cw32::HRESULT __stdcall LockRegion(cw32::com::ULARGE_INTEGER, cw32::com::ULARGE_INTEGER, cw32::DWORD) noexcept override { return cw32::com::S_OK; }
		cw32::HRESULT __stdcall UnlockRegion(cw32::com::ULARGE_INTEGER, cw32::com::ULARGE_INTEGER, cw32::DWORD) noexcept override { return cw32::com::S_OK; }
		cw32::HRESULT __stdcall Stat(cw32::com::STATSTG*, cw32::DWORD) noexcept override { return cw32::com::E_FAIL; }
		cw32::HRESULT __stdcall Clone(cw32::com::IStream**) noexcept override { return cw32::com::E_FAIL; }
	};
}

namespace cw32::com::marshal
{
	template<>
	struct rpc_traits<marshal_test::IValue>
	{
		inline static constexpr GUID interface_id = __uuidof(marshal_test::IValue);
	};

	template<>
	struct by_value_traits<marshal_test::ValueObject>
	{
		static constexpr std::uint64_t type_id = 0x89abcdef01234567ull;
		static HRESULT write_state(byte_writer& writer, const marshal_test::ValueObject& object) noexcept
			{ return marshal_traits<cw32::INT>::write(writer, object.State()); }
		static HRESULT read_state(byte_reader& reader, marshal_test::ValueObject& object) noexcept
		{
			cw32::INT state{};
			const HRESULT result = marshal_traits<cw32::INT>::read(reader, state);
			if (SUCCEEDED(result)) object.SetValue(state);
			return result;
		}
	};
}

int main()
{
	using namespace cw32::com;
	using namespace cw32::com::marshal;

	std::vector<std::byte> encoded;
	if (encode_value<std::uint64_t>(0xFEDCBA9876543210ull, encoded) != S_OK)
		return 1;
	std::uint64_t decoded = 0;
	if (decode_value<std::uint64_t>(encoded, decoded) != S_OK || decoded != 0xFEDCBA9876543210ull)
		return 2;

	const std::string text = "cw32 marshal";
	if (encode_value(text, encoded) != S_OK)
		return 3;
	std::string decodedText;
	if (decode_value<std::string>(encoded, decodedText) != S_OK || decodedText != text)
		return 4;

	rpc_frame frame;
	frame.object_token = 0x123456789ull;
	frame.interface_id = __uuidof(marshal_test::IValue);
	frame.method_id = 9;
	frame.payload = encoded;
	if (encode_request<marshal_test::IValue, 9>(frame.object_token, encoded, std::uint32_t{42}) != S_OK)
		return 5;
	rpc_frame requestFrame;
	if (decode_frame(encoded, requestFrame) != S_OK || requestFrame.method_id != 9 ||
		!guid_equal(requestFrame.interface_id, __uuidof(marshal_test::IValue)))
		return 5;
	std::uint64_t requestObjectToken = 0;
	std::uint32_t requestValue = 0;
	if (decode_request<marshal_test::IValue, 9>(requestFrame, requestObjectToken, requestValue) != S_OK ||
		requestObjectToken != frame.object_token || requestValue != 42)
		return 6;
	frame.payload = encoded;
	if (encode_frame(frame, encoded) != S_OK)
		return 7;
	rpc_frame decodedFrame;
	if (decode_frame(encoded, decodedFrame) != S_OK ||
		decodedFrame.object_token != frame.object_token ||
		decodedFrame.method_id != frame.method_id ||
		!guid_equal(decodedFrame.interface_id, frame.interface_id) ||
		decodedFrame.payload != frame.payload)
		return 8;
	encoded.pop_back();
	if (decode_frame(encoded, decodedFrame) == S_OK)
		return 9;

	memory_transport transport;
	if (transport.send(frame) != S_OK)
		return 10;
	rpc_frame transportedFrame;
	if (transport.receive(transportedFrame) != S_OK ||
		transportedFrame.object_token != frame.object_token ||
		transportedFrame.method_id != frame.method_id)
		return 11;

	constexpr auto pipeName = L"\\\\.\\pipe\\cw32-marshal-tests";
	named_pipe_transport serverPipe;
	named_pipe_transport clientPipe;
	if (named_pipe_transport::create_server(pipeName, serverPipe) != S_OK)
		return 12;
	if (serverPipe.connected())
		return 13;
	cw32::HRESULT clientStatus = E_FAIL;
	std::thread connector([&]
		{ clientStatus = named_pipe_transport::open_client(pipeName, clientPipe); });
	const cw32::HRESULT serverStatus = serverPipe.connect_server();
	connector.join();
	if (serverStatus != S_OK || clientStatus != S_OK || !serverPipe.connected() || !clientPipe.connected() ||
		serverPipe.send(frame) != S_OK ||
		clientPipe.receive(transportedFrame) != S_OK ||
		transportedFrame.object_token != frame.object_token)
		return 14;
	frame.object_token = 0x987654321ull;
	if (clientPipe.send(frame) != S_OK || serverPipe.receive(transportedFrame) != S_OK ||
		transportedFrame.object_token != frame.object_token)
		return 15;

	auto object = make<marshal_test::ValueObject>();
	object->SetValue(73);
	inproc_reference inproc(static_cast<IUnknown*>(object.get()));
	void* inprocValue = nullptr;
	if (inproc.resolve(__uuidof(marshal_test::IValue), &inprocValue) != S_OK)
		return 16;
	static_cast<marshal_test::IValue*>(inprocValue)->Release();
	std::vector<std::byte> state;
	if (marshal_by_value<marshal_test::ValueObject>(*object.get(), state) != S_OK)
		return 17;
	com_ptr<HeapObject<marshal_test::ValueObject>> localCopy;
	if (unmarshal_by_value<marshal_test::ValueObject>(state, localCopy) != S_OK ||
		!localCopy || localCopy->State() != 73)
		return 18;
	auto invalidState = state;
	invalidState[0] = std::byte{0};
	if (unmarshal_by_value<marshal_test::ValueObject>(invalidState, localCopy) == S_OK)
		return 19;
	marshal_test::MemoryStream stateStream;
	if (marshal_by_value<marshal_test::ValueObject>(*object.get(), &stateStream) != S_OK ||
		stateStream.Seek({0}, 0, nullptr) != S_OK)
		return 20;
	localCopy.reset();
	if (unmarshal_by_value<marshal_test::ValueObject>(&stateStream, localCopy) != S_OK ||
		!localCopy || localCopy->State() != 73)
		return 21;
	named_pipe_transport unopenedPipe;
	if (unopenedPipe.connected())
		return 22;
	auto* pointerMarshaler = new inproc_marshaler();
	void* marshalerUnknownValue = nullptr;
	if (pointerMarshaler->QueryInterface(__uuidof(IUnknown), &marshalerUnknownValue) != S_OK ||
		marshalerUnknownValue != static_cast<IUnknown*>(static_cast<IMarshal*>(pointerMarshaler)))
		return 22;
	static_cast<IUnknown*>(marshalerUnknownValue)->Release();
	cw32::DWORD maximumSize = 0;
	const cw32::HRESULT marshalSizeResult = pointerMarshaler->GetMarshalSizeMax(
		__uuidof(marshal_test::IValue), object.get(), 3, nullptr, 0, &maximumSize);
	const bool pointerMarshalerValid = marshalSizeResult == S_OK && maximumSize == sizeof(std::uintptr_t);
	if (!pointerMarshalerValid)
		return 21;
	marshal_test::MemoryStream pointerStream;
	auto* sourceInterface = static_cast<marshal_test::IValue*>(object.get());
	if (pointerMarshaler->MarshalInterface(
		&pointerStream, __uuidof(marshal_test::IValue), sourceInterface, 3, nullptr, 0) != S_OK)
		return 23;
	if (pointerStream.Seek({0}, 0, nullptr) != S_OK)
		return 24;
	void* unmarshaledValue = nullptr;
	if (pointerMarshaler->UnmarshalInterface(
		&pointerStream, __uuidof(marshal_test::IValue), &unmarshaledValue) != S_OK)
		return 25;
	cw32::INT unmarshaledNumber = 0;
	const cw32::HRESULT unmarshaledStatus =
		static_cast<marshal_test::IValue*>(unmarshaledValue)->Value(&unmarshaledNumber);
	static_cast<marshal_test::IValue*>(unmarshaledValue)->Release();
	if (unmarshaledStatus != S_OK || unmarshaledNumber != 73 || pointerStream.Seek({0}, 0, nullptr) != S_OK ||
		pointerMarshaler->ReleaseMarshalData(&pointerStream) != S_OK)
		return 26;
	pointerMarshaler->Release();

	object_table objects;
	std::uint64_t token = 0;
	if (objects.insert(static_cast<cw32::com::IUnknown*>(object.get()), token) != S_OK)
		return 27;
	using ValueCall = rpc_signature<marshal_test::IValue, 9, std::uint32_t>;
	static_assert(ValueCall::method_id == 9);
	std::vector<std::byte> callBytes;
	if (ValueCall::encode(token, callBytes, std::uint32_t{73}) != S_OK)
		return 28;
	rpc_frame callFrame;
	if (decode_frame(callBytes, callFrame) != S_OK ||
		dispatch_request<marshal_test::IValue, 9, std::uint32_t>(
			callFrame, objects,
			[](marshal_test::IValue& target, std::uint32_t expected) noexcept
			{
				cw32::INT actual = 0;
				const auto status = target.Value(&actual);
				return status == S_OK && actual == static_cast<cw32::INT>(expected) ? S_OK : E_FAIL;
			}) != S_OK)
		return 29;
	void* valuePointer = nullptr;
	if (objects.resolve(token, __uuidof(marshal_test::IValue), &valuePointer) != S_OK)
		return 30;
	cw32::INT value = 0;
	const cw32::HRESULT valueResult = static_cast<marshal_test::IValue*>(valuePointer)->Value(&value);
	static_cast<marshal_test::IValue*>(valuePointer)->Release();
	if (valueResult != S_OK || value != 73 || objects.erase(token) != S_OK)
		return 26;
	if (objects.resolve(token, __uuidof(marshal_test::IValue), &valuePointer) == S_OK)
		return 27;

	return 0;
}
