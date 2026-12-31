#pragma once

// Custom, opt-in serialization and RPC framing. This header does not initialize
// or call the operating-system COM runtime.
#include "win32.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <deque>
#include <functional>
#include <limits>
#include <mutex>
#include <span>
#include <string>
#include <type_traits>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

namespace cw32::com::marshal
{
	inline constexpr std::uint16_t protocol_version = 1;
	inline constexpr std::size_t maximum_payload_size = 16 * 1024 * 1024;

	class byte_writer
	{
		std::vector<std::byte> bytes_;
	public:
		[[nodiscard]] HRESULT write(std::span<const std::byte> bytes) noexcept
		{
			if (bytes.size() > maximum_payload_size + 40 - bytes_.size())
				return E_FAIL;
			try { bytes_.insert(bytes_.end(), bytes.begin(), bytes.end()); }
			catch (...) { return E_OUTOFMEMORY; }
			return S_OK;
		}
		[[nodiscard]] const std::vector<std::byte>& bytes() const noexcept { return bytes_; }
		[[nodiscard]] std::vector<std::byte> take() && noexcept { return std::move(bytes_); }
	};

	class byte_reader
	{
		std::span<const std::byte> bytes_;
		std::size_t position_ = 0;
	public:
		explicit byte_reader(std::span<const std::byte> bytes) noexcept : bytes_(bytes) {}
		[[nodiscard]] std::size_t remaining() const noexcept { return bytes_.size() - position_; }
		[[nodiscard]] HRESULT read(std::span<std::byte> destination) noexcept
		{
			if (destination.size() > remaining())
				return E_FAIL;
			if (destination.empty())
				return S_OK;
			std::memcpy(destination.data(), bytes_.data() + position_, destination.size());
			position_ += destination.size();
			return S_OK;
		}
	};

	template<class T, class Enable = void>
	struct marshal_traits;

	template<class T>
	concept marshalable = requires(byte_writer& writer, byte_reader& reader, const T& input, T& output)
	{
		{ marshal_traits<T>::write(writer, input) } -> std::same_as<HRESULT>;
		{ marshal_traits<T>::read(reader, output) } -> std::same_as<HRESULT>;
	};

	namespace detail
	{
		template<class T>
		[[nodiscard]] HRESULT write_unsigned(byte_writer& writer, T value) noexcept
		{
			std::array<std::byte, sizeof(T)> bytes{};
			for (std::size_t index = 0; index < sizeof(T); ++index)
				bytes[index] = static_cast<std::byte>((value >> (index * 8)) & static_cast<T>(0xff));
			return writer.write(bytes);
		}

		template<class T>
		[[nodiscard]] HRESULT read_unsigned(byte_reader& reader, T& value) noexcept
		{
			std::array<std::byte, sizeof(T)> bytes{};
			const HRESULT result = reader.read(bytes);
			if (FAILED(result)) return result;
			value = 0;
			for (std::size_t index = 0; index < sizeof(T); ++index)
				value |= static_cast<T>(std::to_integer<unsigned char>(bytes[index])) << (index * 8);
			return S_OK;
		}
	}

	template<std::integral T>
	requires (!std::same_as<T, bool>)
	struct marshal_traits<T>
	{
		using unsigned_type = std::make_unsigned_t<T>;
		static HRESULT write(byte_writer& writer, const T& value) noexcept
		{
			const auto bits = std::bit_cast<unsigned_type>(value);
			return detail::write_unsigned(writer, bits);
		}
		static HRESULT read(byte_reader& reader, T& value) noexcept
		{
			unsigned_type bits{};
			const HRESULT result = detail::read_unsigned(reader, bits);
			if (SUCCEEDED(result)) value = std::bit_cast<T>(bits);
			return result;
		}
	};

	template<>
	struct marshal_traits<bool>
	{
		static HRESULT write(byte_writer& writer, const bool& value) noexcept
		{
			const std::byte byte = value ? std::byte{1} : std::byte{0};
			return writer.write(std::span(&byte, 1));
		}
		static HRESULT read(byte_reader& reader, bool& value) noexcept
		{
			std::byte byte{};
			const HRESULT result = reader.read(std::span(&byte, 1));
			if (FAILED(result)) return result;
			if (byte != std::byte{0} && byte != std::byte{1}) return E_FAIL;
			value = byte == std::byte{1};
			return S_OK;
		}
	};

