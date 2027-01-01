#include <test_com.h>
#include <mock_instance.h>
#include <mock_trace.h>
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
    const testfw::MockTrace trace = testfw::MockTraceFunction("RAND_bytes").withCaller(file, line, func, buf, num);
    int mock_ret;

    if (auto mock_call = TESTFW_MOCK_ACQUIRE(_mock_openssl); mock_call)
    {
        mock_ret = mock_call->RAND_bytes(file, line, func, buf, num);
    }
    else
    {
        mock_ret = delegate_real_RAND_bytes(file, line, func, buf, num);
    }

    trace.finish(mock_ret);

    return mock_ret;
}
