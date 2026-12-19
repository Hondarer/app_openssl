#include <test_com.h>
#include <mock_instance.h>
#include <sharedLibrary.h>
#include <mock_openssl.h>

using namespace testing;

int delegate_real_RAND_bytes(const char *file, const int line, const char *func, unsigned char *buf, int num)
{
    // avoid -Wunused-parameter
    (void)file;
    (void)line;
    (void)func;

    static auto real_fn =
        reinterpret_cast<decltype(&RAND_bytes)>(resolveSharedSymbolOrExit(kLibCryptoName, "RAND_bytes"));
    return real_fn(buf, num);
}

int mock_RAND_bytes(const char *file, const int line, const char *func, unsigned char *buf, int num)
{
    int mock_ret;

    if (auto mock_call = TESTFW_MOCK_ACQUIRE(_mock_openssl); mock_call)
    {
        mock_ret = mock_call->RAND_bytes(file, line, func, buf, num);
    }
    else
    {
        mock_ret = delegate_real_RAND_bytes(file, line, func, buf, num);
    }

    if (getTraceLevel() > TRACE_NONE)
    {
        printf("  > RAND_bytes");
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
