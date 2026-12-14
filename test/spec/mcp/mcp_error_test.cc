#include <sourcemeta/core/http.h>
#include <sourcemeta/core/json.h>
#include <sourcemeta/core/jsonrpc.h>
#include <sourcemeta/core/mcp.h>
#include <sourcemeta/core/test.h>

#include "mcp_helpers.h"

#include <array>     // std::array
#include <cstdint>   // std::int64_t
#include <limits>    // std::numeric_limits
#include <optional>  // std::optional, std::nullopt
#include <stdexcept> // std::invalid_argument
#include <string>    // std::string
#include <utility>   // std::move

TEST(code_resource_not_found) {
  EXPECT_EQ(sourcemeta::core::MCP_CODE_RESOURCE_NOT_FOUND,
            static_cast<std::int64_t>(-32002));
}

TEST(code_url_elicitation_required) {
  EXPECT_EQ(sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
            static_cast<std::int64_t>(-32042));
}

TEST(code_header_mismatch) {
  EXPECT_EQ(sourcemeta::core::MCP_CODE_HEADER_MISMATCH,
            static_cast<std::int64_t>(-32020));
}

TEST(code_missing_required_client_capability) {
  EXPECT_EQ(sourcemeta::core::MCP_CODE_MISSING_REQUIRED_CLIENT_CAPABILITY,
            static_cast<std::int64_t>(-32021));
}

TEST(code_unsupported_protocol_version) {
  EXPECT_EQ(sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
            static_cast<std::int64_t>(-32022));
}

TEST(make_error_with_integer_identifier) {
  const sourcemeta::core::JSON identifier{42};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 42,
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

TEST(make_error_preserves_integral_real_identifier_2025_03_26) {
  const sourcemeta::core::JSON identifier{42.0};
  const auto error{sourcemeta::core::mcp_make_error(
      sourcemeta::core::MCPProtocolVersion::V_2025_03_26, &identifier,
      sourcemeta::core::JSONRPC_CODE_INVALID_PARAMS, "Invalid params")};
  EXPECT_EQ(error, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 42.0,
    "error": { "code": -32602, "message": "Invalid params" }
  })JSON"));
  EXPECT_TRUE(error.at("id").is_real());
}

TEST(make_error_preserves_integral_real_identifier_2025_06_18) {
  const sourcemeta::core::JSON identifier{42.0};
  const auto error{sourcemeta::core::mcp_make_error(
      sourcemeta::core::MCPProtocolVersion::V_2025_06_18, &identifier,
      sourcemeta::core::JSONRPC_CODE_INVALID_PARAMS, "Invalid params")};
  EXPECT_EQ(error, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 42.0,
    "error": { "code": -32602, "message": "Invalid params" }
  })JSON"));
  EXPECT_TRUE(error.at("id").is_real());
}

TEST(make_error_preserves_integral_real_identifier_2025_11_25) {
  const sourcemeta::core::JSON identifier{42.0};
  const auto error{sourcemeta::core::mcp_make_error(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
      sourcemeta::core::JSONRPC_CODE_INVALID_PARAMS, "Invalid params")};
  EXPECT_EQ(error, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 42.0,
    "error": { "code": -32602, "message": "Invalid params" }
  })JSON"));
  EXPECT_TRUE(error.at("id").is_real());
}

TEST(make_error_preserves_integral_real_identifier_2026_07_28) {
  const sourcemeta::core::JSON identifier{42.0};
  const auto error{sourcemeta::core::mcp_make_error(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
      sourcemeta::core::JSONRPC_CODE_INVALID_PARAMS, "Invalid params")};
  EXPECT_EQ(error, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 42.0,
    "error": { "code": -32602, "message": "Invalid params" }
  })JSON"));
  EXPECT_TRUE(error.at("id").is_real());
}

TEST(make_error_with_string_identifier) {
  const sourcemeta::core::JSON identifier{"abc"};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": "abc",
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

TEST(make_error_with_data) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::JSONRPC_CODE_INTERNAL, "Internal error",
          sourcemeta::core::parse_json(R"JSON({ "detail": "boom" })JSON")),
      sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32603,
      "message": "Internal error",
      "data": { "detail": "boom" }
    }
  })JSON"));
}

// The 2025-03-26 and 2025-06-18 error schemas have no way to express an
// unreadable identifier, so a request response must carry a readable one
// https://modelcontextprotocol.io/specification/2025-06-18/schema#jsonrpcerror
TEST(make_error_rejects_unreadable_identifier_2025_03_26) {
  const sourcemeta::core::JSON identifier{true};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26, &identifier,
          sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST, "Invalid Request"),
      "This MCP revision requires a readable error identifier");
}

TEST(make_error_rejects_unreadable_identifier_2025_06_18) {
  const sourcemeta::core::JSON identifier{true};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_06_18, &identifier,
          sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST, "Invalid Request"),
      "This MCP revision requires a readable error identifier");
}

TEST(make_error_rejects_absent_identifier_2025_03_26) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26, nullptr,
          sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST, "Invalid Request"),
      "This MCP revision requires a readable error identifier");
}

TEST(make_error_rejects_absent_identifier_2025_06_18) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_06_18, nullptr,
          sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST, "Invalid Request"),
      "This MCP revision requires a readable error identifier");
}

TEST(make_error_transport_keeps_null_identifier_2025_03_26) {
  const sourcemeta::core::JSON identifier{true};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, &identifier,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request", std::nullopt,
                sourcemeta::core::MCPErrorContext::Transport),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": null,
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

TEST(make_error_transport_keeps_null_identifier_2025_06_18) {
  const sourcemeta::core::JSON identifier{true};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18, &identifier,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request", std::nullopt,
                sourcemeta::core::MCPErrorContext::Transport),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": null,
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

TEST(make_error_transport_omits_absent_identifier_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, nullptr,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request", std::nullopt,
                sourcemeta::core::MCPErrorContext::Transport),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

TEST(make_error_transport_omits_absent_identifier_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18, nullptr,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request", std::nullopt,
                sourcemeta::core::MCPErrorContext::Transport),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