	template<class T>
	requires std::is_enum_v<T>
	struct marshal_traits<T> : marshal_traits<std::underlying_type_t<T>>
	{
		using base = marshal_traits<std::underlying_type_t<T>>;
		static HRESULT write(byte_writer& writer, const T& value) noexcept
			{ return base::write(writer, static_cast<std::underlying_type_t<T>>(value)); }
		static HRESULT read(byte_reader& reader, T& value) noexcept
		{
			std::underlying_type_t<T> raw{};
			const HRESULT result = base::read(reader, raw);
			if (SUCCEEDED(result)) value = static_cast<T>(raw);
			return result;
		}
	};

	template<std::floating_point T>
	requires (sizeof(T) == sizeof(std::uint32_t) || sizeof(T) == sizeof(std::uint64_t))
	struct marshal_traits<T>
	{
		using bits_type = std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>;
		static HRESULT write(byte_writer& writer, const T& value) noexcept
			{ return marshal_traits<bits_type>::write(writer, std::bit_cast<bits_type>(value)); }
		static HRESULT read(byte_reader& reader, T& value) noexcept
		{
			bits_type bits{};
			const HRESULT result = marshal_traits<bits_type>::read(reader, bits);
			if (SUCCEEDED(result)) value = std::bit_cast<T>(bits);
			return result;
		}
	};

	template<>
	struct marshal_traits<std::string>
	{
		static HRESULT write(byte_writer& writer, const std::string& value) noexcept
		{
			if (value.size() > (std::numeric_limits<std::uint32_t>::max)()) return E_FAIL;
			const auto length = static_cast<std::uint32_t>(value.size());
			HRESULT result = marshal_traits<std::uint32_t>::write(writer, length);
			if (FAILED(result)) return result;
			return writer.write(std::as_bytes(std::span(value.data(), value.size())));
		}
		static HRESULT read(byte_reader& reader, std::string& value) noexcept
		{
			std::uint32_t length{};
			HRESULT result = marshal_traits<std::uint32_t>::read(reader, length);
			if (FAILED(result) || length > maximum_payload_size) return E_FAIL;
			try { value.resize(length); }
			catch (...) { return E_OUTOFMEMORY; }
			return reader.read(std::as_writable_bytes(std::span(value.data(), value.size())));
		}
	};

	template<class T>
		requires marshalable<T>
	[[nodiscard]] HRESULT encode_value(const T& value, std::vector<std::byte>& output) noexcept
	{
		byte_writer writer;
		const HRESULT result = marshal_traits<T>::write(writer, value);
		if (FAILED(result)) return result;
		try { output = writer.bytes(); }
		catch (...) { return E_OUTOFMEMORY; }
		return S_OK;
	}

	template<class T>
		requires marshalable<T>
	[[nodiscard]] HRESULT decode_value(std::span<const std::byte> input, T& output) noexcept
	{
		byte_reader reader(input);
		const HRESULT result = marshal_traits<T>::read(reader, output);
		return FAILED(result) ? result : (reader.remaining() == 0 ? S_OK : E_FAIL);
	}

	template<class Impl>
	struct by_value_traits;

	template<class Impl>
	concept by_value_marshalable = requires(
		byte_writer& writer, byte_reader& reader, const Impl& source, Impl& destination)
	{
		{ by_value_traits<Impl>::type_id } -> std::convertible_to<std::uint64_t>;
		{ by_value_traits<Impl>::write_state(writer, source) } -> std::same_as<HRESULT>;
		{ by_value_traits<Impl>::read_state(reader, destination) } -> std::same_as<HRESULT>;
	};

	template<class Impl>
		requires by_value_marshalable<Impl>
	[[nodiscard]] HRESULT marshal_by_value(const Impl& object, std::vector<std::byte>& output) noexcept
	{
		byte_writer writer;
		HRESULT result = marshal_traits<std::uint32_t>::write(writer, 0x31564d43u);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint16_t>::write(writer, protocol_version);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint16_t>::write(writer, 0);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint64_t>::write(writer, by_value_traits<Impl>::type_id);
		if (SUCCEEDED(result)) result = by_value_traits<Impl>::write_state(writer, object);
		if (FAILED(result)) return result;
		try { output = writer.bytes(); }
		catch (...) { return E_OUTOFMEMORY; }
		return S_OK;
	}

