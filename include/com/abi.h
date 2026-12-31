#pragma once
#include "../types.h"

namespace cw32::com
{
	using REFIID = const GUID&;
	using REFGUID = const GUID&;
	using REFCLSID = const GUID&;
	using CLSID = GUID;

	inline constexpr HRESULT S_OK = 0;
	inline constexpr HRESULT S_FALSE = 1;
	inline constexpr HRESULT E_NOINTERFACE = static_cast<HRESULT>(0x80004002u);
	inline constexpr HRESULT E_POINTER = static_cast<HRESULT>(0x80004003u);
	inline constexpr HRESULT E_OUTOFMEMORY = static_cast<HRESULT>(0x8007000Eu);
	inline constexpr HRESULT E_FAIL = static_cast<HRESULT>(0x80004005u);
	inline constexpr HRESULT E_UNEXPECTED = static_cast<HRESULT>(0x8000FFFFu);
	inline constexpr HRESULT CLASS_E_NOAGGREGATION = static_cast<HRESULT>(0x80040110u);
	inline constexpr HRESULT CLASS_E_CLASSNOTAVAILABLE = static_cast<HRESULT>(0x80040111u);

	[[nodiscard]] constexpr bool FAILED(HRESULT value) noexcept { return value < 0; }
	[[nodiscard]] constexpr bool SUCCEEDED(HRESULT value) noexcept { return value >= 0; }

	struct __declspec(uuid("00000000-0000-0000-C000-000000000046")) IUnknown
	{
		virtual HRESULT __stdcall QueryInterface(REFIID interfaceId, void** result) noexcept = 0;
		virtual ULONG __stdcall AddRef() noexcept = 0;
		virtual ULONG __stdcall Release() noexcept = 0;
	protected:
		~IUnknown() = default;
	};

	struct __declspec(uuid("00000001-0000-0000-C000-000000000046")) IClassFactory : IUnknown
	{
		virtual HRESULT __stdcall CreateInstance(IUnknown* outer, REFIID interfaceId, void** result) noexcept = 0;
		virtual HRESULT __stdcall LockServer(BOOL lock) noexcept = 0;
	};

	struct __declspec(uuid("0C733A30-2A1C-11CE-ADE5-00AA0044773D")) ISequentialStream : IUnknown
	{
		virtual HRESULT __stdcall Read(void* buffer, ULONG bytesToRead, ULONG* bytesRead) noexcept = 0;
		virtual HRESULT __stdcall Write(const void* buffer, ULONG bytesToWrite, ULONG* bytesWritten) noexcept = 0;
	};

	struct ULARGE_INTEGER { ULONGLONG quadPart; };

	struct STATSTG
	{
		WCHAR* name;
		DWORD type;
		ULARGE_INTEGER size;
		FILETIME modificationTime;
		FILETIME creationTime;
		FILETIME accessTime;
		DWORD mode;
		DWORD locksSupported;
		CLSID classId;
		DWORD stateBits;
		DWORD reserved;
	};

	struct __declspec(uuid("0000000C-0000-0000-C000-000000000046")) IStream : ISequentialStream
	{
		virtual HRESULT __stdcall Seek(LARGE_INTEGER move, DWORD origin, ULARGE_INTEGER* newPosition) noexcept = 0;
		virtual HRESULT __stdcall SetSize(ULARGE_INTEGER size) noexcept = 0;
		virtual HRESULT __stdcall CopyTo(IStream* destination, ULARGE_INTEGER count, ULARGE_INTEGER* read, ULARGE_INTEGER* written) noexcept = 0;
		virtual HRESULT __stdcall Commit(DWORD flags) noexcept = 0;
		virtual HRESULT __stdcall Revert() noexcept = 0;
		virtual HRESULT __stdcall LockRegion(ULARGE_INTEGER offset, ULARGE_INTEGER count, DWORD lockType) noexcept = 0;
		virtual HRESULT __stdcall UnlockRegion(ULARGE_INTEGER offset, ULARGE_INTEGER count, DWORD lockType) noexcept = 0;
		virtual HRESULT __stdcall Stat(STATSTG* stat, DWORD flags) noexcept = 0;
		virtual HRESULT __stdcall Clone(IStream** stream) noexcept = 0;
	};