// From 2025-11-25 onwards the identifier is optional on an error response, so
// an unreadable one is omitted rather than reported as null
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#error-responses
TEST(make_error_omits_unreadable_identifier_2025_11_25) {
  const sourcemeta::core::JSON identifier{true};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

TEST(make_error_omits_unreadable_identifier_2026_07_28) {
  const sourcemeta::core::JSON identifier{true};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

TEST(make_error_omits_absent_identifier_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, nullptr,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

TEST(make_error_omits_absent_identifier_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, nullptr,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

// A request identifier is a string or a number that is not fractional
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#requests
TEST(make_error_omits_fractional_identifier_2026_07_28) {
  const sourcemeta::core::JSON identifier{1.5};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

TEST(make_error_omits_object_identifier_2026_07_28) {
  const auto identifier{sourcemeta::core::parse_json(R"JSON({})JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

TEST(make_error_omits_array_identifier_2026_07_28) {
  const auto identifier{sourcemeta::core::parse_json(R"JSON([])JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

TEST(make_error_omits_null_identifier_2026_07_28) {
  const sourcemeta::core::JSON identifier{nullptr};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

// 2026-07-28 retires -32002 in favour of -32602
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#error-codes
TEST(make_error_rejects_resource_not_found_on_2026_07_28) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_RESOURCE_NOT_FOUND, "Resource not found"),
      "Retired MCP error code");
}

// -32042 was defined by 2025-11-25 only
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#error-codes
TEST(make_error_rejects_url_elicitation_required_on_2026_07_28) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_error(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         &identifier,
                         sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
                         "URL elicitation required"),
                     "Retired MCP error code");
}

TEST(make_error_accepts_resource_not_found_on_2025_11_25) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
                sourcemeta::core::MCP_CODE_RESOURCE_NOT_FOUND,
                "Resource not found"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32002, "message": "Resource not found" }
  })JSON"));
}

// Codes from -32020 to -32099 belong to the specification, and an
// implementation must not emit one the specification does not define
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#error-codes
TEST(make_error_rejects_undefined_reserved_code_lower_bound) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_error(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         &identifier, -32099, "Undefined"),
                     "Undefined reserved MCP error code");
}

TEST(make_error_rejects_undefined_reserved_code_upper_bound) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_error(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         &identifier, -32023, "Undefined"),
                     "Undefined reserved MCP error code");
}

TEST(make_error_rejects_undefined_reserved_code_midrange) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_error(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         &identifier, -32050, "Undefined"),
                     "Undefined reserved MCP error code");
}

TEST(make_error_accepts_code_below_the_reserved_range) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                -32100, "Application"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32100, "message": "Application" }
  })JSON"));
}

// The -32000 to -32019 sub-range predates the allocation policy, so it stays
// usable even though new code should avoid it
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#error-codes
TEST(make_error_accepts_code_in_the_legacy_sub_range) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                -32019, "Legacy"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32019, "message": "Legacy" }
  })JSON"));
}

TEST(make_error_accepts_parse_error_code) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::JSONRPC_CODE_PARSE, "Parse error"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32700, "message": "Parse error" }
  })JSON"));
}

TEST(make_error_accepts_method_not_found_code) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::JSONRPC_CODE_METHOD_NOT_FOUND,
                "Method not found"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32601, "message": "Method not found" }
  })JSON"));
}

TEST(make_error_accepts_invalid_params_code) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::JSONRPC_CODE_INVALID_PARAMS,
                "Invalid params"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32602, "message": "Invalid params" }
  })JSON"));
}

TEST(make_error_accepts_internal_error_code) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::JSONRPC_CODE_INTERNAL, "Internal error"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32603, "message": "Internal error" }
  })JSON"));
}

TEST(make_error_accepts_application_code) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                1, "Application"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": 1, "message": "Application" }
  })JSON"));
}

// The reserved sub-range policy was introduced by 2026-07-28, so earlier
// revisions keep whatever their implementations allocated
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#error-codes
TEST(make_error_accepts_undefined_reserved_code_on_2025_11_25) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
                -32050, "Legacy"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32050, "message": "Legacy" }
  })JSON"));
}

TEST(make_error_accepts_undefined_reserved_code_on_2025_06_18) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18, &identifier,
                -32050, "Legacy"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32050, "message": "Legacy" }
  })JSON"));
}

TEST(make_error_accepts_undefined_reserved_code_on_2025_03_26) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, &identifier,
                -32050, "Legacy"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32050, "message": "Legacy" }
  })JSON"));
}

// An unsupported-version error reports what was asked for and what the server
// supports
// https://modelcontextprotocol.io/specification/2026-07-28/schema#unsupportedprotocolversionerror
TEST(make_error_unsupported_protocol_version_requires_data) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
          "Unsupported protocol version"),
      "Protocol version error requires data");
}

TEST(make_error_unsupported_protocol_version_rejects_null_data) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
          "Unsupported protocol version",
          sourcemeta::core::parse_json(R"JSON(null)JSON")),
      "Protocol version error requires data");
}

TEST(make_error_unsupported_protocol_version_rejects_boolean_data) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
          "Unsupported protocol version",
          sourcemeta::core::parse_json(R"JSON(false)JSON")),
      "Protocol version error requires data");
}

TEST(make_error_unsupported_protocol_version_rejects_array_data) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
          "Unsupported protocol version",
          sourcemeta::core::parse_json(R"JSON([])JSON")),
      "Protocol version error requires data");
}

TEST(make_error_unsupported_protocol_version_rejects_empty_data) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
          "Unsupported protocol version",
          sourcemeta::core::parse_json(R"JSON({})JSON")),
      "Invalid protocol version error data");
}

TEST(make_error_unsupported_protocol_version_rejects_non_string_requested) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
          "Unsupported protocol version",
          sourcemeta::core::parse_json(
              R"JSON({ "requested": false, "supported": [] })JSON")),
      "Invalid protocol version error data");
}

TEST(make_error_unsupported_protocol_version_rejects_non_array_supported) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
          "Unsupported protocol version",
          sourcemeta::core::parse_json(
              R"JSON({ "requested": "x", "supported": false })JSON")),
      "Invalid protocol version error data");
}

TEST(make_error_unsupported_protocol_version_rejects_non_string_supported) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
          "Unsupported protocol version",
          sourcemeta::core::parse_json(
              R"JSON({ "requested": "x", "supported": [ 1 ] })JSON")),
      "Supported protocol versions must be strings");
}

// The advertised list is what a client picks its next attempt from, so the
// chokepoint holds it to the same rule as the builders that advertise it
// https://modelcontextprotocol.io/specification/2026-07-28/basic/versioning
TEST(make_error_unsupported_protocol_version_rejects_an_unmodelled_supported) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
          "Unsupported protocol version",
          sourcemeta::core::parse_json(
              R"JSON({
    "requested": "x",
    "supported": [
      "1999-01-01"
    ]
  })JSON")),
      "Unknown server-supported MCP version");
}