	template<class Impl>
		requires by_value_marshalable<Impl>
	[[nodiscard]] HRESULT unmarshal_by_value(std::span<const std::byte> input, com_ptr<HeapObject<Impl>>& output) noexcept
	{
		output.reset();
		try
		{
			auto object = make<Impl>();
			byte_reader reader(input);
			std::uint32_t magic{};
			std::uint16_t version{}, reserved{};
			std::uint64_t typeId{};
			HRESULT result = marshal_traits<std::uint32_t>::read(reader, magic);
			if (SUCCEEDED(result)) result = marshal_traits<std::uint16_t>::read(reader, version);
			if (SUCCEEDED(result)) result = marshal_traits<std::uint16_t>::read(reader, reserved);
			if (SUCCEEDED(result)) result = marshal_traits<std::uint64_t>::read(reader, typeId);
			if (FAILED(result) || magic != 0x31564d43u || version != protocol_version || reserved != 0 ||
				typeId != by_value_traits<Impl>::type_id) return E_FAIL;
			result = by_value_traits<Impl>::read_state(reader, *object.get());
			if (FAILED(result)) return result;
			if (reader.remaining() != 0) return E_FAIL;
			output = std::move(object);
			return S_OK;
		}
		catch (const std::bad_alloc&) { return E_OUTOFMEMORY; }
		catch (...) { return E_FAIL; }
	}

	namespace detail
	{
		[[nodiscard]] inline HRESULT stream_write_exact(IStream* stream, std::span<const std::byte> bytes) noexcept
		{
			std::size_t offset = 0;
			while (offset < bytes.size())
			{
				cw32::ULONG written = 0;
				const auto count = static_cast<cw32::ULONG>((std::min)(bytes.size() - offset,
					static_cast<std::size_t>((std::numeric_limits<cw32::ULONG>::max)())));
				const HRESULT result = stream->Write(bytes.data() + offset, count, &written);
				if (FAILED(result) || written == 0) return FAILED(result) ? result : E_FAIL;
				offset += written;
			}
			return S_OK;
		}
		[[nodiscard]] inline HRESULT stream_read_exact(IStream* stream, std::span<std::byte> bytes) noexcept
		{
			std::size_t offset = 0;
			while (offset < bytes.size())
			{
				cw32::ULONG read = 0;
				const auto count = static_cast<cw32::ULONG>((std::min)(bytes.size() - offset,
					static_cast<std::size_t>((std::numeric_limits<cw32::ULONG>::max)())));
				const HRESULT result = stream->Read(bytes.data() + offset, count, &read);
				if (FAILED(result) || read == 0) return FAILED(result) ? result : E_FAIL;
				offset += read;
			}
			return S_OK;
		}
	}

	template<class Impl>
		requires by_value_marshalable<Impl>
	[[nodiscard]] HRESULT marshal_by_value(const Impl& object, IStream* stream) noexcept
	{
		if (!stream) return E_POINTER;
		std::vector<std::byte> state;
		HRESULT result = marshal_by_value<Impl>(object, state);
		if (FAILED(result) || state.size() > (std::numeric_limits<std::uint32_t>::max)()) return FAILED(result) ? result : E_FAIL;
		byte_writer prefix;
		result = marshal_traits<std::uint32_t>::write(prefix, static_cast<std::uint32_t>(state.size()));
		if (FAILED(result)) return result;
		result = detail::stream_write_exact(stream, prefix.bytes());
		return FAILED(result) ? result : detail::stream_write_exact(stream, state);
	}

	template<class Impl>
		requires by_value_marshalable<Impl>
	[[nodiscard]] HRESULT unmarshal_by_value(IStream* stream, com_ptr<HeapObject<Impl>>& output) noexcept
	{
		output.reset();
		if (!stream) return E_POINTER;
		std::array<std::byte, sizeof(std::uint32_t)> prefix{};
		HRESULT result = detail::stream_read_exact(stream, prefix);
		if (FAILED(result)) return result;
		byte_reader prefixReader(prefix);
		std::uint32_t size{};
		result = marshal_traits<std::uint32_t>::read(prefixReader, size);
		if (FAILED(result) || size > maximum_payload_size) return E_FAIL;
		std::vector<std::byte> state;
		try { state.resize(size); }
		catch (...) { return E_OUTOFMEMORY; }
		result = detail::stream_read_exact(stream, state);
		return FAILED(result) ? result : unmarshal_by_value<Impl>(state, output);
	}