	struct __declspec(uuid("00000003-0000-0000-C000-000000000046")) IMarshal : IUnknown
	{
		virtual HRESULT __stdcall GetUnmarshalClass(
			REFIID interfaceId,
			void* object,
			DWORD destinationContext,
			void* destinationContextData,
			DWORD marshalFlags,
			CLSID* classId) noexcept = 0;
		virtual HRESULT __stdcall GetMarshalSizeMax(
			REFIID interfaceId,
			void* object,
			DWORD destinationContext,
			void* destinationContextData,
			DWORD marshalFlags,
			DWORD* size) noexcept = 0;
		virtual HRESULT __stdcall MarshalInterface(
			IStream* stream,
			REFIID interfaceId,
			void* object,
			DWORD destinationContext,
			void* destinationContextData,
			DWORD marshalFlags) noexcept = 0;
		virtual HRESULT __stdcall UnmarshalInterface(
			IStream* stream,
			REFIID interfaceId,
			void** object) noexcept = 0;
		virtual HRESULT __stdcall ReleaseMarshalData(IStream* stream) noexcept = 0;
		virtual HRESULT __stdcall DisconnectObject(DWORD reserved) noexcept = 0;
	};

	struct __declspec(uuid("AF86E2E0-B12D-4C6A-9C5A-D7AA65101E90")) IInspectable : IUnknown
	{
		virtual HRESULT __stdcall GetIids(ULONG* count, GUID** iids) noexcept = 0;
		virtual HRESULT __stdcall GetRuntimeClassName(void** className) noexcept = 0;
		virtual HRESULT __stdcall GetTrustLevel(INT* trustLevel) noexcept = 0;
	};

	struct __declspec(uuid("00000037-0000-0000-C000-000000000046")) IWeakReference : IUnknown
	{
		virtual HRESULT __stdcall Resolve(REFIID interfaceId, IInspectable** object) noexcept = 0;
	};

	struct __declspec(uuid("00000038-0000-0000-C000-000000000046")) IWeakReferenceSource : IUnknown
	{
		virtual HRESULT __stdcall GetWeakReference(IWeakReference** reference) noexcept = 0;
	};

}

// Minimal SDK-free DirectComposition ABI surface. These declarations preserve
// the COM vtable prefixes used by cw32::ZOrderHost; they intentionally do not
// include Windows SDK headers or expose unrelated DComposition features.
namespace cw32::com::abi
{
	using ::cw32::com::IUnknown;
	using ::cw32::HRESULT;
	using ::cw32::com::REFIID;
	using ::cw32::com::SUCCEEDED;
	using ::cw32::com::FAILED;

	struct D2D_POINT_2F { float x; float y; };
	struct D2D_RECT_F { float left; float top; float right; float bottom; };
	struct D2D_MATRIX_3X2_F { float m11, m12, m21, m22, dx, dy; };
	enum class DXGI_FORMAT : cw32::INT { B8G8R8A8_UNORM = 87 };
	enum class DXGI_ALPHA_MODE : cw32::INT { PREMULTIPLIED = 1 };
	enum class DCompositionBitmapInterpolationMode : cw32::UINT { NearestNeighbor = 0, Linear = 1 };
	enum class DCompositionBorderMode : cw32::UINT { Soft = 0, Hard = 1, Inherit = 2 };
	enum class DCompositionCompositeMode : cw32::UINT { SourceOver = 0, MinBlend = 1, Inherit = 2 };

	struct IDCompositionAnimation;
	struct IDCompositionTransform;
	struct IDCompositionClip;
	struct IDCompositionVisual;
	struct IDCompositionSurface;
	struct IDCompositionTarget;

