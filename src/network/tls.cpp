#include "aetheris/network/tls.hpp"

#include "aetheris/network/socket_abstraction.hpp"

#if !defined(AETHERIS_HAS_TLS)
#define AETHERIS_HAS_TLS 0
#endif

#if AETHERIS_HAS_TLS
#include <cstdio>
#include <string>

#include <openssl/err.h>
#include <openssl/ssl.h>
#include <openssl/x509v3.h>

#if defined(_WIN32)
// Windows has no OpenSSL-style CA bundle directory: SSL_CTX_set_default_verify_paths
// finds nothing and every HTTPS site fails with "certificate verify failed".
// Enumerate the Windows ROOT store into the SSL context instead.
//
// <io.h> is also Windows-only and is where `_dup` lives: MSVC does not declare it from
// <unistd.h>, which does not exist there, so `connect_over()` below had no declaration and the
// Windows job stopped at Build (C2039/C3861 on `_dup`, 2026-12-06).
#include <io.h>
#include <windows.h>
#include <wincrypt.h>
#else
#include <unistd.h>
#endif
#endif

namespace aetheris::network {

#if AETHERIS_HAS_TLS

namespace {

#if AETHERIS_HAS_TLS && defined(_WIN32)
// Adds every certificate in the Windows "ROOT" store to `store`. Returns how
// many were added, so a caller can tell "no roots" from "roots loaded".
int load_windows_root_store(X509_STORE* store)
{
    if (!store)
        return 0;
    HCERTSTORE handle = CertOpenSystemStoreA(0, "ROOT");
    if (!handle)
        return 0;
    int added = 0;
    PCCERT_CONTEXT certificate = nullptr;
    while ((certificate = CertEnumCertificatesInStore(handle, certificate)) != nullptr) {
        const unsigned char* encoded = certificate->pbCertEncoded;
        X509* parsed = d2i_X509(nullptr, &encoded, static_cast<long>(certificate->cbCertEncoded));
        if (!parsed)
            continue;
        if (X509_STORE_add_cert(store, parsed) == 1)
            ++added;
        X509_free(parsed);
    }
    CertCloseStore(handle, 0);
    return added;
}
#endif

std::string last_openssl_error()
{
    unsigned long code = ERR_get_error();
    if (code == 0)
        return "TLS error";
    char buffer[256];
    ERR_error_string_n(code, buffer, sizeof(buffer));
    return buffer;
}

} // namespace

bool TlsStream::available() { return true; }

TlsStream::TlsStream() = default;

TlsStream::~TlsStream() { close(); }

void TlsStream::close()
{
    if (m_ssl) {
        SSL_shutdown(static_cast<SSL*>(m_ssl));
        SSL_free(static_cast<SSL*>(m_ssl));
        m_ssl = nullptr;
    }
    if (m_ctx) {
        SSL_CTX_free(static_cast<SSL_CTX*>(m_ctx));
        m_ctx = nullptr;
    }
    if (m_fd >= 0) {
        // A socket, not a file descriptor: Windows closes it with closesocket()
        // and has no ::close at all, which is also why the unqualified name
        // resolved to TlsStream::close and MSVC reported "does not take 1
        // argument". Same idiom as socket_abstraction.hpp.
#if AETHERIS_PLATFORM_WINDOWS
        ::closesocket(m_fd);
#else
        ::close(m_fd);
#endif
        m_fd = -1;
    }
}

namespace {

// Looks for a CA bundle beside the executable. A shipped bundle is the only
// approach that behaves the same on every machine: OpenSSL's default paths are
// empty on Windows, and the system store varies by build.
std::string bundled_ca_file()
{
    char path[4096] = { 0 };
#if defined(_WIN32)
    DWORD length = GetModuleFileNameA(nullptr, path, sizeof(path));
    if (length == 0 || length >= sizeof(path))
        return {};
#else
    ssize_t length = ::readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (length <= 0)
        return {};
    path[length] = '\0';
#endif
    std::string executable(path);
    auto slash = executable.find_last_of("/\\");
    if (slash == std::string::npos)
        return {};
    std::string candidate = executable.substr(0, slash + 1) + "cacert.pem";
    if (std::FILE* file = std::fopen(candidate.c_str(), "rb")) {
        std::fclose(file);
        return candidate;
    }
    return {};
}

} // namespace

bool TlsStream::connect(std::string const& host, unsigned short port, int timeout_ms, std::string const& ca_file)
{
    close();
    Socket socket;
    if (socket.connect(host, port, timeout_ms) != SocketError::None) {
        m_error = "could not connect to " + host;
        return false;
    }
    // The socket keeps its descriptor; connect_over() works on a duplicate of it.
    return connect_over(static_cast<int>(socket.native_handle()), host, ca_file);
}

// Performs the handshake over a descriptor that is already connected - which is what a proxy
// tunnel is: the TCP connection goes to the proxy, the proxy answers CONNECT, and the TLS
// session that follows belongs to the origin host, not to the proxy. Takes ownership of `fd`.
//
// The shape is upstream's: LibHTTP establishes the tunnel first and then starts TLS inside it,
// so the origin hostname is what is verified (LibHTTP/Proxy.cpp, Proxy::resolves_hostnames).
bool TlsStream::connect_over(int fd, std::string const& host, std::string const& ca_file)
{
    close();
#if defined(_WIN32)
    m_fd = ::_dup(fd);
#else
    m_fd = ::dup(fd);
#endif
    if (m_fd < 0) {
        m_error = "could not duplicate the connected descriptor";
        return false;
    }
    OPENSSL_init_ssl(0, nullptr);
    ERR_clear_error();

    auto* ctx = SSL_CTX_new(TLS_client_method());
    if (!ctx) {
        m_error = "failed to create TLS context: " + last_openssl_error();
        return false;
    }
    m_ctx = ctx;
    SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);
    SSL_CTX_set_mode(ctx, SSL_MODE_AUTO_RETRY);