	class inproc_reference final
	{
		IUnknown* object_ = nullptr;
	public:
		inproc_reference() noexcept = default;
		explicit inproc_reference(IUnknown* object, bool addReference = true) noexcept : object_(object)
			{ if (object_ && addReference) object_->AddRef(); }
		inproc_reference(const inproc_reference& other) noexcept : inproc_reference(other.object_) {}
		inproc_reference(inproc_reference&& other) noexcept : object_(std::exchange(other.object_, nullptr)) {}
		~inproc_reference() { reset(); }
		inproc_reference& operator=(inproc_reference other) noexcept { swap(other); return *this; }
		void swap(inproc_reference& other) noexcept { std::swap(object_, other.object_); }
		void reset() noexcept { if (auto* old = std::exchange(object_, nullptr)) old->Release(); }
		[[nodiscard]] IUnknown* get() const noexcept { return object_; }
		[[nodiscard]] explicit operator bool() const noexcept { return object_ != nullptr; }
		[[nodiscard]] HRESULT resolve(REFIID iid, void** result) const noexcept
		{
			if (!result) return E_POINTER;
			*result = nullptr;
			return object_ ? object_->QueryInterface(iid, result) : E_POINTER;
		}
	};

	inline constexpr CLSID CLSID_Cw32InprocReferenceMarshaler{
		0x93a0a8b1u, 0x7c29u, 0x48d2u, { 0x93, 0x44, 0x31, 0xb0, 0xd8, 0x39, 0x2f, 0x11 }
	};

	// This implements the IMarshal ABI for explicitly driven in-process pointer
	// packets. It is intentionally not registered with or activated by ole32.
	class inproc_marshaler final : public IMarshal
	{
		std::atomic<cw32::ULONG> references_{1};
		static constexpr cw32::DWORD inprocContext = 3;

		[[nodiscard]] static HRESULT write_pointer(IStream* stream, IUnknown* object) noexcept
		{
			const auto address = reinterpret_cast<std::uintptr_t>(object);
			cw32::ULONG written = 0;
			const HRESULT result = stream->Write(&address, static_cast<cw32::ULONG>(sizeof(address)), &written);
			return FAILED(result) ? result : (written == sizeof(address) ? S_OK : E_FAIL);
		}
		[[nodiscard]] static HRESULT read_pointer(IStream* stream, IUnknown*& object) noexcept
		{
			std::uintptr_t address = 0;
			cw32::ULONG read = 0;
			const HRESULT result = stream->Read(&address, static_cast<cw32::ULONG>(sizeof(address)), &read);
			if (FAILED(result) || read != sizeof(address)) return E_FAIL;
			object = reinterpret_cast<IUnknown*>(address);
			return object ? S_OK : E_FAIL;
		}
	public:
		HRESULT __stdcall QueryInterface(REFIID iid, void** result) noexcept override
		{
			if (!result) return E_POINTER;
			*result = nullptr;
			if (!guid_equal(iid, __uuidof(IUnknown)) && !guid_equal(iid, __uuidof(IMarshal)))
				return E_NOINTERFACE;
			*result = guid_equal(iid, __uuidof(IUnknown))
				? static_cast<void*>(static_cast<IUnknown*>(static_cast<IMarshal*>(this)))
				: static_cast<void*>(static_cast<IMarshal*>(this));
			AddRef();
			return S_OK;
		}
		cw32::ULONG __stdcall AddRef() noexcept override
			{ return references_.fetch_add(1, std::memory_order_relaxed) + 1; }
		cw32::ULONG __stdcall Release() noexcept override
		{
			const auto remaining = references_.fetch_sub(1, std::memory_order_acq_rel) - 1;
			if (remaining == 0) delete this;
			return remaining;
		}
		HRESULT __stdcall GetUnmarshalClass(
			REFIID, void* object, cw32::DWORD destinationContext, void*, cw32::DWORD, CLSID* classId) noexcept override
		{
			if (!classId) return E_POINTER;
			*classId = {};
			if (!object || destinationContext != inprocContext) return E_FAIL;
			*classId = CLSID_Cw32InprocReferenceMarshaler;
			return S_OK;
		}
		HRESULT __stdcall GetMarshalSizeMax(
			REFIID, void* object, cw32::DWORD destinationContext, void*, cw32::DWORD, cw32::DWORD* size) noexcept override
		{
			if (!size) return E_POINTER;
			*size = 0;
			if (!object || destinationContext != inprocContext) return E_FAIL;
			*size = static_cast<cw32::DWORD>(sizeof(std::uintptr_t));
			return S_OK;
		}
		HRESULT __stdcall MarshalInterface(
			IStream* stream, REFIID, void* object, cw32::DWORD destinationContext, void*, cw32::DWORD) noexcept override
		{
			if (!stream || !object) return E_POINTER;
			if (destinationContext != inprocContext) return E_FAIL;
			auto* unknown = reinterpret_cast<IUnknown*>(object);
			unknown->AddRef();
			const HRESULT result = write_pointer(stream, unknown);
			if (FAILED(result)) unknown->Release();
			return result;
		}
		HRESULT __stdcall UnmarshalInterface(IStream* stream, REFIID iid, void** object) noexcept override
		{
			if (!object) return E_POINTER;
			*object = nullptr;
			if (!stream) return E_POINTER;
			IUnknown* unknown = nullptr;
			const HRESULT result = read_pointer(stream, unknown);
			return FAILED(result) ? result : unknown->QueryInterface(iid, object);
		}
		HRESULT __stdcall ReleaseMarshalData(IStream* stream) noexcept override
		{
			if (!stream) return E_POINTER;
			IUnknown* unknown = nullptr;
			const HRESULT result = read_pointer(stream, unknown);
			if (SUCCEEDED(result)) unknown->Release();
			return result;
		}
		HRESULT __stdcall DisconnectObject(cw32::DWORD) noexcept override { return S_OK; }
	};