TEST(make_error_unsupported_protocol_version_with_data) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
          "Unsupported protocol version",
          sourcemeta::core::parse_json(
              R"JSON({ "requested": "1999-01-01", "supported": [] })JSON")),
      sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32022,
      "message": "Unsupported protocol version",
      "data": { "requested": "1999-01-01", "supported": [] }
    }
  })JSON"));
}

// A missing-capability error lists the capabilities the server needed
// https://modelcontextprotocol.io/specification/2026-07-28/schema#missingrequiredclientcapabilityerror
TEST(make_error_missing_capability_requires_data) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_MISSING_REQUIRED_CLIENT_CAPABILITY,
          "Missing required client capability"),
      "Capability error requires data");
}

TEST(make_error_missing_capability_rejects_null_data) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_MISSING_REQUIRED_CLIENT_CAPABILITY,
          "Missing required client capability",
          sourcemeta::core::parse_json(R"JSON(null)JSON")),
      "Capability error requires data");
}

TEST(make_error_missing_capability_rejects_array_data) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_MISSING_REQUIRED_CLIENT_CAPABILITY,
          "Missing required client capability",
          sourcemeta::core::parse_json(R"JSON([])JSON")),
      "Capability error requires data");
}

TEST(make_error_missing_capability_rejects_data_without_capabilities) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_MISSING_REQUIRED_CLIENT_CAPABILITY,
          "Missing required client capability",
          sourcemeta::core::parse_json(R"JSON({})JSON")),
      "Invalid required client capabilities");
}

TEST(make_error_missing_capability_rejects_non_object_capabilities) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_MISSING_REQUIRED_CLIENT_CAPABILITY,
          "Missing required client capability",
          sourcemeta::core::parse_json(
              R"JSON({ "requiredCapabilities": false })JSON")),
      "Invalid required client capabilities");
}

TEST(make_error_missing_capability_rejects_malformed_capability) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_MISSING_REQUIRED_CLIENT_CAPABILITY,
          "Missing required client capability",
          sourcemeta::core::parse_json(
              R"JSON({ "requiredCapabilities": { "roots": false } })JSON")),
      "Invalid required client capabilities");
}

TEST(make_error_missing_capability_rejects_malformed_extension_key) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_MISSING_REQUIRED_CLIENT_CAPABILITY,
          "Missing required client capability",
          sourcemeta::core::parse_json(
              R"JSON({
                "requiredCapabilities": { "extensions": { "invalid key": {} } }
              })JSON")),
      "Invalid required client capabilities");
}

TEST(make_error_missing_capability_with_data) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::MCP_CODE_MISSING_REQUIRED_CLIENT_CAPABILITY,
                "Missing required client capability",
                sourcemeta::core::parse_json(
                    R"JSON({
                      "requiredCapabilities": { "roots": {} }
                    })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32021,
      "message": "Missing required client capability",
      "data": { "requiredCapabilities": { "roots": {} } }
    }
  })JSON"));
}

TEST(make_error_header_mismatch_does_not_check_data_on_2026_07_28) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::MCP_CODE_HEADER_MISMATCH, "Header mismatch"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32020, "message": "Header mismatch" }
  })JSON"));
}

TEST(make_error_unsupported_protocol_version_builder) {
  const sourcemeta::core::JSON identifier{7};
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> SUPPORTED{
      {"2025-11-25", "2026-07-28"}};
  EXPECT_EQ(sourcemeta::core::mcp_make_error_unsupported_protocol_version(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                "1999-01-01", SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 7,
    "error": {
      "code": -32022,
      "message": "Unsupported protocol version",
      "data": {
        "supported": [ "2025-11-25", "2026-07-28" ],
        "requested": "1999-01-01"
      }
    }
  })JSON"));
}

TEST(make_error_unsupported_protocol_version_builder_without_identifier) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2026-07-28"}};
  EXPECT_EQ(sourcemeta::core::mcp_make_error_unsupported_protocol_version(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, nullptr,
                "1999-01-01", SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": {
      "code": -32022,
      "message": "Unsupported protocol version",
      "data": {
        "supported": [ "2026-07-28" ],
        "requested": "1999-01-01"
      }
    }
  })JSON"));
}

TEST(make_error_unsupported_protocol_version_builder_rejects_empty_supported) {
  const sourcemeta::core::JSON identifier{1};
  constexpr std::array<sourcemeta::core::JSON::StringView, 0> SUPPORTED{};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error_unsupported_protocol_version(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          "1999-01-01", SUPPORTED),
      "Supported protocol versions must not be empty");
}

TEST(make_error_unsupported_protocol_version_builder_rejects_2025_11_25) {
  const sourcemeta::core::JSON identifier{1};
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error_unsupported_protocol_version(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
          "1999-01-01", SUPPORTED),
      "This protocol error is defined for MCP 2026-07-28");
}

TEST(make_error_missing_required_capability_builder) {
  const sourcemeta::core::JSON identifier{"x"};
  EXPECT_EQ(
      sourcemeta::core::mcp_make_error_missing_required_capability(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::parse_json(R"JSON({ "elicitation": {} })JSON"),
          "Elicitation is required"),
      sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": "x",
    "error": {
      "code": -32021,
      "message": "Elicitation is required",
      "data": { "requiredCapabilities": { "elicitation": {} } }
    }
  })JSON"));
}

TEST(make_error_missing_required_capability_builder_rejects_2025_11_25) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error_missing_required_capability(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
          sourcemeta::core::parse_json(R"JSON({ "roots": {} })JSON"),
          "Roots are required"),
      "This protocol error is defined for MCP 2026-07-28");
}

TEST(make_error_missing_required_capability_builder_rejects_malformed) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error_missing_required_capability(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::parse_json(R"JSON({ "roots": false })JSON"),
          "Roots are required"),
      "Invalid required client capabilities");
}

TEST(make_error_header_mismatch_with_message) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error_header_mismatch(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                "Duplicate routing header"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32020, "message": "Duplicate routing header" }
  })JSON"));
}

TEST(make_error_header_mismatch_with_message_without_identifier) {
  EXPECT_EQ(sourcemeta::core::mcp_make_error_header_mismatch(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, nullptr,
                "Duplicate routing header"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": { "code": -32020, "message": "Duplicate routing header" }
  })JSON"));
}

TEST(make_error_header_mismatch_with_message_rejects_2025_11_25) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_error_header_mismatch(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         &identifier, "Duplicate routing header"),
                     "This protocol error is defined for MCP 2026-07-28");
}

