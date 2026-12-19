#include <test_com.h>
#include <mock_instance.h>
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
    int mock_ret;

    if (auto mock_call = TESTFW_MOCK_ACQUIRE(_mock_openssl); mock_call)
    {
        mock_ret = mock_call->EVP_CIPHER_CTX_ctrl(file, line, func, ctx, type, arg, ptr);
    }
    else
    {
        mock_ret = delegate_real_EVP_CIPHER_CTX_ctrl(file, line, func, ctx, type, arg, ptr);
    }

    if (getTraceLevel() > TRACE_NONE)
    {
        printf("  > EVP_CIPHER_CTX_ctrl");
        if (getTraceLevel() >= TRACE_DETAIL)
        {
            printf(" from %s:%d\n", file, line);
        }
        else
        {
            printf("\n");
        }
    }

    return mock_ret;
}