	struct rpc_frame
	{
		std::uint64_t object_token = 0;
		GUID interface_id{};
		std::uint32_t method_id = 0;
		std::vector<std::byte> payload;
	};

	template<class Interface>
	struct rpc_traits;

	inline constexpr std::uint32_t frame_magic = 0x32335743u;

	[[nodiscard]] inline HRESULT encode_frame(const rpc_frame& frame, std::vector<std::byte>& output) noexcept
	{
		if (frame.payload.size() > maximum_payload_size || frame.payload.size() > (std::numeric_limits<std::uint32_t>::max)())
			return E_FAIL;
		byte_writer writer;
		const std::uint16_t reserved = 0;
		const auto payloadSize = static_cast<std::uint32_t>(frame.payload.size());
		HRESULT result = marshal_traits<std::uint32_t>::write(writer, frame_magic);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint16_t>::write(writer, protocol_version);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint16_t>::write(writer, reserved);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint64_t>::write(writer, frame.object_token);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint32_t>::write(writer, frame.interface_id.data1);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint16_t>::write(writer, frame.interface_id.data2);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint16_t>::write(writer, frame.interface_id.data3);
		if (SUCCEEDED(result)) result = writer.write(std::as_bytes(std::span(frame.interface_id.data4, 8)));
		if (SUCCEEDED(result)) result = marshal_traits<std::uint32_t>::write(writer, frame.method_id);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint32_t>::write(writer, payloadSize);
		if (SUCCEEDED(result)) result = writer.write(frame.payload);
		if (FAILED(result)) return result;
		try { output = writer.bytes(); }
		catch (...) { return E_OUTOFMEMORY; }
		return S_OK;
	}

	[[nodiscard]] inline HRESULT decode_frame(std::span<const std::byte> input, rpc_frame& frame) noexcept
	{
		byte_reader reader(input);
		std::uint32_t magic{}, methodId{}, payloadSize{};
		std::uint64_t objectToken{};
		std::uint16_t version{}, reserved{};
		GUID iid{};
		HRESULT result = marshal_traits<std::uint32_t>::read(reader, magic);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint16_t>::read(reader, version);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint16_t>::read(reader, reserved);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint64_t>::read(reader, objectToken);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint32_t>::read(reader, iid.data1);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint16_t>::read(reader, iid.data2);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint16_t>::read(reader, iid.data3);
		if (SUCCEEDED(result)) result = reader.read(std::as_writable_bytes(std::span(iid.data4, 8)));
		if (SUCCEEDED(result)) result = marshal_traits<std::uint32_t>::read(reader, methodId);
		if (SUCCEEDED(result)) result = marshal_traits<std::uint32_t>::read(reader, payloadSize);
		if (FAILED(result) || magic != frame_magic || version != protocol_version || reserved != 0 || payloadSize > maximum_payload_size || reader.remaining() != payloadSize)
			return E_FAIL;
		try { frame.payload.resize(payloadSize); }
		catch (...) { return E_OUTOFMEMORY; }
		result = reader.read(frame.payload);
		if (FAILED(result)) return result;
		frame.object_token = objectToken;
		frame.interface_id = iid;
		frame.method_id = methodId;
		return S_OK;
	}