TEST(make_error_header_mismatch_with_header_and_body_value) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error_header_mismatch(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                "Mcp-Name", "foo", "bar"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32020,
      "message": "Header mismatch",
      "data": {
        "header": "Mcp-Name",
        "headerValue": "foo",
        "bodyValue": "bar"
      }
    }
  })JSON"));
}

TEST(make_error_header_mismatch_with_header_and_body_value_rejects_2025_11_25) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_error_header_mismatch(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         &identifier, "Mcp-Name", "foo", "bar"),
                     "This protocol error is defined for MCP 2026-07-28");
}

TEST(make_error_header_mismatch_with_unexpected_header) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error_header_mismatch(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                "Mcp-Name", "foo"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32020,
      "message": "Header mismatch: unexpected header provided",
      "data": { "header": "Mcp-Name", "headerValue": "foo" }
    }
  })JSON"));
}

TEST(make_error_header_mismatch_with_unexpected_header_rejects_2025_11_25) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_error_header_mismatch(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         &identifier, "Mcp-Name", "foo"),
                     "This protocol error is defined for MCP 2026-07-28");
}

// Resource-not-found moved from its own code to invalid params in 2026-07-28
// https://modelcontextprotocol.io/specification/2026-07-28/server/resources#error-handling
TEST(make_error_resource_not_found_2026_07_28) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(
      sourcemeta::core::mcp_make_error_resource_not_found(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier),
      sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32602, "message": "Resource not found" }
  })JSON"));
}

TEST(make_error_resource_not_found_2025_11_25) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(
      sourcemeta::core::mcp_make_error_resource_not_found(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier),
      sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32002, "message": "Resource not found" }
  })JSON"));
}

TEST(make_error_resource_not_found_2025_06_18) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(
      sourcemeta::core::mcp_make_error_resource_not_found(
          sourcemeta::core::MCPProtocolVersion::V_2025_06_18, &identifier),
      sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32002, "message": "Resource not found" }
  })JSON"));
}

TEST(make_error_resource_not_found_2025_03_26) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(
      sourcemeta::core::mcp_make_error_resource_not_found(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26, &identifier),
      sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32002, "message": "Resource not found" }
  })JSON"));
}

TEST(make_error_resource_not_found_rejects_absent_identifier_2025_03_26) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error_resource_not_found(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26, nullptr),
      "This MCP revision requires a readable error identifier");
}

TEST(make_error_resource_not_found_omits_absent_identifier_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_error_resource_not_found(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, nullptr),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": { "code": -32602, "message": "Resource not found" }
  })JSON"));
}

// A method the server does not implement is a 404 in 2026-07-28, which the
// JSON-RPC error body distinguishes from a 404 served by a legacy endpoint
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/streamable-http#protocol-version-header
TEST(error_code_to_http_status_method_not_found_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_error_code_to_http_status(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSONRPC_CODE_METHOD_NOT_FOUND),
            sourcemeta::core::HTTP_STATUS_NOT_FOUND);
}

// The three earlier revisions tie a status to a transport condition, such as a
// terminated session, rather than to a JSON-RPC error, which in that era
// travels on a 200, so there is no status to report for any code
// https://modelcontextprotocol.io/specification/2025-11-25/basic/transports
TEST(error_code_to_http_status_method_not_found_2025_11_25) {
  // The revision is held in a variable that is not itself constant, as a
  // mapping handed nothing but constants is answered where it is written
  // rather than where it is defined
  sourcemeta::core::MCPProtocolVersion version{
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_FALSE(sourcemeta::core::mcp_error_code_to_http_status(
                   version, sourcemeta::core::JSONRPC_CODE_METHOD_NOT_FOUND)
                   .has_value());
}

TEST(error_code_to_http_status_method_not_found_2025_06_18) {
  EXPECT_FALSE(sourcemeta::core::mcp_error_code_to_http_status(
                   sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                   sourcemeta::core::JSONRPC_CODE_METHOD_NOT_FOUND)
                   .has_value());
}

TEST(error_code_to_http_status_method_not_found_2025_03_26) {
  EXPECT_FALSE(sourcemeta::core::mcp_error_code_to_http_status(
                   sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                   sourcemeta::core::JSONRPC_CODE_METHOD_NOT_FOUND)
                   .has_value());
}

// 2026-07-28 names a status for four codes on their own, so a parse failure, a
// malformed envelope and an internal fault leave the choice to the adapter
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/streamable-http#server-validation
TEST(error_code_to_http_status_parse_error) {
  EXPECT_FALSE(sourcemeta::core::mcp_error_code_to_http_status(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                   sourcemeta::core::JSONRPC_CODE_PARSE)
                   .has_value());
}

TEST(error_code_to_http_status_invalid_request) {
  EXPECT_FALSE(sourcemeta::core::mcp_error_code_to_http_status(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                   sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST)
                   .has_value());
}

// Invalid parameters answers a missing metadata field, which is mandated a
// 400, but also a resource that cannot be found and an argument disagreeing
// with its mirrored header, which are mandated nothing, so the code alone does
// not determine the status
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(error_code_to_http_status_invalid_params) {
  EXPECT_FALSE(sourcemeta::core::mcp_error_code_to_http_status(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                   sourcemeta::core::JSONRPC_CODE_INVALID_PARAMS)
                   .has_value());
}

TEST(error_code_to_http_status_invalid_params_2025_11_25) {
  EXPECT_FALSE(sourcemeta::core::mcp_error_code_to_http_status(
                   sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                   sourcemeta::core::JSONRPC_CODE_INVALID_PARAMS)
                   .has_value());
}

TEST(error_code_to_http_status_internal_error) {
  EXPECT_FALSE(sourcemeta::core::mcp_error_code_to_http_status(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                   sourcemeta::core::JSONRPC_CODE_INTERNAL)
                   .has_value());
}

// A header mismatch, a missing capability and an unsupported version are all
// rejections of the request as sent
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/streamable-http#server-validation
TEST(error_code_to_http_status_header_mismatch) {
  EXPECT_EQ(sourcemeta::core::mcp_error_code_to_http_status(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::MCP_CODE_HEADER_MISMATCH),
            sourcemeta::core::HTTP_STATUS_BAD_REQUEST);
}

TEST(error_code_to_http_status_missing_required_client_capability) {
  EXPECT_EQ(sourcemeta::core::mcp_error_code_to_http_status(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::MCP_CODE_MISSING_REQUIRED_CLIENT_CAPABILITY),
            sourcemeta::core::HTTP_STATUS_BAD_REQUEST);
}

TEST(error_code_to_http_status_unsupported_protocol_version) {
  EXPECT_EQ(sourcemeta::core::mcp_error_code_to_http_status(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION),
            sourcemeta::core::HTTP_STATUS_BAD_REQUEST);
}

// A resource that cannot be found is the client asking for something absent,
// so the earlier mapping reporting the server at fault was the one row that
// was wrong whichever way the convention went
TEST(error_code_to_http_status_resource_not_found) {
  EXPECT_FALSE(sourcemeta::core::mcp_error_code_to_http_status(
                   sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                   sourcemeta::core::MCP_CODE_RESOURCE_NOT_FOUND)
                   .has_value());
}

TEST(error_code_to_http_status_unmapped_code) {
  std::int64_t code{-99999};
  EXPECT_FALSE(sourcemeta::core::mcp_error_code_to_http_status(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28, code)
                   .has_value());
}

TEST(mcp_error_is_catchable_as_an_mcp_error) {
  try {
    [[maybe_unused]] const auto result{sourcemeta::core::mcp_make_resource_link(
        sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "file:///a", "a")};
    FAIL();
  } catch (const sourcemeta::core::MCPError &error) {
    EXPECT_STREQ(error.what(),
                 "Resource links require MCP 2025-06-18 or later");
  }
}

TEST(mcp_error_reports_a_contract_violation_before_the_json_module) {
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .priority = std::numeric_limits<double>::infinity()};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_serialize_resource_annotations(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26, annotations),
      "Annotation priority must be a finite number");
}

