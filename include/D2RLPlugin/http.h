#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Http {

/// Identifies a request that D2RLoader accepted. Use the handle from send to cancel the request or match its response.
///
/// A value of InvalidRequestHandle does not identify a request.
/// @origin d2rloader
/// @since 0.2.0
using RequestHandle = uint64_t;

inline constexpr RequestHandle InvalidRequestHandle   = 0;
inline constexpr uint32_t      DefaultTimeoutMs       = 30'000;
inline constexpr uint32_t      DefaultMaxResponseSize = 8U * 1'024U * 1'024U;
inline constexpr uint32_t      MaxUrlSize             = 8U * 1'024U;
inline constexpr uint32_t      MaxHeaderCount         = 128;
inline constexpr uint32_t      MaxHeaderNameSize      = 256;
inline constexpr uint32_t      MaxHeaderValueSize     = 16U * 1'024U;
inline constexpr uint32_t      MaxRequestHeaderSize   = 1U * 1'024U * 1'024U;
inline constexpr uint32_t      MaxRequestBodySize     = 64U * 1'024U * 1'024U;
inline constexpr uint32_t      MaxResponseSize        = 64U * 1'024U * 1'024U;

/// Reports the outcome of send, cancel, or the request itself. The request outcome is separate from the HTTP status code.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// Send accepted the request, or cancel stopped it. In a response, the request completed without a transport error.
	Success          = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument  = 1,
	/// The request has nonzero flags or reserved fields, or D2RLoader cannot parse or accept the URL.
	Unsupported      = 2,
	/// D2RLoader encountered an internal error, could not allocate memory, or could not prepare the runtime.
	Unavailable      = 3,
	/// The handle is unknown, or the request already finished or was canceled.
	NotFound         = 4,
	/// Send reached a request limit or could not reserve the initial response budget.
	/// For cancel, the result is final and callback work is pending or running.
	Busy             = 5,
	/// D2RLoader could not obtain access for the plugin, or the plugin is not active when it calls send.
	OwnerInactive    = 6,
	/// The handle belongs to a different plugin.
	OwnerMismatch    = 7,
	/// D2RLoader caught a fault during send or cancel, for example while reading input or writing the handle.
	CallbackFault    = 8,
	/// WinHTTP reported a timeout, or the request deadline expired.
	Timeout          = 9,
	/// WinHTTP reported an error other than a timeout or TLS error, or D2RLoader rejected the response headers.
	NetworkError     = 10,
	/// WinHTTP reported a TLS or certificate error.
	TlsError         = 11,
	/// The response body exceeded maxResponseSize. The response contains the bytes that fit within that limit.
	ResponseTooLarge = 12,
	/// The response buffer could not grow within its budget. The response contains the bytes that fit in the existing buffer.
	/// @since 0.4.0
	BudgetExhausted  = 13,
};

/// Selects the HTTP method for a request.
/// @origin d2rloader
/// @since 0.2.0
enum class Method : uint32_t {
	/// Sends a GET request.
	Get    = 1,
	/// Sends a POST request.
	Post   = 2,
	/// Sends a PUT request.
	Put    = 3,
	/// Sends a PATCH request.
	Patch  = 4,
	/// Sends a DELETE request.
	Delete = 5,
	/// Sends a HEAD request.
	Head   = 6,
};

/// Holds the name and value of one HTTP header as null-terminated UTF-8 strings.
///
/// The plugin supplies request headers. D2RLoader copies their strings before send returns.
/// D2RLoader supplies response headers. Their strings are valid only during the response callback.
/// @origin d2rloader
/// @since 0.2.0
struct Header {
	/// The header name. A request name must be an HTTP token of 1 to 256 bytes, excluding the null terminator.
	const char* name;
	/// The header value. A request value can contain 0 to 16,384 bytes, excluding the null terminator.
	/// It cannot contain CR or LF in a request.
	const char* value;
};