	template<class Interface, std::uint32_t MethodId, marshalable... Args>
	[[nodiscard]] HRESULT encode_request(std::uint64_t objectToken, std::vector<std::byte>& output, const Args&... args) noexcept
	{
		byte_writer payload;
		HRESULT result = S_OK;
		((result = SUCCEEDED(result) ? marshal_traits<Args>::write(payload, args) : result), ...);
		if (FAILED(result)) return result;
		rpc_frame frame{ objectToken, rpc_traits<Interface>::interface_id, MethodId, std::move(payload).take() };
		return encode_frame(frame, output);
	}

	template<class Interface, std::uint32_t MethodId, marshalable... Args>
	[[nodiscard]] HRESULT decode_request(const rpc_frame& frame, std::uint64_t& objectToken, Args&... args) noexcept
	{
		if (!guid_equal(frame.interface_id, rpc_traits<Interface>::interface_id) || frame.method_id != MethodId)
			return E_FAIL;
		byte_reader reader(frame.payload);
		HRESULT result = S_OK;
		((result = SUCCEEDED(result) ? marshal_traits<Args>::read(reader, args) : result), ...);
		if (FAILED(result)) return result;
		if (reader.remaining() != 0) return E_FAIL;
		objectToken = frame.object_token;
		return S_OK;
	}

	template<class Interface, std::uint32_t MethodId, marshalable... Args>
	struct rpc_signature final
	{
		using interface_type = Interface;
		using argument_types = std::tuple<Args...>;
		static constexpr std::uint32_t method_id = MethodId;
		static HRESULT encode(std::uint64_t token, std::vector<std::byte>& output, const Args&... args) noexcept
			{ return encode_request<Interface, MethodId>(token, output, args...); }
		static HRESULT decode(const rpc_frame& frame, std::uint64_t& token, Args&... args) noexcept
			{ return decode_request<Interface, MethodId>(frame, token, args...); }
	};

	class byte_transport
	{
	public:
		virtual ~byte_transport() = default;
		virtual HRESULT send(std::span<const std::byte> message) noexcept = 0;
		virtual HRESULT receive(std::vector<std::byte>& message) noexcept = 0;
	};

	class memory_transport final : public byte_transport
	{
		std::mutex mutex_;
		std::deque<std::vector<std::byte>> messages_;
	public:
		HRESULT send(std::span<const std::byte> message) noexcept override
		{
			if (message.size() > maximum_payload_size + 40) return E_FAIL;
			try
			{
				std::vector<std::byte> copy(message.begin(), message.end());
				std::lock_guard lock(mutex_);
				messages_.push_back(std::move(copy));
			}
			catch (...) { return E_OUTOFMEMORY; }
			return S_OK;
		}
		HRESULT receive(std::vector<std::byte>& message) noexcept override
		{
			std::lock_guard lock(mutex_);
			if (messages_.empty()) return E_UNEXPECTED;
			message = std::move(messages_.front());
			messages_.pop_front();
			return S_OK;
		}
		HRESULT send(const rpc_frame& frame) noexcept
		{
			std::vector<std::byte> bytes;
			const HRESULT result = encode_frame(frame, bytes);
			return FAILED(result) ? result : send(bytes);
		}
		HRESULT receive(rpc_frame& frame) noexcept
		{
			std::vector<std::byte> bytes;
			const HRESULT result = receive(bytes);
			return FAILED(result) ? result : decode_frame(bytes, frame);
		}
	};

	namespace detail
	{
		namespace kernel32
		{
			extern "C" __declspec(dllimport) void* __stdcall CreateNamedPipeW(
				const cw32::WCHAR*, cw32::DWORD, cw32::DWORD, cw32::DWORD,
				cw32::DWORD, cw32::DWORD, cw32::DWORD, void*);
			extern "C" __declspec(dllimport) cw32::BOOL __stdcall ConnectNamedPipe(void*, void*);
			extern "C" __declspec(dllimport) cw32::BOOL __stdcall WaitNamedPipeW(const cw32::WCHAR*, cw32::DWORD);
			extern "C" __declspec(dllimport) void* __stdcall CreateFileW(
				const cw32::WCHAR*, cw32::DWORD, cw32::DWORD, void*, cw32::DWORD, cw32::DWORD, void*);
			extern "C" __declspec(dllimport) cw32::BOOL __stdcall ReadFile(void*, void*, cw32::DWORD, cw32::DWORD*, void*);
			extern "C" __declspec(dllimport) cw32::BOOL __stdcall WriteFile(void*, const void*, cw32::DWORD, cw32::DWORD*, void*);
			extern "C" __declspec(dllimport) cw32::BOOL __stdcall CloseHandle(void*);
			extern "C" __declspec(dllimport) cw32::DWORD __stdcall GetLastError();
		}
	}

