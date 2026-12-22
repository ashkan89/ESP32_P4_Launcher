/* mbedtls_sha256_*: a public header up to mbedTLS 3 (IDF 5), a private one in mbedTLS 4 (IDF 6) */
#pragma once
#if __has_include("mbedtls/sha256.h")
#include "mbedtls/sha256.h"
#else
#define MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#include "mbedtls/private/sha256.h"
#endif
