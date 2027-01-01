#include <test_com.h>
#include <mock_instance.h>
#include <mock_trace.h>
#include <sharedLibrary.h>
#include <mock_openssl.h>

using namespace testing;

const EVP_CIPHER *delegate_real_EVP_aes_256_gcm(const char *file, const int line, const char *func)
{
    // avoid -Wunused-parameter
    (void)file;
    (void)line;
    (void)func;

    static auto real_fn =
        reinterpret_cast<decltype(&EVP_aes_256_gcm)>(resolveSharedSymbolOrExit(kLibCryptoName, "EVP_aes_256_gcm"));

    return real_fn();
}

const EVP_CIPHER *mock_EVP_aes_256_gcm(const char *file, const int line, const char *func)
{
    const testfw::MockTrace trace = testfw::MockTraceFunction("EVP_aes_256_gcm").withCaller(file, line, func);
    const EVP_CIPHER *mock_ret;

    if (auto mock_call = TESTFW_MOCK_ACQUIRE(_mock_openssl); mock_call)
    {
        mock_ret = mock_call->EVP_aes_256_gcm(file, line, func);
    }
    else
    {
        mock_ret = delegate_real_EVP_aes_256_gcm(file, line, func);
    }

    trace.finish(mock_ret);

    return mock_ret;
}