/// Describes an asynchronous HTTP request. The plugin fills this structure before calling send.
///
/// D2RLoader copies the URL, headers, and body before send returns. Set reserved to zero.
///
/// Use HTTPS, or use HTTP only with localhost, 127.0.0.1, or [::1]. Local HTTP uses no proxy and does not follow redirects.
/// HTTPS can redirect only to HTTPS.
/// @origin d2rloader
/// @since 0.2.0
struct Request {
	/// The size of this structure in bytes. Set it to RequestSize.
	uint32_t      structSize;
	/// Request flags. Set this field to zero.
	uint32_t      flags;
	/// The HTTP method to use. Set this field to one of the Method values.
	Method        method;
	/// The deadline in milliseconds for connecting, sending, and receiving the headers and body after request setup.
	/// Zero uses 30,000 milliseconds. The maximum is 2,147,483,647 milliseconds.
	uint32_t      timeoutMs;
	/// The URL without credentials, as null-terminated UTF-8. Supply 1 to 8,192 bytes, excluding the null terminator.
	const char*   url;
	/// The number of entries in headers. Supply at most 128 entries.
	uint32_t      headerCount;
	/// The number of bytes in body. Supply at most 64 MiB.
	uint32_t      bodySize;
	/// The request header array. It may be null if headerCount is zero.
	/// The total limit is 1 MiB for all names and values, with four bytes per header for the separator and line ending.
	const Header* headers;
	/// The request body can contain any bytes. This pointer may be null if bodySize is zero.
	const void*   body;
	/// The maximum response body size in bytes. Zero uses 8 MiB. The maximum is 64 MiB.
	uint32_t      maxResponseSize;
	uint32_t      reserved;
};

/// Holds the transport result and any HTTP response data. D2RLoader fills this structure for the response callback.
///
/// The response, its header array and strings, and its body are valid only during the callback.
/// @origin d2rloader
/// @since 0.2.0
struct Response {
	/// The size of this structure in bytes. D2RLoader sets it to ResponseSize.
	uint32_t      structSize;
	/// Response flags. D2RLoader sets this field to zero.
	uint32_t      flags;
	/// The handle that D2RLoader assigned to the request.
	RequestHandle request;
	/// The transport result. Success can still have an HTTP error status such as 404.
	Result        result;
	/// The HTTP status code. It is zero if D2RLoader did not obtain both the status and the response headers.
	uint32_t      statusCode;
	/// The number of entries in headers.
	uint32_t      headerCount;
	/// The number of bytes in body. This count can include a partial body if the request failed.
	uint32_t      bodySize;
	/// The response header array. It is null if headerCount is zero.
	const Header* headers;
	/// The response body. It is null if bodySize is zero.
	const void*   body;
};

/// Receives the final result of a request. D2RLoader calls it at most once for each accepted request.
///
/// A successful cancel prevents the call. The callback can start before send returns.
/// D2RLoader starts delivery only if it can obtain access for the plugin.
/// The response, its headers and strings, and its body are valid only during the call.
///
/// At most eight D2RLoader worker threads run these callbacks. Keep each call short.
/// D2RLoader never calls this function on the game or UI thread.
/// @param context The context of the plugin that sent the request. It cannot be null.
/// @param response The response for the request. It cannot be null.
/// @param userData The pointer supplied to send. It may be null.
/// @side shared
/// @thread worker
/// @origin d2rloader
/// @since 0.2.0
using ResponseCallback = void(__cdecl*)(const PluginContext* context, const Response* response, void* userData) noexcept;
using SendFn           = Result(__cdecl*)(const PluginContext* context, const Request* request, ResponseCallback callback, void* userData, RequestHandle* handle) noexcept;
// A successful cancel suppresses the callback. It returns Busy when the response
// is ready and its callback is queued or running. Plugin unload cancels every
// request owned by that plugin.
using CancelFn         = Result(__cdecl*)(const PluginContext* context, RequestHandle handle) noexcept;

inline constexpr uint32_t HeaderSize           = static_cast<uint32_t>(sizeof(Header));
inline constexpr uint32_t RequestSize          = static_cast<uint32_t>(sizeof(Request));
inline constexpr uint32_t RequestRequiredSize  = RequestSize;
inline constexpr uint32_t ResponseSize         = static_cast<uint32_t>(sizeof(Response));
inline constexpr uint32_t ResponseRequiredSize = ResponseSize;

inline auto HasRequestField(const Request* request, uint32_t fieldEndOffset) noexcept -> bool {
	return request != nullptr && request->structSize >= fieldEndOffset;
}

inline auto HasResponseField(const Response* response, uint32_t fieldEndOffset) noexcept -> bool {
	return response != nullptr && response->structSize >= fieldEndOffset;
}

static_assert(sizeof(RequestHandle) == sizeof(uint64_t));
static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(Method) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<Header> && std::is_trivially_copyable_v<Header>);
static_assert(std::is_standard_layout_v<Request> && std::is_trivially_copyable_v<Request>);
static_assert(std::is_standard_layout_v<Response> && std::is_trivially_copyable_v<Response>);
static_assert(sizeof(Header) == 16);
static_assert(sizeof(Request) == 56);
static_assert(sizeof(Response) == 48);

}

struct HttpService {
	static constexpr ServiceId Id         = ServiceId::Http;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t       serviceSize;
	uint32_t       serviceVersion;