TEST(a_json_non_finite_value_is_not_an_mcp_error) {
  try {
    const sourcemeta::core::JSON value{std::numeric_limits<double>::infinity()};
    EXPECT_TRUE(value.is_real());
    FAIL();
  } catch (const sourcemeta::core::MCPError &) {
    FAIL();
  } catch (const sourcemeta::core::JSONNonFiniteError &error) {
    EXPECT_STREQ(error.what(), "JSON does not support Infinity or NaN");
  }
}

TEST(make_error_unsupported_protocol_version_rejects_missing_supported) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
          "Unsupported protocol version",
          sourcemeta::core::parse_json(R"JSON({ "requested": "x" })JSON")),
      "Invalid protocol version error data");
}

// Every revision requires an error to name its reason, so a reason whose
// bytes are not text leaves no response to build
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_error_rejects_a_message_that_is_not_text) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST, "a\xFF"),
      "An error message must be text");
}

// The error that turns a version down names the version it refused, so a
// version whose bytes are not text leaves this error with nothing to say
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#error-codes
TEST(
    make_error_unsupported_protocol_version_rejects_a_requested_version_that_is_not_text) {
  const sourcemeta::core::JSON identifier{1};
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2026-07-28"}};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error_unsupported_protocol_version(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          "a\xFF", SUPPORTED),
      "The requested protocol version must be text");
}

// An identifier reaches a response as the bytes a caller handed over, and a
// response is a message that must be text, so bytes that are not leave nothing
// readable to echo
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_error_omits_an_identifier_that_is_not_text_2026_07_28) {
  const sourcemeta::core::JSON identifier{"a\xFF"};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

TEST(make_error_omits_an_identifier_that_is_not_text_2025_11_25) {
  const sourcemeta::core::JSON identifier{"a\xFF"};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

TEST(make_error_rejects_an_identifier_that_is_not_text_2025_06_18) {
  const sourcemeta::core::JSON identifier{"a\xFF"};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_06_18, &identifier,
          sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST, "Invalid Request"),
      "This MCP revision requires a readable error identifier");
}

TEST(make_error_transport_nulls_an_identifier_that_is_not_text_2025_03_26) {
  const sourcemeta::core::JSON identifier{"a\xFF"};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, &identifier,
                sourcemeta::core::JSONRPC_CODE_INVALID_REQUEST,
                "Invalid Request", std::nullopt,
                sourcemeta::core::MCPErrorContext::Transport),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": null,
    "error": { "code": -32600, "message": "Invalid Request" }
  })JSON"));
}

// The chokepoint holds the member that names the refused version to the same
// rule as the builder that fills it in
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_error_unsupported_protocol_version_rejects_non_text_requested) {
  const sourcemeta::core::JSON identifier{1};
  auto data{sourcemeta::core::parse_json(
      R"JSON({ "supported": [ "2026-07-28" ] })JSON")};
  data.assign("requested", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
          "Unsupported protocol version", std::move(data)),
      "The requested protocol version must be text");
}

TEST(make_error_unsupported_protocol_version_rejects_missing_requested) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
          "Unsupported protocol version",
          sourcemeta::core::parse_json(
              R"JSON({ "supported": [ "2026-07-28" ] })JSON")),
      "Invalid protocol version error data");
}

TEST(make_error_header_mismatch_omits_a_header_name_that_is_not_text) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error_header_mismatch(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                "a\xFF", "foo", "bar"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32020,
      "message": "Header mismatch",
      "data": { "headerValue": "foo", "bodyValue": "bar" }
    }
  })JSON"));
}

// A control byte is text the transport carries, and a response says it in
// escaped form rather than not at all, unlike a byte that is not text
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_error_header_mismatch_keeps_bytes_a_response_can_escape) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error_header_mismatch(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                "Mcp-Name", sourcemeta::core::JSON::StringView{"a\0b", 3},
                "c\r\nd"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32020,
      "message": "Header mismatch",
      "data": {
        "header": "Mcp-Name",
        "headerValue": "a\u0000b",
        "bodyValue": "c\r\nd"
      }
    }
  })JSON"));
}

TEST(make_error_header_mismatch_omits_an_unexpected_name_that_is_not_text) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error_header_mismatch(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                "a\xFF", "foo"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32020,
      "message": "Header mismatch: unexpected header provided",
      "data": { "headerValue": "foo" }
    }
  })JSON"));
}

TEST(make_error_header_mismatch_keeps_unexpected_bytes_a_response_can_escape) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error_header_mismatch(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                "Mcp-Name", sourcemeta::core::JSON::StringView{"a\0\r\nb", 5}),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32020,
      "message": "Header mismatch: unexpected header provided",
      "data": { "header": "Mcp-Name", "headerValue": "a\u0000\r\nb" }
    }
  })JSON"));
}

// This error names its reason in the words the caller gives it, so a reason
// whose bytes are not text leaves no response to build rather than one to
// answer under another reason
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_error_header_mismatch_rejects_a_message_that_is_not_text) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_error_header_mismatch(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         &identifier, "Duplicate routing header\xFF"),
                     "An error message must be text");
}

