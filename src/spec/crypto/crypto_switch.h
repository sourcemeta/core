#ifndef SOURCEMETA_CORE_CRYPTO_SWITCH_H_
#define SOURCEMETA_CORE_CRYPTO_SWITCH_H_

// Clang reads an exhaustive switch as carrying an arm for the value that never
// arrives, which this fold closes by labelling as the default the one arm that
// leaves the switch for the answer below it, so every compiler answers a value
// no enumerator names the same way. The arm has to open its switch, since a
// macro written after another one is indented as part of that arm's body, and
// the directives have to sit outside the function, since one inside it takes a
// region nothing reaches
#if defined(__clang__)
#define SOURCEMETA_CORE_CRYPTO_LEAVING_CASE(value) default:
#else
#define SOURCEMETA_CORE_CRYPTO_LEAVING_CASE(value) case value:
#endif

#endif
