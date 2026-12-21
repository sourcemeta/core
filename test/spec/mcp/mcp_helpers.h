#ifndef SOURCEMETA_CORE_MCP_TEST_HELPERS_H_
#define SOURCEMETA_CORE_MCP_TEST_HELPERS_H_

#include <sourcemeta/core/mcp.h>
#include <sourcemeta/core/test.h>

// Every MCP rejection carries a distinct message, so a test names the
// rejection it expects instead of accepting any failure. Naming the module's
// own error type also asserts that a contract violation is reported as such
// rather than as a plain invalid argument
#define EXPECT_MCP_REJECTS(expression, expected_message)                       \
  EXPECT_THROW(expression, ::sourcemeta::core::MCPError, expected_message)

#endif