	/// Starts an asynchronous HTTP request. D2RLoader copies the URL, headers, and body before send returns.
	///
	/// Use GET, POST, PUT, PATCH, DELETE, or HEAD. Use HTTPS, or use HTTP with localhost, 127.0.0.1, or [::1].
	/// URLs cannot include credentials. Local HTTP uses no proxy and does not follow redirects.
	/// HTTPS keeps normal certificate and host name checks and can redirect only to HTTPS.
	/// D2RLoader does not store cookies or send them automatically, even on redirects. To keep a session,
	/// read Set-Cookie from the response and supply a Cookie header in a later request.
	///
	/// Set structSize to RequestSize and set flags and reserved to zero. The URL, header names, and header values
	/// are null-terminated UTF-8. The URL must have 1 to 8,192 bytes. Supply at most 128 headers, with names
	/// of 1 to 256 bytes and values of 0 to 16,384 bytes. These lengths exclude the null terminator.
	/// Header names must be HTTP tokens. Header values cannot contain CR or LF. All headers share a 1 MiB limit,
	/// which includes four bytes of separator and line ending per header. The body can contain any bytes,
	/// up to 64 MiB. headers and body may be null if headerCount and bodySize, respectively, are zero.
	///
	/// After request setup, timeoutMs sets one deadline for connecting, sending, and receiving the headers and body.
	/// Its range is 0 to 2,147,483,647 milliseconds. Zero uses 30,000 milliseconds.
	/// maxResponseSize limits the body in bytes. Zero uses 8 MiB, and the maximum is 64 MiB.
	/// The response body budget is 64 MiB per plugin and 256 MiB total.
	/// If the body exceeds its limit or the buffer cannot grow within its budget, the callback gets the bytes
	/// that fit and a result of ResponseTooLarge or BudgetExhausted, respectively.
	///
	/// The callback reports the transport result separately from the HTTP status. A result of Success can have
	/// an HTTP error status such as 404. If the deadline stops the request, the callback reports Timeout.
	/// The response, its headers, strings, and body are valid only during the callback. At most eight D2RLoader
	/// worker threads run these callbacks. Keep callbacks short and use userData for per-request state rather
	/// than thread-local storage. Use ThreadService for UI or game work. A callback can start before send returns.
	/// D2RLoader starts delivery only if it can obtain access for an active plugin.
	/// @param context The plugin context. It cannot be null.
	/// @param request The request and its input data. It cannot be null.
	/// @param callback The function that receives the response on a worker thread. It cannot be null.
	/// @param userData The pointer to pass to callback. It may be null.
	/// @param handle Receives the request handle on success. It cannot be null.
	/// @retval Success D2RLoader accepted the request. This does not report the transport result or HTTP status.
	/// @retval Busy The request limit is reached, or there is not enough budget for the initial response buffer.
	/// The request limit is 128 per plugin and 1,024 in total. Requests with callbacks waiting or running still count.
	/// @retval Unsupported flags or reserved is nonzero, or D2RLoader could not parse or accept the URL.
	/// @retval Timeout WinHTTP reported a timeout during request setup.
	/// @retval TlsError WinHTTP reported a TLS or certificate error during request setup.
	/// @retval NetworkError WinHTTP reported another error during request setup.
	/// @retval InvalidArgument A required argument is null, structSize is too small, or the method, timeout, URL text,
	/// headers, body, or size limits fail validation.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin, or the plugin is not active.
	/// @retval Unavailable D2RLoader caught an internal error, could not allocate memory, or could not prepare the runtime.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example while reading input or writing handle.
	/// @side shared
	/// @thread any
	/// @when active
	/// @since 0.2.0
	Http::SendFn   send;

	/// Cancels a pending request owned by this plugin. A successful cancellation prevents its response callback.
	///
	/// The request stops counting toward the request limit when cancel succeeds. Plugin unload cancels pending
	/// requests and waits for response callbacks that already have access to the plugin.
	/// @param context The plugin context. It cannot be null.
	/// @param handle The handle from send. It cannot be InvalidRequestHandle.
	/// @retval Success The request was canceled and its response callback will not run.
	/// @retval Busy The result is final and its callback is ready to queue, queued, or running.
	/// @retval NotFound The handle is unknown, or the request already finished or was canceled.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidRequestHandle.
	/// @retval OwnerInactive D2RLoader could not obtain cleanup access for the plugin.
	/// @retval Unavailable D2RLoader could not look up or cancel the request because of an internal error.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Http::CancelFn cancel;
};

inline constexpr uint32_t HttpServiceSize         = static_cast<uint32_t>(sizeof(HttpService));
inline constexpr uint32_t HttpServiceRequiredSize = HttpServiceSize;

inline auto HasHttpServiceField(const HttpService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == HttpService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<HttpService> && std::is_trivially_copyable_v<HttpService>);
static_assert(sizeof(HttpService) == 24);

}
