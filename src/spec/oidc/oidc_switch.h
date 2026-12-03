#ifndef SOURCEMETA_CORE_OIDC_SWITCH_H_
#define SOURCEMETA_CORE_OIDC_SWITCH_H_

// Clang reads an exhaustive switch as carrying an arm for the value that never
// arrives, which this fold closes there while the compilers that read case
// labels keep holding the switch to naming every one of them
#if defined(__clang__)
#define SOURCEMETA_CORE_OIDC_FIRST_CASE(value) default:
#else
#define SOURCEMETA_CORE_OIDC_FIRST_CASE(value) case value:
#endif

#endif