TEST(make_error_header_mismatch_keeps_a_message_that_is_not_ascii) {
  const sourcemeta::core::JSON identifier{1};
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32020
    }
  })JSON")};
  expected.at("error").assign(
      "message", sourcemeta::core::JSON{"Cabecera duplicada: caf\xC3\xA9"});
  EXPECT_EQ(sourcemeta::core::mcp_make_error_header_mismatch(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                "Cabecera duplicada: caf\xC3\xA9"),
            expected);
}

TEST(make_error_url_elicitation_requires_data) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_error(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         &identifier,
                         sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
                         "URL elicitation required"),
                     "URL elicitation error requires data");
}

TEST(make_error_url_elicitation_rejects_non_object_data) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_error(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         &identifier,
                         sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
                         "URL elicitation required",
                         sourcemeta::core::parse_json(R"JSON([])JSON")),
                     "URL elicitation error requires data");
}

TEST(make_error_url_elicitation_requires_elicitations) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_error(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         &identifier,
                         sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
                         "URL elicitation required",
                         sourcemeta::core::parse_json(R"JSON({})JSON")),
                     "URL elicitation error requires elicitations");
}

TEST(make_error_url_elicitation_rejects_non_array_elicitations) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
          sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
          "URL elicitation required",
          sourcemeta::core::parse_json(R"JSON({ "elicitations": {} })JSON")),
      "URL elicitation error requires elicitations");
}

// The revision that defines this error marks no least number of elicitations
// on it, so a report that names none is still one a server may build
// https://modelcontextprotocol.io/specification/2025-11-25/schema
TEST(make_error_url_elicitation_accepts_an_empty_elicitation_list) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
          sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
          "URL elicitation required",
          sourcemeta::core::parse_json(R"JSON({ "elicitations": [] })JSON")),
      sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32042,
      "message": "URL elicitation required",
      "data": { "elicitations": [] }
    }
  })JSON"));
}

TEST(make_error_url_elicitation_rejects_an_elicitation_without_a_mode) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
          sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
          "URL elicitation required", sourcemeta::core::parse_json(R"JSON({
        "elicitations": [
          {
            "elicitationId": "e1",
            "message": "m",
            "url": "https://a.test/b"
          }
        ]
      })JSON")),
      "Invalid URL elicitation");
}

TEST(make_error_url_elicitation_rejects_a_non_string_elicitation_mode) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
          sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
          "URL elicitation required", sourcemeta::core::parse_json(R"JSON({
        "elicitations": [
          {
            "mode": 1,
            "elicitationId": "e1",
            "message": "m",
            "url": "https://a.test/b"
          }
        ]
      })JSON")),
      "Invalid URL elicitation");
}

TEST(make_error_url_elicitation_rejects_another_elicitation_mode) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
          sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
          "URL elicitation required", sourcemeta::core::parse_json(R"JSON({
        "elicitations": [
          {
            "mode": "form",
            "elicitationId": "e1",
            "message": "m",
            "url": "https://a.test/b"
          }
        ]
      })JSON")),
      "Invalid URL elicitation");
}

TEST(make_error_url_elicitation_rejects_an_elicitation_without_an_identifier) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
          sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
          "URL elicitation required", sourcemeta::core::parse_json(R"JSON({
        "elicitations": [
          {
            "mode": "url",
            "message": "m",
            "url": "https://a.test/b"
          }
        ]
      })JSON")),
      "Invalid URL elicitation");
}

TEST(make_error_url_elicitation_rejects_an_elicitation_without_a_message) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
          sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
          "URL elicitation required", sourcemeta::core::parse_json(R"JSON({
        "elicitations": [
          {
            "mode": "url",
            "elicitationId": "e1",
            "url": "https://a.test/b"
          }
        ]
      })JSON")),
      "Invalid URL elicitation");
}

// The user is sent out of band to this address, so a reference to resolve
// against something else names no destination
TEST(make_error_url_elicitation_rejects_a_relative_elicitation_url) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
          sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
          "URL elicitation required", sourcemeta::core::parse_json(R"JSON({
        "elicitations": [
          {
            "mode": "url",
            "elicitationId": "e1",
            "message": "m",
            "url": "auth/start"
          }
        ]
      })JSON")),
      "Invalid URL elicitation");
}

TEST(make_error_url_elicitation_rejects_a_non_string_elicitation_identifier) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
          sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
          "URL elicitation required", sourcemeta::core::parse_json(R"JSON({
        "elicitations": [
          {
            "mode": "url",
            "elicitationId": 1,
            "message": "m",
            "url": "https://a.test/b"
          }
        ]
      })JSON")),
      "Invalid URL elicitation");
}

// The revision that defines this error requires the member that names an
// elicitation, so bytes a response cannot hold leave it with nothing to name
// rather than a member to leave out
// https://modelcontextprotocol.io/specification/2025-11-25/schema
TEST(make_error_url_elicitation_rejects_an_unreadable_elicitation_identifier) {
  const sourcemeta::core::JSON identifier{1};
  auto data{sourcemeta::core::parse_json(R"JSON({
    "elicitations": [
      { "mode": "url", "message": "m", "url": "https://a.test/b" }
    ]
  })JSON")};
  data.at("elicitations")
      .at(0)
      .assign("elicitationId", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_error(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         &identifier,
                         sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
                         "URL elicitation required", std::move(data)),
                     "Invalid URL elicitation");
}

TEST(make_error_url_elicitation_rejects_an_unreadable_elicitation_message) {
  const sourcemeta::core::JSON identifier{1};
  auto data{sourcemeta::core::parse_json(R"JSON({
    "elicitations": [
      { "mode": "url", "elicitationId": "e1", "url": "https://a.test/b" }
    ]
  })JSON")};
  data.at("elicitations")
      .at(0)
      .assign("message", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_error(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         &identifier,
                         sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
                         "URL elicitation required", std::move(data)),
                     "Invalid URL elicitation");
}

TEST(make_error_url_elicitation_rejects_an_unreadable_elicitation_url) {
  const sourcemeta::core::JSON identifier{1};
  auto data{sourcemeta::core::parse_json(R"JSON({
    "elicitations": [
      { "mode": "url", "elicitationId": "e1", "message": "m" }
    ]
  })JSON")};
  data.at("elicitations")
      .at(0)
      .assign("url", sourcemeta::core::JSON{"https://a.test/a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_error(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         &identifier,
                         sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
                         "URL elicitation required", std::move(data)),
                     "Invalid URL elicitation");
}

