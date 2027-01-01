#include <test_com.h>
#include <mock_instance.h>
#include <mock_trace.h>
#include <sharedLibrary.h>
#include <mock_openssl.h>

using namespace testing;

int delegate_real_EVP_CIPHER_CTX_ctrl(const char *file, const int line, const char *func, EVP_CIPHER_CTX *ctx, int type,
                                      int arg, void *ptr)
{
    // avoid -Wunused-parameter
    (void)file;
    (void)line;
    (void)func;

    static auto real_fn = reinterpret_cast<decltype(&EVP_CIPHER_CTX_ctrl)>(
        resolveSharedSymbolOrExit(kLibCryptoName, "EVP_CIPHER_CTX_ctrl"));

    return real_fn(ctx, type, arg, ptr);
}

int mock_EVP_CIPHER_CTX_ctrl(const char *file, const int line, const char *func, EVP_CIPHER_CTX *ctx, int type, int arg,
                             void *ptr)
{
    const testfw::MockTrace trace =
        testfw::MockTraceFunction("EVP_CIPHER_CTX_ctrl").withCaller(file, line, func, ctx, type, arg, ptr);
    int mock_ret;

    if (auto mock_call = TESTFW_MOCK_ACQUIRE(_mock_openssl); mock_call)
    {
        mock_ret = mock_call->EVP_CIPHER_CTX_ctrl(file, line, func, ctx, type, arg, ptr);
    }
    else
    {
        mock_ret = delegate_real_EVP_CIPHER_CTX_ctrl(file, line, func, ctx, type, arg, ptr);
    }

    trace.finish(mock_ret);

    return mock_ret;
}
