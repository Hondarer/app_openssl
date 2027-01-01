#include <test_com.h>
#include <mock_instance.h>
#include <mock_trace.h>
#include <sharedLibrary.h>
#include <mock_openssl.h>

using namespace testing;

int delegate_real_EVP_DecryptInit_ex(const char *file, const int line, const char *func, EVP_CIPHER_CTX *ctx,
                                     const EVP_CIPHER *type, ENGINE *impl, const unsigned char *key,
                                     const unsigned char *iv)
{
    // avoid -Wunused-parameter
    (void)file;
    (void)line;
    (void)func;

    static auto real_fn = reinterpret_cast<decltype(&EVP_DecryptInit_ex)>(
        resolveSharedSymbolOrExit(kLibCryptoName, "EVP_DecryptInit_ex"));

    return real_fn(ctx, type, impl, key, iv);
}

int mock_EVP_DecryptInit_ex(const char *file, const int line, const char *func, EVP_CIPHER_CTX *ctx,
                            const EVP_CIPHER *type, ENGINE *impl, const unsigned char *key, const unsigned char *iv)
{
    const testfw::MockTrace trace =
        testfw::MockTraceFunction("EVP_DecryptInit_ex").withCaller(file, line, func, ctx, type, impl, key, iv);
    int mock_ret;

    if (auto mock_call = TESTFW_MOCK_ACQUIRE(_mock_openssl); mock_call)
    {
        mock_ret = mock_call->EVP_DecryptInit_ex(file, line, func, ctx, type, impl, key, iv);
    }
    else
    {
        mock_ret = delegate_real_EVP_DecryptInit_ex(file, line, func, ctx, type, impl, key, iv);
    }

    trace.finish(mock_ret);

    return mock_ret;
}