	class named_pipe_transport final : public byte_transport
	{
		static constexpr cw32::DWORD errorPipeConnected = 535;
		void* handle_ = nullptr;
		bool connected_ = false;

		[[nodiscard]] HRESULT read_all(std::span<std::byte> bytes) noexcept
		{
			std::size_t offset = 0;
			while (offset < bytes.size())
			{
				cw32::DWORD read = 0;
				const auto count = static_cast<cw32::DWORD>((std::min)(bytes.size() - offset,
					static_cast<std::size_t>((std::numeric_limits<cw32::DWORD>::max)())));
				if (!detail::kernel32::ReadFile(handle_, bytes.data() + offset, count, &read, nullptr) || read == 0)
					return E_FAIL;
				offset += read;
			}
			return S_OK;
		}
		[[nodiscard]] HRESULT write_all(std::span<const std::byte> bytes) noexcept
		{
			std::size_t offset = 0;
			while (offset < bytes.size())
			{
				cw32::DWORD written = 0;
				const auto count = static_cast<cw32::DWORD>((std::min)(bytes.size() - offset,
					static_cast<std::size_t>((std::numeric_limits<cw32::DWORD>::max)())));
				if (!detail::kernel32::WriteFile(handle_, bytes.data() + offset, count, &written, nullptr) || written == 0)
					return E_FAIL;
				offset += written;
			}
			return S_OK;
		}
	public:
		named_pipe_transport() noexcept = default;
		named_pipe_transport(const named_pipe_transport&) = delete;
		named_pipe_transport& operator=(const named_pipe_transport&) = delete;
		named_pipe_transport(named_pipe_transport&& other) noexcept
			: handle_(std::exchange(other.handle_, nullptr)), connected_(std::exchange(other.connected_, false)) {}
		named_pipe_transport& operator=(named_pipe_transport&& other) noexcept
			{ if (this != &other) { close(); handle_ = std::exchange(other.handle_, nullptr); connected_ = std::exchange(other.connected_, false); } return *this; }
		~named_pipe_transport() override { close(); }
		void close() noexcept
			{ if (handle_) { (void)detail::kernel32::CloseHandle(handle_); handle_ = nullptr; } connected_ = false; }
		[[nodiscard]] bool connected() const noexcept { return connected_; }
		[[nodiscard]] static HRESULT create_server(const cw32::WCHAR* name, named_pipe_transport& output) noexcept
		{
			if (!name) return E_POINTER;
			output.close();
			void* handle = detail::kernel32::CreateNamedPipeW(name, 3, 8, 1, 65536, 65536, 0, nullptr);
			if (handle == reinterpret_cast<void*>(static_cast<std::intptr_t>(-1))) return E_FAIL;
			output.handle_ = handle;
			output.connected_ = false;
			return S_OK;
		}
		[[nodiscard]] HRESULT connect_server() noexcept
		{
			if (!handle_) return E_UNEXPECTED;
			if (!detail::kernel32::ConnectNamedPipe(handle_, nullptr) &&
				detail::kernel32::GetLastError() != errorPipeConnected) return E_FAIL;
			connected_ = true;
			return S_OK;
		}
		[[nodiscard]] static HRESULT open_client(const cw32::WCHAR* name, named_pipe_transport& output, cw32::DWORD timeoutMs = 5000) noexcept
		{
			if (!name) return E_POINTER;
			output.close();
			if (!detail::kernel32::WaitNamedPipeW(name, timeoutMs)) return E_FAIL;
			void* handle = detail::kernel32::CreateFileW(name, 0xc0000000u, 0, nullptr, 3, 0, nullptr);
			if (handle == reinterpret_cast<void*>(static_cast<std::intptr_t>(-1))) return E_FAIL;
			output.handle_ = handle;
			output.connected_ = true;
			return S_OK;
		}
		HRESULT send(std::span<const std::byte> message) noexcept override
		{
			if (!connected_) return E_UNEXPECTED;
			if (message.size() > maximum_payload_size + 40) return E_FAIL;
			const auto length = static_cast<std::uint32_t>(message.size());
			byte_writer prefix;
			const HRESULT encoded = marshal_traits<std::uint32_t>::write(prefix, length);
			if (FAILED(encoded)) return encoded;
			const HRESULT prefixResult = write_all(prefix.bytes());
			return FAILED(prefixResult) ? prefixResult : write_all(message);
		}
		HRESULT receive(std::vector<std::byte>& message) noexcept override
		{
			if (!connected_) return E_UNEXPECTED;
			std::array<std::byte, sizeof(std::uint32_t)> prefix{};
			HRESULT result = read_all(prefix);
			if (FAILED(result)) return result;
			byte_reader reader(prefix);
			std::uint32_t length{};
			result = marshal_traits<std::uint32_t>::read(reader, length);
			if (FAILED(result) || length > maximum_payload_size + 40) return E_FAIL;
			try { message.resize(length); }
			catch (...) { return E_OUTOFMEMORY; }
			return read_all(message);
		}
		HRESULT send(const rpc_frame& frame) noexcept
		{
			std::vector<std::byte> bytes;
			const HRESULT result = encode_frame(frame, bytes);
			return FAILED(result) ? result : send(bytes);
		}
		HRESULT receive(rpc_frame& frame) noexcept
		{
			std::vector<std::byte> bytes;
			const HRESULT result = receive(bytes);
			return FAILED(result) ? result : decode_frame(bytes, frame);
		}
	};

