#ifndef MOCK_OPENSSL_AUTH_IMPLEMENTATION_H
#define MOCK_OPENSSL_AUTH_IMPLEMENTATION_H

#include <mock_instance.h>
#include <mock_trace.h>

#ifndef MOCK_OPENSSL_AUTH_ONE_FUNCTION
    #error "Select one function before including the implementation"
#endif

#define MOCK_OPENSSL_AUTH_BODY_VALUE(result, name, arguments) \
    const testfw::MockTrace trace = testfw::MockTraceFunction(#name).withCaller arguments; \
    result mock_ret; \
    if (auto mock_call = TESTFW_MOCK_ACQUIRE(_mock_openssl); mock_call) \
    { \
        mock_ret = mock_call->name arguments; \
    } \
    else \
    { \
        mock_ret = delegate_real_##name arguments; \
    } \
    trace.finish(mock_ret); \
    return mock_ret;

#define MOCK_OPENSSL_AUTH_BODY_VOID(result, name, arguments) \
    const testfw::MockTrace trace = testfw::MockTraceFunction(#name).withCaller arguments; \
    if (auto mock_call = TESTFW_MOCK_ACQUIRE(_mock_openssl); mock_call) \
    { \
        mock_call->name arguments; \
    } \
    else \
    { \
        delegate_real_##name arguments; \
    } \
    trace.finish();

#define MOCK_OPENSSL_AUTH_API(library, result, name, parameters, arguments, types, matchers, real_parameters, \
                              real_arguments, kind) \
    result delegate_real_##name parameters \
    { \
        (void)file; \
        (void)line; \
        (void)func; \
        static auto real_fn = \
            reinterpret_cast<decltype(&name)>(testing::resolveSharedSymbolOrExit(kLib##library##Name, #name)); \
        return real_fn real_arguments; \
    } \
    result mock_##name parameters \
    { \
        MOCK_OPENSSL_AUTH_BODY_##kind(result, name, arguments) \
    }

#include <mock_openssl_auth_api_table.h>

#undef MOCK_OPENSSL_AUTH_API
#undef MOCK_OPENSSL_AUTH_BODY_VOID
#undef MOCK_OPENSSL_AUTH_BODY_VALUE

#endif // MOCK_OPENSSL_AUTH_IMPLEMENTATION_H