    if (ca_file.empty()) {
        // A bundle shipped beside the executable wins: it is the same trust set
        // on every machine. The system store is the fallback.
        auto bundled = bundled_ca_file();
        if (!bundled.empty() && SSL_CTX_load_verify_locations(ctx, bundled.c_str(), nullptr) == 1) {
            // loaded from the shipped bundle
        } else {
        bool have_roots = SSL_CTX_set_default_verify_paths(ctx) == 1;
#if defined(_WIN32)
        have_roots = load_windows_root_store(SSL_CTX_get_cert_store(ctx)) > 0 || have_roots;
#endif
        if (!have_roots) {
            m_error = "failed to load the system trust store";
            close();
            return false;
        }
        }
    } else if (SSL_CTX_load_verify_locations(ctx, ca_file.c_str(), nullptr) != 1) {
        m_error = "failed to load CA file: " + last_openssl_error();
        close();
        return false;
    }
    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, nullptr);

    auto* ssl = SSL_new(ctx);
    if (!ssl) {
        m_error = "failed to create TLS session";
        close();
        return false;
    }
    m_ssl = ssl;
    SSL_set_fd(ssl, m_fd);
    SSL_set_tlsext_host_name(ssl, host.c_str());
    SSL_set1_host(ssl, host.c_str());

    if (SSL_connect(ssl) != 1) {
        m_error = "TLS handshake failed: " + last_openssl_error();
        close();
        return false;
    }
    long verify = SSL_get_verify_result(ssl);
    if (verify != X509_V_OK) {
        m_error = std::string("certificate verification failed: ") + X509_verify_cert_error_string(verify);
        close();
        return false;
    }
    return true;
}

bool TlsStream::write(std::string_view data)
{
    if (!m_ssl) {
        m_error = "not connected";
        return false;
    }
    std::size_t written = 0;
    while (written < data.size()) {
        int result = SSL_write(static_cast<SSL*>(m_ssl), data.data() + written, static_cast<int>(data.size() - written));
        if (result <= 0) {
            m_error = "TLS write failed: " + last_openssl_error();
            return false;
        }
        written += static_cast<std::size_t>(result);
    }
    return true;
}

bool TlsStream::read(char* buffer, std::size_t capacity, std::size_t& bytes_read)
{
    bytes_read = 0;
    if (!m_ssl) {
        m_error = "not connected";
        return false;
    }
    int result = SSL_read(static_cast<SSL*>(m_ssl), buffer, static_cast<int>(capacity));
    if (result < 0) {
        m_error = "TLS read failed: " + last_openssl_error();
        return false;
    }
    bytes_read = static_cast<std::size_t>(result);
    return true;
}

#else // !AETHERIS_HAS_TLS

bool TlsStream::available() { return false; }

TlsStream::TlsStream() = default;
TlsStream::~TlsStream() = default;
void TlsStream::close() {}

bool TlsStream::connect(std::string const&, unsigned short, int, std::string const&)
{
    m_error = "TLS support is not built in";
    return false;
}

bool TlsStream::connect_over(int, std::string const&, std::string const&)
{
    m_error = "TLS support is not built in";
    return false;
}

bool TlsStream::write(std::string_view)
{
    m_error = "TLS support is not built in";
    return false;
}

bool TlsStream::read(char*, std::size_t, std::size_t& bytes_read)
{
    bytes_read = 0;
    m_error = "TLS support is not built in";
    return false;
}

#endif

} // namespace aetheris::network
