#include <test_com.h>
#include <mock_instance.h>
#include <mock_trace.h>
#include <sharedLibrary.h>
#include <mock_openssl.h>

using namespace testing;

void delegate_real_EVP_CIPHER_CTX_free(const char *file, const int line, const char *func, EVP_CIPHER_CTX *ctx)
{
    // avoid -Wunused-parameter
    (void)file;
    (void)line;
    (void)func;

    static auto real_fn = reinterpret_cast<decltype(&EVP_CIPHER_CTX_free)>(
        resolveSharedSymbolOrExit(kLibCryptoName, "EVP_CIPHER_CTX_free"));
    real_fn(ctx);
}

void mock_EVP_CIPHER_CTX_free(const char *file, const int line, const char *func, EVP_CIPHER_CTX *ctx)
{
    const testfw::MockTrace trace = testfw::MockTraceFunction("EVP_CIPHER_CTX_free").withCaller(file, line, func, ctx);

    if (auto mock_call = TESTFW_MOCK_ACQUIRE(_mock_openssl); mock_call)
    {
        mock_call->EVP_CIPHER_CTX_free(file, line, func, ctx);
    }
    else
    {
        delegate_real_EVP_CIPHER_CTX_free(file, line, func, ctx);
    }

    trace.finish();
}
