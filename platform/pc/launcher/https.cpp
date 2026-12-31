// C++17, platform/pc/launcher/https.cpp, Windows (PC). Lihat https.h.
#include "https.h"

#include <windows.h>
#include <winhttp.h>

#include <vector>

namespace mcpc
{
namespace
{
struct Handle
{
    HINTERNET h = nullptr;
    explicit Handle(HINTERNET handle) : h(handle) {}
    ~Handle()
    {
        if (h)
            WinHttpCloseHandle(h);
    }
    Handle(const Handle &) = delete;
    Handle &operator=(const Handle &) = delete;
};

std::wstring wide(const std::string &text)
{
    const int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0);
    std::wstring out((size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), &out[0], n);
    return out;
}

std::string narrow(const wchar_t *text, int size)
{
    const int n = WideCharToMultiByte(CP_UTF8, 0, text, size, nullptr, 0, nullptr, nullptr);
    std::string out((size_t)n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, size, &out[0], n, nullptr, nullptr);
    return out;
}

std::string failure(const char *step)
{
    const DWORD code = GetLastError();
    const char *why = nullptr;
    switch (code)
    {
    case ERROR_WINHTTP_NAME_NOT_RESOLVED: why = "the address was not found (no internet?)"; break;
    case ERROR_WINHTTP_CANNOT_CONNECT: why = "cannot connect"; break;
    case ERROR_WINHTTP_TIMEOUT: why = "timed out"; break;
    case ERROR_WINHTTP_CONNECTION_ERROR: why = "the connection was closed"; break;
    case ERROR_WINHTTP_SECURE_FAILURE: why = "the secure connection failed (check the date and time of this PC)"; break;
    }
    return why ? std::string(why) : std::string(step) + ", Windows error " + std::to_string(code);
}

std::string header(HINTERNET request, DWORD what)
{
    wchar_t text[256];
    DWORD size = sizeof(text);
    if (!WinHttpQueryHeaders(request, what, WINHTTP_HEADER_NAME_BY_INDEX, text, &size, WINHTTP_NO_HEADER_INDEX))
        return "";
    return narrow(text, (int)(size / sizeof(wchar_t)));
}

// Satu sesi untuk seluruh program: sambungan ke hos yang sama dipakai semula
HINTERNET session()
{
    static const HINTERNET s =
        WinHttpOpen(L"MALAYCITY PC", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    return s;
}
}  // namespace

bool http_get(const HttpRequest &r, std::string &error)
{
    error.clear();
    const std::wstring url = wide(r.url);
    URL_COMPONENTS parts;
    memset(&parts, 0, sizeof(parts));
    parts.dwStructSize = sizeof(parts);
    parts.dwHostNameLength = parts.dwUrlPathLength = parts.dwExtraInfoLength = (DWORD)-1;
    if (!session() || !WinHttpCrackUrl(url.c_str(), (DWORD)url.size(), 0, &parts))
        return error = failure("bad address"), false;
    const std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
    const std::wstring path(parts.lpszUrlPath, parts.dwUrlPathLength + parts.dwExtraInfoLength);

    const Handle connection(WinHttpConnect(session(), host.c_str(), parts.nPort, 0));
    if (!connection.h)
        return error = failure("connect"), false;
    const Handle request(WinHttpOpenRequest(connection.h, L"GET", path.empty() ? L"/" : path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                            WINHTTP_DEFAULT_ACCEPT_TYPES, parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0));
    if (!request.h)
        return error = failure("request"), false;
    WinHttpSetTimeouts(request.h, r.connect_ms, r.connect_ms, r.read_ms, r.read_ms);
    std::wstring headers = L"Cache-Control: no-cache\r\nAccept-Encoding: identity\r\n";  // saiz + Range mesti tepat: jangan gzip
    if (r.from > 0)
        headers += L"Range: bytes=" + std::to_wstring(r.from) + L"-\r\n";
    if (!WinHttpSendRequest(request.h, headers.c_str(), (DWORD)headers.size(), WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request.h, nullptr))
        return error = failure("send"), false;

    DWORD code = 0, size = sizeof(code);
    if (!WinHttpQueryHeaders(request.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &code, &size,
                             WINHTTP_NO_HEADER_INDEX))
        return error = failure("answer"), false;
    if (r.head && !r.head((int)code, header(request.h, WINHTTP_QUERY_CONTENT_RANGE)))
        return false;
    const std::string length = header(request.h, WINHTTP_QUERY_CONTENT_LENGTH);
    int64_t left = length.empty() ? -1 : _strtoi64(length.c_str(), nullptr, 10);

    std::vector<char> block(1 << 16);
    for (;;)
    {
        DWORD got = 0;
        if (!WinHttpReadData(request.h, block.data(), (DWORD)block.size(), &got))
            return error = failure("read"), false;
        if (!got)
            break;
        if (left >= 0)
            left -= got;
        if (r.body && !r.body(block.data(), got))
            return false;
    }
    if (left > 0)  // sambungan putus di tengah: WinHTTP kadang-kadang melaporkannya sebagai hujung fail biasa
        return error = "the connection was closed early", false;
    return true;
}

bool http_text(const std::string &url, std::string &text, std::string &error, int connect_ms, int read_ms)
{
    text.clear();
    std::string refused;
    HttpRequest r;
    r.url = url;
    r.connect_ms = connect_ms;
    r.read_ms = read_ms;
    r.head = [&](int code, const std::string &) {
        if (code != 200)
            refused = "HTTP " + std::to_string(code);
        return code == 200;
    };
    r.body = [&](const char *data, size_t size) {
        text.append(data, size);
        return text.size() < 64u * 1024 * 1024;
    };
    if (http_get(r, error))
        return true;
    if (!refused.empty())
        error = refused;
    return false;
}
}  // namespace mcpc