	class object_table final
	{
		mutable std::mutex mutex_;
		std::unordered_map<std::uint64_t, IUnknown*> objects_;
		std::uint64_t next_token_ = 1;
	public:
		object_table() = default;
		object_table(const object_table&) = delete;
		object_table& operator=(const object_table&) = delete;
		~object_table()
		{
			for (auto& [token, object] : objects_) { (void)token; object->Release(); }
		}
		HRESULT insert(IUnknown* object, std::uint64_t& token) noexcept
		{
			token = 0;
			if (!object) return E_POINTER;
			std::lock_guard lock(mutex_);
			try
			{
				while (next_token_ == 0 || objects_.contains(next_token_)) ++next_token_;
				const auto newToken = next_token_++;
				object->AddRef();
				try { objects_.emplace(newToken, object); }
				catch (...) { object->Release(); throw; }
				token = newToken;
			}
			catch (...) { return E_OUTOFMEMORY; }
			return S_OK;
		}
		HRESULT resolve(std::uint64_t token, REFIID iid, void** result) const noexcept
		{
			if (!result) return E_POINTER;
			*result = nullptr;
			IUnknown* object = nullptr;
			{
				std::lock_guard lock(mutex_);
				auto found = objects_.find(token);
				if (found == objects_.end()) return E_FAIL;
				object = found->second;
				object->AddRef();
			}
			const HRESULT status = object->QueryInterface(iid, result);
			object->Release();
			if (FAILED(status)) *result = nullptr;
			return status;
		}
		HRESULT erase(std::uint64_t token) noexcept
		{
			IUnknown* object = nullptr;
			{
				std::lock_guard lock(mutex_);
				auto found = objects_.find(token);
				if (found == objects_.end()) return E_FAIL;
				object = found->second;
				objects_.erase(found);
			}
			object->Release();
			return S_OK;
		}
	};

	template<class Interface, std::uint32_t MethodId, marshalable... Args, class Invoker>
		requires (std::default_initializable<Args> && ...)
	[[nodiscard]] HRESULT dispatch_request(
		const rpc_frame& frame, const object_table& objects, Invoker&& invoke) noexcept
	{
		std::uint64_t token = 0;
		std::tuple<Args...> arguments{};
		const HRESULT decodeResult = std::apply(
			[&](auto&... values) noexcept
				{ return decode_request<Interface, MethodId>(frame, token, values...); }, arguments);
		if (FAILED(decodeResult)) return decodeResult;
		void* target = nullptr;
		const HRESULT resolveResult = objects.resolve(token, rpc_traits<Interface>::interface_id, &target);
		if (FAILED(resolveResult)) return resolveResult;
		HRESULT callResult = E_FAIL;
		try
		{
			callResult = std::apply(
				[&](auto&... values) noexcept(noexcept(std::invoke(
					std::forward<Invoker>(invoke), *static_cast<Interface*>(target), values...)))
					{ return std::invoke(std::forward<Invoker>(invoke), *static_cast<Interface*>(target), values...); },
				arguments);
		}
		catch (...) { callResult = E_FAIL; }
		static_cast<Interface*>(target)->Release();
		return callResult;
	}
}