// Every elicitation the error carries is one the client is asked to run, so
// each is held to the shape the revision names rather than the first alone
// https://modelcontextprotocol.io/specification/2025-11-25/schema#elicitrequesturlparams
TEST(make_error_url_elicitation_rejects_a_later_malformed_entry) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
          sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
          "URL elicitation required", sourcemeta::core::parse_json(R"JSON({
                  "elicitations": [
                    {
                      "mode": "url",
                      "elicitationId": "e1",
                      "message": "Sign in to continue",
                      "url": "https://example.com/auth"
                    },
                    {
                      "mode": "url",
                      "elicitationId": "e2",
                      "message": "Sign in to continue"
                    }
                  ]
                })JSON")),
      "Invalid URL elicitation");
}

// An elicitation the error carries is the parameters of a request, and this
// revision states the format of a key name for the metadata those parameters
// hold
// https://modelcontextprotocol.io/specification/2025-11-25/basic/index#_meta
TEST(make_error_url_elicitation_rejects_a_malformed_metadata_key) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
          sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
          "URL elicitation required", sourcemeta::core::parse_json(R"JSON({
        "elicitations": [
          {
            "mode": "url",
            "elicitationId": "e1",
            "message": "Sign in to continue",
            "url": "https://example.com/auth",
            "_meta": { "invalid key": true }
          }
        ]
      })JSON")),
      "Invalid URL elicitation");
}

TEST(make_error_url_elicitation_rejects_unreadable_elicitation_metadata) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
          sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
          "URL elicitation required", sourcemeta::core::parse_json(R"JSON({
        "elicitations": [
          {
            "mode": "url",
            "elicitationId": "e1",
            "message": "m",
            "url": "https://a.test/b",
            "_meta": 1
          }
        ]
      })JSON")),
      "Invalid URL elicitation");
}

// Text outside the ASCII range and a control character a response escapes are
// both values a reply can hold, so they reach the client as they arrived
// https://modelcontextprotocol.io/specification/2025-11-25/schema
TEST(make_error_url_elicitation_accepts_text_beyond_ascii) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
                sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
                "URL elicitation required",
                sourcemeta::core::parse_json(R"JSON({
                  "elicitations": [
                    {
                      "mode": "url",
                      "elicitationId": "caf\u00e9\u0001",
                      "message": "Se connecter \u00e0 caf\u00e9",
                      "url": "https://a.test/b"
                    }
                  ]
                })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32042,
      "message": "URL elicitation required",
      "data": {
        "elicitations": [
          {
            "mode": "url",
            "elicitationId": "caf\u00e9\u0001",
            "message": "Se connecter \u00e0 caf\u00e9",
            "url": "https://a.test/b"
          }
        ]
      }
    }
  })JSON"));
}

// The metadata an elicitation carries takes any value under a key of the
// caller's, so what the declared fields are held to does not reach inside one
// https://modelcontextprotocol.io/specification/2025-11-25/schema#elicitrequesturlparams
TEST(make_error_keeps_elicitation_metadata_a_message_could_not_carry) {
  const sourcemeta::core::JSON identifier{1};
  auto data{sourcemeta::core::parse_json(R"JSON({
    "elicitations": [
      {
        "mode": "url",
        "elicitationId": "e1",
        "message": "Sign in to continue",
        "url": "https://example.com/auth",
        "_meta": { "example.com/trace": {} }
      }
    ]
  })JSON")};
  data.at("elicitations")
      .at(0)
      .at("_meta")
      .at("example.com/trace")
      .assign("note", sourcemeta::core::JSON{"a\xFF"});
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32042,
      "message": "URL elicitation required",
      "data": {
        "elicitations": [
          {
            "mode": "url",
            "elicitationId": "e1",
            "message": "Sign in to continue",
            "url": "https://example.com/auth",
            "_meta": { "example.com/trace": {} }
          }
        ]
      }
    }
  })JSON")};
  expected.at("error")
      .at("data")
      .at("elicitations")
      .at(0)
      .at("_meta")
      .at("example.com/trace")
      .assign("note", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
                sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
                "URL elicitation required", std::move(data)),
            expected);
}

// No earlier revision defines this error, so what it carries is left to
// whoever emits it
TEST(make_error_accepts_url_elicitation_required_without_data_on_2025_06_18) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18, &identifier,
                sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
                "URL elicitation required"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32042, "message": "URL elicitation required" }
  })JSON"));
}

// The revision that defines this error requires the elicitations its data
// carries, each of them a request the client is asked to run in a browser
// https://modelcontextprotocol.io/specification/2025-11-25/schema
TEST(make_error_accepts_url_elicitation_required_on_2025_11_25) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier,
                sourcemeta::core::MCP_CODE_URL_ELICITATION_REQUIRED,
                "URL elicitation required",
                sourcemeta::core::parse_json(R"JSON({
                  "elicitations": [
                    {
                      "mode": "url",
                      "elicitationId": "e1",
                      "message": "Sign in to continue",
                      "url": "https://example.com/auth"
                    }
                  ]
                })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32042,
      "message": "URL elicitation required",
      "data": {
        "elicitations": [
          {
            "mode": "url",
            "elicitationId": "e1",
            "message": "Sign in to continue",
            "url": "https://example.com/auth"
          }
        ]
      }
    }
  })JSON"));
}

// What a caller attaches to an error is the caller's to shape, so the general
// builder forwards it as it arrives even where its members share the names a
// specialized builder reads
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#error-responses
TEST(make_error_keeps_opaque_data_under_a_header_mismatch_code) {
  const sourcemeta::core::JSON identifier{1};
  auto data{sourcemeta::core::JSON::make_object()};
  data.assign("header", sourcemeta::core::JSON{"a\xFF"});
  data.assign("headerValue", sourcemeta::core::JSON{"a\xFF"});
  data.assign("bodyValue", sourcemeta::core::JSON{"a\xFF"});
  data.assign("nested", sourcemeta::core::JSON{data});
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32020, "message": "Header mismatch" }
  })JSON")};
  expected.at("error").assign("data", sourcemeta::core::JSON{data});
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::MCP_CODE_HEADER_MISMATCH, "Header mismatch",
                data),
            expected);
}

TEST(make_error_keeps_opaque_members_beside_a_required_capability) {
  const sourcemeta::core::JSON identifier{1};
  auto data{sourcemeta::core::parse_json(R"JSON({
    "requiredCapabilities": {},
    "example.com/note": ""
  })JSON")};
  data.assign("example.com/note", sourcemeta::core::JSON{"a\xFF"});
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32021,
      "message": "Missing required client capability",
      "data": {
        "requiredCapabilities": {},
        "example.com/note": ""
      }
    }
  })JSON")};
  expected.at("error").at("data").assign("example.com/note",
                                         sourcemeta::core::JSON{"a\xFF"});
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                sourcemeta::core::MCP_CODE_MISSING_REQUIRED_CLIENT_CAPABILITY,
                "Missing required client capability", std::move(data)),
            expected);
}