	struct __declspec(uuid("EACDD04C-117E-4E17-88F4-D1B12B0E3D89")) IDCompositionTarget : IUnknown
	{
		virtual HRESULT __stdcall SetRoot(IDCompositionVisual* visual) noexcept = 0;
	};

	struct __declspec(uuid("4D93059D-097B-4651-9A60-F0F25116E2F3")) IDCompositionVisual : IUnknown
	{
		virtual HRESULT __stdcall SetOffsetX(float offset) noexcept = 0;
		virtual HRESULT __stdcall SetOffsetX(IDCompositionAnimation* animation) noexcept = 0;
		virtual HRESULT __stdcall SetOffsetY(float offset) noexcept = 0;
		virtual HRESULT __stdcall SetOffsetY(IDCompositionAnimation* animation) noexcept = 0;
		virtual HRESULT __stdcall SetTransform(const D2D_MATRIX_3X2_F* transform) noexcept = 0;
		virtual HRESULT __stdcall SetTransform(IDCompositionTransform* transform) noexcept = 0;
		virtual HRESULT __stdcall SetTransformParent(IDCompositionVisual* visual) noexcept = 0;
		virtual HRESULT __stdcall SetEffect(IUnknown* effect) noexcept = 0;
		virtual HRESULT __stdcall SetBitmapInterpolationMode(DCompositionBitmapInterpolationMode mode) noexcept = 0;
		virtual HRESULT __stdcall SetBorderMode(DCompositionBorderMode mode) noexcept = 0;
		virtual HRESULT __stdcall SetClip(const D2D_RECT_F* rect) noexcept = 0;
		virtual HRESULT __stdcall SetClip(IDCompositionClip* clip) noexcept = 0;
		virtual HRESULT __stdcall SetContent(IUnknown* content) noexcept = 0;
		virtual HRESULT __stdcall AddVisual(IDCompositionVisual* visual, cw32::BOOL insertAbove,
			IDCompositionVisual* referenceVisual) noexcept = 0;
		virtual HRESULT __stdcall RemoveVisual(IDCompositionVisual* visual) noexcept = 0;
		virtual HRESULT __stdcall RemoveAllVisuals() noexcept = 0;
	};

	struct __declspec(uuid("BB8A4953-2C99-4F5A-96F5-4819027FA3AC")) IDCompositionSurface : IUnknown
	{
		virtual HRESULT __stdcall BeginDraw(const cw32::RECT* updateRect, REFIID iid,
			void** updateObject, cw32::POINT* updateOffset) noexcept = 0;
		virtual HRESULT __stdcall EndDraw() noexcept = 0;
		virtual HRESULT __stdcall SuspendDraw() noexcept = 0;
		virtual HRESULT __stdcall ResumeDraw() noexcept = 0;
		virtual HRESULT __stdcall Scroll(const cw32::RECT* scrollRect, const cw32::RECT* clipRect,
			cw32::INT offsetX, cw32::INT offsetY) noexcept = 0;
	};

	struct __declspec(uuid("C37EA93A-E7AA-450D-B16F-9746CB0407F3")) IDCompositionDevice : IUnknown
	{
		virtual HRESULT __stdcall Commit() noexcept = 0;
		virtual HRESULT __stdcall WaitForCommitCompletion() noexcept = 0;
		virtual HRESULT __stdcall GetFrameStatistics(void* statistics) noexcept = 0;
		virtual HRESULT __stdcall CreateTargetForHwnd(cw32::Wnd* hwnd, cw32::BOOL topmost,
			IDCompositionTarget** target) noexcept = 0;
		virtual HRESULT __stdcall CreateVisual(IDCompositionVisual** visual) noexcept = 0;
		virtual HRESULT __stdcall CreateSurface(cw32::UINT width, cw32::UINT height,
			DXGI_FORMAT pixelFormat, DXGI_ALPHA_MODE alphaMode,
			IDCompositionSurface** surface) noexcept = 0;
	};

	struct __declspec(uuid("CAFCB56C-6AC3-4889-BF47-9E23BBD260EC")) IDXGISurface : IUnknown {};
}
