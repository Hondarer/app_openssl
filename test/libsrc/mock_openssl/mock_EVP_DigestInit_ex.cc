#include <test_com.h>
#include <mock_instance.h>
#include <mock_trace.h>
#include <sharedLibrary.h>
#include <mock_openssl.h>

using namespace testing;

int delegate_real_EVP_DigestInit_ex(const char *file, const int line, const char *func, EVP_MD_CTX *ctx,
                                    const EVP_MD *type, ENGINE *impl)
{
    // avoid -Wunused-parameter
    (void)file;
    (void)line;
    (void)func;

    static auto real_fn =
        reinterpret_cast<decltype(&EVP_DigestInit_ex)>(resolveSharedSymbolOrExit(kLibCryptoName, "EVP_DigestInit_ex"));

    return real_fn(ctx, type, impl);
}

int mock_EVP_DigestInit_ex(const char *file, const int line, const char *func, EVP_MD_CTX *ctx, const EVP_MD *type,
                           ENGINE *impl)
{
    const testfw::MockTrace trace =
        testfw::MockTraceFunction("EVP_DigestInit_ex").withCaller(file, line, func, ctx, type, impl);
    int mock_ret;

    if (auto mock_call = TESTFW_MOCK_ACQUIRE(_mock_openssl); mock_call)
    {
        mock_ret = mock_call->EVP_DigestInit_ex(file, line, func, ctx, type, impl);
    }
    else
    {
        mock_ret = delegate_real_EVP_DigestInit_ex(file, line, func, ctx, type, impl);
    }

    trace.finish(mock_ret);

    return mock_ret;
}