// The members a revision names in an error's data are the ones held to it, so
// a member standing beside them under a key of the caller's own goes out as it
// came, whatever it holds
// https://modelcontextprotocol.io/specification/2026-07-28/schema#unsupportedprotocolversionerror
TEST(make_error_keeps_opaque_members_beside_the_ones_it_models) {
  const sourcemeta::core::JSON identifier{1};
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  auto data{sourcemeta::core::parse_json(R"JSON({
    "supported": [ "2026-07-28" ],
    "requested": "1999-01-01",
    "example.com/list": [],
    "example.com/object": {}
  })JSON")};
  data.assign("example.com/text", sourcemeta::core::JSON{"a\xFF"});
  data.at("example.com/list").push_back(sourcemeta::core::JSON{"b\xFF"});
  data.at("example.com/object")
      .assign("inner", sourcemeta::core::JSON{"c\xFF"});
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32022,
      "message": "Unsupported protocol version",
      "data": {
        "supported": [ "2026-07-28" ],
        "requested": "1999-01-01",
        "example.com/list": [],
        "example.com/object": {}
      }
    }
  })JSON")};
  auto &carried{expected.at("error").at("data")};
  carried.assign("example.com/text", sourcemeta::core::JSON{"a\xFF"});
  carried.at("example.com/list").push_back(sourcemeta::core::JSON{"b\xFF"});
  carried.at("example.com/object")
      .assign("inner", sourcemeta::core::JSON{"c\xFF"});
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                version, &identifier,
                sourcemeta::core::MCP_CODE_UNSUPPORTED_PROTOCOL_VERSION,
                "Unsupported protocol version", std::move(data)),
            expected);
}

// The revision says of this member only that "The value of this member is
// defined by the sender", and names it no type, so what the sender put there
// goes out as it arrived however its bytes spell, unlike the message beside
// it, which every revision asks to be a string
// https://modelcontextprotocol.io/specification/2026-07-28/schema#error
TEST(make_error_keeps_sender_defined_data_that_is_not_an_object) {
  const sourcemeta::core::JSON identifier{1};
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32000,
      "message": "Server error"
    }
  })JSON")};
  expected.at("error").assign("data", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_EQ(sourcemeta::core::mcp_make_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                -32000, "Server error", sourcemeta::core::JSON{"a\xFF"}),
            expected);
}

TEST(make_error_missing_required_capability_builder_rejects_a_list_set) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error_missing_required_capability(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::JSON::make_array(), "Roots are required"),
      "Invalid required client capabilities");
}

// The settings this reports are the capabilities the request needed, which the
// revision states as an object, so a set of another shape is turned down by the
// reply that reports it rather than read for members it has none of
// https://modelcontextprotocol.io/specification/2026-07-28/schema#missingrequiredclientcapabilityerror
TEST(make_error_missing_required_capability_builder_rejects_a_scalar_set) {
  const sourcemeta::core::JSON identifier{1};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error_missing_required_capability(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::JSON{nullptr}, "Roots are required"),
      "Invalid required client capabilities");
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error_missing_required_capability(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::JSON{false}, "Roots are required"),
      "Invalid required client capabilities");
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error_missing_required_capability(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::JSON{5}, "Roots are required"),
      "Invalid required client capabilities");
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error_missing_required_capability(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          sourcemeta::core::JSON{"roots"}, "Roots are required"),
      "Invalid required client capabilities");
}

// The capabilities an error names are the caller's to describe, so a setting
// the revision does not define reaches the response as it arrived
// https://modelcontextprotocol.io/specification/2026-07-28/schema#clientcapabilities
TEST(make_error_missing_required_capability_keeps_a_setting_not_text) {
  const sourcemeta::core::JSON identifier{"x"};
  auto custom{sourcemeta::core::JSON::make_object()};
  custom.assign("setting", sourcemeta::core::JSON{"a\xFF"});
  auto sampling{sourcemeta::core::JSON::make_object()};
  sampling.assign("custom", std::move(custom));
  auto required{sourcemeta::core::JSON::make_object()};
  required.assign("sampling", std::move(sampling));
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": "x",
    "error": {
      "code": -32021,
      "message": "Sampling is required",
      "data": {}
    }
  })JSON")};
  expected.at("error").at("data").assign("requiredCapabilities",
                                         sourcemeta::core::JSON{required});
  EXPECT_EQ(sourcemeta::core::mcp_make_error_missing_required_capability(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                required, "Sampling is required"),
            expected);
}

// What an experimental capability is called is the caller's to choose, so the
// capabilities an error names reach the response under the names they arrived
// with
// https://modelcontextprotocol.io/specification/2026-07-28/schema#clientcapabilities
TEST(make_error_missing_required_capability_keeps_an_experimental_name) {
  const sourcemeta::core::JSON identifier{"x"};
  auto experimental{sourcemeta::core::JSON::make_object()};
  experimental.assign("cust\xFFom", sourcemeta::core::JSON::make_object());
  auto required{sourcemeta::core::JSON::make_object()};
  required.assign("experimental", std::move(experimental));
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": "x",
    "error": {
      "code": -32021,
      "message": "An experimental capability is required",
      "data": {}
    }
  })JSON")};
  expected.at("error").at("data").assign("requiredCapabilities",
                                         sourcemeta::core::JSON{required});
  EXPECT_EQ(sourcemeta::core::mcp_make_error_missing_required_capability(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                required, "An experimental capability is required"),
            expected);
}

// The list a client picks its next attempt from can only name revisions this
// library speaks, so one naming anything else turns the error down rather than
// going out with that entry left off it
// https://modelcontextprotocol.io/specification/2026-07-28/basic/versioning
TEST(make_error_unsupported_protocol_version_rejects_an_unknown_advertisement) {
  const sourcemeta::core::JSON identifier{1};
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> UNKNOWN{
      {"1999-01-01"}};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error_unsupported_protocol_version(
          version, &identifier, "2026-07-28", UNKNOWN),
      "Unknown server-supported MCP version");
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> MIXED{
      {"2026-07-28", "1999-01-01"}};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_error_unsupported_protocol_version(
          version, &identifier, "2026-07-28", MIXED),
      "Unknown server-supported MCP version");
}
