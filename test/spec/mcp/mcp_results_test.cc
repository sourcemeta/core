#include <sourcemeta/core/json.h>
#include <sourcemeta/core/jsonrpc.h>
#include <sourcemeta/core/mcp.h>
#include <sourcemeta/core/test.h>

#include "mcp_helpers.h"

#include <array>    // std::array
#include <cstddef>  // std::size_t
#include <cstdint>  // std::int64_t
#include <limits>   // std::numeric_limits
#include <optional> // std::optional, std::nullopt
#include <sstream>  // std::ostringstream
#include <utility>  // std::move
#include <vector>   // std::vector

TEST(make_text_block) {
  const auto block{sourcemeta::core::mcp_make_text_block("hello")};
  const auto expected{sourcemeta::core::parse_json(
      R"JSON({ "type": "text", "text": "hello" })JSON")};
  EXPECT_EQ(block, expected);
}

TEST(make_text_block_empty_string) {
  const auto block{sourcemeta::core::mcp_make_text_block("")};
  const auto expected{sourcemeta::core::parse_json(
      R"JSON({ "type": "text", "text": "" })JSON")};
  EXPECT_EQ(block, expected);
}

TEST(make_text_block_with_newlines) {
  const auto block{sourcemeta::core::mcp_make_text_block("line1\nline2")};
  const auto expected{sourcemeta::core::parse_json(
      R"JSON({ "type": "text", "text": "line1\nline2" })JSON")};
  EXPECT_EQ(block, expected);
}

TEST(make_resource_link_2025_11_25_full) {
  const auto block{sourcemeta::core::mcp_make_resource_link(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "file:///foo",
      "My File", "text/plain", "A description")};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "type": "resource_link",
    "uri": "file:///foo",
    "name": "My File",
    "description": "A description",
    "mimeType": "text/plain"
  })JSON")};
  EXPECT_EQ(block, expected);
}

TEST(make_resource_link_2025_11_25_without_description) {
  const auto block{sourcemeta::core::mcp_make_resource_link(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "file:///foo",
      "My File", "text/plain")};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "type": "resource_link",
    "uri": "file:///foo",
    "name": "My File",
    "mimeType": "text/plain"
  })JSON")};
  EXPECT_EQ(block, expected);
}

TEST(make_resource_link_2025_06_18_supports_structured) {
  const auto block{sourcemeta::core::mcp_make_resource_link(
      sourcemeta::core::MCPProtocolVersion::V_2025_06_18, "file:///foo",
      "My File", "text/plain")};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "type": "resource_link",
    "uri": "file:///foo",
    "name": "My File",
    "mimeType": "text/plain"
  })JSON")};
  EXPECT_EQ(block, expected);
}

TEST(tool_success_with_object_result) {
  const auto identifier{sourcemeta::core::JSON{1}};
  auto result{sourcemeta::core::JSON::make_object()};
  result.assign("foo", sourcemeta::core::JSON{42});
  const auto envelope{sourcemeta::core::mcp_make_tool_success(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, identifier,
      std::move(result))};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "content": [ { "type": "text", "text": "{\n  \"foo\": 42\n}" } ],
      "structuredContent": { "foo": 42 },
      "isError": false
    }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

TEST(tool_success_preserves_integral_decimal_identifier) {
  const auto identifier{sourcemeta::core::parse_json("18446744073709551617")};
  const auto envelope{sourcemeta::core::mcp_make_tool_success(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, identifier,
      sourcemeta::core::JSON::make_object())};
  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 18446744073709551617,
    "result": {
      "content": [
        {
          "type": "text",
          "text": "{}"
        }
      ],
      "structuredContent": {},
      "isError": false,
      "resultType": "complete"
    }
  })JSON"));
}

TEST(tool_success_with_array_result) {
  const auto identifier{sourcemeta::core::JSON{"abc"}};
  const auto envelope{sourcemeta::core::mcp_make_tool_success(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, identifier,
      sourcemeta::core::parse_json(R"JSON([ 1, 2, 3 ])JSON"))};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": "abc",
    "result": {
      "resultType": "complete",
      "content": [ { "type": "text", "text": "[ 1, 2, 3 ]" } ],
      "structuredContent": [ 1, 2, 3 ],
      "isError": false
    }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

TEST(tool_success_with_null_id) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         sourcemeta::core::JSON{nullptr},
                         sourcemeta::core::JSON::make_object()),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_success_2025_03_26_omits_structured_content) {
  const auto identifier{sourcemeta::core::JSON{1}};
  auto result{sourcemeta::core::JSON::make_object()};
  result.assign("foo", sourcemeta::core::JSON{42});
  const auto envelope{sourcemeta::core::mcp_make_tool_success(
      sourcemeta::core::MCPProtocolVersion::V_2025_03_26, identifier,
      std::move(result))};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "content": [ { "type": "text", "text": "{\n  \"foo\": 42\n}" } ],
      "isError": false
    }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

TEST(tool_success_with_explicit_content_blocks) {
  const auto identifier{sourcemeta::core::JSON{1}};
  auto structured{sourcemeta::core::JSON::make_object()};
  structured.assign("ok", sourcemeta::core::JSON{true});
  auto blocks{sourcemeta::core::JSON::make_array()};
  blocks.push_back(sourcemeta::core::mcp_make_text_block("done"));
  const auto envelope{sourcemeta::core::mcp_make_tool_success(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, identifier,
      std::move(structured), std::move(blocks))};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "content": [ { "type": "text", "text": "done" } ],
      "structuredContent": { "ok": true },
      "isError": false
    }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

TEST(tool_success_with_explicit_blocks_omits_structured_on_2025_03_26) {
  const auto identifier{sourcemeta::core::JSON{1}};
  auto structured{sourcemeta::core::JSON::make_object()};
  structured.assign("ok", sourcemeta::core::JSON{true});
  auto blocks{sourcemeta::core::JSON::make_array()};
  blocks.push_back(sourcemeta::core::mcp_make_text_block("done"));
  const auto envelope{sourcemeta::core::mcp_make_tool_success(
      sourcemeta::core::MCPProtocolVersion::V_2025_03_26, identifier,
      std::move(structured), std::move(blocks))};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "content": [ { "type": "text", "text": "done" } ],
      "isError": false
    }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

TEST(tool_error_with_message) {
  const auto identifier{sourcemeta::core::JSON{7}};
  const auto envelope{sourcemeta::core::mcp_make_tool_error(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, identifier,
      "Schema not found")};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 7,
    "result": {
      "content": [ { "type": "text", "text": "Schema not found" } ],
      "isError": true
    }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

TEST(tool_error_with_string_id) {
  const auto identifier{sourcemeta::core::JSON{"req-1"}};
  const auto envelope{sourcemeta::core::mcp_make_tool_error(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, identifier,
      "Invalid input")};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": "req-1",
    "result": {
      "content": [ { "type": "text", "text": "Invalid input" } ],
      "isError": true
    }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

TEST(tool_error_with_null_id) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_error(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         sourcemeta::core::JSON{nullptr}, "Failure"),
                     "MCP identifiers must be strings or integers");
}

TEST(error_resource_not_found_with_integer_id) {
  const auto identifier{sourcemeta::core::JSON{3}};
  const auto envelope{sourcemeta::core::mcp_make_error_resource_not_found(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier)};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 3,
    "error": { "code": -32002, "message": "Resource not found" }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

TEST(error_resource_not_found_with_string_id) {
  const auto identifier{sourcemeta::core::JSON{"req-7"}};
  const auto envelope{sourcemeta::core::mcp_make_error_resource_not_found(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier)};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": "req-7",
    "error": { "code": -32002, "message": "Resource not found" }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

TEST(make_resource_full) {
  const auto resource{sourcemeta::core::mcp_make_resource(
      sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "file:///a", "Alpha",
      "text/plain", "First file", std::optional<std::size_t>{1024})};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "Alpha",
    "description": "First file",
    "mimeType": "text/plain",
    "size": 1024
  })JSON")};
  EXPECT_EQ(resource, expected);
}

TEST(make_resource_without_description) {
  const auto resource{sourcemeta::core::mcp_make_resource(
      sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "file:///a", "Alpha",
      "text/plain")};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "Alpha",
    "mimeType": "text/plain"
  })JSON")};
  EXPECT_EQ(resource, expected);
}

TEST(make_resource_without_size) {
  const auto resource{sourcemeta::core::mcp_make_resource(
      sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "file:///a", "Alpha",
      "text/plain", "First file")};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "Alpha",
    "description": "First file",
    "mimeType": "text/plain"
  })JSON")};
  EXPECT_EQ(resource, expected);
}

TEST(make_resource_with_priority) {
  const auto resource{sourcemeta::core::mcp_make_resource(
      sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "file:///a", "Alpha",
      "text/plain", "First file", std::optional<std::size_t>{1024},
      std::optional<double>{0.75})};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "Alpha",
    "description": "First file",
    "mimeType": "text/plain",
    "size": 1024,
    "annotations": { "priority": 0.75 }
  })JSON")};
  EXPECT_EQ(resource, expected);
}

TEST(make_resource_with_priority_without_size) {
  const auto resource{sourcemeta::core::mcp_make_resource(
      sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "file:///a", "Alpha",
      "text/plain", {}, std::nullopt, std::optional<double>{0.25})};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "Alpha",
    "mimeType": "text/plain",
    "annotations": { "priority": 0.25 }
  })JSON")};
  EXPECT_EQ(resource, expected);
}

// The schema bounds this between zero and one, so a value outside them is
// refused rather than folded in, which is the same answer a descriptor
// carrying one gets from the validator
// https://modelcontextprotocol.io/specification/2026-07-28/schema#annotations
TEST(make_resource_rejects_a_priority_above_one) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource(
                         sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                         "file:///a", "Alpha", "text/plain", {}, std::nullopt,
                         std::optional<double>{2.5}),
                     "Annotation priority must be between zero and one");
}

TEST(make_resource_rejects_a_priority_below_zero) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource(
                         sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                         "file:///a", "Alpha", "text/plain", {}, std::nullopt,
                         std::optional<double>{-5.0}),
                     "Annotation priority must be between zero and one");
}

TEST(make_resource_accepts_a_priority_at_each_bound) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "file:///a",
                "Alpha", "text/plain", {}, std::nullopt,
                std::optional<double>{0.0}),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "Alpha",
    "mimeType": "text/plain",
    "annotations": { "priority": 0.0 }
  })JSON"));
  EXPECT_EQ(sourcemeta::core::mcp_make_resource(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "file:///a",
                "Alpha", "text/plain", {}, std::nullopt,
                std::optional<double>{1.0}),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "Alpha",
    "mimeType": "text/plain",
    "annotations": { "priority": 1.0 }
  })JSON"));
}

TEST(make_resource_rejects_priority_positive_infinity) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resource(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "file:///a",
          "Alpha", "text/plain", {}, std::nullopt,
          std::optional<double>{std::numeric_limits<double>::infinity()}),
      "Annotation priority must be a finite number");
}

TEST(make_resource_rejects_priority_negative_infinity) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resource(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "file:///a",
          "Alpha", "text/plain", {}, std::nullopt,
          std::optional<double>{-std::numeric_limits<double>::infinity()}),
      "Annotation priority must be a finite number");
}

TEST(make_resource_rejects_priority_nan) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resource(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "file:///a",
          "Alpha", "text/plain", {}, std::nullopt,
          std::optional<double>{std::numeric_limits<double>::quiet_NaN()}),
      "Annotation priority must be a finite number");
}

TEST(make_resource_text_content) {
  const auto content{sourcemeta::core::mcp_make_resource_text_content(
      "file:///a", "text/plain", "Hello")};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "mimeType": "text/plain",
    "text": "Hello"
  })JSON")};
  EXPECT_EQ(content, expected);
}

TEST(make_resources_read_result_single) {
  auto contents{sourcemeta::core::JSON::make_array()};
  contents.push_back(sourcemeta::core::mcp_make_resource_text_content(
      "file:///a", "text/plain", "Hello"));
  const sourcemeta::core::MCPCachePolicy policy{
      .ttl_ms = 30000, .scope = sourcemeta::core::MCPCacheScope::Public};
  const auto result{sourcemeta::core::mcp_make_resources_read_result(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, std::move(contents),
      policy)};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "contents": [
      {
        "uri": "file:///a",
        "mimeType": "text/plain",
        "text": "Hello"
      }
    ]
  })JSON")};
  EXPECT_EQ(result, expected);
}

TEST(make_resources_read_result_empty) {
  const sourcemeta::core::MCPCachePolicy policy{
      .ttl_ms = 30000, .scope = sourcemeta::core::MCPCacheScope::Public};
  const auto result{sourcemeta::core::mcp_make_resources_read_result(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
      sourcemeta::core::JSON::make_array(), policy)};
  const auto expected{
      sourcemeta::core::parse_json(R"JSON({ "contents": [] })JSON")};
  EXPECT_EQ(result, expected);
}

TEST(make_resource_template) {
  const auto entry{sourcemeta::core::mcp_make_resource_template(
      sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "file:///{path}",
      "Files", "Resolves a file path", "text/plain")};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "uriTemplate": "file:///{path}",
    "name": "Files",
    "description": "Resolves a file path",
    "mimeType": "text/plain"
  })JSON")};
  EXPECT_EQ(entry, expected);
}

TEST(make_tool_descriptor_default_annotations_2025_11_25) {
  const auto entry{sourcemeta::core::mcp_make_tool_descriptor(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "say", "Says hello",
      sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON"))};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "name": "say",
    "description": "Says hello",
    "inputSchema": { "type": "object" },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON")};
  EXPECT_EQ(entry, expected);
}

TEST(make_tool_descriptor_with_output_schema_2025_11_25) {
  const auto entry{sourcemeta::core::mcp_make_tool_descriptor(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "say", "Says hello",
      sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON"),
      sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON"))};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "name": "say",
    "description": "Says hello",
    "inputSchema": { "type": "object" },
    "outputSchema": { "type": "object" },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON")};
  EXPECT_EQ(entry, expected);
}

TEST(make_tool_descriptor_with_output_schema_dropped_on_2025_03_26) {
  const auto entry{sourcemeta::core::mcp_make_tool_descriptor(
      sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "say", "Says hello",
      sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON"),
      sourcemeta::core::parse_json(R"JSON({ "type": "string" })JSON"))};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "name": "say",
    "description": "Says hello",
    "inputSchema": { "type": "object" },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON")};
  EXPECT_EQ(entry, expected);
}

TEST(make_tool_descriptor_with_title_and_read_only_hints) {
  sourcemeta::core::MCPToolAnnotations annotations;
  annotations.title = "Say Hello";
  annotations.read_only = true;
  annotations.destructive = false;
  annotations.idempotent = true;
  annotations.open_world = false;
  const auto entry{sourcemeta::core::mcp_make_tool_descriptor(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "say", "Says hello",
      sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON"),
      std::nullopt, annotations)};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "name": "say",
    "description": "Says hello",
    "inputSchema": { "type": "object" },
    "annotations": {
      "title": "Say Hello",
      "readOnlyHint": true,
      "destructiveHint": false,
      "idempotentHint": true,
      "openWorldHint": false
    }
  })JSON")};
  EXPECT_EQ(entry, expected);
}

TEST(make_initialize_result_minimal_2025_11_25) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto envelope{sourcemeta::core::mcp_make_initialize_response(
      request, capabilities, server, SUPPORTED)};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": { "name": "srv", "version": "1.0.0" }
    }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

// The client descriptor in a handshake arrived from the peer, so its icons are
// read on the same terms as anything else received, even though the function
// around them is building a result
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#general-fields
TEST(make_initialize_result_accepts_loose_client_icon_formats) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": {
        "name": "client",
        "version": "1",
        "icons": [
          {
            "src": "/relative",
            "mimeType": "not a media type",
            "sizes": [ "big" ]
          }
        ]
      }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": { "name": "srv", "version": "1.0.0" }
    }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            expected);
}

TEST(make_initialize_result_missing_protocol_version_is_invalid_params) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {}
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto envelope{sourcemeta::core::mcp_make_initialize_response(
      request, capabilities, server, SUPPORTED)};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32602, "message": "Invalid params" }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

TEST(make_initialize_result_non_string_protocol_version_is_invalid_params) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": { "protocolVersion": 123 }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto envelope{sourcemeta::core::mcp_make_initialize_response(
      request, capabilities, server, SUPPORTED)};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32602, "message": "Invalid params" }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

TEST(make_initialize_result_unsupported_protocol_version_negotiates_latest) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "9999-01-01",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto envelope{sourcemeta::core::mcp_make_initialize_response(
      request, capabilities, server, SUPPORTED)};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": { "name": "srv", "version": "1.0.0" }
    }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

TEST(make_initialize_result_with_all_capabilities) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON")};
  sourcemeta::core::MCPServerCapabilities capabilities;
  capabilities.prompts = true;
  capabilities.resources = true;
  capabilities.tools = true;
  capabilities.logging = true;
  capabilities.completions = true;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto envelope{sourcemeta::core::mcp_make_initialize_response(
      request, capabilities, server, SUPPORTED)};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {
        "prompts": {},
        "resources": {},
        "tools": {},
        "logging": {},
        "completions": {}
      },
      "serverInfo": { "name": "srv", "version": "1.0.0" }
    }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

TEST(make_initialize_result_includes_instructions_when_provided) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto envelope{sourcemeta::core::mcp_make_initialize_response(
      request, capabilities, server, SUPPORTED, "Be careful.")};
  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": {
        "name": "srv",
        "version": "1.0.0"
      },
      "instructions": "Be careful."
    }
  })JSON"));
}

// A description and a website URL arrived in 2025-11-25, so an earlier
// handshake carries only the title
// https://modelcontextprotocol.io/specification/2026-07-28/schema#implementation
TEST(make_initialize_result_includes_only_the_title_on_2025_06_18) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = "Server",
                                                   .description = "desc",
                                                   .website_url =
                                                       "https://example.com"};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-06-18",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON"),
                {}, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-06-18",
      "capabilities": {},
      "serverInfo": { "name": "srv", "version": "1.0.0", "title": "Server" }
    }
  })JSON"));
}

TEST(make_initialize_result_includes_full_implementation_on_2025_11_25) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = "Server",
                                                   .description = "desc",
                                                   .website_url = "https://x"};
  const auto envelope{sourcemeta::core::mcp_make_initialize_response(
      request, capabilities, server, SUPPORTED)};
  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": {
        "name": "srv",
        "version": "1.0.0",
        "title": "Server",
        "description": "desc",
        "websiteUrl": "https://x"
      }
    }
  })JSON"));
}

TEST(
    make_initialize_result_strips_unsupported_implementation_fields_on_2025_03_26) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-03-26",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = "Server",
                                                   .description = "desc",
                                                   .website_url = "https://x"};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-03-26",
      "capabilities": {},
      "serverInfo": { "name": "srv", "version": "1.0.0" }
    }
  })JSON"));
}

TEST(make_initialize_result_falls_back_to_2025_11_25_on_unknown_version) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "9999-01-01",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto envelope{sourcemeta::core::mcp_make_initialize_response(
      request, capabilities, server, SUPPORTED)};
  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": {
        "name": "srv",
        "version": "1.0.0"
      }
    }
  })JSON"));
}

// A version a peer asks for that is no text at all names no revision, so it is
// answered the way any other unnamed one is: "the server MUST respond with
// another protocol version it supports", which "SHOULD be the latest version
// supported by the server", and that reply carries none of those bytes
// https://modelcontextprotocol.io/specification/2025-11-25/basic/lifecycle
TEST(make_initialize_result_falls_back_on_a_version_no_message_holds) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON")};
  request.at("params").assign("protocolVersion",
                              sourcemeta::core::JSON{"2026-07-28\xFF"});
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto envelope{sourcemeta::core::mcp_make_initialize_response(
      request, capabilities, server, SUPPORTED)};
  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": {
        "name": "srv",
        "version": "1.0.0"
      }
    }
  })JSON"));
}

TEST(make_initialize_result_returns_invalid_request_when_missing_params) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(
      R"JSON({ "jsonrpc": "2.0", "id": 1, "method": "initialize" })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto envelope{sourcemeta::core::mcp_make_initialize_response(
      request, capabilities, server, SUPPORTED)};
  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32600,
      "message": "Invalid Request"
    }
  })JSON"));
}

TEST(make_initialize_result_returns_invalid_request_when_id_missing) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(
      R"JSON({
        "jsonrpc": "2.0",
        "method": "initialize",
        "params": {}
      })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto envelope{sourcemeta::core::mcp_make_initialize_response(
      request, capabilities, server, SUPPORTED)};
  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": {
      "code": -32600,
      "message": "Invalid Request"
    }
  })JSON"));
}

TEST(tool_call_arguments_of_a_tool_call) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "tools/call",
    "params": { "name": "foo", "arguments": { "x": 1 } }
  })JSON")};
  EXPECT_EQ(*sourcemeta::core::mcp_tool_call_arguments(envelope),
            sourcemeta::core::parse_json(R"JSON({ "x": 1 })JSON"));
}

TEST(tool_call_arguments_missing) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "tools/call",
    "params": { "name": "foo" }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_tool_call_arguments(envelope), nullptr);
}

TEST(tool_call_arguments_params_not_object) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "tools/call",
    "params": [ 1, 2 ]
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_tool_call_arguments(envelope), nullptr);
}

TEST(tool_call_arguments_no_params) {
  const auto envelope{sourcemeta::core::parse_json(
      R"JSON({ "jsonrpc": "2.0", "id": 1, "method": "tools/call" })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_tool_call_arguments(envelope), nullptr);
}

TEST(tool_call_arguments_string_value) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "tools/call",
    "params": { "name": "foo", "arguments": "not-an-object" }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_tool_call_arguments(envelope), nullptr);
}

TEST(tool_call_arguments_array_value) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "tools/call",
    "params": { "name": "foo", "arguments": [ 1, 2, 3 ] }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_tool_call_arguments(envelope), nullptr);
}

TEST(tool_call_arguments_null_value) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "tools/call",
    "params": { "name": "foo", "arguments": null }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_tool_call_arguments(envelope), nullptr);
}

TEST(version_aware_request_methods_legacy) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_TRUE(sourcemeta::core::mcp_is_request_method(version, "initialize"));
  EXPECT_TRUE(sourcemeta::core::mcp_is_request_method(version, "ping"));
  EXPECT_TRUE(sourcemeta::core::mcp_is_request_method(version, "tools/list"));
  EXPECT_TRUE(sourcemeta::core::mcp_is_request_method(version, "tools/call"));
  EXPECT_TRUE(
      sourcemeta::core::mcp_is_request_method(version, "resources/list"));
  EXPECT_TRUE(
      sourcemeta::core::mcp_is_request_method(version, "resources/read"));
  EXPECT_TRUE(sourcemeta::core::mcp_is_request_method(
      version, "resources/templates/list"));
  EXPECT_FALSE(
      sourcemeta::core::mcp_is_request_method(version, "server/discover"));
  EXPECT_FALSE(
      sourcemeta::core::mcp_is_request_method(version, "subscriptions/listen"));
  EXPECT_FALSE(sourcemeta::core::mcp_is_request_method(
      version, "notifications/initialized"));
}

TEST(version_aware_request_methods_modern) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_FALSE(sourcemeta::core::mcp_is_request_method(version, "initialize"));
  EXPECT_FALSE(sourcemeta::core::mcp_is_request_method(version, "ping"));
  EXPECT_TRUE(
      sourcemeta::core::mcp_is_request_method(version, "server/discover"));
  EXPECT_TRUE(sourcemeta::core::mcp_is_request_method(version, "tools/list"));
  EXPECT_TRUE(sourcemeta::core::mcp_is_request_method(version, "tools/call"));
  EXPECT_TRUE(
      sourcemeta::core::mcp_is_request_method(version, "resources/list"));
  EXPECT_TRUE(
      sourcemeta::core::mcp_is_request_method(version, "resources/read"));
  EXPECT_TRUE(sourcemeta::core::mcp_is_request_method(
      version, "resources/templates/list"));
  EXPECT_TRUE(
      sourcemeta::core::mcp_is_request_method(version, "subscriptions/listen"));
  EXPECT_FALSE(sourcemeta::core::mcp_is_request_method(
      version, "notifications/initialized"));
}

TEST(cache_scope_strings) {
  EXPECT_EQ(sourcemeta::core::mcp_cache_scope_string(
                sourcemeta::core::MCPCacheScope::Public),
            "public");
  EXPECT_EQ(sourcemeta::core::mcp_cache_scope_string(
                sourcemeta::core::MCPCacheScope::Private),
            "private");
}

TEST(cache_scope_parsing) {
  EXPECT_EQ(sourcemeta::core::mcp_resolve_cache_scope("public"),
            sourcemeta::core::MCPCacheScope::Public);
  EXPECT_EQ(sourcemeta::core::mcp_resolve_cache_scope("private"),
            sourcemeta::core::MCPCacheScope::Private);
  EXPECT_EQ(sourcemeta::core::mcp_resolve_cache_scope("shared"), std::nullopt);
}

TEST(body_extraction_name) {
  const auto tool_call{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "tools/call",
    "params": { "name": "my-tool", "arguments": {} }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_name_from_body(tool_call), "my-tool");

  const auto res_read{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "resources/read",
    "params": { "uri": "file:///path/to/file" }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_name_from_body(res_read),
            "file:///path/to/file");

  const auto prompt_get{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "prompts/get",
    "params": { "name": "code-review" }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_name_from_body(prompt_get),
            "code-review");

  const auto neither{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "tools/list",
    "params": {}
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_name_from_body(neither),
            std::nullopt);
}

TEST(error_unsupported_protocol_version) {
  const auto identifier{sourcemeta::core::JSON{10}};
  const std::vector<sourcemeta::core::JSON::StringView> supported{"2026-07-28",
                                                                  "2025-11-25"};
  const auto envelope{
      sourcemeta::core::mcp_make_error_unsupported_protocol_version(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
          "1900-01-01", supported)};

  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 10,
    "error": {
      "code": -32022,
      "message": "Unsupported protocol version",
      "data": {
        "supported": [ "2026-07-28", "2025-11-25" ],
        "requested": "1900-01-01"
      }
    }
  })JSON"));
}

TEST(error_missing_required_capability) {
  const auto identifier{sourcemeta::core::JSON{11}};
  auto required{sourcemeta::core::JSON::make_object()};
  required.assign("elicitation", sourcemeta::core::JSON::make_object());

  EXPECT_EQ(sourcemeta::core::mcp_make_error_missing_required_capability(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                std::move(required), "Missing required client capability"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 11,
    "error": {
      "code": -32021,
      "message": "Missing required client capability",
      "data": { "requiredCapabilities": { "elicitation": {} } }
    }
  })JSON"));
}

TEST(error_header_mismatch) {
  const auto identifier{sourcemeta::core::JSON{12}};
  const auto envelope{sourcemeta::core::mcp_make_error_header_mismatch(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
      "Mcp-Method header does not match body method")};

  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 12,
    "error": {
      "code": -32020,
      "message": "Mcp-Method header does not match body method"
    }
  })JSON"));
}

TEST(error_header_mismatch_unexpected) {
  const auto identifier{sourcemeta::core::JSON{14}};
  const auto envelope{sourcemeta::core::mcp_make_error_header_mismatch(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
      "Mcp-Name", "unexpected-name")};

  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 14,
    "error": {
      "code": -32020,
      "message": "Header mismatch: unexpected header provided",
      "data": {
        "header": "Mcp-Name",
        "headerValue": "unexpected-name"
      }
    }
  })JSON"));
}

TEST(error_header_mismatch_detailed) {
  const auto identifier{sourcemeta::core::JSON{15}};
  const auto envelope{sourcemeta::core::mcp_make_error_header_mismatch(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
      "Mcp-Method", "tools/call", "resources/read")};

  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 15,
    "error": {
      "code": -32020,
      "message": "Header mismatch",
      "data": {
        "header": "Mcp-Method",
        "headerValue": "tools/call",
        "bodyValue": "resources/read"
      }
    }
  })JSON"));
}

TEST(make_error_header_mismatch_omits_a_null_identifier) {
  const sourcemeta::core::JSON identifier{nullptr};
  EXPECT_EQ(sourcemeta::core::mcp_make_error_header_mismatch(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier,
                "Mcp-Method", "tools/call", "resources/read"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": {
      "code": -32020,
      "message": "Header mismatch",
      "data": {
        "header": "Mcp-Method",
        "headerValue": "tools/call",
        "bodyValue": "resources/read"
      }
    }
  })JSON"));
}

TEST(make_error_header_mismatch_omits_an_absent_identifier) {
  EXPECT_EQ(sourcemeta::core::mcp_make_error_header_mismatch(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, nullptr,
                "Mcp-Method", "tools/call", "resources/read"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": {
      "code": -32020,
      "message": "Header mismatch",
      "data": {
        "header": "Mcp-Method",
        "headerValue": "tools/call",
        "bodyValue": "resources/read"
      }
    }
  })JSON"));
}

TEST(error_resource_not_found_version_aware) {
  const auto identifier{sourcemeta::core::JSON{13}};

  const auto modern_err{sourcemeta::core::mcp_make_error_resource_not_found(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, &identifier)};
  EXPECT_EQ(modern_err, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 13,
    "error": {
      "code": -32602,
      "message": "Resource not found"
    }
  })JSON"));

  const auto legacy_err{sourcemeta::core::mcp_make_error_resource_not_found(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, &identifier)};
  EXPECT_EQ(legacy_err, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 13,
    "error": {
      "code": -32002,
      "message": "Resource not found"
    }
  })JSON"));
}

TEST(decorate_result_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_decorate_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::parse_json(R"JSON({ "status": "ok" })JSON")),
            sourcemeta::core::parse_json(R"JSON({ "status": "ok" })JSON"));
}

TEST(decorate_result_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_decorate_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON({ "status": "ok" })JSON")),
            sourcemeta::core::parse_json(
                R"JSON({ "status": "ok", "resultType": "complete" })JSON"));
}

// The revision names this member on the discovery result alone, and this call
// is told no operation to place it against, so what a call told the operation
// would leave out stays standing where the caller put it
// https://modelcontextprotocol.io/specification/2026-07-28/schema#listtoolsresult
TEST(decorate_result_keeps_guidance_it_is_told_no_operation_for) {
  auto result{sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON")};
  result.assign("instructions", sourcemeta::core::JSON{"a\xFF"});
  auto expected{sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON")};
  expected.assign("instructions", sourcemeta::core::JSON{"a\xFF"});
  expected.assign("resultType", sourcemeta::core::JSON{"complete"});
  EXPECT_EQ(sourcemeta::core::mcp_decorate_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                std::move(result)),
            expected);
}

TEST(decorate_result_with_full_server_information) {
  const sourcemeta::core::MCPImplementation server{.name = "ExampleServer",
                                                   .version = "1.0.0",
                                                   .title = "Example Title",
                                                   .description = "Description",
                                                   .website_url =
                                                       "https://example.com"};
  EXPECT_EQ(sourcemeta::core::mcp_decorate_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON({ "status": "ok" })JSON"),
                server),
            sourcemeta::core::parse_json(R"JSON({
    "status": "ok",
    "resultType": "complete",
    "_meta": {
      "io.modelcontextprotocol/serverInfo": {
        "name": "ExampleServer",
        "version": "1.0.0",
        "title": "Example Title",
        "description": "Description",
        "websiteUrl": "https://example.com"
      }
    }
  })JSON"));
}

TEST(decorate_result_ignores_server_information_on_2025_11_25) {
  const sourcemeta::core::MCPImplementation server{.name = "ExampleServer",
                                                   .version = "1.0.0"};
  EXPECT_EQ(sourcemeta::core::mcp_decorate_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::parse_json(R"JSON({ "status": "ok" })JSON"),
                server),
            sourcemeta::core::parse_json(R"JSON({ "status": "ok" })JSON"));
}

TEST(server_discover_result) {
  const auto identifier{sourcemeta::core::JSON{1}};
  sourcemeta::core::MCPServerCapabilities capabilities;
  capabilities.tools = true;
  capabilities.tools_list_changed = true;
  capabilities.resources = true;
  capabilities.resources_subscribe = true;

  const sourcemeta::core::MCPImplementation server{.name = "TestServer",
                                                   .version = "2.0.0"};
  const sourcemeta::core::MCPCachePolicy cache{
      .ttl_ms = 3600000, .scope = sourcemeta::core::MCPCacheScope::Public};

  const std::vector<sourcemeta::core::JSON::StringView> discovery_versions{
      "2026-07-28", "2025-11-25", "2025-06-18", "2025-03-26"};
  const auto envelope{sourcemeta::core::mcp_make_server_discover_response(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, identifier,
      capabilities, server, discovery_versions, "Instructions here", cache)};

  const auto &result{envelope.at("result")};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "supportedVersions": [
      "2026-07-28",
      "2025-11-25",
      "2025-06-18",
      "2025-03-26"
    ],
    "capabilities": {
      "resources": {
        "subscribe": true
      },
      "tools": {
        "listChanged": true
      }
    },
    "_meta": {
      "io.modelcontextprotocol/serverInfo": {
        "name": "TestServer",
        "version": "2.0.0"
      }
    },
    "instructions": "Instructions here",
    "ttlMs": 3600000,
    "cacheScope": "public"
  })JSON"));
}

// The handshake only exists before 2026-07-28, so a client asking for the
// stateless revision is answered with the newest revision that still has one
// https://modelcontextprotocol.io/specification/2026-07-28/basic/versioning#protocol-version-negotiation
TEST(make_initialize_result_negotiates_down_from_2026_07_28) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0"};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2026-07-28",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON"),
                {}, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": { "name": "srv", "version": "1.0.0" }
    }
  })JSON"));
}

TEST(initialize_negotiation_with_unknown_version) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "3000-01-01",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON")};

  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0"};
  const auto envelope{sourcemeta::core::mcp_make_initialize_response(
      request, capabilities, server, SUPPORTED)};

  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": {
        "name": "srv",
        "version": "1.0.0"
      }
    }
  })JSON"));
}

TEST(mrtr_input_required_result) {
  const auto identifier{sourcemeta::core::JSON{50}};
  auto input_requests{sourcemeta::core::JSON::make_object()};
  auto input_request{sourcemeta::core::JSON::make_object()};
  input_request.assign("method", sourcemeta::core::JSON{"elicitation/create"});
  input_request.assign("params", sourcemeta::core::parse_json(
                                     R"JSON({
            "message": "Confirm delete?",
            "requestedSchema": { "type": "object", "properties": {} }
          })JSON"));
  input_requests.assign("confirm", std::move(input_request));

  const auto envelope{sourcemeta::core::mcp_make_input_required_response(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/call",
      identifier, std::move(input_requests), "opaque-state-token-123",
      sourcemeta::core::MCPClientCapabilities{.elicitation = true,
                                              .elicitation_form = true})};

  const auto &result{envelope.at("result")};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({
    "resultType": "input_required",
    "inputRequests": {
      "confirm": {
        "method": "elicitation/create",
        "params": {
          "message": "Confirm delete?",
          "requestedSchema": {
            "type": "object",
            "properties": {}
          }
        }
      }
    },
    "requestState": "opaque-state-token-123"
  })JSON"));
}

TEST(mrtr_request_accessors) {
  const auto continuation{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 51,
    "method": "tools/call",
    "params": {
      "name": "my-tool",
      "requestState": "token-xyz",
      "inputResponses": { "confirm": { "value": true } }
    }
  })JSON")};

  EXPECT_EQ(
      sourcemeta::core::mcp_request_state(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, continuation),
      "token-xyz");
  EXPECT_EQ(
      *sourcemeta::core::mcp_request_input_responses(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, continuation),
      sourcemeta::core::parse_json(
          R"JSON({ "confirm": { "value": true } })JSON"));
}

// A list result carries its page cursor and, in 2026-07-28, the caching hints
// the operation requires
// https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/caching#cacheable-results
TEST(tools_list_result_with_a_cursor_2026_07_28) {
  auto entries{sourcemeta::core::JSON::make_array()};
  entries.push_back(sourcemeta::core::mcp_make_tool_descriptor(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "calc", "Calculator",
      sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON")));
  EXPECT_EQ(
      sourcemeta::core::mcp_make_tools_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::JSON{entries}, "cursor-abc",
          {.ttl_ms = 120000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "tools": [
      {
        "name": "calc",
        "description": "Calculator",
        "inputSchema": { "type": "object" },
        "annotations": {
          "readOnlyHint": false,
          "destructiveHint": true,
          "idempotentHint": false,
          "openWorldHint": true
        }
      }
    ],
    "nextCursor": "cursor-abc",
    "ttlMs": 120000,
    "cacheScope": "public"
  })JSON"));
}

TEST(tools_list_result_with_a_cursor_2025_11_25) {
  auto entries{sourcemeta::core::JSON::make_array()};
  entries.push_back(sourcemeta::core::mcp_make_tool_descriptor(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "calc", "Calculator",
      sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON")));
  EXPECT_EQ(
      sourcemeta::core::mcp_make_tools_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON{entries}, "cursor-abc",
          {.ttl_ms = 120000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(R"JSON({
    "tools": [
      {
        "name": "calc",
        "description": "Calculator",
        "inputSchema": { "type": "object" },
        "annotations": {
          "readOnlyHint": false,
          "destructiveHint": true,
          "idempotentHint": false,
          "openWorldHint": true
        }
      }
    ],
    "nextCursor": "cursor-abc"
  })JSON"));
}

TEST(resources_list_result_with_a_cursor_2026_07_28) {
  auto entries{sourcemeta::core::JSON::make_array()};
  entries.push_back(sourcemeta::core::mcp_make_resource(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "file:///a", "a",
      "text/plain"));
  EXPECT_EQ(
      sourcemeta::core::mcp_make_resources_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::JSON{entries}, "cursor-abc",
          {.ttl_ms = 120000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [
      {
        "uri": "file:///a",
        "name": "a",
        "mimeType": "text/plain"
      }
    ],
    "nextCursor": "cursor-abc",
    "ttlMs": 120000,
    "cacheScope": "public"
  })JSON"));
}

TEST(resources_list_result_with_a_cursor_2025_11_25) {
  auto entries{sourcemeta::core::JSON::make_array()};
  entries.push_back(sourcemeta::core::mcp_make_resource(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "file:///a", "a",
      "text/plain"));
  EXPECT_EQ(
      sourcemeta::core::mcp_make_resources_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON{entries}, "cursor-abc",
          {.ttl_ms = 120000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(R"JSON({
    "resources": [
      {
        "uri": "file:///a",
        "name": "a",
        "mimeType": "text/plain"
      }
    ],
    "nextCursor": "cursor-abc"
  })JSON"));
}

TEST(resource_templates_list_result_with_a_cursor_2026_07_28) {
  auto entries{sourcemeta::core::JSON::make_array()};
  entries.push_back(sourcemeta::core::mcp_make_resource_template(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "file:///{name}",
      "template", "description", "text/plain"));
  EXPECT_EQ(
      sourcemeta::core::mcp_make_resource_templates_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::JSON{entries}, "cursor-abc",
          {.ttl_ms = 120000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resourceTemplates": [
      {
        "uriTemplate": "file:///{name}",
        "name": "template",
        "description": "description",
        "mimeType": "text/plain"
      }
    ],
    "nextCursor": "cursor-abc",
    "ttlMs": 120000,
    "cacheScope": "public"
  })JSON"));
}

TEST(resource_templates_list_result_with_a_cursor_2025_11_25) {
  auto entries{sourcemeta::core::JSON::make_array()};
  entries.push_back(sourcemeta::core::mcp_make_resource_template(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "file:///{name}",
      "template", "description", "text/plain"));
  EXPECT_EQ(
      sourcemeta::core::mcp_make_resource_templates_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON{entries}, "cursor-abc",
          {.ttl_ms = 120000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(R"JSON({
    "resourceTemplates": [
      {
        "uriTemplate": "file:///{name}",
        "name": "template",
        "description": "description",
        "mimeType": "text/plain"
      }
    ],
    "nextCursor": "cursor-abc"
  })JSON"));
}

TEST(prompts_list_result_with_a_cursor_2026_07_28) {
  const auto entries{sourcemeta::core::parse_json(
      R"JSON([ { "name": "review", "description": "Review" } ])JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_make_prompts_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::JSON{entries}, "cursor-abc",
          {.ttl_ms = 120000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "prompts": [ { "name": "review", "description": "Review" } ],
    "nextCursor": "cursor-abc",
    "ttlMs": 120000,
    "cacheScope": "public"
  })JSON"));
}

TEST(prompts_list_result_with_a_cursor_2025_11_25) {
  const auto entries{sourcemeta::core::parse_json(
      R"JSON([ { "name": "review", "description": "Review" } ])JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_make_prompts_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON{entries}, "cursor-abc",
          {.ttl_ms = 120000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(R"JSON({
    "prompts": [ { "name": "review", "description": "Review" } ],
    "nextCursor": "cursor-abc"
  })JSON"));
}

// An empty cursor is a cursor, so a caller that asks for one gets it rather
// than having it treated as absent
// https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/pagination
TEST(tools_list_result_preserves_an_empty_cursor_2026_07_28) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_tools_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::JSON::make_array(), "",
          {.ttl_ms = 10000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "tools": [],
    "nextCursor": "",
    "ttlMs": 10000,
    "cacheScope": "public"
  })JSON"));
}

TEST(tools_list_result_preserves_an_empty_cursor_2025_11_25) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_tools_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON::make_array(), "",
          {.ttl_ms = 10000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(
          R"JSON({ "tools": [], "nextCursor": "" })JSON"));
}

TEST(resources_list_result_preserves_an_empty_cursor_2026_07_28) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_resources_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::JSON::make_array(), "",
          {.ttl_ms = 10000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [],
    "nextCursor": "",
    "ttlMs": 10000,
    "cacheScope": "public"
  })JSON"));
}

TEST(resources_list_result_preserves_an_empty_cursor_2025_11_25) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_resources_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON::make_array(), "",
          {.ttl_ms = 10000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(
          R"JSON({ "resources": [], "nextCursor": "" })JSON"));
}

TEST(resource_templates_list_result_preserves_an_empty_cursor_2026_07_28) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_resource_templates_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::JSON::make_array(), "",
          {.ttl_ms = 10000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resourceTemplates": [],
    "nextCursor": "",
    "ttlMs": 10000,
    "cacheScope": "public"
  })JSON"));
}

TEST(resource_templates_list_result_preserves_an_empty_cursor_2025_11_25) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_resource_templates_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON::make_array(), "",
          {.ttl_ms = 10000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(
          R"JSON({ "resourceTemplates": [], "nextCursor": "" })JSON"));
}

TEST(prompts_list_result_preserves_an_empty_cursor_2026_07_28) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_prompts_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::JSON::make_array(), "",
          {.ttl_ms = 10000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "prompts": [],
    "nextCursor": "",
    "ttlMs": 10000,
    "cacheScope": "public"
  })JSON"));
}

TEST(prompts_list_result_preserves_an_empty_cursor_2025_11_25) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_prompts_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON::make_array(), "",
          {.ttl_ms = 10000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      sourcemeta::core::parse_json(
          R"JSON({ "prompts": [], "nextCursor": "" })JSON"));
}

// Schema keywords are carried through verbatim, so a tool may use the whole of
// JSON Schema 2020-12
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#json-schema-usage
TEST(make_tool_descriptor_with_arbitrary_schema_keywords) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "advanced_tool", "Tool using modern JSON Schema",
                sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "type": "object",
    "$defs": { "item": { "type": "string" } },
    "properties": {
      "tags": {
        "type": "array",
        "prefixItems": [ { "$ref": "#/$defs/item" } ]
      }
    },
    "dependentRequired": { "tags": [ "name" ] },
    "unevaluatedProperties": false
  })JSON"),
                sourcemeta::core::parse_json(R"JSON({
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "type": "object",
    "properties": { "status": { "type": "string" } }
  })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "name": "advanced_tool",
    "description": "Tool using modern JSON Schema",
    "inputSchema": {
      "$schema": "https://json-schema.org/draft/2020-12/schema",
      "type": "object",
      "$defs": { "item": { "type": "string" } },
      "properties": {
        "tags": {
          "type": "array",
          "prefixItems": [ { "$ref": "#/$defs/item" } ]
        }
      },
      "dependentRequired": { "tags": [ "name" ] },
      "unevaluatedProperties": false
    },
    "outputSchema": {
      "$schema": "https://json-schema.org/draft/2020-12/schema",
      "type": "object",
      "properties": { "status": { "type": "string" } }
    },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON"));
}

TEST(make_initialize_result_negotiates_up_from_an_unknown_revision) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0"};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2024-11-05",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON"),
                {}, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": { "name": "srv", "version": "1.0.0" }
    }
  })JSON"));
}

// A server identifies itself in the metadata of a result it returns
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(make_empty_result_with_server_information) {
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0"};
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{100}, server),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 100,
    "result": {
      "resultType": "complete",
      "_meta": {
        "io.modelcontextprotocol/serverInfo": {
          "name": "srv",
          "version": "1.0.0"
        }
      }
    }
  })JSON"));
}

TEST(make_empty_result_ignores_server_information_on_2025_11_25) {
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0"};
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::JSON{100}, server),
            sourcemeta::core::parse_json(
                R"JSON({ "jsonrpc": "2.0", "id": 100, "result": {} })JSON"));
}

TEST(decorate_cacheable_result_2026_07_28) {
  EXPECT_EQ(
      sourcemeta::core::mcp_decorate_cacheable_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::JSON::make_object(),
          {.ttl_ms = 5000, .scope = sourcemeta::core::MCPCacheScope::Private},
          sourcemeta::core::MCP_METHOD_TOOLS_LIST),
      sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "ttlMs": 5000,
    "cacheScope": "private"
  })JSON"));
}

TEST(decorate_cacheable_result_2025_11_25) {
  EXPECT_EQ(
      sourcemeta::core::mcp_decorate_cacheable_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON::make_object(),
          {.ttl_ms = 5000, .scope = sourcemeta::core::MCPCacheScope::Private},
          sourcemeta::core::MCP_METHOD_TOOLS_LIST),
      sourcemeta::core::parse_json(R"JSON({})JSON"));
}

TEST(base64_header_malformed_rejected_on_2026) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "tools/call",
    "params": {
      "_meta": {
        "io.modelcontextprotocol/protocolVersion": "2026-07-28",
        "io.modelcontextprotocol/clientCapabilities": {}
      },
      "name": "calc"
    }
  })JSON")};

  // Malformed base64 in Mcp-Name header on 2026-07-28
  const auto error{sourcemeta::core::mcp_validate_request_headers(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "2026-07-28",
      "tools/call", "base64:%%%invalid-chars&&&", request, SUPPORTED)};
  EXPECT_EQ(error.value(), sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32020,
      "message": "Header mismatch",
      "data": {
        "header": "Mcp-Name",
        "headerValue": "base64:%%%invalid-chars&&&",
        "bodyValue": "calc"
      }
    }
  })JSON"));
}

TEST(request_name_from_body_prefers_uri_for_resources_read) {
  const auto envelope_with_both{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "resources/read",
    "params": {
      "name": "ignored-name",
      "uri": "file:///path/to/resource"
    }
  })JSON")};
  const auto extracted_uri{
      sourcemeta::core::mcp_request_name_from_body(envelope_with_both)};
  EXPECT_TRUE(extracted_uri.has_value());
  EXPECT_EQ(extracted_uri.value(), "file:///path/to/resource");

  const auto envelope_uri_only{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 2,
    "method": "resources/read",
    "params": { "uri": "file:///path/only" }
  })JSON")};
  const auto extracted_uri_only{
      sourcemeta::core::mcp_request_name_from_body(envelope_uri_only)};
  EXPECT_TRUE(extracted_uri_only.has_value());
  EXPECT_EQ(extracted_uri_only.value(), "file:///path/only");
}

TEST(decorate_result_rejects_non_object_meta) {
  auto result{sourcemeta::core::parse_json(
      R"JSON({ "resultType": "complete", "_meta": "invalid" })JSON")};
  const auto before{result};
  EXPECT_MCP_REJECTS(
      result = sourcemeta::core::mcp_decorate_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, result),
      "MCP result _meta must be an object");
  EXPECT_EQ(result, before);
}

// Metadata a result carries is named an object, so bytes no message can hold
// inside a value of another type leave the result where it stood rather than
// leaving the member out of it
TEST(decorate_result_rejects_meta_of_bytes_no_message_holds) {
  auto result{
      sourcemeta::core::parse_json(R"JSON({ "resultType": "complete" })JSON")};
  result.assign("_meta", sourcemeta::core::JSON{"a\xFF"});
  const auto before{result};
  EXPECT_MCP_REJECTS(
      result = sourcemeta::core::mcp_decorate_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, result),
      "MCP result _meta must be an object");
  EXPECT_EQ(result, before);
}

TEST(result_type_defaults_to_complete_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  EXPECT_EQ(sourcemeta::core::mcp_resolve_result_type(
                version, sourcemeta::core::JSON::make_object())
                .value(),
            "complete");
}

TEST(result_type_rejects_unnegotiated_extension_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  const auto custom{sourcemeta::core::parse_json(
      R"JSON({ "resultType": "org.example/custom" })JSON")};
  EXPECT_FALSE(
      sourcemeta::core::mcp_resolve_result_type(version, custom).has_value());
}

TEST(result_type_negotiated_extension_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  const std::array<sourcemeta::core::JSON::StringView, 1> extensions{
      {"org.example/custom"}};
  const auto custom{sourcemeta::core::parse_json(
      R"JSON({ "resultType": "org.example/custom" })JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_resolve_result_type(version, custom, extensions)
          .has_value(),
      false);
}

TEST(result_type_input_required_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  const auto interim{sourcemeta::core::parse_json(
      R"JSON({ "resultType": "input_required" })JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_resolve_result_type(version, interim).has_value(),
      false);
}

TEST(result_type_rejects_boolean_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  EXPECT_FALSE(sourcemeta::core::mcp_resolve_result_type(
                   version, sourcemeta::core::JSON{false})
                   .has_value());
}

TEST(result_type_defaults_to_complete_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  EXPECT_EQ(sourcemeta::core::mcp_resolve_result_type(
                version, sourcemeta::core::JSON::make_object())
                .value(),
            "complete");
}

TEST(result_type_rejects_unnegotiated_extension_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  const auto custom{sourcemeta::core::parse_json(
      R"JSON({ "resultType": "org.example/custom" })JSON")};
  EXPECT_FALSE(
      sourcemeta::core::mcp_resolve_result_type(version, custom).has_value());
}

TEST(result_type_negotiated_extension_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  const std::array<sourcemeta::core::JSON::StringView, 1> extensions{
      {"org.example/custom"}};
  const auto custom{sourcemeta::core::parse_json(
      R"JSON({ "resultType": "org.example/custom" })JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_resolve_result_type(version, custom, extensions)
          .has_value(),
      false);
}

TEST(result_type_input_required_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  const auto interim{sourcemeta::core::parse_json(
      R"JSON({ "resultType": "input_required" })JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_resolve_result_type(version, interim).has_value(),
      false);
}

TEST(result_type_rejects_boolean_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  EXPECT_FALSE(sourcemeta::core::mcp_resolve_result_type(
                   version, sourcemeta::core::JSON{false})
                   .has_value());
}

TEST(result_type_defaults_to_complete_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_EQ(sourcemeta::core::mcp_resolve_result_type(
                version, sourcemeta::core::JSON::make_object())
                .value(),
            "complete");
}

TEST(result_type_rejects_unnegotiated_extension_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  const auto custom{sourcemeta::core::parse_json(
      R"JSON({ "resultType": "org.example/custom" })JSON")};
  EXPECT_FALSE(
      sourcemeta::core::mcp_resolve_result_type(version, custom).has_value());
}

TEST(result_type_negotiated_extension_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  const std::array<sourcemeta::core::JSON::StringView, 1> extensions{
      {"org.example/custom"}};
  const auto custom{sourcemeta::core::parse_json(
      R"JSON({ "resultType": "org.example/custom" })JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_resolve_result_type(version, custom, extensions)
          .has_value(),
      false);
}

TEST(result_type_input_required_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  const auto interim{sourcemeta::core::parse_json(
      R"JSON({ "resultType": "input_required" })JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_resolve_result_type(version, interim).has_value(),
      false);
}

TEST(result_type_rejects_boolean_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_FALSE(sourcemeta::core::mcp_resolve_result_type(
                   version, sourcemeta::core::JSON{false})
                   .has_value());
}

TEST(result_type_defaults_to_complete_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_EQ(sourcemeta::core::mcp_resolve_result_type(
                version, sourcemeta::core::JSON::make_object())
                .value(),
            "complete");
}

TEST(result_type_rejects_unnegotiated_extension_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  const auto custom{sourcemeta::core::parse_json(
      R"JSON({ "resultType": "org.example/custom" })JSON")};
  EXPECT_FALSE(
      sourcemeta::core::mcp_resolve_result_type(version, custom).has_value());
}

TEST(result_type_negotiated_extension_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  const std::array<sourcemeta::core::JSON::StringView, 1> extensions{
      {"org.example/custom"}};
  const auto custom{sourcemeta::core::parse_json(
      R"JSON({ "resultType": "org.example/custom" })JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_resolve_result_type(version, custom, extensions)
          .value(),
      "org.example/custom");
}

TEST(result_type_input_required_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  const auto interim{sourcemeta::core::parse_json(
      R"JSON({ "resultType": "input_required" })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_resolve_result_type(version, interim).value(),
            "input_required");
}

TEST(result_type_rejects_boolean_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_FALSE(sourcemeta::core::mcp_resolve_result_type(
                   version, sourcemeta::core::JSON{false})
                   .has_value());
}

TEST(empty_result_rejects_null_id_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON{nullptr}),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_null_id_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_error(
                         version, sourcemeta::core::JSON{nullptr}, "error"),
                     "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_boolean_id_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON{true}),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_boolean_id_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_error(
                         version, sourcemeta::core::JSON{true}, "error"),
                     "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_real_id_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON{1.5}),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_real_id_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_error(
                         version, sourcemeta::core::JSON{1.5}, "error"),
                     "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_array_id_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON::make_array()),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_array_id_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_error(
          version, sourcemeta::core::JSON::make_array(), "error"),
      "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_object_id_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON::make_object()),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_object_id_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_error(
          version, sourcemeta::core::JSON::make_object(), "error"),
      "MCP identifiers must be strings or integers");
}

TEST(empty_result_accepts_zero_id_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                version, sourcemeta::core::JSON{0}),
            sourcemeta::core::parse_json(
                R"JSON({ "jsonrpc": "2.0", "id": 0, "result": {} })JSON"));
}

TEST(empty_result_accepts_empty_string_id_2025_03_26) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_03_26};
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                version, sourcemeta::core::JSON{""}),
            sourcemeta::core::parse_json(
                R"JSON({ "jsonrpc": "2.0", "id": "", "result": {} })JSON"));
}

TEST(empty_result_rejects_null_id_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON{nullptr}),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_null_id_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_error(
                         version, sourcemeta::core::JSON{nullptr}, "error"),
                     "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_boolean_id_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON{true}),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_boolean_id_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_error(
                         version, sourcemeta::core::JSON{true}, "error"),
                     "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_real_id_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON{1.5}),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_real_id_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_error(
                         version, sourcemeta::core::JSON{1.5}, "error"),
                     "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_array_id_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON::make_array()),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_array_id_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_error(
          version, sourcemeta::core::JSON::make_array(), "error"),
      "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_object_id_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON::make_object()),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_object_id_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_error(
          version, sourcemeta::core::JSON::make_object(), "error"),
      "MCP identifiers must be strings or integers");
}

TEST(empty_result_accepts_zero_id_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                version, sourcemeta::core::JSON{0}),
            sourcemeta::core::parse_json(
                R"JSON({ "jsonrpc": "2.0", "id": 0, "result": {} })JSON"));
}

TEST(empty_result_accepts_empty_string_id_2025_06_18) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_06_18};
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                version, sourcemeta::core::JSON{""}),
            sourcemeta::core::parse_json(
                R"JSON({ "jsonrpc": "2.0", "id": "", "result": {} })JSON"));
}

TEST(empty_result_rejects_null_id_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON{nullptr}),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_null_id_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_error(
                         version, sourcemeta::core::JSON{nullptr}, "error"),
                     "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_boolean_id_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON{true}),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_boolean_id_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_error(
                         version, sourcemeta::core::JSON{true}, "error"),
                     "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_real_id_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON{1.5}),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_real_id_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_error(
                         version, sourcemeta::core::JSON{1.5}, "error"),
                     "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_array_id_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON::make_array()),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_array_id_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_error(
          version, sourcemeta::core::JSON::make_array(), "error"),
      "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_object_id_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON::make_object()),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_object_id_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_error(
          version, sourcemeta::core::JSON::make_object(), "error"),
      "MCP identifiers must be strings or integers");
}

TEST(empty_result_accepts_zero_id_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                version, sourcemeta::core::JSON{0}),
            sourcemeta::core::parse_json(
                R"JSON({ "jsonrpc": "2.0", "id": 0, "result": {} })JSON"));
}

TEST(empty_result_accepts_empty_string_id_2025_11_25) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2025_11_25};
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                version, sourcemeta::core::JSON{""}),
            sourcemeta::core::parse_json(
                R"JSON({ "jsonrpc": "2.0", "id": "", "result": {} })JSON"));
}

TEST(empty_result_rejects_null_id_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON{nullptr}),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_null_id_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_error(
                         version, sourcemeta::core::JSON{nullptr}, "error"),
                     "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_boolean_id_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON{true}),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_boolean_id_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_error(
                         version, sourcemeta::core::JSON{true}, "error"),
                     "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_real_id_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON{1.5}),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_real_id_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_error(
                         version, sourcemeta::core::JSON{1.5}, "error"),
                     "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_array_id_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON::make_array()),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_array_id_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_error(
          version, sourcemeta::core::JSON::make_array(), "error"),
      "MCP identifiers must be strings or integers");
}

TEST(empty_result_rejects_object_id_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON::make_object()),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_error_rejects_object_id_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_error(
          version, sourcemeta::core::JSON::make_object(), "error"),
      "MCP identifiers must be strings or integers");
}

TEST(empty_result_accepts_zero_id_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                version, sourcemeta::core::JSON{0}),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "complete"
    }
  })JSON"));
}

TEST(empty_result_accepts_empty_string_id_2026_07_28) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                version, sourcemeta::core::JSON{""}),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": "",
    "result": {
      "resultType": "complete"
    }
  })JSON"));
}

TEST(initialize_supported_subset) {
  const std::array<sourcemeta::core::JSON::StringView, 1> only{{"2025-03-26"}};
  const auto init{sourcemeta::core::parse_json(
      R"JSON({
        "jsonrpc": "2.0",
        "id": 0,
        "method": "initialize",
        "params": {
          "protocolVersion": "unknown",
          "capabilities": {},
          "clientInfo": { "name": "client", "version": "1" }
        }
      })JSON")};
  const auto result{sourcemeta::core::mcp_make_initialize_response(
      init, {}, {.name = "server", .version = "1"}, only)};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "protocolVersion": "2025-03-26",
      "capabilities": {},
      "serverInfo": {
        "name": "server",
        "version": "1"
      }
    }
  })JSON"));
}

TEST(initialize_missing_client_info) {
  const std::array<sourcemeta::core::JSON::StringView, 1> only{{"2025-03-26"}};
  const auto init{sourcemeta::core::parse_json(
      R"JSON({
        "jsonrpc": "2.0",
        "id": 0,
        "method": "initialize",
        "params": {
          "protocolVersion": "unknown",
          "capabilities": {},
          "clientInfo": { "name": "client", "version": "1" }
        }
      })JSON")};
  auto invalid{init};
  invalid.at("params").erase("clientInfo");
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                invalid, {}, {"server", "1"}, only),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "error": {
      "code": -32602,
      "message": "Invalid params"
    }
  })JSON"));
}

TEST(initialize_invalid_identifier) {
  const std::array<sourcemeta::core::JSON::StringView, 1> only{{"2025-03-26"}};
  const auto init{sourcemeta::core::parse_json(
      R"JSON({
        "jsonrpc": "2.0",
        "id": 0,
        "method": "initialize",
        "params": {
          "protocolVersion": "unknown",
          "capabilities": {},
          "clientInfo": { "name": "client", "version": "1" }
        }
      })JSON")};

  auto invalid{init};
  invalid.at("params").erase("clientInfo");
  invalid.assign("id", sourcemeta::core::JSON{});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_initialize_response(
                         invalid, {}, {.name = "server", .version = "1"}, only),
                     "This MCP revision requires a readable error identifier");
}

TEST(initialize_rejects_modern_only_support) {
  const auto init{sourcemeta::core::parse_json(
      R"JSON({
        "jsonrpc": "2.0",
        "id": 0,
        "method": "initialize",
        "params": {
          "protocolVersion": "unknown",
          "capabilities": {},
          "clientInfo": { "name": "client", "version": "1" }
        }
      })JSON")};
  const std::array<sourcemeta::core::JSON::StringView, 1> modern_only{
      {"2026-07-28"}};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_initialize_response(
          init, {}, {.name = "server", .version = "1"}, modern_only),
      "No initialization-compatible version is supported");
}

// An absent discriminator means the result is complete, which keeps results
// from earlier revisions readable
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#result-responses
TEST(result_type_of_a_result_without_a_discriminator) {
  EXPECT_EQ(
      sourcemeta::core::mcp_result_type(sourcemeta::core::JSON::make_object()),
      "complete");
}

TEST(result_type_of_an_extension_discriminator) {
  EXPECT_EQ(sourcemeta::core::mcp_result_type(sourcemeta::core::parse_json(
                R"JSON({ "resultType": "example/extension" })JSON")),
            "example/extension");
}

TEST(result_type_of_a_non_object) {
  EXPECT_FALSE(
      sourcemeta::core::mcp_result_type(sourcemeta::core::JSON{nullptr})
          .has_value());
}

TEST(result_type_of_a_non_string_discriminator) {
  EXPECT_FALSE(
      sourcemeta::core::mcp_result_type(
          sourcemeta::core::parse_json(R"JSON({ "resultType": false })JSON"))
          .has_value());
}

TEST(decorate_result_rejects_an_interim_result) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_decorate_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(
              R"JSON({
                "resultType": "input_required",
                "requestState": "s"
              })JSON")),
      "The complete-result decorator cannot construct interim or extension "
      "results");
}

TEST(decorate_result_rejects_an_extension_result) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_decorate_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(
              R"JSON({ "resultType": "unknown" })JSON")),
      "The complete-result decorator cannot construct interim or extension "
      "results");
}

TEST(decorate_cacheable_result_rejects_an_interim_result) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_decorate_cacheable_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(
              R"JSON({
                "resultType": "input_required",
                "requestState": "s"
              })JSON"),
          {}, "resources/read"),
      "The complete-result decorator cannot construct interim or extension "
      "results");
}

TEST(decorate_cacheable_result_rejects_an_extension_result) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_decorate_cacheable_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(
              R"JSON({ "resultType": "unknown" })JSON"),
          {}, "resources/read"),
      "The complete-result decorator cannot construct interim or extension "
      "results");
}

// Caching hints belong to the six cacheable operations and nowhere else
// https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/caching#cacheable-results
TEST(decorate_cacheable_result_rejects_a_non_cacheable_operation) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_decorate_cacheable_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON::make_object(), {},
                         "tools/call"),
                     "Operation is not cacheable");
}

// A time to live is a count of milliseconds, so a negative hint becomes an
// immediately stale one
// https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/caching#time-to-live-ttl-field
// The schema bounds the hint below by zero, so a negative one is refused
// https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/caching#cacheable-results
TEST(decorate_cacheable_result_rejects_a_negative_time_to_live) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_decorate_cacheable_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::JSON::make_object(),
          {.ttl_ms = -4, .scope = sourcemeta::core::MCPCacheScope::Private},
          "resources/read"),
      "A cache time to live cannot be negative");
}

TEST(decorate_result_rejects_incomplete_server_information) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_decorate_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/serverInfo": { "name": "server" }
    }
  })JSON")),
                     "Invalid server information");
}

// A tool's input schema declares an object at its root
// https://modelcontextprotocol.io/specification/2026-07-28/schema#tool
TEST(tool_descriptor_rejects_a_non_object_schema_2025_03_26) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_descriptor(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "tool", "",
          sourcemeta::core::parse_json(R"JSON({ "type": "string" })JSON")),
      "Invalid MCP tool descriptor");
}

TEST(tool_descriptor_rejects_a_non_object_schema_2025_06_18) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_descriptor(
          sourcemeta::core::MCPProtocolVersion::V_2025_06_18, "tool", "",
          sourcemeta::core::parse_json(R"JSON({ "type": "string" })JSON")),
      "Invalid MCP tool descriptor");
}

TEST(tool_descriptor_rejects_a_non_object_schema_2025_11_25) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_descriptor(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "tool", "",
          sourcemeta::core::parse_json(R"JSON({ "type": "string" })JSON")),
      "Invalid MCP tool descriptor");
}

TEST(tool_descriptor_rejects_a_non_object_schema_2026_07_28) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_descriptor(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tool", "",
          sourcemeta::core::parse_json(R"JSON({ "type": "string" })JSON")),
      "Invalid MCP tool descriptor");
}

TEST(resources_list_result_accepts_integral_real_size) {
  const auto entries{sourcemeta::core::parse_json(R"JSON([
    { "name": "x", "uri": "file:///x", "size": 42.0 }
  ])JSON")};
  const auto result{sourcemeta::core::mcp_make_resources_list_result(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, entries, std::nullopt,
      {})};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [
      {
        "name": "x",
        "uri": "file:///x",
        "size": 42.0
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(resources_list_result_accepts_integral_decimal_size) {
  const auto entries{sourcemeta::core::parse_json(R"JSON([
    { "name": "x", "uri": "file:///x", "size": 18446744073709551617 }
  ])JSON")};
  const auto result{sourcemeta::core::mcp_make_resources_list_result(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, entries, std::nullopt,
      {})};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [
      {
        "name": "x",
        "uri": "file:///x",
        "size": 18446744073709551617
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(resources_list_result_rejects_negative_integral_real_size) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
            { "name": "x", "uri": "file:///x", "size": -42.0 }
          ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_fractional_decimal_size) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
            { "name": "x", "uri": "file:///x", "size": 42.00000000000000000001 }
          ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_nameless_resource_2025_03_26) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resources_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
          sourcemeta::core::parse_json(R"JSON([ { "uri": "file:///x" } ])JSON"),
          std::nullopt, {}),
      "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_nameless_resource_2025_06_18) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resources_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
          sourcemeta::core::parse_json(R"JSON([ { "uri": "file:///x" } ])JSON"),
          std::nullopt, {}),
      "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_nameless_resource_2025_11_25) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resources_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::parse_json(R"JSON([ { "uri": "file:///x" } ])JSON"),
          std::nullopt, {}),
      "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_nameless_resource_2026_07_28) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resources_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(R"JSON([ { "uri": "file:///x" } ])JSON"),
          std::nullopt, {}),
      "Invalid MCP resource descriptor entry");
}

TEST(prompts_list_result_rejects_a_non_string_argument_name_2025_03_26) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                         sourcemeta::core::parse_json(
                             R"JSON([
                {
                  "name": "prompt",
                  "arguments": [ { "name": 3 } ]
                }
              ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

TEST(prompts_list_result_rejects_a_non_string_argument_name_2025_06_18) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                         sourcemeta::core::parse_json(
                             R"JSON([
                {
                  "name": "prompt",
                  "arguments": [ { "name": 3 } ]
                }
              ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

TEST(prompts_list_result_rejects_a_non_string_argument_name_2025_11_25) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         sourcemeta::core::parse_json(
                             R"JSON([
                {
                  "name": "prompt",
                  "arguments": [ { "name": 3 } ]
                }
              ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

TEST(prompts_list_result_rejects_a_non_string_argument_name_2026_07_28) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                {
                  "name": "prompt",
                  "arguments": [ { "name": 3 } ]
                }
              ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

TEST(resources_read_result_rejects_a_non_string_blob_2025_03_26) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resources_read_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
          sourcemeta::core::parse_json(
              R"JSON([ { "uri": "file:///x", "blob": false } ])JSON"),
          {}),
      "Invalid MCP resource contents entry");
}

TEST(resources_read_result_rejects_a_non_string_blob_2025_06_18) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resources_read_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
          sourcemeta::core::parse_json(
              R"JSON([ { "uri": "file:///x", "blob": false } ])JSON"),
          {}),
      "Invalid MCP resource contents entry");
}

TEST(resources_read_result_rejects_a_non_string_blob_2025_11_25) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resources_read_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::parse_json(
              R"JSON([ { "uri": "file:///x", "blob": false } ])JSON"),
          {}),
      "Invalid MCP resource contents entry");
}

TEST(resources_read_result_rejects_a_non_string_blob_2026_07_28) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resources_read_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(
              R"JSON([ { "uri": "file:///x", "blob": false } ])JSON"),
          {}),
      "Invalid MCP resource contents entry");
}

TEST(tool_success_rejects_a_non_string_text_block_2025_03_26) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_success(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
          sourcemeta::core::JSON{0}, sourcemeta::core::JSON::make_object(),
          sourcemeta::core::parse_json(
              R"JSON([ { "type": "text", "text": false } ])JSON")),
      "Invalid MCP content block");
}

TEST(tool_success_rejects_a_non_string_text_block_2025_06_18) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_success(
          sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
          sourcemeta::core::JSON{0}, sourcemeta::core::JSON::make_object(),
          sourcemeta::core::parse_json(
              R"JSON([ { "type": "text", "text": false } ])JSON")),
      "Invalid MCP content block");
}

TEST(tool_success_rejects_a_non_string_text_block_2025_11_25) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_success(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON{0}, sourcemeta::core::JSON::make_object(),
          sourcemeta::core::parse_json(
              R"JSON([ { "type": "text", "text": false } ])JSON")),
      "Invalid MCP content block");
}

TEST(tool_success_rejects_a_non_string_text_block_2026_07_28) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_success(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::JSON{0}, sourcemeta::core::JSON::make_object(),
          sourcemeta::core::parse_json(
              R"JSON([ { "type": "text", "text": false } ])JSON")),
      "Invalid MCP content block");
}

// A prompt message speaks as the user or as the assistant
// https://modelcontextprotocol.io/specification/2026-07-28/schema#promptmessage
TEST(prompts_get_result_rejects_an_unknown_role_2025_03_26) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_get_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "",
                         sourcemeta::core::parse_json(R"JSON([
    {
      "role": "system",
      "content": { "type": "text", "text": "hi" }
    }
  ])JSON")),
                     "Invalid prompt message");
}

TEST(prompts_get_result_rejects_an_unknown_role_2025_06_18) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_get_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_06_18, "",
                         sourcemeta::core::parse_json(R"JSON([
    {
      "role": "system",
      "content": { "type": "text", "text": "hi" }
    }
  ])JSON")),
                     "Invalid prompt message");
}

TEST(prompts_get_result_rejects_an_unknown_role_2025_11_25) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_get_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "",
                         sourcemeta::core::parse_json(R"JSON([
    {
      "role": "system",
      "content": { "type": "text", "text": "hi" }
    }
  ])JSON")),
                     "Invalid prompt message");
}

TEST(prompts_get_result_rejects_an_unknown_role_2026_07_28) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_get_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "",
                         sourcemeta::core::parse_json(R"JSON([
    {
      "role": "system",
      "content": { "type": "text", "text": "hi" }
    }
  ])JSON")),
                     "Invalid prompt message");
}

// Structured content became an object only from 2025-06-18, and
// 2026-07-28 allows any JSON value again
// https://modelcontextprotocol.io/specification/2026-07-28/schema#calltoolresult
TEST(tool_success_rejects_an_array_structured_content_on_2025_06_18) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                         sourcemeta::core::JSON{0},
                         sourcemeta::core::JSON::make_array()),
                     "Legacy structuredContent must be an object");
}

TEST(tool_success_rejects_an_array_structured_content_on_2025_11_25) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         sourcemeta::core::JSON{0},
                         sourcemeta::core::JSON::make_array()),
                     "Legacy structuredContent must be an object");
}

TEST(tool_descriptor_rejects_a_non_object_output_schema_on_2025_06_18) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_descriptor(
          sourcemeta::core::MCPProtocolVersion::V_2025_06_18, "tool", "",
          sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON"),
          sourcemeta::core::parse_json(R"JSON({ "type": "string" })JSON")),
      "Invalid MCP tool descriptor");
}

TEST(tool_descriptor_rejects_a_non_object_output_schema_on_2025_11_25) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_descriptor(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "tool", "",
          sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON"),
          sourcemeta::core::parse_json(R"JSON({ "type": "string" })JSON")),
      "Invalid MCP tool descriptor");
}

TEST(tool_success_accepts_null_structured_content_on_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON(null)JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [
        {
          "type": "text",
          "text": "null"
        }
      ],
      "structuredContent": null,
      "isError": false,
      "resultType": "complete"
    }
  })JSON"));
}

TEST(tool_success_accepts_a_boolean_structured_content_on_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON(true)JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [
        {
          "type": "text",
          "text": "true"
        }
      ],
      "structuredContent": true,
      "isError": false,
      "resultType": "complete"
    }
  })JSON"));
}

TEST(tool_success_accepts_an_integer_structured_content_on_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON(5)JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [
        {
          "type": "text",
          "text": "5"
        }
      ],
      "structuredContent": 5,
      "isError": false,
      "resultType": "complete"
    }
  })JSON"));
}

TEST(tool_success_accepts_a_string_structured_content_on_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON("text")JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [
        {
          "type": "text",
          "text": "\"text\""
        }
      ],
      "structuredContent": "text",
      "isError": false,
      "resultType": "complete"
    }
  })JSON"));
}

TEST(tool_success_accepts_an_array_structured_content_on_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON([])JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [
        {
          "type": "text",
          "text": "[]"
        }
      ],
      "structuredContent": [],
      "isError": false,
      "resultType": "complete"
    }
  })JSON"));
}

// A completion result carries at most 100 values
// https://modelcontextprotocol.io/specification/2026-07-28/schema#completeresult
TEST(completion_result_rejects_more_than_one_hundred_values) {
  auto values{sourcemeta::core::JSON::make_array()};
  for (std::size_t index = 0; index < 101; ++index) {
    values.push_back(sourcemeta::core::JSON{"value"});
  }
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_completion_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         values, std::nullopt, std::nullopt),
                     "At most 100 completion values are permitted");
}

TEST(completion_result_accepts_exactly_one_hundred_values) {
  auto values{sourcemeta::core::JSON::make_array()};
  for (std::size_t index = 0; index < 100; ++index) {
    values.push_back(sourcemeta::core::JSON{"value"});
  }
  auto completion{sourcemeta::core::JSON::make_object()};
  completion.assign("values", values);
  auto expected{sourcemeta::core::JSON::make_object()};
  expected.assign("resultType", sourcemeta::core::JSON{"complete"});
  expected.assign("completion", std::move(completion));
  EXPECT_EQ(sourcemeta::core::mcp_make_completion_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, values,
                std::nullopt, std::nullopt),
            expected);
}

// A total may exceed the values actually sent, so it may never fall below them
// https://modelcontextprotocol.io/specification/2026-07-28/schema#completeresult
TEST(completion_result_rejects_a_total_below_the_value_count) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_completion_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([ "value" ])JSON"),
                         0, false),
                     "Invalid completion total");
}

TEST(completion_result_rejects_a_negative_total_2025_03_26) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_completion_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                         sourcemeta::core::JSON::make_array(), -1, false),
                     "Invalid completion total");
}

TEST(completion_result_rejects_a_negative_total_2025_06_18) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_completion_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                         sourcemeta::core::JSON::make_array(), -1, false),
                     "Invalid completion total");
}

TEST(completion_result_rejects_a_negative_total_2025_11_25) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_completion_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         sourcemeta::core::JSON::make_array(), -1, false),
                     "Invalid completion total");
}

TEST(completion_result_rejects_a_negative_total_2026_07_28) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_completion_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON::make_array(), -1, false),
                     "Invalid completion total");
}

TEST(completion_result_with_a_zero_total_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_completion_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                sourcemeta::core::JSON::make_array(), 0, false),
            sourcemeta::core::parse_json(R"JSON({
    "completion": { "values": [], "total": 0, "hasMore": false }
  })JSON"));
}

TEST(completion_result_with_a_zero_total_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_completion_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                sourcemeta::core::JSON::make_array(), 0, false),
            sourcemeta::core::parse_json(R"JSON({
    "completion": { "values": [], "total": 0, "hasMore": false }
  })JSON"));
}

TEST(completion_result_with_a_zero_total_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_completion_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::JSON::make_array(), 0, false),
            sourcemeta::core::parse_json(R"JSON({
    "completion": { "values": [], "total": 0, "hasMore": false }
  })JSON"));
}

TEST(completion_result_with_a_zero_total_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_completion_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON::make_array(), 0, false),
            sourcemeta::core::parse_json(R"JSON({
    "completion": { "values": [], "total": 0, "hasMore": false },
    "resultType": "complete"
  })JSON"));
}

TEST(completion_result_with_the_maximum_total) {
  constexpr auto MAXIMUM{std::numeric_limits<std::int64_t>::max()};
  EXPECT_EQ(sourcemeta::core::mcp_make_completion_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([ "value" ])JSON"), MAXIMUM,
                false),
            sourcemeta::core::parse_json(R"JSON({
    "completion": {
      "values": [ "value" ],
      "total": 9223372036854775807,
      "hasMore": false
    },
    "resultType": "complete"
  })JSON"));
}

// A server asks for roots, elicitation or sampling, and nothing else
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr#inputrequiredresult
TEST(input_required_result_with_a_roots_request) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(
                    R"JSON({ "r": { "method": "roots/list" } })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "roots/list"
        }
      }
    }
  })JSON"));
}

TEST(input_required_result_with_a_url_elicitation) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "mode": "url",
        "message": "visit",
        "url": "https://example.com"
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "elicitation/create",
          "params": {
            "mode": "url",
            "message": "visit",
            "url": "https://example.com"
          }
        }
      }
    }
  })JSON"));
}

// The user navigates to this address out of band, so a reference that only
// resolves against some base is not one they can be sent to
// https://modelcontextprotocol.io/specification/2026-07-28/client/elicitation#url-mode-elicitation-requests
TEST(input_required_result_rejects_a_relative_elicitation_url) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "mode": "url",
        "message": "visit",
        "url": "/ui/set_api_key"
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_malformed_elicitation_url) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "mode": "url",
        "message": "visit",
        "url": "http://[not a host]/x"
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// The specification restricts the scheme no further than requiring a URL, so
// a destination outside the web is still one a user can be sent to
TEST(input_required_result_accepts_a_non_web_elicitation_url) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "mode": "url",
        "message": "visit",
        "url": "ftp://files.example.com/form"
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "elicitation/create",
          "params": {
            "mode": "url",
            "message": "visit",
            "url": "ftp://files.example.com/form"
          }
        }
      }
    }
  })JSON"));
}

TEST(input_required_result_with_a_form_elicitation) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "choose",
        "requestedSchema": {
          "type": "object",
          "properties": {
            "choice": {
              "type": "array",
              "items": { "type": "string", "enum": [ "a" ] }
            }
          }
        }
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "elicitation/create",
          "params": {
            "message": "choose",
            "requestedSchema": {
              "type": "object",
              "properties": {
                "choice": {
                  "type": "array",
                  "items": {
                    "type": "string",
                    "enum": [ "a" ]
                  }
                }
              }
            }
          }
        }
      }
    }
  })JSON"));
}

TEST(input_required_result_with_a_sampling_request) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use",
              "id": "call",
              "name": "tool",
              "input": {}
            }
          },
          {
            "role": "user",
            "content": {
              "type": "tool_result",
              "toolUseId": "call",
              "content": [ { "type": "text", "text": "ok" } ]
            }
          }
        ],
        "tools": [
          {
            "name": "tool",
            "inputSchema": { "type": "object" }
          }
        ],
        "toolChoice": { "mode": "auto" }
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 10,
            "messages": [
              {
                "role": "assistant",
                "content": {
                  "type": "tool_use",
                  "id": "call",
                  "name": "tool",
                  "input": {}
                }
              },
              {
                "role": "user",
                "content": {
                  "type": "tool_result",
                  "toolUseId": "call",
                  "content": [
                    {
                      "type": "text",
                      "text": "ok"
                    }
                  ]
                }
              }
            ],
            "tools": [
              {
                "name": "tool",
                "inputSchema": {
                  "type": "object"
                }
              }
            ],
            "toolChoice": {
              "mode": "auto"
            }
          }
        }
      }
    }
  })JSON"));
}

TEST(input_required_result_rejects_non_object_roots_parameters) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({
                "r": { "method": "roots/list", "params": false }
              })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// An elicitation form describes an object of fields
// https://modelcontextprotocol.io/specification/2026-07-28/client/elicitation
TEST(input_required_result_rejects_a_non_object_elicitation_schema) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "choose",
        "requestedSchema": { "type": "array" }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A form names the fields it asks for, so the property map is mandatory
// https://modelcontextprotocol.io/specification/2026-07-28/schema#elicitrequestformparams
TEST(input_required_result_rejects_an_elicitation_schema_without_properties) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "choose",
        "requestedSchema": { "type": "object" }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_non_object_elicitation_properties) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "choose",
        "requestedSchema": { "type": "object", "properties": [] }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// What a property contains is a schema, which this module does not interpret,
// so a nested object is accepted here and left for a schema validator
TEST(input_required_result_accepts_an_uninterpreted_property_schema) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  const auto envelope{sourcemeta::core::mcp_make_input_required_response(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/call",
      sourcemeta::core::JSON{0}, sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "choose",
        "requestedSchema": {
          "type": "object",
          "properties": { "nested": { "type": "object" } }
        }
      }
    }
  })JSON"),
      std::nullopt, capabilities)};
  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "elicitation/create",
          "params": {
            "message": "choose",
            "requestedSchema": {
              "type": "object",
              "properties": {
                "nested": {
                  "type": "object"
                }
              }
            }
          }
        }
      }
    }
  })JSON"));
}

// An optional member the caller leaves empty is absent rather than present and
// empty, consistently across the descriptor and contents builders
// https://modelcontextprotocol.io/specification/2026-07-28/schema#resource
TEST(make_resource_omits_an_empty_mime_type) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "file:///a",
                "a", ""),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "a"
  })JSON"));
}

TEST(make_resource_template_omits_an_empty_description_and_mime_type) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_template(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "file:///{path}", "Files", "", ""),
            sourcemeta::core::parse_json(R"JSON({
    "uriTemplate": "file:///{path}",
    "name": "Files"
  })JSON"));
}

TEST(make_tool_descriptor_omits_an_empty_description) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_tool_descriptor(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "calc", "",
          sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON")),
      sourcemeta::core::parse_json(R"JSON({
    "name": "calc",
    "inputSchema": { "type": "object" },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON"));
}

TEST(make_resource_text_content_omits_an_empty_mime_type) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_text_content("file:///a", "",
                                                             "Hello"),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "text": "Hello"
  })JSON"));
}

TEST(make_resource_blob_content_omits_an_empty_mime_type) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_resource_blob_content("file:///a", "", "YWJj"),
      sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "blob": "YWJj"
  })JSON"));
}

// A server identifies itself on every result it sends, including the interim
// and subscription results whose own result type rules out the complete-result
// decorator
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#responses
TEST(tool_success_carries_server_information_2026_07_28) {
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0"};
  const auto identifier{sourcemeta::core::JSON{1}};
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, identifier,
                sourcemeta::core::parse_json(R"JSON({ "ok": true })JSON"),
                server),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "content": [ { "type": "text", "text": "{\n  \"ok\": true\n}" } ],
      "structuredContent": { "ok": true },
      "isError": false,
      "resultType": "complete",
      "_meta": {
        "io.modelcontextprotocol/serverInfo": {
          "name": "srv",
          "version": "1.0.0"
        }
      }
    }
  })JSON"));
}

TEST(tool_error_carries_server_information_2026_07_28) {
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0"};
  const auto identifier{sourcemeta::core::JSON{2}};
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, identifier,
                "Nope", server),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 2,
    "result": {
      "content": [ { "type": "text", "text": "Nope" } ],
      "isError": true,
      "resultType": "complete",
      "_meta": {
        "io.modelcontextprotocol/serverInfo": {
          "name": "srv",
          "version": "1.0.0"
        }
      }
    }
  })JSON"));
}

TEST(tool_success_ignores_server_information_on_2025_11_25) {
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0"};
  const auto identifier{sourcemeta::core::JSON{1}};
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, identifier,
                sourcemeta::core::parse_json(R"JSON({ "ok": true })JSON"),
                server),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "content": [ { "type": "text", "text": "{\n  \"ok\": true\n}" } ],
      "structuredContent": { "ok": true },
      "isError": false
    }
  })JSON"));
}

TEST(input_required_result_carries_server_information) {
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0"};
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{50}, std::nullopt, "token",
                sourcemeta::core::MCPClientCapabilities{}, server),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 50,
    "result": {
      "resultType": "input_required",
      "requestState": "token",
      "_meta": {
        "io.modelcontextprotocol/serverInfo": {
          "name": "srv",
          "version": "1.0.0"
        }
      }
    }
  })JSON"));
}

TEST(subscription_close_result_carries_server_information) {
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0"};
  EXPECT_EQ(sourcemeta::core::mcp_make_subscription_close_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{"sub-1"}, server),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": "sub-1",
    "result": {
      "resultType": "complete",
      "_meta": {
        "io.modelcontextprotocol/subscriptionId": "sub-1",
        "io.modelcontextprotocol/serverInfo": {
          "name": "srv",
          "version": "1.0.0"
        }
      }
    }
  })JSON"));
}

// A sampling message carries text, an image, audio or a tool exchange
// https://modelcontextprotocol.io/specification/2026-07-28/schema#samplingmessage
TEST(input_required_result_rejects_a_resource_link_sampling_message) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [
          {
            "role": "user",
            "content": {
              "type": "resource_link",
              "uri": "x",
              "name": "x"
            }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// The nested requests a server composes here are ones it sends, so the data it
// puts in a sampled image block is held to the encoding the revision asks for
// https://modelcontextprotocol.io/specification/2026-07-28/server/prompts
TEST(input_required_result_rejects_sampled_image_data_without_padding) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [
          {
            "role": "user",
            "content": {
              "type": "image",
              "data": "aGVsbG8",
              "mimeType": "image/png"
            }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_accepts_sampled_image_data_with_padding) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  const auto result{sourcemeta::core::mcp_make_input_required_response(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/call",
      sourcemeta::core::JSON{0}, sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [
          {
            "role": "user",
            "content": {
              "type": "image",
              "data": "aGVsbG8=",
              "mimeType": "image/png"
            }
          }
        ]
      }
    }
  })JSON"),
      std::nullopt, capabilities)};
  EXPECT_EQ(result.at("result").at("resultType"),
            sourcemeta::core::JSON{"input_required"});
}

TEST(input_required_result_rejects_a_non_numeric_temperature) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "temperature": false
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A model preference priority is normalized between zero and one
// https://modelcontextprotocol.io/specification/2026-07-28/schema#modelpreferences
TEST(input_required_result_rejects_an_out_of_range_model_priority) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "modelPreferences": { "costPriority": 2 }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_an_unknown_tool_choice_mode) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "toolChoice": { "mode": "bad" }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// Only a tool call, a resource read and a prompt get may answer with an
// interim result
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr#supported-requests
TEST(input_required_result_rejects_tools_list) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/list", sourcemeta::core::JSON{0}, std::nullopt,
                         "token", {}),
                     "Operation does not support MRTR");
}

TEST(input_required_result_rejects_prompts_list) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "prompts/list", sourcemeta::core::JSON{0},
                         std::nullopt, "token", {}),
                     "Operation does not support MRTR");
}

TEST(input_required_result_rejects_server_discover) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "server/discover", sourcemeta::core::JSON{0},
                         std::nullopt, "token", {}),
                     "Operation does not support MRTR");
}

TEST(input_required_result_rejects_2025_03_26) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                         "tools/call", sourcemeta::core::JSON{0}, std::nullopt,
                         "token", {}),
                     "MRTR requires MCP 2026-07-28");
}

TEST(input_required_result_rejects_2025_06_18) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                         "tools/call", sourcemeta::core::JSON{0}, std::nullopt,
                         "token", {}),
                     "MRTR requires MCP 2026-07-28");
}

TEST(input_required_result_rejects_2025_11_25) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         "tools/call", sourcemeta::core::JSON{0}, std::nullopt,
                         "token", {}),
                     "MRTR requires MCP 2026-07-28");
}

// An interim result carries input requests, a state token, or both
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr#inputrequiredresult
TEST(input_required_result_requires_requests_or_state) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0}, std::nullopt,
                         std::nullopt, {}),
                     "An interim result requires input or state");
}

// The client echoes the state token back on the request that continues the
// operation
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr#client-requirements-basic-workflow
TEST(request_state_of_a_continuation) {
  const auto continuation{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "method": "tools/call",
    "params": { "requestState": "s", "inputResponses": {} }
  })JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_request_state(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, continuation)
          .value(),
      "s");
}

TEST(request_state_on_2025_11_25) {
  const auto continuation{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "method": "tools/call",
    "params": { "requestState": "s", "inputResponses": {} }
  })JSON")};
  EXPECT_FALSE(
      sourcemeta::core::mcp_request_state(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, continuation)
          .has_value());
}

TEST(request_input_responses_of_a_non_mrtr_method) {
  const auto continuation{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "method": "tools/list",
    "params": { "requestState": "s", "inputResponses": {} }
  })JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_request_input_responses(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, continuation),
      nullptr);
}

TEST(make_empty_result_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                sourcemeta::core::JSON{0}),
            sourcemeta::core::parse_json(
                R"JSON({ "jsonrpc": "2.0", "id": 0, "result": {} })JSON"));
}

TEST(make_empty_result_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                sourcemeta::core::JSON{0}),
            sourcemeta::core::parse_json(
                R"JSON({ "jsonrpc": "2.0", "id": 0, "result": {} })JSON"));
}

TEST(make_empty_result_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::JSON{0}),
            sourcemeta::core::parse_json(
                R"JSON({ "jsonrpc": "2.0", "id": 0, "result": {} })JSON"));
}

TEST(make_empty_result_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{0}),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": { "resultType": "complete" }
  })JSON"));
}

TEST(make_tool_success_from_a_structured_payload_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({ "value": 1 })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [ { "type": "text", "text": "{\n  \"value\": 1\n}" } ],
      "isError": false
    }
  })JSON"));
}

TEST(make_tool_success_from_a_structured_payload_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({ "value": 1 })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [ { "type": "text", "text": "{\n  \"value\": 1\n}" } ],
      "structuredContent": { "value": 1 },
      "isError": false
    }
  })JSON"));
}

TEST(make_tool_success_from_a_structured_payload_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({ "value": 1 })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [ { "type": "text", "text": "{\n  \"value\": 1\n}" } ],
      "structuredContent": { "value": 1 },
      "isError": false
    }
  })JSON"));
}

TEST(make_tool_success_from_a_structured_payload_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({ "value": 1 })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "complete",
      "content": [ { "type": "text", "text": "{\n  \"value\": 1\n}" } ],
      "structuredContent": { "value": 1 },
      "isError": false
    }
  })JSON"));
}

TEST(make_tool_success_from_content_blocks_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                sourcemeta::core::JSON{0},
                sourcemeta::core::JSON::make_object(),
                sourcemeta::core::parse_json(
                    R"JSON([ { "type": "text", "text": "hello" } ])JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [ { "type": "text", "text": "hello" } ],
      "isError": false
    }
  })JSON"));
}

TEST(make_tool_success_from_content_blocks_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                sourcemeta::core::JSON{0},
                sourcemeta::core::JSON::make_object(),
                sourcemeta::core::parse_json(
                    R"JSON([ { "type": "text", "text": "hello" } ])JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [ { "type": "text", "text": "hello" } ],
      "structuredContent": {},
      "isError": false
    }
  })JSON"));
}

TEST(make_tool_success_from_content_blocks_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::JSON{0},
                sourcemeta::core::JSON::make_object(),
                sourcemeta::core::parse_json(
                    R"JSON([ { "type": "text", "text": "hello" } ])JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [ { "type": "text", "text": "hello" } ],
      "structuredContent": {},
      "isError": false
    }
  })JSON"));
}

TEST(make_tool_success_from_content_blocks_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{0},
                sourcemeta::core::JSON::make_object(),
                sourcemeta::core::parse_json(
                    R"JSON([ { "type": "text", "text": "hello" } ])JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "complete",
      "content": [ { "type": "text", "text": "hello" } ],
      "structuredContent": {},
      "isError": false
    }
  })JSON"));
}

TEST(make_tool_error_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                sourcemeta::core::JSON{0}, "failure"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [ { "type": "text", "text": "failure" } ],
      "isError": true
    }
  })JSON"));
}

TEST(make_tool_error_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                sourcemeta::core::JSON{0}, "failure"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [ { "type": "text", "text": "failure" } ],
      "isError": true
    }
  })JSON"));
}

TEST(make_tool_error_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_error(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::JSON{0}, "failure"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [ { "type": "text", "text": "failure" } ],
      "isError": true
    }
  })JSON"));
}

TEST(make_tool_error_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_error(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{0}, "failure"),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "complete",
      "content": [ { "type": "text", "text": "failure" } ],
      "isError": true
    }
  })JSON"));
}

TEST(make_tool_descriptor_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "tool",
                "description",
                sourcemeta::core::parse_json(
                    R"JSON({ "type": "object", "properties": {} })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "name": "tool",
    "description": "description",
    "inputSchema": { "type": "object", "properties": {} },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON"));
}

TEST(make_tool_descriptor_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18, "tool",
                "description",
                sourcemeta::core::parse_json(
                    R"JSON({ "type": "object", "properties": {} })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "name": "tool",
    "description": "description",
    "inputSchema": { "type": "object", "properties": {} },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON"));
}

TEST(make_tool_descriptor_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "tool",
                "description",
                sourcemeta::core::parse_json(
                    R"JSON({ "type": "object", "properties": {} })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "name": "tool",
    "description": "description",
    "inputSchema": { "type": "object", "properties": {} },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON"));
}

TEST(make_tool_descriptor_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tool",
                "description",
                sourcemeta::core::parse_json(
                    R"JSON({ "type": "object", "properties": {} })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "name": "tool",
    "description": "description",
    "inputSchema": { "type": "object", "properties": {} },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON"));
}

TEST(make_resource_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                "https://example.com", "resource", "text/plain", "", 10, 0.5),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "https://example.com",
    "name": "resource",
    "mimeType": "text/plain",
    "size": 10,
    "annotations": { "priority": 0.5 }
  })JSON"));
}

TEST(make_resource_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                "https://example.com", "resource", "text/plain", "", 10, 0.5),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "https://example.com",
    "name": "resource",
    "mimeType": "text/plain",
    "size": 10,
    "annotations": { "priority": 0.5 }
  })JSON"));
}

TEST(make_resource_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                "https://example.com", "resource", "text/plain", "", 10, 0.5),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "https://example.com",
    "name": "resource",
    "mimeType": "text/plain",
    "size": 10,
    "annotations": { "priority": 0.5 }
  })JSON"));
}

TEST(make_resource_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "https://example.com", "resource", "text/plain", "", 10, 0.5),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "https://example.com",
    "name": "resource",
    "mimeType": "text/plain",
    "size": 10,
    "annotations": { "priority": 0.5 }
  })JSON"));
}

TEST(make_resource_template_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_template(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                "https://example.com/{name}", "template", "description",
                "text/plain"),
            sourcemeta::core::parse_json(R"JSON({
    "uriTemplate": "https://example.com/{name}",
    "name": "template",
    "description": "description",
    "mimeType": "text/plain"
  })JSON"));
}

TEST(make_resource_template_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_template(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                "https://example.com/{name}", "template", "description",
                "text/plain"),
            sourcemeta::core::parse_json(R"JSON({
    "uriTemplate": "https://example.com/{name}",
    "name": "template",
    "description": "description",
    "mimeType": "text/plain"
  })JSON"));
}

TEST(make_resource_template_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_template(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                "https://example.com/{name}", "template", "description",
                "text/plain"),
            sourcemeta::core::parse_json(R"JSON({
    "uriTemplate": "https://example.com/{name}",
    "name": "template",
    "description": "description",
    "mimeType": "text/plain"
  })JSON"));
}

TEST(make_resource_template_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_template(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "https://example.com/{name}", "template", "description",
                "text/plain"),
            sourcemeta::core::parse_json(R"JSON({
    "uriTemplate": "https://example.com/{name}",
    "name": "template",
    "description": "description",
    "mimeType": "text/plain"
  })JSON"));
}

TEST(make_tools_list_result_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tools_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(
                R"JSON({ "tools": [], "nextCursor": "" })JSON"));
}

TEST(make_tools_list_result_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tools_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(
                R"JSON({ "tools": [], "nextCursor": "" })JSON"));
}

TEST(make_tools_list_result_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tools_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(
                R"JSON({ "tools": [], "nextCursor": "" })JSON"));
}

TEST(make_tools_list_result_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tools_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "tools": [],
    "nextCursor": "",
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(make_resources_list_result_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(
                R"JSON({ "resources": [], "nextCursor": "" })JSON"));
}

TEST(make_resources_list_result_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(
                R"JSON({ "resources": [], "nextCursor": "" })JSON"));
}

TEST(make_resources_list_result_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(
                R"JSON({ "resources": [], "nextCursor": "" })JSON"));
}

TEST(make_resources_list_result_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [],
    "nextCursor": "",
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(make_resource_templates_list_result_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_templates_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(
                R"JSON({ "resourceTemplates": [], "nextCursor": "" })JSON"));
}

TEST(make_resource_templates_list_result_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_templates_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(
                R"JSON({ "resourceTemplates": [], "nextCursor": "" })JSON"));
}

TEST(make_resource_templates_list_result_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_templates_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(
                R"JSON({ "resourceTemplates": [], "nextCursor": "" })JSON"));
}

TEST(make_resource_templates_list_result_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_templates_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resourceTemplates": [],
    "nextCursor": "",
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(make_prompts_list_result_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_prompts_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(
                R"JSON({ "prompts": [], "nextCursor": "" })JSON"));
}

TEST(make_prompts_list_result_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_prompts_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(
                R"JSON({ "prompts": [], "nextCursor": "" })JSON"));
}

TEST(make_prompts_list_result_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_prompts_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(
                R"JSON({ "prompts": [], "nextCursor": "" })JSON"));
}

TEST(make_prompts_list_result_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_prompts_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON::make_array(), "", {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "prompts": [],
    "nextCursor": "",
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(make_resources_read_result_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_read_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                sourcemeta::core::parse_json(
                    R"JSON([
    {
      "uri": "https://example.com",
      "text": "hello"
    }
  ])JSON"),
                {}),
            sourcemeta::core::parse_json(R"JSON({
    "contents": [ { "uri": "https://example.com", "text": "hello" } ]
  })JSON"));
}

TEST(make_resources_read_result_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_read_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                sourcemeta::core::parse_json(
                    R"JSON([
    {
      "uri": "https://example.com",
      "text": "hello"
    }
  ])JSON"),
                {}),
            sourcemeta::core::parse_json(R"JSON({
    "contents": [ { "uri": "https://example.com", "text": "hello" } ]
  })JSON"));
}

TEST(make_resources_read_result_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_read_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::parse_json(
                    R"JSON([
    {
      "uri": "https://example.com",
      "text": "hello"
    }
  ])JSON"),
                {}),
            sourcemeta::core::parse_json(R"JSON({
    "contents": [ { "uri": "https://example.com", "text": "hello" } ]
  })JSON"));
}

TEST(make_resources_read_result_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_read_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(
                    R"JSON([
    {
      "uri": "https://example.com",
      "text": "hello"
    }
  ])JSON"),
                {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "contents": [ { "uri": "https://example.com", "text": "hello" } ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(make_prompts_get_result_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_prompts_get_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                "description", sourcemeta::core::parse_json(R"JSON([
    {
      "role": "user",
      "content": { "type": "text", "text": "hello" }
    }
  ])JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "description": "description",
    "messages": [
      {
        "role": "user",
        "content": { "type": "text", "text": "hello" }
      }
    ]
  })JSON"));
}

TEST(make_prompts_get_result_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_prompts_get_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                "description", sourcemeta::core::parse_json(R"JSON([
    {
      "role": "user",
      "content": { "type": "text", "text": "hello" }
    }
  ])JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "description": "description",
    "messages": [
      {
        "role": "user",
        "content": { "type": "text", "text": "hello" }
      }
    ]
  })JSON"));
}

TEST(make_prompts_get_result_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_prompts_get_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                "description", sourcemeta::core::parse_json(R"JSON([
    {
      "role": "user",
      "content": { "type": "text", "text": "hello" }
    }
  ])JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "description": "description",
    "messages": [
      {
        "role": "user",
        "content": { "type": "text", "text": "hello" }
      }
    ]
  })JSON"));
}

TEST(make_prompts_get_result_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_prompts_get_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "description", sourcemeta::core::parse_json(R"JSON([
    {
      "role": "user",
      "content": { "type": "text", "text": "hello" }
    }
  ])JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "description": "description",
    "messages": [
      {
        "role": "user",
        "content": { "type": "text", "text": "hello" }
      }
    ],
    "resultType": "complete"
  })JSON"));
}

TEST(make_completion_result_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_completion_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                sourcemeta::core::parse_json(R"JSON([ "one", "two" ])JSON"), 3,
                true),
            sourcemeta::core::parse_json(R"JSON({
    "completion": {
      "values": [ "one", "two" ],
      "total": 3,
      "hasMore": true
    }
  })JSON"));
}

TEST(make_completion_result_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_completion_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                sourcemeta::core::parse_json(R"JSON([ "one", "two" ])JSON"), 3,
                true),
            sourcemeta::core::parse_json(R"JSON({
    "completion": {
      "values": [ "one", "two" ],
      "total": 3,
      "hasMore": true
    }
  })JSON"));
}

TEST(make_completion_result_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_completion_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::parse_json(R"JSON([ "one", "two" ])JSON"), 3,
                true),
            sourcemeta::core::parse_json(R"JSON({
    "completion": {
      "values": [ "one", "two" ],
      "total": 3,
      "hasMore": true
    }
  })JSON"));
}

TEST(make_completion_result_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_completion_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([ "one", "two" ])JSON"), 3,
                true),
            sourcemeta::core::parse_json(R"JSON({
    "completion": {
      "values": [ "one", "two" ],
      "total": 3,
      "hasMore": true
    },
    "resultType": "complete"
  })JSON"));
}

TEST(make_resource_link_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_link(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                "https://example.com", "link"),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource_link",
    "uri": "https://example.com",
    "name": "link"
  })JSON"));
}

TEST(make_resource_link_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_link(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                "https://example.com", "link"),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource_link",
    "uri": "https://example.com",
    "name": "link"
  })JSON"));
}

TEST(make_resource_link_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_link(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "https://example.com", "link"),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource_link",
    "uri": "https://example.com",
    "name": "link"
  })JSON"));
}

// Resource link content blocks arrived in 2025-06-18
// https://modelcontextprotocol.io/specification/2026-07-28/schema#resourcelink
TEST(make_resource_link_rejects_2025_03_26) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource_link(
                         sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                         "https://example.com", "link"),
                     "Resource links require MCP 2025-06-18 or later");
}

TEST(make_initialize_result_2025_03_26) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const sourcemeta::core::MCPImplementation server{.name = "server",
                                                   .version = "1",
                                                   .title = "Title",
                                                   .description = "Description",
                                                   .website_url =
                                                       "https://example.com"};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-03-26",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON"),
                {}, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "protocolVersion": "2025-03-26",
      "capabilities": {},
      "serverInfo": { "name": "server", "version": "1" }
    }
  })JSON"));
}

TEST(make_initialize_result_2025_06_18) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const sourcemeta::core::MCPImplementation server{.name = "server",
                                                   .version = "1",
                                                   .title = "Title",
                                                   .description = "Description",
                                                   .website_url =
                                                       "https://example.com"};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-06-18",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON"),
                {}, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "protocolVersion": "2025-06-18",
      "capabilities": {},
      "serverInfo": { "name": "server", "version": "1", "title": "Title" }
    }
  })JSON"));
}

TEST(make_initialize_result_2025_11_25) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const sourcemeta::core::MCPImplementation server{.name = "server",
                                                   .version = "1",
                                                   .title = "Title",
                                                   .description = "Description",
                                                   .website_url =
                                                       "https://example.com"};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON"),
                {}, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": {
        "name": "server",
        "version": "1",
        "title": "Title",
        "description": "Description",
        "websiteUrl": "https://example.com"
      }
    }
  })JSON"));
}

TEST(make_server_discover_result) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const sourcemeta::core::MCPImplementation server{.name = "server",
                                                   .version = "1",
                                                   .title = "Title",
                                                   .description = "Description",
                                                   .website_url =
                                                       "https://example.com"};
  EXPECT_EQ(sourcemeta::core::mcp_make_server_discover_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{0}, {}, server, SUPPORTED,
                "instructions", {}),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "complete",
      "supportedVersions": [
        "2025-03-26",
        "2025-06-18",
        "2025-11-25",
        "2026-07-28"
      ],
      "capabilities": {},
      "_meta": {
        "io.modelcontextprotocol/serverInfo": {
          "name": "server",
          "version": "1",
          "title": "Title",
          "description": "Description",
          "websiteUrl": "https://example.com"
        }
      },
      "instructions": "instructions",
      "ttlMs": 0,
      "cacheScope": "private"
    }
  })JSON"));
}

TEST(make_input_required_result_from_request_state) {
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "resources/read", sourcemeta::core::JSON{0}, std::nullopt,
                "state", {}),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "requestState": "state"
    }
  })JSON"));
}

// The continuation echoes the state token exactly and answers the requests
// the server asked for, while an unrecognized key is ignored
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr#client-requirements-basic-workflow
TEST(validate_continuation_with_every_response_kind) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "roots": { "roots": [ { "uri": "file:///workspace" } ] },
      "form": {
        "action": "accept",
        "content": { "choice": [ "a" ], "accepted": true }
      },
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": { "type": "text", "text": "hello" }
      },
      "unknown": { "ignored": true }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "roots": { "method": "roots/list" },
    "form": { "method": "elicitation/create" },
    "sample": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      "state"));
}

// The format checks apply to what this module builds, never to what a peer
// sends, so a sampled block carrying a loose timestamp and a generic media
// type is still a valid continuation
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#general-fields
TEST(validate_continuation_accepts_loose_formats_from_a_peer) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": {
          "type": "image",
          "data": "AAAA",
          "mimeType": "not a media type",
          "annotations": { "lastModified": "yesterday" }
        }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "sample": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      "state"));
}

// The encoding rule binds whoever puts data in a message, so a sampled block
// coming back from a peer is read as the text it is and an unpadded payload is
// still a valid continuation
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#general-fields
TEST(validate_continuation_accepts_unpadded_sampled_data_from_a_peer) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": {
          "type": "image",
          "data": "aGVsbG8",
          "mimeType": "image/png"
        }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "sample": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      "state"));
}

// The block types a sampled response may carry are text, an image, audio, a
// tool use and a tool result. A resource is not among them, so one is refused
// for its type rather than for anything about the fields on it, which is why
// the format rules never arise for a received resource
// https://modelcontextprotocol.io/specification/2026-07-28/schema#samplingmessagecontentblock
TEST(validate_continuation_rejects_a_resource_link_in_a_sampled_response) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": {
          "type": "resource_link",
          "name": "r",
          "uri": "file:///r"
        }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "sample": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      "state"));
}

TEST(validate_continuation_rejects_a_different_state_token) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "roots": { "roots": [ { "uri": "file:///workspace" } ] },
      "form": {
        "action": "accept",
        "content": { "choice": [ "a" ], "accepted": true }
      },
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": { "type": "text", "text": "hello" }
      },
      "unknown": { "ignored": true }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "roots": { "method": "roots/list" },
    "form": { "method": "elicitation/create" },
    "sample": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      "different"));
}

// A continuation is read for the members it names and the token it echoes,
// and neither reading holds a peer's value to the format this module writes,
// so a token carrying bytes no message can hold is still a continuation and
// still the one an expected token selects
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr
TEST(validate_continuation_accepts_a_state_a_message_could_not_carry) {
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "roots": { "roots": [ { "uri": "file:///workspace" } ] }
    }
  })JSON")};
  parameters.assign("requestState", sourcemeta::core::JSON{"token\xFF"});
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "roots": { "method": "roots/list" }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      "token\xFF"));
}

TEST(validate_continuation_rejects_2025_11_25) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "roots": { "roots": [ { "uri": "file:///workspace" } ] },
      "form": {
        "action": "accept",
        "content": { "choice": [ "a" ], "accepted": true }
      },
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": { "type": "text", "text": "hello" }
      },
      "unknown": { "ignored": true }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "roots": { "method": "roots/list" },
    "form": { "method": "elicitation/create" },
    "sample": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, parameters, prior,
      "state"));
}

// A root is a file URI
// https://modelcontextprotocol.io/specification/2026-07-28/schema#root
TEST(validate_continuation_rejects_a_non_file_root) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "roots": { "roots": [ { "uri": "https://example.com" } ] }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "roots": { "method": "roots/list" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      "state"));
}

// An elicitation is accepted, declined or cancelled
// https://modelcontextprotocol.io/specification/2026-07-28/schema#elicitresult
TEST(validate_continuation_rejects_an_unknown_elicitation_action) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": { "form": { "action": "unknown" } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "form": { "method": "elicitation/create" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      "state"));
}

// A sampling result names the model that produced it
// https://modelcontextprotocol.io/specification/2026-07-28/schema#createmessageresult
TEST(
    validate_continuation_rejects_a_resumed_sampling_response_without_a_model) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "content": { "type": "text", "text": "hello" }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "sample": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      "state"));
}

TEST(validate_continuation_rejects_non_object_responses) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": false
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "roots": { "method": "roots/list" },
    "form": { "method": "elicitation/create" },
    "sample": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      "state"));
}

TEST(validate_continuation_rejects_a_non_string_state_token) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": 1,
    "inputResponses": {}
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "roots": { "method": "roots/list" },
    "form": { "method": "elicitation/create" },
    "sample": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

// A continuation carries responses, a state token, or both
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr#client-requirements-basic-workflow
TEST(validate_continuation_rejects_neither_responses_nor_state) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "roots": { "method": "roots/list" },
    "form": { "method": "elicitation/create" },
    "sample": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(continuation_empty_expected_state) {
  auto value{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    }
  })JSON")};
  value.assign("inputResponses", sourcemeta::core::JSON::make_object());
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, value, prior));
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, value, prior, ""));
  value.assign("requestState", sourcemeta::core::JSON{""});
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, value, prior, ""));
  value.assign("requestState", sourcemeta::core::JSON{"different"});
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, value, prior, ""));
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      sourcemeta::core::JSON{false}, prior, ""));
  value.assign("requestState", sourcemeta::core::JSON{false});
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, value, prior, ""));
}

// A tool's input schema is carried through untouched, so neither a nested
// annotation-looking key nor a reference is interpreted
// https://modelcontextprotocol.io/specification/2026-07-28/schema#tool
TEST(tool_schema_content_is_opaque_2025_03_26) {
  const auto schema{sourcemeta::core::parse_json(R"JSON({
    "type": "object",
    "$defs": { "value": { "type": "string" } },
    "properties": { "name": { "$ref": "#/$defs/value" } },
    "examples": [
      {
        "x-mcp-header": "Not an annotation",
        "properties": { "type": "invalid" }
      }
    ]
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "tool", "",
                schema),
            sourcemeta::core::parse_json(R"JSON({
    "name": "tool",
    "inputSchema": {
      "type": "object",
      "$defs": {
        "value": {
          "type": "string"
        }
      },
      "properties": {
        "name": {
          "$ref": "#/$defs/value"
        }
      },
      "examples": [
        {
          "x-mcp-header": "Not an annotation",
          "properties": {
            "type": "invalid"
          }
        }
      ]
    },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON"));
}

TEST(tool_schema_content_is_opaque_2025_06_18) {
  const auto schema{sourcemeta::core::parse_json(R"JSON({
    "type": "object",
    "$defs": { "value": { "type": "string" } },
    "properties": { "name": { "$ref": "#/$defs/value" } },
    "examples": [
      {
        "x-mcp-header": "Not an annotation",
        "properties": { "type": "invalid" }
      }
    ]
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18, "tool", "",
                schema),
            sourcemeta::core::parse_json(R"JSON({
    "name": "tool",
    "inputSchema": {
      "type": "object",
      "$defs": {
        "value": {
          "type": "string"
        }
      },
      "properties": {
        "name": {
          "$ref": "#/$defs/value"
        }
      },
      "examples": [
        {
          "x-mcp-header": "Not an annotation",
          "properties": {
            "type": "invalid"
          }
        }
      ]
    },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON"));
}

TEST(tool_schema_content_is_opaque_2025_11_25) {
  const auto schema{sourcemeta::core::parse_json(R"JSON({
    "type": "object",
    "$defs": { "value": { "type": "string" } },
    "properties": { "name": { "$ref": "#/$defs/value" } },
    "examples": [
      {
        "x-mcp-header": "Not an annotation",
        "properties": { "type": "invalid" }
      }
    ]
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "tool", "",
                schema),
            sourcemeta::core::parse_json(R"JSON({
    "name": "tool",
    "inputSchema": {
      "type": "object",
      "$defs": {
        "value": {
          "type": "string"
        }
      },
      "properties": {
        "name": {
          "$ref": "#/$defs/value"
        }
      },
      "examples": [
        {
          "x-mcp-header": "Not an annotation",
          "properties": {
            "type": "invalid"
          }
        }
      ]
    },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON"));
}

TEST(tool_schema_content_is_opaque_2026_07_28) {
  const auto schema{sourcemeta::core::parse_json(R"JSON({
    "type": "object",
    "$defs": { "value": { "type": "string" } },
    "properties": { "name": { "$ref": "#/$defs/value" } },
    "examples": [
      {
        "x-mcp-header": "Not an annotation",
        "properties": { "type": "invalid" }
      }
    ]
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tool", "",
                schema),
            sourcemeta::core::parse_json(R"JSON({
    "name": "tool",
    "inputSchema": {
      "type": "object",
      "$defs": {
        "value": {
          "type": "string"
        }
      },
      "properties": {
        "name": {
          "$ref": "#/$defs/value"
        }
      },
      "examples": [
        {
          "x-mcp-header": "Not an annotation",
          "properties": {
            "type": "invalid"
          }
        }
      ]
    },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON"));
}

TEST(make_tool_descriptor_rejects_a_boolean_schema) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_descriptor(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tool", "",
                         sourcemeta::core::parse_json(R"JSON(false)JSON")),
                     "Invalid MCP tool descriptor");
}

TEST(make_tool_descriptor_rejects_a_null_schema) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_descriptor(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tool", "",
                         sourcemeta::core::parse_json(R"JSON(null)JSON")),
                     "Invalid MCP tool descriptor");
}

TEST(make_tool_descriptor_rejects_an_array_schema) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_descriptor(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tool", "",
                         sourcemeta::core::parse_json(R"JSON([])JSON")),
                     "Invalid MCP tool descriptor");
}

TEST(make_tool_descriptor_rejects_an_untyped_object_schema) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_descriptor(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tool", "",
                         sourcemeta::core::parse_json(R"JSON({})JSON")),
                     "Invalid MCP tool descriptor");
}

TEST(make_tool_descriptor_rejects_an_array_type_schema) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_descriptor(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tool", "",
          sourcemeta::core::parse_json(R"JSON({ "type": "array" })JSON")),
      "Invalid MCP tool descriptor");
}

// Form content answers a form elicitation, and a URL elicitation carries no
// content to validate
// https://modelcontextprotocol.io/specification/2026-07-28/client/elicitation
TEST(validate_continuation_accepts_fractional_form_content) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "form": {
        "action": "accept",
        "content": { "value": 1.25, "precise": 1.0 }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "form": {
      "method": "elicitation/create",
      "params": {
        "mode": "form",
        "message": "value",
        "requestedSchema": { "type": "object", "properties": {} }
      }
    }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_content_for_a_url_elicitation) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "form": { "action": "accept", "content": { "value": 1.25 } }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "form": {
      "method": "elicitation/create",
      "params": {
        "mode": "url",
        "message": "value",
        "requestedSchema": { "type": "object", "properties": {} }
      }
    }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_accepts_a_url_elicitation_without_content) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": { "form": { "action": "accept" } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "form": {
      "method": "elicitation/create",
      "params": {
        "mode": "url",
        "message": "value",
        "requestedSchema": { "type": "object", "properties": {} }
      }
    }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_accepts_a_declined_elicitation) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": { "form": { "action": "decline" } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "form": {
      "method": "elicitation/create",
      "params": {
        "mode": "form",
        "message": "value",
        "requestedSchema": { "type": "object", "properties": {} }
      }
    }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_accepts_a_cancelled_form_elicitation) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": { "form": { "action": "cancel" } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "form": {
      "method": "elicitation/create",
      "params": {
        "mode": "form",
        "message": "value",
        "requestedSchema": { "type": "object", "properties": {} }
      }
    }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

// Only an accepted elicitation carries content
// https://modelcontextprotocol.io/specification/2026-07-28/schema#elicitresult
TEST(validate_continuation_rejects_content_on_a_declined_elicitation) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": { "form": { "action": "decline", "content": {} } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "form": {
      "method": "elicitation/create",
      "params": {
        "mode": "form",
        "message": "value",
        "requestedSchema": { "type": "object", "properties": {} }
      }
    }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_content_on_a_cancelled_elicitation) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": { "form": { "action": "cancel", "content": {} } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "form": {
      "method": "elicitation/create",
      "params": {
        "mode": "form",
        "message": "value",
        "requestedSchema": { "type": "object", "properties": {} }
      }
    }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

// A token budget is a number the protocol does not otherwise constrain
// https://modelcontextprotocol.io/specification/2026-07-28/schema#createmessagerequestparams
TEST(input_required_result_accepts_a_fractional_token_budget) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "sample": {
      "method": "sampling/createMessage",
      "params": { "messages": [], "maxTokens": 100.0 }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "sample": {
          "method": "sampling/createMessage",
          "params": {
            "messages": [],
            "maxTokens": 100.0
          }
        }
      }
    }
  })JSON"));
}

TEST(input_required_result_accepts_a_zero_token_budget) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "sample": {
      "method": "sampling/createMessage",
      "params": { "messages": [], "maxTokens": 0 }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "sample": {
          "method": "sampling/createMessage",
          "params": {
            "messages": [],
            "maxTokens": 0
          }
        }
      }
    }
  })JSON"));
}

TEST(input_required_result_accepts_a_negative_token_budget) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "sample": {
      "method": "sampling/createMessage",
      "params": { "messages": [], "maxTokens": -1 }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "sample": {
          "method": "sampling/createMessage",
          "params": {
            "messages": [],
            "maxTokens": -1
          }
        }
      }
    }
  })JSON"));
}

// A title arrived in 2025-06-18 and icons in 2025-11-25, so a descriptor
// built for an earlier revision carries neither
// https://modelcontextprotocol.io/specification/2026-07-28/schema#implementation
TEST(make_resource_with_presentation_and_annotations_2025_03_26) {
  const auto icons{sourcemeta::core::parse_json(R"JSON([
    {
      "src": "https://example.com/icon.png",
      "mimeType": "image/png",
      "sizes": [ "32x32" ],
      "theme": "dark"
    }
  ])JSON")};
  const sourcemeta::core::MCPDescriptorPresentation presentation{
      .title = "Title", .icons = &icons};
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_resource(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "file:///a",
                "a", "text/plain", "description", std::nullopt, std::nullopt,
                presentation, annotations),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "a",
    "description": "description",
    "mimeType": "text/plain",
    "annotations": { "audience": [ "user", "assistant" ], "priority": 0.5 }
  })JSON"));
}

TEST(make_resource_with_presentation_and_annotations_2025_06_18) {
  const auto icons{sourcemeta::core::parse_json(R"JSON([
    {
      "src": "https://example.com/icon.png",
      "mimeType": "image/png",
      "sizes": [ "32x32" ],
      "theme": "dark"
    }
  ])JSON")};
  const sourcemeta::core::MCPDescriptorPresentation presentation{
      .title = "Title", .icons = &icons};
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_resource(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18, "file:///a",
                "a", "text/plain", "description", std::nullopt, std::nullopt,
                presentation, annotations),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "a",
    "description": "description",
    "mimeType": "text/plain",
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    },
    "title": "Title"
  })JSON"));
}

TEST(make_resource_with_presentation_and_annotations_2025_11_25) {
  const auto icons{sourcemeta::core::parse_json(R"JSON([
    {
      "src": "https://example.com/icon.png",
      "mimeType": "image/png",
      "sizes": [ "32x32" ],
      "theme": "dark"
    }
  ])JSON")};
  const sourcemeta::core::MCPDescriptorPresentation presentation{
      .title = "Title", .icons = &icons};
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_resource(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "file:///a",
                "a", "text/plain", "description", std::nullopt, std::nullopt,
                presentation, annotations),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "a",
    "description": "description",
    "mimeType": "text/plain",
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    },
    "title": "Title",
    "icons": [
      {
        "src": "https://example.com/icon.png",
        "mimeType": "image/png",
        "sizes": [ "32x32" ],
        "theme": "dark"
      }
    ]
  })JSON"));
}

TEST(make_resource_with_presentation_and_annotations_2026_07_28) {
  const auto icons{sourcemeta::core::parse_json(R"JSON([
    {
      "src": "https://example.com/icon.png",
      "mimeType": "image/png",
      "sizes": [ "32x32" ],
      "theme": "dark"
    }
  ])JSON")};
  const sourcemeta::core::MCPDescriptorPresentation presentation{
      .title = "Title", .icons = &icons};
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_resource(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "file:///a",
                "a", "text/plain", "description", std::nullopt, std::nullopt,
                presentation, annotations),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "a",
    "description": "description",
    "mimeType": "text/plain",
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    },
    "title": "Title",
    "icons": [
      {
        "src": "https://example.com/icon.png",
        "mimeType": "image/png",
        "sizes": [ "32x32" ],
        "theme": "dark"
      }
    ]
  })JSON"));
}

TEST(make_resource_template_with_presentation_2025_03_26) {
  const auto icons{sourcemeta::core::parse_json(R"JSON([
    {
      "src": "https://example.com/icon.png",
      "mimeType": "image/png",
      "sizes": [ "32x32" ],
      "theme": "dark"
    }
  ])JSON")};
  const sourcemeta::core::MCPDescriptorPresentation presentation{
      .title = "Title", .icons = &icons};
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_template(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                "file:///{name}", "template", "description", "text/plain",
                presentation, annotations),
            sourcemeta::core::parse_json(R"JSON({
    "uriTemplate": "file:///{name}",
    "name": "template",
    "description": "description",
    "mimeType": "text/plain",
    "annotations": { "audience": [ "user", "assistant" ], "priority": 0.5 }
  })JSON"));
}

TEST(make_resource_template_with_presentation_2025_06_18) {
  const auto icons{sourcemeta::core::parse_json(R"JSON([
    {
      "src": "https://example.com/icon.png",
      "mimeType": "image/png",
      "sizes": [ "32x32" ],
      "theme": "dark"
    }
  ])JSON")};
  const sourcemeta::core::MCPDescriptorPresentation presentation{
      .title = "Title", .icons = &icons};
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_template(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                "file:///{name}", "template", "description", "text/plain",
                presentation, annotations),
            sourcemeta::core::parse_json(R"JSON({
    "uriTemplate": "file:///{name}",
    "name": "template",
    "description": "description",
    "mimeType": "text/plain",
    "title": "Title",
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

TEST(make_resource_template_with_presentation_2025_11_25) {
  const auto icons{sourcemeta::core::parse_json(R"JSON([
    {
      "src": "https://example.com/icon.png",
      "mimeType": "image/png",
      "sizes": [ "32x32" ],
      "theme": "dark"
    }
  ])JSON")};
  const sourcemeta::core::MCPDescriptorPresentation presentation{
      .title = "Title", .icons = &icons};
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_template(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                "file:///{name}", "template", "description", "text/plain",
                presentation, annotations),
            sourcemeta::core::parse_json(R"JSON({
    "uriTemplate": "file:///{name}",
    "name": "template",
    "description": "description",
    "mimeType": "text/plain",
    "title": "Title",
    "icons": [
      {
        "src": "https://example.com/icon.png",
        "mimeType": "image/png",
        "sizes": [ "32x32" ],
        "theme": "dark"
      }
    ],
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

TEST(make_resource_template_with_presentation_2026_07_28) {
  const auto icons{sourcemeta::core::parse_json(R"JSON([
    {
      "src": "https://example.com/icon.png",
      "mimeType": "image/png",
      "sizes": [ "32x32" ],
      "theme": "dark"
    }
  ])JSON")};
  const sourcemeta::core::MCPDescriptorPresentation presentation{
      .title = "Title", .icons = &icons};
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_template(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "file:///{name}", "template", "description", "text/plain",
                presentation, annotations),
            sourcemeta::core::parse_json(R"JSON({
    "uriTemplate": "file:///{name}",
    "name": "template",
    "description": "description",
    "mimeType": "text/plain",
    "title": "Title",
    "icons": [
      {
        "src": "https://example.com/icon.png",
        "mimeType": "image/png",
        "sizes": [ "32x32" ],
        "theme": "dark"
      }
    ],
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

TEST(make_tool_descriptor_with_presentation_2025_03_26) {
  const auto icons{sourcemeta::core::parse_json(R"JSON([
    {
      "src": "https://example.com/icon.png",
      "mimeType": "image/png",
      "sizes": [ "32x32" ],
      "theme": "dark"
    }
  ])JSON")};
  const sourcemeta::core::MCPDescriptorPresentation presentation{
      .title = "Title", .icons = &icons};
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "tool",
                "description",
                sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON"),
                std::nullopt, {}, presentation),
            sourcemeta::core::parse_json(R"JSON({
    "name": "tool",
    "description": "description",
    "inputSchema": { "type": "object" },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON"));
}

TEST(make_tool_descriptor_with_presentation_2025_06_18) {
  const auto icons{sourcemeta::core::parse_json(R"JSON([
    {
      "src": "https://example.com/icon.png",
      "mimeType": "image/png",
      "sizes": [ "32x32" ],
      "theme": "dark"
    }
  ])JSON")};
  const sourcemeta::core::MCPDescriptorPresentation presentation{
      .title = "Title", .icons = &icons};
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18, "tool",
                "description",
                sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON"),
                std::nullopt, {}, presentation),
            sourcemeta::core::parse_json(R"JSON({
    "name": "tool",
    "description": "description",
    "inputSchema": { "type": "object" },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    },
    "title": "Title"
  })JSON"));
}

TEST(make_tool_descriptor_with_presentation_2025_11_25) {
  const auto icons{sourcemeta::core::parse_json(R"JSON([
    {
      "src": "https://example.com/icon.png",
      "mimeType": "image/png",
      "sizes": [ "32x32" ],
      "theme": "dark"
    }
  ])JSON")};
  const sourcemeta::core::MCPDescriptorPresentation presentation{
      .title = "Title", .icons = &icons};
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "tool",
                "description",
                sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON"),
                std::nullopt, {}, presentation),
            sourcemeta::core::parse_json(R"JSON({
    "name": "tool",
    "description": "description",
    "inputSchema": { "type": "object" },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    },
    "title": "Title",
    "icons": [
      {
        "src": "https://example.com/icon.png",
        "mimeType": "image/png",
        "sizes": [ "32x32" ],
        "theme": "dark"
      }
    ]
  })JSON"));
}

TEST(make_tool_descriptor_with_presentation_2026_07_28) {
  const auto icons{sourcemeta::core::parse_json(R"JSON([
    {
      "src": "https://example.com/icon.png",
      "mimeType": "image/png",
      "sizes": [ "32x32" ],
      "theme": "dark"
    }
  ])JSON")};
  const sourcemeta::core::MCPDescriptorPresentation presentation{
      .title = "Title", .icons = &icons};
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tool",
                "description",
                sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON"),
                std::nullopt, {}, presentation),
            sourcemeta::core::parse_json(R"JSON({
    "name": "tool",
    "description": "description",
    "inputSchema": { "type": "object" },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    },
    "title": "Title",
    "icons": [
      {
        "src": "https://example.com/icon.png",
        "mimeType": "image/png",
        "sizes": [ "32x32" ],
        "theme": "dark"
      }
    ]
  })JSON"));
}

TEST(serialize_resource_annotations_2025_03_26) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(
      sourcemeta::core::mcp_serialize_resource_annotations(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26, annotations),
      sourcemeta::core::parse_json(
          R"JSON({
            "audience": [ "user", "assistant" ],
            "priority": 0.5
          })JSON"));
}

TEST(serialize_resource_annotations_2025_06_18) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(
      sourcemeta::core::mcp_serialize_resource_annotations(
          sourcemeta::core::MCPProtocolVersion::V_2025_06_18, annotations),
      sourcemeta::core::parse_json(R"JSON({
    "audience": [ "user", "assistant" ],
    "priority": 0.5,
    "lastModified": "2026-07-28T00:00:00Z"
  })JSON"));
}

TEST(serialize_resource_annotations_2025_11_25) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(
      sourcemeta::core::mcp_serialize_resource_annotations(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, annotations),
      sourcemeta::core::parse_json(R"JSON({
    "audience": [ "user", "assistant" ],
    "priority": 0.5,
    "lastModified": "2026-07-28T00:00:00Z"
  })JSON"));
}

TEST(serialize_resource_annotations_2026_07_28) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(
      sourcemeta::core::mcp_serialize_resource_annotations(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, annotations),
      sourcemeta::core::parse_json(R"JSON({
    "audience": [ "user", "assistant" ],
    "priority": 0.5,
    "lastModified": "2026-07-28T00:00:00Z"
  })JSON"));
}

TEST(make_image_block_2025_03_26) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_image_block(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "YWJj",
                "image/png", annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "image",
    "data": "YWJj",
    "mimeType": "image/png",
    "annotations": { "audience": [ "user", "assistant" ], "priority": 0.5 }
  })JSON"));
}

TEST(make_image_block_2025_06_18) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_image_block(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18, "YWJj",
                "image/png", annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "image",
    "data": "YWJj",
    "mimeType": "image/png",
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

TEST(make_image_block_2025_11_25) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_image_block(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "YWJj",
                "image/png", annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "image",
    "data": "YWJj",
    "mimeType": "image/png",
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

TEST(make_image_block_2026_07_28) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_image_block(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "YWJj",
                "image/png", annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "image",
    "data": "YWJj",
    "mimeType": "image/png",
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

TEST(make_audio_block_2025_03_26) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_audio_block(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "YWJj",
                "audio/wav", annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "audio",
    "data": "YWJj",
    "mimeType": "audio/wav",
    "annotations": { "audience": [ "user", "assistant" ], "priority": 0.5 }
  })JSON"));
}

TEST(make_audio_block_2025_06_18) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_audio_block(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18, "YWJj",
                "audio/wav", annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "audio",
    "data": "YWJj",
    "mimeType": "audio/wav",
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

TEST(make_audio_block_2025_11_25) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_audio_block(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "YWJj",
                "audio/wav", annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "audio",
    "data": "YWJj",
    "mimeType": "audio/wav",
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

TEST(make_audio_block_2026_07_28) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_audio_block(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "YWJj",
                "audio/wav", annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "audio",
    "data": "YWJj",
    "mimeType": "audio/wav",
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

TEST(make_resource_blob_content) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_blob_content(
                "file:///a", "application/octet-stream", "YWJj"),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "mimeType": "application/octet-stream",
    "blob": "YWJj"
  })JSON"));
}

TEST(make_embedded_resource_from_a_blob_2025_03_26) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_embedded_resource(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                sourcemeta::core::mcp_make_resource_blob_content(
                    "file:///a", "application/octet-stream", "YWJj"),
                annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource",
    "resource": {
      "uri": "file:///a",
      "mimeType": "application/octet-stream",
      "blob": "YWJj"
    },
    "annotations": { "audience": [ "user", "assistant" ], "priority": 0.5 }
  })JSON"));
}

TEST(make_embedded_resource_from_a_blob_2025_06_18) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_embedded_resource(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                sourcemeta::core::mcp_make_resource_blob_content(
                    "file:///a", "application/octet-stream", "YWJj"),
                annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource",
    "resource": {
      "uri": "file:///a",
      "mimeType": "application/octet-stream",
      "blob": "YWJj"
    },
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

TEST(make_embedded_resource_from_a_blob_2025_11_25) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_embedded_resource(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::mcp_make_resource_blob_content(
                    "file:///a", "application/octet-stream", "YWJj"),
                annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource",
    "resource": {
      "uri": "file:///a",
      "mimeType": "application/octet-stream",
      "blob": "YWJj"
    },
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

TEST(make_embedded_resource_from_a_blob_2026_07_28) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_embedded_resource(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::mcp_make_resource_blob_content(
                    "file:///a", "application/octet-stream", "YWJj"),
                annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource",
    "resource": {
      "uri": "file:///a",
      "mimeType": "application/octet-stream",
      "blob": "YWJj"
    },
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

TEST(make_embedded_resource_from_text_2025_03_26) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_embedded_resource(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                sourcemeta::core::mcp_make_resource_text_content(
                    "file:///a", "text/plain", "hello"),
                annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource",
    "resource": {
      "uri": "file:///a",
      "mimeType": "text/plain",
      "text": "hello"
    },
    "annotations": { "audience": [ "user", "assistant" ], "priority": 0.5 }
  })JSON"));
}

TEST(make_embedded_resource_from_text_2025_06_18) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_embedded_resource(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                sourcemeta::core::mcp_make_resource_text_content(
                    "file:///a", "text/plain", "hello"),
                annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource",
    "resource": {
      "uri": "file:///a",
      "mimeType": "text/plain",
      "text": "hello"
    },
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

TEST(make_embedded_resource_from_text_2025_11_25) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_embedded_resource(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::mcp_make_resource_text_content(
                    "file:///a", "text/plain", "hello"),
                annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource",
    "resource": {
      "uri": "file:///a",
      "mimeType": "text/plain",
      "text": "hello"
    },
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

TEST(make_embedded_resource_from_text_2026_07_28) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES,
      .priority = 0.5,
      .last_modified = "2026-07-28T00:00:00Z"};
  EXPECT_EQ(sourcemeta::core::mcp_make_embedded_resource(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::mcp_make_resource_text_content(
                    "file:///a", "text/plain", "hello"),
                annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource",
    "resource": {
      "uri": "file:///a",
      "mimeType": "text/plain",
      "text": "hello"
    },
    "annotations": {
      "audience": [ "user", "assistant" ],
      "priority": 0.5,
      "lastModified": "2026-07-28T00:00:00Z"
    }
  })JSON"));
}

// Only the user and the assistant are audiences
// https://modelcontextprotocol.io/specification/2026-07-28/schema#annotations
TEST(serialize_resource_annotations_rejects_an_unknown_audience) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> ROLES{{"system"}};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_serialize_resource_annotations(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          {.audience = ROLES, .priority = std::nullopt, .last_modified = {}}),
      "Invalid annotation audience");
}

// An embedded resource carries either text or a blob
// https://modelcontextprotocol.io/specification/2026-07-28/schema#embeddedresource
TEST(make_embedded_resource_rejects_a_resource_without_contents) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_embedded_resource(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(R"JSON({ "uri": "file:///a" })JSON")),
      "Invalid embedded resource");
}

TEST(make_tool_descriptor_rejects_a_non_string_icon_source) {
  const auto icons{
      sourcemeta::core::parse_json(R"JSON([ { "src": true } ])JSON")};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_descriptor(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tool", "",
          sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON"),
          std::nullopt, {}, {.title = {}, .icons = &icons}),
      "Invalid descriptor icons");
}

TEST(make_resource_rejects_an_unknown_icon_theme) {
  const auto icons{sourcemeta::core::parse_json(
      R"JSON([
        {
          "src": "https://example.com/i.png",
          "theme": "sepia"
        }
      ])JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "file:///a", "a", "text/plain", "", std::nullopt,
                         std::nullopt, {.title = {}, .icons = &icons}),
                     "Invalid descriptor icons");
}

// An icon names its source as "A standard URI pointing to an icon resource"
// and the revision holds that member to the uri format, while a message
// carrying it "MUST be UTF-8 encoded", so bytes no URI spells leave the
// descriptor unable to report the icon it was handed
// https://modelcontextprotocol.io/specification/2026-07-28/schema#icon
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_resource_rejects_an_icon_source_that_is_not_text) {
  auto icons{sourcemeta::core::parse_json(R"JSON([ {} ])JSON")};
  icons.at(0).assign("src", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "file:///a", "a", "text/plain", "", std::nullopt,
                         std::nullopt, {.title = {}, .icons = &icons}),
                     "Invalid descriptor icons");
}

// The writer emits the JSON-RPC envelope for one of the six cacheable
// operations, decorated for the revision it serves
// https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/caching#cacheable-results
TEST(write_result_tools_list_2026_07_28) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Public});
  EXPECT_EQ(
      stream.str(),
      "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"tools\":[],\"resultType\":"
      "\"complete\",\"ttlMs\":123,\"cacheScope\":\"public\"}}");
}

TEST(write_result_resources_list_2026_07_28) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "resources/list", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(R"JSON({ "resources": [] })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Public});
  EXPECT_EQ(
      stream.str(),
      "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"resources\":[],"
      "\"resultType\":\"complete\",\"ttlMs\":123,\"cacheScope\":\"public\"}}");
}

TEST(write_result_resource_templates_list_2026_07_28) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "resources/templates/list", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(R"JSON({ "resourceTemplates": [] })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Public});
  EXPECT_EQ(
      stream.str(),
      "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"resourceTemplates\":[],"
      "\"resultType\":\"complete\",\"ttlMs\":123,\"cacheScope\":\"public\"}}");
}

TEST(write_result_moves_rvalue_payload) {
  std::ostringstream stream;
  auto result{sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON")};
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      sourcemeta::core::JSON{1}, std::move(result),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Public});
  EXPECT_EQ(
      stream.str(),
      "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"tools\":[],\"resultType\":"
      "\"complete\",\"ttlMs\":123,\"cacheScope\":\"public\"}}");
}

TEST(write_result_preserves_const_lvalue_payload) {
  std::ostringstream stream;
  const auto result{sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON")};
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      sourcemeta::core::JSON{1}, result,
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Public});
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON"));
  EXPECT_EQ(
      stream.str(),
      "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"tools\":[],\"resultType\":"
      "\"complete\",\"ttlMs\":123,\"cacheScope\":\"public\"}}");
}

TEST(write_result_supports_aliased_identifier) {
  std::ostringstream stream;
  auto result{
      sourcemeta::core::parse_json(R"JSON({ "id": 1, "tools": [] })JSON")};
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      result.at("id"), std::move(result),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Public});
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"id\":1,\"tools\":[],"
            "\"resultType\":"
            "\"complete\",\"ttlMs\":123,\"cacheScope\":\"public\"}}");
}

TEST(write_result_supports_aliased_method) {
  std::ostringstream stream;
  auto result{sourcemeta::core::parse_json(
      R"JSON({ "op": "tools/list", "tools": [] })JSON")};
  const sourcemeta::core::JSON::StringView method_view{
      result.at("op").to_string()};
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, method_view,
      sourcemeta::core::JSON{1}, std::move(result),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Public});
  EXPECT_EQ(
      stream.str(),
      "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"op\":\"tools/list\","
      "\"tools\":[],\"resultType\":\"complete\",\"ttlMs\":123,\"cacheScope\":"
      "\"public\"}}");
}

// The cache hints are the members decoration replaces, so an operation read
// out of one of them has to outlive that member for the write to still know
// which operation it is writing
TEST(write_result_supports_a_method_aliased_into_a_replaced_cache_hint) {
  std::ostringstream stream;
  auto result{sourcemeta::core::parse_json(R"JSON({
    "cacheScope": "server/discover",
    "resultType": "complete",
    "ttlMs": 1,
    "supportedVersions": [ "2026-07-28" ],
    "capabilities": {}
  })JSON")};
  result.assign("instructions", sourcemeta::core::JSON{"a\xFF"});
  const sourcemeta::core::JSON::StringView method_view{
      result.at("cacheScope").to_string()};
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, method_view,
      sourcemeta::core::JSON{1}, std::move(result),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 99, .scope = sourcemeta::core::MCPCacheScope::Public});
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"cacheScope\":"
            "\"public\",\"resultType\":\"complete\",\"ttlMs\":99,"
            "\"supportedVersions\":[\"2026-07-28\"],\"capabilities\":{}}}");
}

TEST(write_result_supports_aliased_server_info) {
  std::ostringstream stream;
  auto result{sourcemeta::core::parse_json(
      R"JSON({ "srv": "my-server", "ver": "1.0", "tools": [] })JSON")};
  const sourcemeta::core::MCPImplementation server{
      .name = result.at("srv").to_string(),
      .version = result.at("ver").to_string()};
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      sourcemeta::core::JSON{1}, std::move(result),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Public},
      server);
  EXPECT_EQ(
      stream.str(),
      "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"srv\":\"my-server\","
      "\"ver\":\"1.0\",\"tools\":[],\"resultType\":\"complete\",\"_meta\":"
      "{\"io.modelcontextprotocol/serverInfo\":{\"name\":\"my-server\","
      "\"version\":\"1.0\"}},\"ttlMs\":123,\"cacheScope\":\"public\"}}");
}

TEST(write_result_lvalue_rejects_invalid_identifier_before_copy) {
  std::ostringstream stream;
  const auto result{sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON")};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "tools/list", sourcemeta::core::JSON{nullptr}, result,
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid MCP identifier");
}

TEST(write_result_rejects_an_identifier_that_is_not_text) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "tools/list", sourcemeta::core::JSON{"a\xFF"},
          sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid MCP identifier");
  EXPECT_TRUE(stream.str().empty());
}

TEST(write_result_lvalue_rejects_an_identifier_that_is_not_text) {
  std::ostringstream stream;
  const auto result{sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON")};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "tools/list", sourcemeta::core::JSON{"a\xFF"}, result,
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid MCP identifier");
  EXPECT_TRUE(stream.str().empty());
}

TEST(write_result_keeps_an_identifier_beyond_ascii) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      sourcemeta::core::JSON{"caf\xC3\xA9"},
      sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Public});
  EXPECT_EQ(
      stream.str(),
      "{\"jsonrpc\":\"2.0\",\"id\":\"caf\xC3\xA9\",\"result\":{\"tools\":[],"
      "\"resultType\":\"complete\",\"ttlMs\":123,\"cacheScope\":"
      "\"public\"}}");
}

TEST(write_result_prompts_list_2026_07_28) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "prompts/list", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(R"JSON({ "prompts": [] })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Public});
  EXPECT_EQ(
      stream.str(),
      "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"prompts\":[],\"resultType\":"
      "\"complete\",\"ttlMs\":123,\"cacheScope\":\"public\"}}");
}

TEST(write_result_resources_read_2026_07_28) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "resources/read", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(
          R"JSON({
            "contents": [ { "uri": "file:///a", "text": "hello" } ]
          })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Public});
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"contents\":[{\"uri\":"
            "\"file:///"
            "a\",\"text\":\"hello\"}],\"resultType\":\"complete\",\"ttlMs\":"
            "123,\"cacheScope\":\"public\"}}");
}

TEST(write_result_tools_list_2025_11_25) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "tools/list",
      sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON"), std::nullopt);
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"tools\":[]}}");
}

TEST(write_result_resources_list_2025_11_25) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
      "resources/list", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(R"JSON({ "resources": [] })JSON"),
      std::nullopt);
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"resources\":[]}}");
}

TEST(write_result_resource_templates_list_2025_11_25) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
      "resources/templates/list", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(R"JSON({ "resourceTemplates": [] })JSON"),
      std::nullopt);
  EXPECT_EQ(
      stream.str(),
      "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"resourceTemplates\":[]}}");
}

TEST(write_result_prompts_list_2025_11_25) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
      "prompts/list", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(R"JSON({ "prompts": [] })JSON"),
      std::nullopt);
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"prompts\":[]}}");
}

TEST(write_result_resources_read_2025_11_25) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
      "resources/read", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(
          R"JSON({
            "contents": [ { "uri": "file:///a", "text": "hello" } ]
          })JSON"),
      std::nullopt);
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"contents\":[{\"uri\":"
            "\"file:///a\",\"text\":\"hello\"}]}}");
}

TEST(write_result_server_discover_2026_07_28) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "server/discover", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(R"JSON({
    "supportedVersions": [ "2026-07-28" ],
    "capabilities": {}
  })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private});
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"supportedVersions\":["
            "\"2026-07-28\"],\"capabilities\":{},\"resultType\":\"complete\","
            "\"ttlMs\":0,\"cacheScope\":\"private\"}}");
}

TEST(write_result_with_server_information) {
  const sourcemeta::core::MCPImplementation server{.name = "server",
                                                   .version = "1"};
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "resources/list", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(R"JSON({ "resources": [] })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private},
      server);
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"resources\":[],"
            "\"resultType\":\"complete\",\"_meta\":{\"io.modelcontextprotocol/"
            "serverInfo\":{\"name\":\"server\",\"version\":\"1\"}},\"ttlMs\":0,"
            "\"cacheScope\":\"private\"}}");
}

TEST(write_result_preserves_a_pagination_cursor) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(
          R"JSON({ "tools": [], "nextCursor": "" })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private});
  EXPECT_EQ(stream.str(), "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"tools\":"
                          "[],\"nextCursor\":\"\",\"resultType\":\"complete\","
                          "\"ttlMs\":0,\"cacheScope\":\"private\"}}");
}

TEST(write_result_preserves_vendor_metadata_and_extension_keys) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "resources/list", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(R"JSON({
    "resources": [],
    "_meta": { "org.example/custom": { "value": true } },
    "org.example/extension": [ null, true, "line" ]
  })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private});
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"resources\":[],\"_"
            "meta\":{\"org.example/custom\":{\"value\":true}},\"org.example/"
            "extension\":[null,true,\"line\"],\"resultType\":\"complete\","
            "\"ttlMs\":0,\"cacheScope\":\"private\"}}");
}

TEST(write_result_escapes_the_identifier) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "resources/list", sourcemeta::core::JSON{"escaped\"\\\n"},
      sourcemeta::core::parse_json(R"JSON({ "resources": [] })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private});
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":\"escaped\\\"\\\\\\n\",\"result\":{"
            "\"resources\":[],\"resultType\":\"complete\",\"ttlMs\":0,"
            "\"cacheScope\":\"private\"}}");
}

TEST(write_result_accepts_an_already_decorated_result) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "resources/list", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [],
    "ttlMs": 5,
    "cacheScope": "public"
  })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 123, .scope = sourcemeta::core::MCPCacheScope::Private});
  EXPECT_EQ(
      stream.str(),
      "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"resultType\":\"complete\","
      "\"resources\":[],\"ttlMs\":123,\"cacheScope\":\"private\"}}");
}

// The writer takes the result by reference and leaves it untouched
TEST(write_result_does_not_mutate_the_result) {
  const auto result{
      sourcemeta::core::parse_json(R"JSON({ "resources": [] })JSON")};
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "resources/list", sourcemeta::core::JSON{1}, result,
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private});
  EXPECT_EQ(result,
            sourcemeta::core::parse_json(R"JSON({ "resources": [] })JSON"));
}

TEST(write_result_rejects_a_non_array_entry_collection) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "resources/list", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({ "resources": false })JSON"),
          sourcemeta::core::MCPCachePolicy{}),
      "MCP result entries must be an array");
  EXPECT_TRUE(stream.str().empty());
}

TEST(write_result_rejects_a_non_string_cursor) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "resources/list", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(
              R"JSON({ "resources": [], "nextCursor": false })JSON"),
          sourcemeta::core::MCPCachePolicy{}),
      "Invalid result cursor");
  EXPECT_TRUE(stream.str().empty());
}

TEST(write_result_rejects_non_object_metadata) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_write_result(
                         stream,
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "resources/list", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(
                             R"JSON({
                               "resources": [],
                               "_meta": false
                             })JSON"),
                         sourcemeta::core::MCPCachePolicy{}),
                     "Invalid MCP result object");
  EXPECT_TRUE(stream.str().empty());
}

// Only a complete result is cacheable, so an interim one cannot be written
// through the cacheable writer
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr
TEST(write_result_rejects_an_interim_result) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_write_result(
                         stream,
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "resources/list", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(
                             R"JSON({
                "resources": [],
                "resultType": "input_required"
              })JSON"),
                         sourcemeta::core::MCPCachePolicy{}),
                     "Writer requires a complete result");
  EXPECT_TRUE(stream.str().empty());
}

// An extension key is a prefix with an empty name, which the key rules allow
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(request_parameters_accept_an_extension_key_without_a_name) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {
        "extensions": { "org.example/": {} }
      }
    }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_validate_request_parameters(parameters).first,
            sourcemeta::core::MCPRequestMetaStatus::Valid);
}

TEST(result_writer_metadata_rejections) {
  std::ostringstream stream;
  const auto bad{sourcemeta::core::parse_json(
      R"JSON({
        "resources": [],
        "_meta": {
          "io.modelcontextprotocol/serverInfo": { "name": "missing-version" }
        }
      })JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_write_result(
                         stream,
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "resources/list", sourcemeta::core::JSON{0}, bad,
                         sourcemeta::core::MCPCachePolicy{}),
                     "Invalid precomputed server information");
  EXPECT_TRUE(stream.str().empty());
  const auto discovery{sourcemeta::core::parse_json(
      R"JSON({
        "supportedVersions": [ "2025-11-25" ],
        "capabilities": {}
      })JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_write_result(
                         stream,
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "server/discover", sourcemeta::core::JSON{0},
                         discovery, sourcemeta::core::MCPCachePolicy{}),
                     "Discovery must include its serving revision");
}

TEST(result_writer_rejects_empty_metadata_key) {
  std::ostringstream stream;
  const auto bad{sourcemeta::core::parse_json(
      R"JSON({
        "resources": [],
        "_meta": {
          "": 1
        }
      })JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_write_result(
                         stream,
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "resources/list", sourcemeta::core::JSON{0}, bad,
                         sourcemeta::core::MCPCachePolicy{}),
                     "Invalid precomputed metadata");
  EXPECT_TRUE(stream.str().empty());
}

// An elicitation schema may describe a single or a multiple choice, and the
// builder carries the schema through untouched
// https://modelcontextprotocol.io/specification/2026-07-28/schema#titledsingleselectenumschema
TEST(input_required_result_carries_enum_form_schemas_through) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  const auto requests{sourcemeta::core::parse_json(R"JSON({
    "form": {
      "method": "elicitation/create",
      "params": {
        "mode": "form",
        "message": "Choose options",
        "requestedSchema": {
          "type": "object",
          "properties": {
            "single": {
              "type": "string",
              "oneOf": [
                { "const": "a", "title": "Alpha" },
                { "const": "b", "title": "Beta" }
              ]
            },
            "multiple": {
              "type": "array",
              "items": {
                "anyOf": [
                  { "const": "a", "title": "Alpha" },
                  { "const": "b", "title": "Beta" }
                ]
              }
            }
          }
        }
      }
    }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0}, requests, std::nullopt,
                capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "form": {
          "method": "elicitation/create",
          "params": {
            "mode": "form",
            "message": "Choose options",
            "requestedSchema": {
              "type": "object",
              "properties": {
                "single": {
                  "type": "string",
                  "oneOf": [
                    {
                      "const": "a",
                      "title": "Alpha"
                    },
                    {
                      "const": "b",
                      "title": "Beta"
                    }
                  ]
                },
                "multiple": {
                  "type": "array",
                  "items": {
                    "anyOf": [
                      {
                        "const": "a",
                        "title": "Alpha"
                      },
                      {
                        "const": "b",
                        "title": "Beta"
                      }
                    ]
                  }
                }
              }
            }
          }
        }
      }
    }
  })JSON"));
}

// A sampling result may answer with several content blocks, including a tool
// call of its own
// https://modelcontextprotocol.io/specification/2026-07-28/schema#createmessageresult
TEST(validate_continuation_accepts_a_multi_block_sampling_response) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": [
          { "type": "text", "text": "answer" },
          {
            "type": "tool_use",
            "id": "call-1",
            "name": "tool",
            "input": {}
          }
        ]
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "sample": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_a_non_object_tool_use_input) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": [
          {
            "type": "tool_use",
            "id": "call-1",
            "name": "tool",
            "input": false
          }
        ]
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "sample": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

// A descriptor's own metadata must follow the 2026-07-28 key naming rules and
// the tracing formats
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(resources_list_result_rejects_a_boolean_entry_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "_meta": false
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_null_entry_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "_meta": null
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_an_array_entry_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "_meta": []
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_malformed_key_entry_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "_meta": { "invalid key": true }
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

// Four string fields name an external format in prose rather than in capitals,
// and a value this module builds is held to that format anyway, since the
// recommendation is addressed to whoever writes the value
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#general-fields
// A resource built through a content builder never passes through a list
// builder, so the two fields it carries are checked where they are written
// rather than left to a path it does not take
// https://modelcontextprotocol.io/specification/2026-07-28/server/resources#security-considerations
TEST(resource_text_content_rejects_a_relative_uri) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource_text_content(
                         "relative/path", "text/plain", "hello"),
                     "Invalid resource contents");
}

TEST(resource_text_content_rejects_a_malformed_media_type) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource_text_content(
                         "file:///r", "not a media type", "hello"),
                     "Invalid resource contents");
}

TEST(resource_text_content_accepts_an_absent_media_type) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_text_content("file:///r", "",
                                                             "hello"),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///r",
    "text": "hello"
  })JSON"));
}

TEST(resource_blob_content_rejects_a_relative_uri) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource_blob_content(
                         "relative/path", "image/png", "AAAA"),
                     "Invalid resource contents");
}

TEST(resource_blob_content_rejects_a_malformed_media_type) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource_blob_content(
                         "file:///r", "not a media type", "AAAA"),
                     "Invalid resource contents");
}

TEST(resource_blob_content_accepts_a_well_formed_pair) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_blob_content(
                "file:///r", "image/png", "AAAA"),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///r",
    "mimeType": "image/png",
    "blob": "AAAA"
  })JSON"));
}

TEST(resources_read_result_rejects_a_blob_that_is_not_base64) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_read_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "uri": "file:///a",
      "blob": "binary?"
    }
  ])JSON"),
                         {}),
                     "Invalid MCP resource contents entry");
}

// "The image data MUST be base64-encoded", and the encoding that names
// itself asks for padding of whoever refers to it:  "Implementations MUST
// include appropriate pad characters at the end of encoded data unless the
// specification referring to this document explicitly states otherwise". MCP
// states nothing otherwise, so an unpadded payload is not the encoding the
// revision asked for
// https://www.rfc-editor.org/rfc/rfc4648#section-3.2
// https://modelcontextprotocol.io/specification/2026-07-28/server/prompts
TEST(resource_blob_content_rejects_a_payload_without_padding) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource_blob_content(
                         "file:///r", "image/png", "aGVsbG8"),
                     "Resource blob must be base64");
}

TEST(resource_blob_content_rejects_a_payload_outside_the_alphabet) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource_blob_content(
                         "file:///r", "image/png", "aGVs!G8="),
                     "Resource blob must be base64");
}

// "Implementations MUST NOT add line feeds to base-encoded data unless the
// specification referring to this document explicitly directs base encoders to
// add line feeds after a specific number of characters", which MCP does not
// https://www.rfc-editor.org/rfc/rfc4648#section-3.1
TEST(resource_blob_content_rejects_a_payload_broken_across_lines) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource_blob_content(
                         "file:///r", "image/png", "aGVs\nbG8="),
                     "Resource blob must be base64");
}

TEST(resource_blob_content_accepts_a_padded_payload) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_blob_content(
                "file:///r", "image/png", "aGVsbG8="),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///r",
    "mimeType": "image/png",
    "blob": "aGVsbG8="
  })JSON"));
}

TEST(resources_list_result_rejects_a_relative_uri) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               { "name": "r", "uri": "relative/path" }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_accepts_an_absolute_uri) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(
                    R"JSON([ { "name": "r", "uri": "file:///r" } ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [ { "name": "r", "uri": "file:///r" } ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(resources_list_result_rejects_a_uri_that_is_not_one) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               { "name": "r", "uri": "not a uri" }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_malformed_media_type) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "mimeType": "not a media type"
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_malformed_last_modified) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "annotations": { "lastModified": "yesterday" }
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

// The example the specification gives is written in the profile of ISO 8601
// that RFC 3339 defines, which is what this accepts
TEST(resources_list_result_accepts_the_documented_timestamp) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([
                  {
                    "name": "r",
                    "uri": "file:///r",
                    "annotations": { "lastModified": "2025-01-12T15:00:58Z" }
                  }
                ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [
      {
        "name": "r",
        "uri": "file:///r",
        "annotations": { "lastModified": "2025-01-12T15:00:58Z" }
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(resources_list_result_rejects_a_doubled_icon_separator) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "icons": [
                                   { "src": "file:///i", "sizes": [ "48xx48" ] }
                                 ]
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_three_icon_dimensions) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "icons": [
                                   { "src": "file:///i", "sizes": [ "1x2x3" ] }
                                 ]
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_trailing_icon_separator) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "icons": [
                                   { "src": "file:///i", "sizes": [ "48x48x" ] }
                                 ]
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_malformed_icon_size) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "icons": [
                                   { "src": "file:///i", "sizes": [ "big" ] }
                                 ]
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_accepts_the_documented_icon_sizes) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([
    {
      "name": "r",
      "uri": "file:///r",
      "icons": [ { "src": "file:///i", "sizes": [ "48x48", "96x96", "any" ] } ]
    }
  ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [
      {
        "name": "r",
        "uri": "file:///r",
        "icons": [
          { "src": "file:///i", "sizes": [ "48x48", "96x96", "any" ] }
        ]
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(resources_list_result_rejects_a_relative_icon_source) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "icons": [
                                   { "src": "/icons/i.png" }
                                 ]
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_boolean_traceparent_entry_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "_meta": { "traceparent": false }
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_malformed_traceparent_entry_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "_meta": { "traceparent": "bad" }
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

// The grammar protects a receiver reading what someone else sent, so a sender
// gets no such latitude: a value this module builds is held to the format MCP
// requires of whoever emits it, even where a valid traceparent accompanies it
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(decorate_result_rejects_a_malformed_tracestate_it_would_send) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_decorate_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON({
            "_meta": {
              "traceparent":
                  "00-0123456789abcdef0123456789abcdef-0123456789abcdef-01",
              "tracestate": "UPPER=value"
            }
          })JSON")),
                     "Invalid MCP 2026-07-28 metadata");
}

TEST(decorate_result_rejects_a_non_string_tracestate_it_would_send) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_decorate_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON({
            "_meta": {
              "traceparent":
                  "00-0123456789abcdef0123456789abcdef-0123456789abcdef-01",
              "tracestate": false
            }
          })JSON")),
                     "Invalid MCP 2026-07-28 metadata");
}

TEST(resources_list_result_rejects_an_array_tracestate_entry_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "_meta": { "tracestate": [] }
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_null_baggage_entry_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uri": "file:///r",
                                 "_meta": { "baggage": null }
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_templates_list_result_rejects_malformed_entry_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource_templates_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "name": "r",
                                 "uriTemplate": "file:///{name}",
                                 "_meta": false
                               }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource template entry");
}

TEST(resources_read_result_rejects_malformed_entry_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_read_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               {
                                 "uri": "file:///r",
                                 "text": "value",
                                 "_meta": false
                               }
                             ])JSON"),
                         {}),
                     "Invalid MCP resource contents entry");
}

TEST(prompts_list_result_rejects_malformed_entry_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
                               { "name": "p", "_meta": false }
                             ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

TEST(tools_list_result_rejects_malformed_entry_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "_meta": false
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

// A tool's input schema is opaque to the protocol, so a property named like a
// metadata field is just a property
// https://modelcontextprotocol.io/specification/2026-07-28/schema#tool
TEST(tools_list_result_accepts_a_metadata_shaped_schema_property) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tools_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": {
        "type": "object",
        "properties": { "_meta": { "const": false } }
      }
    }
  ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "tools": [
      {
        "name": "t",
        "inputSchema": {
          "type": "object",
          "properties": { "_meta": { "const": false } }
        }
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

// Earlier revisions only require the metadata to be an object, so a key that
// 2026-07-28 rejects still passes there
// https://modelcontextprotocol.io/specification/2025-11-25/basic/index#_meta
TEST(resources_list_result_accepts_a_malformed_key_on_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                sourcemeta::core::parse_json(R"JSON([
    {
      "name": "r",
      "uri": "file:///r",
      "_meta": { "invalid key": true }
    }
  ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "resources": [
      {
        "name": "r",
        "uri": "file:///r",
        "_meta": { "invalid key": true }
      }
    ]
  })JSON"));
}

TEST(resources_list_result_accepts_empty_entry_metadata) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(
                    R"JSON([
                {
                  "name": "r",
                  "uri": "file:///r",
                  "_meta": {}
                }
              ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [ { "name": "r", "uri": "file:///r", "_meta": {} } ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

// A prefixed vendor key may hold anything, including a nested object that
// happens to use a reserved name
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(resources_list_result_accepts_a_vendor_prefixed_entry_key) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([
    {
      "name": "r",
      "uri": "file:///r",
      "_meta": { "org.example/data": { "_meta": false } }
    }
  ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [
      {
        "name": "r",
        "uri": "file:///r",
        "_meta": { "org.example/data": { "_meta": false } }
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(resources_list_result_accepts_well_formed_tracing_metadata) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([
    {
      "name": "r",
      "uri": "file:///r",
      "_meta": {
        "traceparent": "00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01",
        "tracestate": "vendor=value",
        "baggage": "key=value"
      }
    }
  ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [
      {
        "name": "r",
        "uri": "file:///r",
        "_meta": {
          "traceparent": "00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01",
          "tracestate": "vendor=value",
          "baggage": "key=value"
        }
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(embedded_resource_metadata) {
  const auto embedded{sourcemeta::core::parse_json(
      R"JSON([
        {
          "type": "resource",
          "resource": {
            "uri": "file:///r",
            "text": "value",
            "_meta": { "invalid key": true }
          }
        }
      ])JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{1},
                         sourcemeta::core::JSON::make_object(), embedded),
                     "Invalid MCP content block");
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_get_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "",
                         sourcemeta::core::parse_json(
                             R"JSON([
                {
                  "role": "user",
                  "content": {
                    "type": "text",
                    "text": "value",
                    "_meta": false
                  }
                }
              ])JSON")),
                     "Invalid prompt message");
  const auto business{sourcemeta::core::parse_json(
      R"JSON({
        "_meta": false,
        "nested": { "_meta": { "invalid key": true } }
      })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{1}, business)
                .at("result")
                .at("structuredContent"),
            business);
}

// A nested request does not carry the outer stateless metadata, and whatever
// metadata it does carry must still be well formed
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(input_required_result_rejects_a_boolean_in_roots_list_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": { "method": "roots/list", "params": { "_meta": false } }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_null_in_roots_list_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": { "method": "roots/list", "params": { "_meta": null } }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_an_array_in_roots_list_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": { "method": "roots/list", "params": { "_meta": [] } }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_malformed_key_in_roots_list_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "roots/list",
      "params": { "_meta": { "invalid key": true } }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(
    input_required_result_rejects_a_malformed_traceparent_in_roots_list_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "roots/list",
      "params": { "_meta": { "traceparent": "bad" } }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_boolean_in_elicitation_create_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "choose",
        "requestedSchema": { "type": "object", "properties": {} },
        "_meta": false
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_null_in_elicitation_create_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "choose",
        "requestedSchema": { "type": "object", "properties": {} },
        "_meta": null
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_an_array_in_elicitation_create_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "choose",
        "requestedSchema": { "type": "object", "properties": {} },
        "_meta": []
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(
    input_required_result_rejects_a_malformed_key_in_elicitation_create_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "choose",
        "requestedSchema": { "type": "object", "properties": {} },
        "_meta": { "invalid key": true }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(
    input_required_result_rejects_a_malformed_traceparent_in_elicitation_create_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "choose",
        "requestedSchema": { "type": "object", "properties": {} },
        "_meta": { "traceparent": "bad" }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(
    input_required_result_rejects_a_boolean_in_sampling_create_message_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "user",
            "content": { "type": "text", "text": "hello" }
          }
        ],
        "_meta": false
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_null_in_sampling_create_message_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "user",
            "content": { "type": "text", "text": "hello" }
          }
        ],
        "_meta": null
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(
    input_required_result_rejects_an_array_in_sampling_create_message_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "user",
            "content": { "type": "text", "text": "hello" }
          }
        ],
        "_meta": []
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(
    input_required_result_rejects_a_malformed_key_in_sampling_create_message_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "user",
            "content": { "type": "text", "text": "hello" }
          }
        ],
        "_meta": { "invalid key": true }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(
    input_required_result_rejects_a_malformed_traceparent_in_sampling_create_message_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "user",
            "content": { "type": "text", "text": "hello" }
          }
        ],
        "_meta": { "traceparent": "bad" }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A prompt argument carries its own metadata, which follows the same rules as
// everywhere else
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(prompts_list_result_rejects_a_boolean_argument_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "p",
      "arguments": [ { "name": "a", "_meta": false } ]
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

TEST(prompts_list_result_rejects_a_null_argument_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "p",
      "arguments": [ { "name": "a", "_meta": null } ]
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

TEST(prompts_list_result_rejects_an_array_argument_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "p",
      "arguments": [ { "name": "a", "_meta": [] } ]
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

TEST(prompts_list_result_rejects_a_malformed_key_argument_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "p",
      "arguments": [ { "name": "a", "_meta": { "invalid key": true } } ]
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

TEST(prompts_list_result_rejects_a_malformed_traceparent_argument_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "p",
      "arguments": [ { "name": "a", "_meta": { "traceparent": "bad" } } ]
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

TEST(write_result_rejects_malformed_prompt_argument_metadata) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_write_result(
                         stream,
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "prompts/list", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "prompts": [
      {
        "name": "p",
        "arguments": [ { "name": "a", "_meta": false } ]
      }
    ]
  })JSON"),
                         sourcemeta::core::MCPCachePolicy{}),
                     "Invalid precomputed MCP result entry");
  EXPECT_TRUE(stream.str().empty());
}

TEST(prompts_list_result_accepts_well_formed_argument_metadata) {
  EXPECT_EQ(sourcemeta::core::mcp_make_prompts_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([
    {
      "name": "p",
      "arguments": [
        {
          "name": "a",
          "_meta": { "org.example/data": { "value": 1 } }
        }
      ]
    }
  ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "prompts": [
      {
        "name": "p",
        "arguments": [
          {
            "name": "a",
            "_meta": { "org.example/data": { "value": 1 } }
          }
        ]
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(prompts_list_result_rejects_a_non_boolean_required_argument) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "p",
      "arguments": [ { "name": "a", "required": 1 } ]
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

TEST(prompts_list_result_rejects_non_array_arguments) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_prompts_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(
              R"JSON([ { "name": "p", "arguments": false } ])JSON"),
          std::nullopt, {}),
      "Invalid MCP prompt descriptor entry");
}

// A tool call is resolved by the immediately following user message, which
// may answer the outstanding calls in any order
// https://modelcontextprotocol.io/specification/2026-07-28/client/sampling
TEST(sampling_history_accepts_tool_calls_answered_in_any_order) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  const auto requests{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "assistant",
            "content": [
              {
                "type": "tool_use",
                "id": "a",
                "name": "tool",
                "input": {}
              },
              {
                "type": "tool_use",
                "id": "b",
                "name": "tool",
                "input": {}
              }
            ]
          },
          {
            "role": "user",
            "content": [
              {
                "type": "tool_result",
                "toolUseId": "b",
                "content": []
              },
              {
                "type": "tool_result",
                "toolUseId": "a",
                "content": []
              }
            ]
          },
          {
            "role": "assistant",
            "content": { "type": "text", "text": "ok" }
          }
        ]
      }
    }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{1}, requests, std::nullopt,
                capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 1,
            "messages": [
              {
                "role": "assistant",
                "content": [
                  {
                    "type": "tool_use",
                    "id": "a",
                    "name": "tool",
                    "input": {}
                  },
                  {
                    "type": "tool_use",
                    "id": "b",
                    "name": "tool",
                    "input": {}
                  }
                ]
              },
              {
                "role": "user",
                "content": [
                  {
                    "type": "tool_result",
                    "toolUseId": "b",
                    "content": []
                  },
                  {
                    "type": "tool_result",
                    "toolUseId": "a",
                    "content": []
                  }
                ]
              },
              {
                "role": "assistant",
                "content": {
                  "type": "text",
                  "text": "ok"
                }
              }
            ]
          }
        }
      }
    }
  })JSON"));
}

TEST(sampling_history_requires_the_tool_use_capability) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  const auto requests{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "assistant",
            "content": [
              {
                "type": "tool_use",
                "id": "a",
                "name": "tool",
                "input": {}
              },
              {
                "type": "tool_use",
                "id": "b",
                "name": "tool",
                "input": {}
              }
            ]
          },
          {
            "role": "user",
            "content": [
              {
                "type": "tool_result",
                "toolUseId": "b",
                "content": []
              },
              {
                "type": "tool_result",
                "toolUseId": "a",
                "content": []
              }
            ]
          },
          {
            "role": "assistant",
            "content": { "type": "text", "text": "ok" }
          }
        ]
      }
    }
  })JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1}, requests,
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// Only an assistant message carries a tool call
TEST(sampling_history_rejects_a_tool_call_from_a_user) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  const auto requests{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "user",
            "content": {
              "type": "tool_use",
              "id": "call",
              "name": "tool",
              "input": {}
            }
          }
        ]
      }
    }
  })JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1}, requests,
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(sampling_history_rejects_an_unanswered_tool_call) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  const auto requests{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use",
              "id": "call",
              "name": "tool",
              "input": {}
            }
          }
        ]
      }
    }
  })JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1}, requests,
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(sampling_history_rejects_a_tool_result_from_an_assistant) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  const auto requests{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use",
              "id": "call",
              "name": "tool",
              "input": {}
            }
          },
          {
            "role": "assistant",
            "content": {
              "type": "tool_result",
              "toolUseId": "call",
              "content": []
            }
          }
        ]
      }
    }
  })JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1}, requests,
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// The answering user message may contain only the corresponding tool
// results
TEST(sampling_history_rejects_a_tool_result_mixed_with_other_content) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  const auto requests{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use",
              "id": "call",
              "name": "tool",
              "input": {}
            }
          },
          {
            "role": "user",
            "content": [
              {
                "type": "tool_result",
                "toolUseId": "call",
                "content": []
              },
              { "type": "text", "text": "mixed" }
            ]
          }
        ]
      }
    }
  })JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1}, requests,
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(sampling_history_rejects_an_unknown_tool_use_identifier) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  const auto requests{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use",
              "id": "call",
              "name": "tool",
              "input": {}
            }
          },
          {
            "role": "user",
            "content": {
              "type": "tool_result",
              "toolUseId": "unknown",
              "content": []
            }
          }
        ]
      }
    }
  })JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1}, requests,
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(sampling_history_rejects_duplicate_tool_use_identifiers) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  const auto requests{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "assistant",
            "content": [
              {
                "type": "tool_use",
                "id": "a",
                "name": "tool",
                "input": {}
              },
              {
                "type": "tool_use",
                "id": "a",
                "name": "tool",
                "input": {}
              }
            ]
          },
          {
            "role": "user",
            "content": [
              {
                "type": "tool_result",
                "toolUseId": "a",
                "content": []
              }
            ]
          }
        ]
      }
    }
  })JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1}, requests,
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// Every block here is well formed on its own, and only the intervening text
// message breaks the immediate-answer requirement
TEST(sampling_history_rejects_an_interrupted_tool_call) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  const auto requests{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use",
              "id": "call",
              "name": "tool",
              "input": {}
            }
          },
          {
            "role": "assistant",
            "content": { "type": "text", "text": "interrupted" }
          },
          {
            "role": "user",
            "content": {
              "type": "tool_result",
              "toolUseId": "call",
              "content": []
            }
          }
        ]
      }
    }
  })JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1}, requests,
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(sampling_history_rejects_an_orphan_tool_result) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  const auto requests{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "user",
            "content": {
              "type": "tool_result",
              "toolUseId": "call",
              "content": []
            }
          }
        ]
      }
    }
  })JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1}, requests,
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(sampling_history_rejects_a_non_object_tool_input) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  const auto requests{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use",
              "id": "call",
              "name": "tool",
              "input": false
            }
          },
          {
            "role": "user",
            "content": {
              "type": "tool_result",
              "toolUseId": "call",
              "content": []
            }
          }
        ]
      }
    }
  })JSON")};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{1}, requests,
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// Metadata nested inside a continuation response follows the same key and
// tracing rules as metadata anywhere else
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(validate_continuation_rejects_a_boolean_in_root_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "roots": { "roots": [ { "uri": "file:///r", "_meta": false } ] }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "roots": { "method": "roots/list" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_a_boolean_in_sampling_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": { "type": "text", "text": "hello" },
        "_meta": false
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "sample": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_a_boolean_in_content_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": { "type": "text", "text": "hello", "_meta": false }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "sample": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_a_null_in_root_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "roots": { "roots": [ { "uri": "file:///r", "_meta": null } ] }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "roots": { "method": "roots/list" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_a_null_in_sampling_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": { "type": "text", "text": "hello" },
        "_meta": null
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "sample": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_a_null_in_content_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": { "type": "text", "text": "hello", "_meta": null }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "sample": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_an_array_in_root_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "roots": { "roots": [ { "uri": "file:///r", "_meta": [] } ] }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "roots": { "method": "roots/list" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_an_array_in_sampling_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": { "type": "text", "text": "hello" },
        "_meta": []
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "sample": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_an_array_in_content_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": { "type": "text", "text": "hello", "_meta": [] }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "sample": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_a_malformed_key_in_root_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "roots": {
        "roots": [
          {
            "uri": "file:///r",
            "_meta": { "invalid key": true }
          }
        ]
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "roots": { "method": "roots/list" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_a_malformed_key_in_sampling_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": { "type": "text", "text": "hello" },
        "_meta": { "invalid key": true }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "sample": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_a_malformed_key_in_content_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": {
          "type": "text",
          "text": "hello",
          "_meta": { "invalid key": true }
        }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "sample": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_rejects_a_malformed_traceparent_in_root_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "roots": {
        "roots": [
          {
            "uri": "file:///r",
            "_meta": { "traceparent": "bad" }
          }
        ]
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "roots": { "method": "roots/list" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(
    validate_continuation_rejects_a_malformed_traceparent_in_sampling_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": { "type": "text", "text": "hello" },
        "_meta": { "traceparent": "bad" }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "sample": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(
    validate_continuation_rejects_a_malformed_traceparent_in_content_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": {
          "type": "text",
          "text": "hello",
          "_meta": { "traceparent": "bad" }
        }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "sample": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(validate_continuation_accepts_well_formed_nested_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "roots": { "roots": [ { "uri": "file:///r", "_meta": {} } ] },
      "sample": {
        "role": "assistant",
        "model": "model",
        "content": {
          "type": "text",
          "text": "hello",
          "_meta": { "org.example/value": { "_meta": false } }
        }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "roots": { "method": "roots/list" },
    "sample": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

TEST(result_writer_requires_cache_policy) {
  constexpr auto *FIXTURE{
      R"JSON({
        "resources": [ { "name": "test", "uri": "https://example.com/a" } ],
        "nextCursor": "",
        "_meta": { "example.org/value": "preserved" }
      })JSON"};
  const auto page{sourcemeta::core::parse_json(FIXTURE)};
  // Parse a separate snapshot so the comparison detects source mutation.
  const auto saved{sourcemeta::core::parse_json(FIXTURE)};

  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "resources/list", sourcemeta::core::JSON{0}, page, std::nullopt),
      "Cacheable results require a policy");
}

TEST(result_writer_rejects_non_cacheable_method) {
  constexpr auto *FIXTURE{
      R"JSON({
        "resources": [ { "name": "test", "uri": "https://example.com/a" } ],
        "nextCursor": "",
        "_meta": { "example.org/value": "preserved" }
      })JSON"};
  const auto page{sourcemeta::core::parse_json(FIXTURE)};
  // Parse a separate snapshot so the comparison detects source mutation.
  const auto saved{sourcemeta::core::parse_json(FIXTURE)};

  std::ostringstream stream;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_write_result(
                         stream,
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0}, page,
                         sourcemeta::core::MCPCachePolicy{}),
                     "Writer requires a cacheable operation");
}

// The initialize parameters are an Object, so a request carrying any other
// JSON value there is as malformed as one carrying none
TEST(make_initialize_result_returns_invalid_request_when_params_is_an_array) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": []
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto envelope{sourcemeta::core::mcp_make_initialize_response(
      request, capabilities, server, SUPPORTED)};
  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32600,
      "message": "Invalid Request"
    }
  })JSON"));
}

TEST(make_resources_list_with_a_priority_above_the_interval) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                         sourcemeta::core::parse_json(R"JSON([ {
            "uri": "file:///a",
            "name": "a",
            "mimeType": "text/plain",
            "annotations": { "priority": 2 }
          } ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(make_resources_list_with_a_priority_that_is_not_a_number) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                         sourcemeta::core::parse_json(R"JSON([ {
            "uri": "file:///a",
            "name": "a",
            "mimeType": "text/plain",
            "annotations": { "priority": "high" }
          } ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(make_resources_list_with_an_audience_that_is_not_a_list) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                         sourcemeta::core::parse_json(R"JSON([ {
            "uri": "file:///a",
            "name": "a",
            "mimeType": "text/plain",
            "annotations": { "audience": "user" }
          } ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(make_resources_list_with_an_audience_role_the_protocol_lacks) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                         sourcemeta::core::parse_json(R"JSON([ {
            "uri": "file:///a",
            "name": "a",
            "mimeType": "text/plain",
            "annotations": { "audience": [ "administrator" ] }
          } ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(make_resources_list_with_icons_that_are_not_a_list) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                         sourcemeta::core::parse_json(R"JSON([ {
            "uri": "file:///a",
            "name": "a",
            "mimeType": "text/plain",
            "icons": { "src": "file:///icon.png" }
          } ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(make_resources_list_with_icon_sizes_that_are_not_strings) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                         sourcemeta::core::parse_json(R"JSON([ {
            "uri": "file:///a",
            "name": "a",
            "mimeType": "text/plain",
            "icons": [ { "src": "file:///icon.png", "sizes": [ 48 ] } ]
          } ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(input_required_with_messages_that_are_not_a_list) {
  const sourcemeta::core::JSON identifier{1};
  auto input_requests{sourcemeta::core::JSON::make_object()};
  input_requests.assign("s1", sourcemeta::core::parse_json(R"JSON({
    "method": "sampling/createMessage",
    "params": { "messages": "hello", "maxTokens": 10 }
  })JSON"));
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_input_required_response(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/call",
          identifier, std::move(input_requests), "state-token",
          sourcemeta::core::MCPClientCapabilities{.sampling = true}),
      "Invalid or unsupported nested input requests");
}

TEST(input_required_with_a_message_role_the_protocol_lacks) {
  const sourcemeta::core::JSON identifier{1};
  auto input_requests{sourcemeta::core::JSON::make_object()};
  input_requests.assign("s1", sourcemeta::core::parse_json(R"JSON({
    "method": "sampling/createMessage",
    "params": {
      "messages": [
        { "role": "system", "content": { "type": "text", "text": "x" } }
      ],
      "maxTokens": 10
    }
  })JSON"));
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_input_required_response(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/call",
          identifier, std::move(input_requests), "state-token",
          sourcemeta::core::MCPClientCapabilities{.sampling = true}),
      "Invalid or unsupported nested input requests");
}

TEST(input_required_with_a_system_prompt_that_is_not_a_string) {
  const sourcemeta::core::JSON identifier{1};
  auto input_requests{sourcemeta::core::JSON::make_object()};
  input_requests.assign("s1", sourcemeta::core::parse_json(R"JSON({
    "method": "sampling/createMessage",
    "params": {
      "systemPrompt": 1,
      "messages": [
        { "role": "user", "content": { "type": "text", "text": "x" } }
      ],
      "maxTokens": 10
    }
  })JSON"));
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_input_required_response(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/call",
          identifier, std::move(input_requests), "state-token",
          sourcemeta::core::MCPClientCapabilities{.sampling = true}),
      "Invalid or unsupported nested input requests");
}

TEST(input_required_with_stop_sequences_that_are_not_strings) {
  const sourcemeta::core::JSON identifier{1};
  auto input_requests{sourcemeta::core::JSON::make_object()};
  input_requests.assign("s1", sourcemeta::core::parse_json(R"JSON({
    "method": "sampling/createMessage",
    "params": {
      "stopSequences": [ 1 ],
      "messages": [
        { "role": "user", "content": { "type": "text", "text": "x" } }
      ],
      "maxTokens": 10
    }
  })JSON"));
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_input_required_response(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/call",
          identifier, std::move(input_requests), "state-token",
          sourcemeta::core::MCPClientCapabilities{.sampling = true}),
      "Invalid or unsupported nested input requests");
}

// A tool call must be answered by the message that immediately follows it, so
// a turn that answers only some of the calls it was given leaves the rest
// unresolved and the conversation incomplete
// https://modelcontextprotocol.io/specification/2026-07-28/client/sampling
TEST(input_required_with_a_tool_call_left_unanswered) {
  const sourcemeta::core::JSON identifier{1};
  auto input_requests{sourcemeta::core::JSON::make_object()};
  input_requests.assign("s1", sourcemeta::core::parse_json(R"JSON({
    "method": "sampling/createMessage",
    "params": {
      "maxTokens": 10,
      "messages": [
        {
          "role": "assistant",
          "content": [
            { "type": "tool_use", "id": "t1", "name": "a", "input": {} },
            { "type": "tool_use", "id": "t2", "name": "b", "input": {} }
          ]
        },
        {
          "role": "user",
          "content": [
            { "type": "tool_result", "toolUseId": "t1", "content": [] }
          ]
        }
      ]
    }
  })JSON"));
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_input_required_response(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/call",
          identifier, std::move(input_requests), "state-token",
          sourcemeta::core::MCPClientCapabilities{.sampling = true,
                                                  .sampling_tools = true}),
      "Invalid or unsupported nested input requests");
}

// What a retried request carries is read only off a request that could be
// retried in the first place, so an envelope with no usable identifier, one
// whose method is not retriable, and one carrying no parameters all answer
// with nothing rather than reaching for members that may not be there
TEST(mrtr_accessors_ignore_an_envelope_without_an_identifier) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0", "method": "tools/call",
    "params": { "inputResponses": {}, "requestState": "s" }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_input_responses(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            nullptr);
  EXPECT_FALSE(sourcemeta::core::mcp_request_state(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope)
                   .has_value());
}

TEST(mrtr_accessors_ignore_a_method_that_cannot_be_retried) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0", "id": 1, "method": "initialize",
    "params": { "inputResponses": {}, "requestState": "s" }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_input_responses(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            nullptr);
  EXPECT_FALSE(sourcemeta::core::mcp_request_state(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope)
                   .has_value());
}

TEST(mrtr_accessors_ignore_an_envelope_whose_parameters_are_not_an_object) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0", "id": 1, "method": "tools/call", "params": []
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_input_responses(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            nullptr);
  EXPECT_FALSE(sourcemeta::core::mcp_request_state(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope)
                   .has_value());
}

// Both members are optional, so parameters that carry neither, or carry them
// as something other than what they are read as, leave nothing to hand back
TEST(mrtr_accessors_ignore_members_of_the_wrong_shape) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0", "id": 1, "method": "tools/call",
    "params": { "inputResponses": 42, "requestState": 42 }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_input_responses(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            nullptr);
  EXPECT_FALSE(sourcemeta::core::mcp_request_state(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope)
                   .has_value());
}

// A discovery result may carry instructions for the client, which are text,
// so one carrying them as anything else describes nothing to follow
TEST(write_result_server_discover_rejects_non_string_instructions) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "server/discover", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({
            "supportedVersions": [ "2026-07-28" ],
            "capabilities": {},
            "instructions": 42
          })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private}),
      "Invalid discovery instructions");
}

TEST(
    write_result_server_discover_rejects_an_instructions_list_that_is_not_text) {
  std::ostringstream stream;
  auto instructions{sourcemeta::core::JSON::make_array()};
  instructions.push_back(sourcemeta::core::JSON{"a\xFF"});
  auto result{sourcemeta::core::parse_json(R"JSON({
    "supportedVersions": [ "2026-07-28" ],
    "capabilities": {}
  })JSON")};
  result.assign("instructions", std::move(instructions));
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "server/discover", sourcemeta::core::JSON{1}, std::move(result),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private}),
      "Invalid discovery instructions");
}

// The arguments of a tool call are read only off a tool call, so an envelope
// with no usable identifier and one naming another operation both answer with
// nothing
TEST(tool_call_arguments_ignore_an_envelope_without_an_identifier) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0", "method": "tools/call",
    "params": { "name": "foo", "arguments": {} }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_tool_call_arguments(envelope), nullptr);
}

TEST(tool_call_arguments_ignore_another_operation) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0", "id": 1, "method": "tools/list",
    "params": { "name": "foo", "arguments": {} }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_tool_call_arguments(envelope), nullptr);
}

// A client names itself alongside what it supports, so a handshake whose
// client is described as something other than an implementation is turned
// down once the revision to answer in has been settled
TEST(make_initialize_result_malformed_client_info_is_invalid_params) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "clientInfo": { "version": "1.0.0" },
      "capabilities": {}
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": { "code": -32602, "message": "Invalid params" }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            expected);
}

// A server may picture itself with icons, which travel alongside the rest of
// what it says about itself
TEST(make_initialize_result_carries_server_icons) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "clientInfo": { "name": "client", "version": "1.0.0" },
      "capabilities": {}
    }
  })JSON")};
  const auto icons{sourcemeta::core::parse_json(R"JSON([
    { "src": "https://example.com/a.png", "mimeType": "image/png" }
  ])JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {},
                                                   .icons = &icons};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": {
        "name": "srv",
        "version": "1.0.0",
        "icons": [
          {
            "src": "https://example.com/a.png",
            "mimeType": "image/png"
          }
        ]
      }
    }
  })JSON"));
}

// An icon says where it is drawn from, so one that says nothing pictures
// nothing
TEST(make_initialize_result_rejects_a_server_icon_without_a_source) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "clientInfo": { "name": "client", "version": "1.0.0" },
      "capabilities": {}
    }
  })JSON")};
  const auto icons{sourcemeta::core::parse_json(
      R"JSON([ { "mimeType": "image/png" } ])JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {},
                                                   .icons = &icons};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_initialize_response(
                         request, capabilities, server, SUPPORTED),
                     "Invalid MCP implementation information");
}

// The same holds of the icons a handshake reports for the server it describes,
// since the member they sit in is one the message carries rather than one it
// leaves to the peer that reads it
// https://modelcontextprotocol.io/specification/2026-07-28/schema#icon
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_initialize_result_rejects_a_server_icon_source_that_is_not_text) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "clientInfo": { "name": "client", "version": "1.0.0" },
      "capabilities": {}
    }
  })JSON")};
  auto icons{sourcemeta::core::parse_json(
      R"JSON([ { "mimeType": "image/png" } ])JSON")};
  icons.at(0).assign("src", sourcemeta::core::JSON{"a\xFF"});
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {},
                                                   .icons = &icons};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_initialize_response(
                         request, capabilities, server, SUPPORTED),
                     "Invalid MCP implementation information");
}

// A client's title is text, so a handshake describing it as anything else
// describes no client
TEST(make_initialize_result_non_string_client_title_is_invalid_params) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "clientInfo": { "name": "client", "version": "1.0.0", "title": 42 },
      "capabilities": {}
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32602,
      "message": "Invalid params"
    }
  })JSON"));
}

// The nested requests are named one by one, so anything that does not name
// them carries no request at all
TEST(input_required_result_rejects_input_requests_that_are_not_an_object) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON([])JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A nested request is named by the envelope that carries it, so it names no
// identifier and no protocol of its own
TEST(input_required_result_rejects_a_nested_request_with_an_identifier) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": { "method": "roots/list", "id": 1 }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A server only asks for what the client said it could answer
TEST(input_required_result_rejects_roots_without_the_capability) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": { "method": "roots/list" }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// What the user is being asked is the one thing an elicitation cannot leave
// out
TEST(input_required_result_rejects_an_elicitation_without_a_message) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "requestedSchema": { "type": "object", "properties": {} }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// An elicitation is answered either in a form or at an address, and naming
// any other way of asking names none of them
TEST(input_required_result_rejects_an_unknown_elicitation_mode) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": { "mode": "chat", "message": "ask" }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// Sending the user out of band is its own capability, which a client that
// never claimed it cannot be asked to act on
TEST(input_required_result_rejects_a_url_elicitation_without_the_capability) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "mode": "url",
        "message": "visit",
        "url": "https://example.com"
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A client may say which models it would rather be served by, naming each as
// a hint the server is free to read or ignore
TEST(input_required_result_accepts_sampling_model_hints) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "modelPreferences": {
          "costPriority": 0.5,
          "hints": [ { "name": "claude" } ]
        },
        "messages": [
          { "role": "user", "content": { "type": "text", "text": "hi" } }
        ]
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 10,
            "modelPreferences": {
              "costPriority": 0.5,
              "hints": [
                {
                  "name": "claude"
                }
              ]
            },
            "messages": [
              {
                "role": "user",
                "content": {
                  "type": "text",
                  "text": "hi"
                }
              }
            ]
          }
        }
      }
    }
  })JSON"));
}

TEST(input_required_result_rejects_sampling_hints_that_are_not_an_array) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "modelPreferences": { "hints": "claude" },
        "messages": [
          { "role": "user", "content": { "type": "text", "text": "hi" } }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A hint hints at a model by naming it, so one naming nothing hints at
// nothing
TEST(input_required_result_rejects_a_sampling_hint_without_a_name) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "modelPreferences": { "hints": [ { "name": 42 } ] },
        "messages": [
          { "role": "user", "content": { "type": "text", "text": "hi" } }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_sampling_tools_that_are_not_an_array) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "tools": {},
        "messages": [
          { "role": "user", "content": { "type": "text", "text": "hi" } }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_malformed_sampling_tool) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "tools": [ { "description": "no name" } ],
        "messages": [
          { "role": "user", "content": { "type": "text", "text": "hi" } }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// How much surrounding conversation to draw on is named out of a closed set
TEST(input_required_result_rejects_a_non_string_include_context) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "includeContext": 42,
        "messages": [
          { "role": "user", "content": { "type": "text", "text": "hi" } }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_an_unknown_include_context) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "includeContext": "everywhere",
        "messages": [
          { "role": "user", "content": { "type": "text", "text": "hi" } }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// Drawing on anything beyond the request itself is its own capability, so a
// client that never claimed it is only ever asked for none
TEST(input_required_result_rejects_include_context_without_the_capability) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "includeContext": "thisServer",
        "messages": [
          { "role": "user", "content": { "type": "text", "text": "hi" } }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A link stands in for a resource without carrying it, so it is held to the
// same description the resource itself would be
TEST(tool_success_accepts_a_resource_link_block) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{0},
                sourcemeta::core::JSON::make_object(),
                sourcemeta::core::parse_json(R"JSON([
    {
      "type": "resource_link",
      "uri": "file:///a",
      "name": "a",
      "mimeType": "text/plain"
    }
  ])JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "content": [
        {
          "type": "resource_link",
          "uri": "file:///a",
          "name": "a",
          "mimeType": "text/plain"
        }
      ],
      "structuredContent": {},
      "isError": false,
      "resultType": "complete"
    }
  })JSON"));
}

// What a resource is written in is a media type, so a link describing it as
// something that names no type describes nothing
TEST(tool_success_rejects_a_resource_link_with_a_malformed_media_type) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{0},
                         sourcemeta::core::JSON::make_object(),
                         sourcemeta::core::parse_json(R"JSON([
    { "type": "resource_link", "uri": "file:///a", "name": "a",
      "mimeType": "not a media type" }
  ])JSON")),
                     "Invalid MCP content block");
}

TEST(tool_success_rejects_a_content_block_that_is_not_an_object) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{0},
                         sourcemeta::core::JSON::make_object(),
                         sourcemeta::core::parse_json(R"JSON([ 42 ])JSON")),
                     "Invalid MCP content block");
}

// Each hint answers yes or no about how a tool behaves
TEST(tools_list_rejects_a_non_boolean_tool_hint) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "weather",
      "inputSchema": { "type": "object" },
      "annotations": { "readOnlyHint": "yes" }
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

// What a client can be asked for is described one operation at a time, each
// as its own object
TEST(make_initialize_result_rejects_malformed_client_request_capabilities) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "clientInfo": { "name": "client", "version": "1.0.0" },
      "capabilities": { "tasks": { "requests": { "sampling": 42 } } }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32602,
      "message": "Invalid params"
    }
  })JSON"));
}

TEST(make_initialize_result_rejects_malformed_client_elicitation_capability) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-06-18"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-06-18",
      "clientInfo": { "name": "client", "version": "1.0.0" },
      "capabilities": { "elicitation": 42 }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32602,
      "message": "Invalid params"
    }
  })JSON"));
}

// Every content block says what kind it is before anything else about it can
// be read
TEST(tool_success_rejects_a_content_block_without_a_type) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_success(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::JSON{0}, sourcemeta::core::JSON::make_object(),
          sourcemeta::core::parse_json(R"JSON([ { "text": "hi" } ])JSON")),
      "Invalid MCP content block");
}

// Offering the model tools to call is its own capability
TEST(input_required_result_rejects_sampling_tools_without_the_capability) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "tools": [],
        "messages": [
          { "role": "user", "content": { "type": "text", "text": "hi" } }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// Only three operations ask the client for input, so nesting any other one
// asks for nothing it could answer
TEST(input_required_result_rejects_a_nested_request_of_another_operation) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.elicitation = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": { "method": "tools/list" }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(envelope_builder_does_not_evaluate_an_application_schema) {
  const auto payload{
      sourcemeta::core::parse_json(R"JSON({ "accepted": "wrong type" })JSON")};
  const auto result{sourcemeta::core::mcp_make_tool_success(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
      sourcemeta::core::JSON{1}, payload)};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "content": [
        {
          "type": "text",
          "text": "{\n  \"accepted\": \"wrong type\"\n}"
        }
      ],
      "structuredContent": {
        "accepted": "wrong type"
      },
      "isError": false
    }
  })JSON"));
}

// A priority is weighed against its bounds as the number reads, so one too
// wide for a binary64 is turned down as out of range rather than failing the
// conversion that a comparison through that format would need
TEST(input_required_result_rejects_a_model_priority_wider_than_binary64) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "modelPreferences": { "costPriority": 1e400 }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// Every descriptor is an object naming itself, with an optional title and
// description that are strings where they appear
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#general-fields
TEST(tools_list_result_rejects_an_entry_that_is_not_an_object) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([ true ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_rejects_a_non_string_title) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    { "name": "t", "title": 1, "inputSchema": { "type": "object" } }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_rejects_a_non_string_description) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    { "name": "t", "description": 1, "inputSchema": { "type": "object" } }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

// A schema member is an object declaring the object type, so a type that is
// not a string declares none
// https://modelcontextprotocol.io/specification/2026-07-28/schema#tool
TEST(tools_list_result_rejects_a_non_string_schema_type) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    { "name": "t", "inputSchema": { "type": 1 } }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

// An icon is an object, its theme is one of two names, and each size it lists
// is a pair of counts or the word that stands for every size
// https://modelcontextprotocol.io/specification/2026-07-28/schema#icon
TEST(tools_list_result_rejects_an_icon_that_is_not_an_object) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    { "name": "t", "inputSchema": { "type": "object" }, "icons": [ true ] }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_rejects_a_non_string_icon_theme) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "icons": [ { "src": "https://e.com/i.svg", "theme": 1 } ]
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_accepts_a_dark_icon_theme) {
  const auto result{sourcemeta::core::mcp_make_tools_list_result(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "icons": [ { "src": "https://e.com/i.svg", "theme": "dark" } ]
    }
  ])JSON"),
      std::nullopt, {})};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "tools": [
      {
        "name": "t",
        "inputSchema": {
          "type": "object"
        },
        "icons": [
          {
            "src": "https://e.com/i.svg",
            "theme": "dark"
          }
        ]
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(tools_list_result_rejects_an_icon_size_without_a_width) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "icons": [ { "src": "https://e.com/i.svg", "sizes": [ "x48" ] } ]
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_rejects_an_icon_size_without_a_height) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "icons": [ { "src": "https://e.com/i.svg", "sizes": [ "48x" ] } ]
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_rejects_an_icon_size_that_is_not_all_digits) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "icons": [ { "src": "https://e.com/i.svg", "sizes": [ "48x4a" ] } ]
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

// A resource annotation is an object, and a priority within it is a number
// between zero and one
// https://modelcontextprotocol.io/specification/2026-07-28/schema#annotations
TEST(resources_list_result_rejects_annotations_that_are_not_an_object) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    { "uri": "file:///a", "name": "a", "annotations": true }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_negative_annotation_priority) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "uri": "file:///a",
      "name": "a",
      "annotations": { "priority": -1 }
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(tools_list_result_accepts_a_light_icon_theme) {
  const auto result{sourcemeta::core::mcp_make_tools_list_result(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "icons": [ { "src": "https://e.com/i.svg", "theme": "light" } ]
    }
  ])JSON"),
      std::nullopt, {})};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "tools": [
      {
        "name": "t",
        "inputSchema": {
          "type": "object"
        },
        "icons": [
          {
            "src": "https://e.com/i.svg",
            "theme": "light"
          }
        ]
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

// A metadata prefix reads as dot separated labels of letters, digits and
// hyphens, where a label begins with a letter and nothing may sit next to a
// separator but an alphanumeric
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(tools_list_result_rejects_a_metadata_prefix_label_after_a_hyphen) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "_meta": { "a-.b/x": 1 }
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_accepts_a_hyphen_inside_a_metadata_prefix) {
  const auto result{sourcemeta::core::mcp_make_tools_list_result(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "_meta": { "a-b.c/x": 1 }
    }
  ])JSON"),
      std::nullopt, {})};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "tools": [
      {
        "name": "t",
        "inputSchema": {
          "type": "object"
        },
        "_meta": {
          "a-b.c/x": 1
        }
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(tools_list_result_rejects_a_metadata_prefix_ending_in_a_hyphen) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "_meta": { "a-/x": 1 }
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

// The name after the slash "MUST begin and end with an alphanumeric
// character" and may carry hyphens, underscores and dots in between
TEST(tools_list_result_rejects_a_metadata_name_starting_with_a_hyphen) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "_meta": { "a.b/-x": 1 }
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_rejects_a_metadata_name_ending_with_a_hyphen) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "_meta": { "a.b/x-": 1 }
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_accepts_a_metadata_name_with_inner_punctuation) {
  const auto result{sourcemeta::core::mcp_make_tools_list_result(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "_meta": { "a.b/x_y-z.w0": 1 }
    }
  ])JSON"),
      std::nullopt, {})};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "tools": [
      {
        "name": "t",
        "inputSchema": {
          "type": "object"
        },
        "_meta": {
          "a.b/x_y-z.w0": 1
        }
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

// A sampling block names its own kind, so one that names none, or names it
// with something other than a string, is no block at all
// https://modelcontextprotocol.io/specification/2026-07-28/schema#samplingmessage
TEST(input_required_result_rejects_a_sampling_block_without_a_type) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [ { "role": "user", "content": {} } ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_sampling_block_with_a_non_string_type) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [ { "role": "user", "content": { "type": 1 } } ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_with_a_sampling_audio_block) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [
          {
            "role": "user",
            "content": {
              "type": "audio",
              "data": "AAAA",
              "mimeType": "audio/wav"
            }
          }
        ]
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 10,
            "messages": [
              {
                "role": "user",
                "content": {
                  "type": "audio",
                  "data": "AAAA",
                  "mimeType": "audio/wav"
                }
              }
            ]
          }
        }
      }
    }
  })JSON"));
}

// A tool use names the call it stands for and carries its arguments as an
// object
// https://modelcontextprotocol.io/specification/2026-07-28/schema#toolusecontent
TEST(input_required_result_rejects_a_tool_use_with_a_non_string_id) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use", "id": 1, "name": "tool", "input": {}
            }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_tool_use_with_a_non_string_name) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use", "id": "call", "name": 1, "input": {}
            }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_tool_use_without_an_input) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [
          {
            "role": "assistant",
            "content": { "type": "tool_use", "id": "call", "name": "tool" }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// Each sampling option is held to its own shape
// https://modelcontextprotocol.io/specification/2026-07-28/schema#createmessagerequestparams
TEST(input_required_result_rejects_a_non_number_temperature) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "temperature": "warm"
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_accepts_a_numeric_temperature) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "temperature": 0.5
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 10,
            "messages": [],
            "temperature": 0.5
          }
        }
      }
    }
  })JSON"));
}

TEST(input_required_result_rejects_stop_sequences_that_are_not_strings) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "stopSequences": [ 1 ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_accepts_stop_sequences) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "stopSequences": [ "stop" ]
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 10,
            "messages": [],
            "stopSequences": [ "stop" ]
          }
        }
      }
    }
  })JSON"));
}

// A tool choice names one of three modes
// https://modelcontextprotocol.io/specification/2026-07-28/schema#toolchoice
TEST(input_required_result_rejects_a_non_string_tool_choice_mode) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "toolChoice": { "mode": 1 }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_accepts_the_auto_tool_choice_mode) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "toolChoice": { "mode": "auto" }
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 10,
            "messages": [],
            "toolChoice": {
              "mode": "auto"
            }
          }
        }
      }
    }
  })JSON"));
}

TEST(input_required_result_accepts_the_none_tool_choice_mode) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "toolChoice": { "mode": "none" }
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 10,
            "messages": [],
            "toolChoice": {
              "mode": "none"
            }
          }
        }
      }
    }
  })JSON"));
}

TEST(input_required_result_accepts_the_required_tool_choice_mode) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "toolChoice": { "mode": "required" }
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 10,
            "messages": [],
            "toolChoice": {
              "mode": "required"
            }
          }
        }
      }
    }
  })JSON"));
}

TEST(input_required_result_accepts_a_tool_choice_without_a_mode) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "toolChoice": {}
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 10,
            "messages": [],
            "toolChoice": {}
          }
        }
      }
    }
  })JSON"));
}

TEST(input_required_result_rejects_a_non_number_model_priority) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "modelPreferences": { "costPriority": "high" }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_negative_model_priority) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "modelPreferences": { "speedPriority": -1 }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_accepts_a_model_priority_at_its_bounds) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "modelPreferences": { "costPriority": 0, "speedPriority": 1 }
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 10,
            "messages": [],
            "modelPreferences": {
              "costPriority": 0,
              "speedPriority": 1
            }
          }
        }
      }
    }
  })JSON"));
}

// A model hint is an object naming a model
// https://modelcontextprotocol.io/specification/2026-07-28/schema#modelhint
TEST(input_required_result_rejects_a_model_hint_that_is_not_an_object) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "modelPreferences": { "hints": [ true ] }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_accepts_a_model_hint) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "modelPreferences": { "hints": [ { "name": "m" } ] }
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 10,
            "messages": [],
            "modelPreferences": {
              "hints": [
                {
                  "name": "m"
                }
              ]
            }
          }
        }
      }
    }
  })JSON"));
}

// An interim continuation is read off a request that names itself, speaks a
// revision carrying MRTR, and names an operation that can be continued
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr
TEST(request_input_responses_ignores_a_fractional_identifier) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1.5,
    "method": "tools/call",
    "params": { "inputResponses": {} }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_input_responses(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            nullptr);
}

TEST(request_input_responses_ignores_a_revision_without_mrtr) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "tools/call",
    "params": { "inputResponses": {} }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_input_responses(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, envelope),
            nullptr);
}

TEST(request_input_responses_ignores_a_response_envelope) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0", "id": 1, "result": {}
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_input_responses(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            nullptr);
}

TEST(request_input_responses_ignores_positional_parameters) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0", "id": 1, "method": "tools/call", "params": []
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_input_responses(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            nullptr);
}

TEST(request_input_responses_ignores_absent_responses) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0", "id": 1, "method": "tools/call", "params": {}
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_input_responses(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            nullptr);
}

TEST(request_input_responses_ignores_responses_that_are_not_an_object) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "tools/call",
    "params": { "inputResponses": true }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_input_responses(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            nullptr);
}

TEST(request_state_ignores_a_fractional_identifier) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1.5,
    "method": "tools/call",
    "params": { "requestState": "token" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_request_state(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope)
                   .has_value());
}

TEST(request_state_ignores_a_revision_without_mrtr) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "tools/call",
    "params": { "requestState": "token" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_request_state(
                   sourcemeta::core::MCPProtocolVersion::V_2025_11_25, envelope)
                   .has_value());
}

TEST(request_state_ignores_a_response_envelope) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0", "id": 1, "result": {}
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_request_state(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope)
                   .has_value());
}

TEST(request_state_ignores_positional_parameters) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0", "id": 1, "method": "tools/call", "params": []
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_request_state(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope)
                   .has_value());
}

TEST(request_state_ignores_an_absent_state) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0", "id": 1, "method": "tools/call", "params": {}
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_request_state(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope)
                   .has_value());
}

TEST(request_state_ignores_a_state_that_is_not_a_string) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "tools/call",
    "params": { "requestState": 1 }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_request_state(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope)
                   .has_value());
}

// A nested request names its operation and carries no envelope of its
// own, since the outer response is the envelope
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr
TEST(input_required_result_rejects_a_nested_request_without_a_method) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_input_required_response(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/call",
          sourcemeta::core::JSON{0},
          sourcemeta::core::parse_json(R"JSON({ "r": { "params": {} } })JSON"),
          std::nullopt, capabilities),
      "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_nested_method_that_is_not_a_string) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_input_required_response(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/call",
          sourcemeta::core::JSON{0},
          sourcemeta::core::parse_json(R"JSON({ "r": { "method": 1 } })JSON"),
          std::nullopt, capabilities),
      "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_nested_request_carrying_jsonrpc) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({
    "r": {
      "method": "roots/list",
      "jsonrpc": "2.0"
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_nested_parameters_that_are_not_an_object) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_input_required_response(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/call",
          sourcemeta::core::JSON{0},
          sourcemeta::core::parse_json(
              R"JSON({ "r": { "method": "roots/list", "params": true } })JSON"),
          std::nullopt, capabilities),
      "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_nested_parameters_with_bad_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({
    "r": {
      "method": "roots/list",
      "params": {
        "_meta": true
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_an_unknown_nested_method) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({ "r": { "method": "tools/list" } })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// An elicitation asks a question, so it carries the message that asks
// it and either a form schema or an address to send the user to
// https://modelcontextprotocol.io/specification/2026-07-28/client/elicitation
TEST(input_required_result_rejects_an_elicitation_without_parameters) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_input_required_response(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/call",
          sourcemeta::core::JSON{0},
          sourcemeta::core::parse_json(
              R"JSON({ "r": { "method": "elicitation/create" } })JSON"),
          std::nullopt, capabilities),
      "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_non_string_elicitation_mode) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "m",
        "mode": 1
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_url_elicitation_without_an_address) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "m",
        "mode": "url"
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_non_string_elicitation_address) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "m",
        "mode": "url",
        "url": 1
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_url_elicitation_the_client_cannot_take) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "m",
        "mode": "url",
        "url": "https://e.com/"
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_form_elicitation_without_a_schema) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "m",
        "mode": "form"
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_form_elicitation_the_client_cannot_take) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "m",
        "mode": "form",
        "requestedSchema": {
          "type": "object",
          "properties": {}
        }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A client that asked for elicitation without naming the url mode is
// asking for the form mode, which is the only other one
TEST(input_required_result_accepts_an_implicit_form_elicitation) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.elicitation = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(
                    R"JSON({
    "r": {
      "method": "elicitation/create",
      "params": {
        "message": "m",
        "requestedSchema": {
          "type": "object",
          "properties": {}
        }
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "elicitation/create",
          "params": {
            "message": "m",
            "requestedSchema": {
              "type": "object",
              "properties": {}
            }
          }
        }
      }
    }
  })JSON"));
}

// Sampling is asked for only of a client that offered it
// https://modelcontextprotocol.io/specification/2026-07-28/client/sampling
TEST(input_required_result_rejects_sampling_the_client_cannot_take) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": []
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_sampling_without_parameters) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_input_required_response(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/call",
          sourcemeta::core::JSON{0},
          sourcemeta::core::parse_json(
              R"JSON({ "r": { "method": "sampling/createMessage" } })JSON"),
          std::nullopt, capabilities),
      "Invalid or unsupported nested input requests");
}

// The context a sampling request may draw on is one of three names,
// and anything beyond this server needs the client to have offered it
TEST(input_required_result_accepts_a_context_of_none_without_the_capability) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(
                    R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [],
        "includeContext": "none"
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 1,
            "messages": [],
            "includeContext": "none"
          }
        }
      }
    }
  })JSON"));
}

TEST(input_required_result_rejects_this_server_context_without_the_capability) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [],
        "includeContext": "thisServer"
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_sampling_without_messages) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_sampling_without_a_token_budget) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "messages": []
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_fractional_token_budget) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1.5,
        "messages": []
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A tool declares the arguments it takes, and where it declares a
// result it declares that as an object too
// https://modelcontextprotocol.io/specification/2026-07-28/schema#tool
TEST(tools_list_result_rejects_a_tool_without_an_input_schema) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tools_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(R"JSON([ { "name": "t" } ])JSON"),
          std::nullopt, {}),
      "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_rejects_an_output_schema_that_is_not_an_object) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
    {
      "name": "t",
      "inputSchema": {
        "type": "object"
      },
      "outputSchema": true
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

// A tool annotation carries a display title and a set of boolean
// hints
// https://modelcontextprotocol.io/specification/2026-07-28/schema#toolannotations
TEST(tools_list_result_rejects_tool_annotations_that_are_not_an_object) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
    {
      "name": "t",
      "inputSchema": {
        "type": "object"
      },
      "annotations": true
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_rejects_a_non_string_annotation_title) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
    {
      "name": "t",
      "inputSchema": {
        "type": "object"
      },
      "annotations": {
        "title": 1
      }
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_accepts_an_annotation_title) {
  const auto result{sourcemeta::core::mcp_make_tools_list_result(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      sourcemeta::core::parse_json(
          R"JSON([
    {
      "name": "t",
      "inputSchema": {
        "type": "object"
      },
      "annotations": {
        "title": "T"
      }
    }
  ])JSON"),
      std::nullopt, {})};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "tools": [
      {
        "name": "t",
        "inputSchema": {
          "type": "object"
        },
        "annotations": {
          "title": "T"
        }
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

// A resource is an object addressed by a URI, with a media type
// that parses where it carries one
// https://modelcontextprotocol.io/specification/2026-07-28/schema#resource
TEST(resources_list_result_rejects_an_entry_that_is_not_an_object) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([ true ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_uri_that_is_not_a_uri) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resources_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(
              R"JSON([ { "uri": "/relative", "name": "a" } ])JSON"),
          std::nullopt, {}),
      "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_media_type_that_does_not_parse) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
    {
      "uri": "file:///a",
      "name": "a",
      "mimeType": "not a media type"
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

// A size counts octets, so it is a whole number and not a negative one. An
// empty resource counts zero of them, which is a size like any other
TEST(resources_list_result_rejects_a_negative_size) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resources_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(
              R"JSON([ { "uri": "file:///a", "name": "a", "size": -1 } ])JSON"),
          std::nullopt, {}),
      "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_accepts_a_size_of_zero) {
  const auto result{sourcemeta::core::mcp_make_resources_list_result(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      sourcemeta::core::parse_json(
          R"JSON([ { "uri": "file:///a", "name": "a", "size": 0 } ])JSON"),
      std::nullopt, {})};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [
      {
        "uri": "file:///a",
        "name": "a",
        "size": 0
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(resources_list_result_rejects_a_fractional_size) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(
                             R"JSON([
    {
      "uri": "file:///a",
      "name": "a",
      "size": 1.5
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_accepts_a_size) {
  const auto result{sourcemeta::core::mcp_make_resources_list_result(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      sourcemeta::core::parse_json(
          R"JSON([ { "uri": "file:///a", "name": "a", "size": 12 } ])JSON"),
      std::nullopt, {})};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [
      {
        "uri": "file:///a",
        "name": "a",
        "size": 12
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

// Resource contents carry either text or a blob
// https://modelcontextprotocol.io/specification/2026-07-28/server/prompts#embedded-resources
TEST(resources_read_result_rejects_contents_with_neither_text_nor_blob) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_read_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "uri": "file:///a",
      "name": "a"
    }
  ])JSON"),
                         {}),
                     "Invalid MCP resource contents entry");
}

TEST(resources_read_result_rejects_contents_with_a_non_string_text) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_read_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "uri": "file:///a",
      "name": "a",
      "text": 1
    }
  ])JSON"),
                         {}),
                     "Invalid MCP resource contents entry");
}

TEST(resources_read_result_rejects_contents_with_a_non_string_blob) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_read_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "uri": "file:///a",
      "name": "a",
      "blob": 1
    }
  ])JSON"),
                         {}),
                     "Invalid MCP resource contents entry");
}

TEST(resources_read_result_accepts_contents_carrying_a_blob) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_read_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([
    {
      "uri": "file:///a",
      "name": "a",
      "blob": "AAAA"
    }
  ])JSON"),
                {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "contents": [ { "uri": "file:///a", "name": "a", "blob": "AAAA" } ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

// A resource is addressed by a URI written as a string, and its
// media type likewise
TEST(resources_list_result_rejects_a_uri_that_is_not_a_string) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "uri": 1,
      "name": "a"
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_media_type_that_is_not_a_string) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "uri": "file:///a",
      "name": "a",
      "mimeType": 1
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

// A prompt lists the arguments it takes, each an object naming
// itself and saying whether it is required
// https://modelcontextprotocol.io/specification/2026-07-28/schema#prompt
TEST(prompts_list_result_rejects_arguments_that_are_not_an_array) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "p",
      "arguments": true
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

TEST(prompts_list_result_rejects_an_argument_without_a_name) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "p",
      "arguments": [
        {}
      ]
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

TEST(prompts_list_result_rejects_a_prompt_that_is_not_an_object) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([ true ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

// A content block carries the same annotations a resource does
// https://modelcontextprotocol.io/specification/2026-07-28/schema#contentblock
TEST(tool_success_rejects_a_content_block_with_bad_annotations) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{0},
                         sourcemeta::core::JSON::make_object(),
                         sourcemeta::core::parse_json(R"JSON([
    {
      "type": "text",
      "text": "x",
      "annotations": true
    }
  ])JSON"),
                         std::nullopt),
                     "Invalid MCP content block");
}

TEST(tool_success_rejects_a_content_block_with_a_non_string_type) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{0},
                         sourcemeta::core::JSON::make_object(),
                         sourcemeta::core::parse_json(R"JSON([
    {
      "type": 1
    }
  ])JSON"),
                         std::nullopt),
                     "Invalid MCP content block");
}

TEST(tool_success_rejects_an_image_block_without_data) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{0},
                         sourcemeta::core::JSON::make_object(),
                         sourcemeta::core::parse_json(R"JSON([
    {
      "type": "image",
      "mimeType": "image/png"
    }
  ])JSON"),
                         std::nullopt),
                     "Invalid MCP content block");
}

TEST(tool_success_rejects_an_image_block_with_an_unparseable_media_type) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{0},
                         sourcemeta::core::JSON::make_object(),
                         sourcemeta::core::parse_json(R"JSON([
    {
      "type": "image",
      "data": "AAAA",
      "mimeType": "nope"
    }
  ])JSON"),
                         std::nullopt),
                     "Invalid MCP content block");
}

TEST(tool_success_rejects_a_resource_block_without_a_resource) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{0},
                         sourcemeta::core::JSON::make_object(),
                         sourcemeta::core::parse_json(R"JSON([
    {
      "type": "resource"
    }
  ])JSON"),
                         std::nullopt),
                     "Invalid MCP content block");
}

TEST(tool_success_rejects_an_unknown_content_block_type) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{0},
                         sourcemeta::core::JSON::make_object(),
                         sourcemeta::core::parse_json(R"JSON([
    {
      "type": "video"
    }
  ])JSON"),
                         std::nullopt),
                     "Invalid MCP content block");
}

// A resource link block arrived in 2025-06-18
// https://modelcontextprotocol.io/specification/2026-07-28/schema#resourcelink
TEST(tool_success_rejects_a_resource_link_on_2025_03_26) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2025_03_26,
                         sourcemeta::core::JSON{0},
                         sourcemeta::core::JSON::make_object(),
                         sourcemeta::core::parse_json(R"JSON([
    {
      "type": "resource_link",
      "uri": "file:///a",
      "name": "a"
    }
  ])JSON"),
                         std::nullopt),
                     "Invalid MCP content block");
}

// A last-modified annotation is a timestamp written as a
// string, so anything else is no timestamp
TEST(resources_list_result_rejects_a_non_string_last_modified) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "uri": "file:///a",
      "name": "a",
      "annotations": {
        "lastModified": 1
      }
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_last_modified_that_is_not_rfc3339) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "uri": "file:///a",
      "name": "a",
      "annotations": {
        "lastModified": "yesterday"
      }
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

// A sampling message names the role that produced it and the
// content it carries
// https://modelcontextprotocol.io/specification/2026-07-28/schema#samplingmessage
TEST(input_required_result_rejects_a_sampling_message_without_a_role) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "content": {
              "type": "text",
              "text": "x"
            }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_sampling_message_with_a_non_string_role) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": 1,
            "content": {
              "type": "text",
              "text": "x"
            }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_sampling_message_with_an_unknown_role) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "system",
            "content": {
              "type": "text",
              "text": "x"
            }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_sampling_message_without_content) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "user"
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_sampling_message_with_bad_metadata) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "user",
            "content": {
              "type": "text",
              "text": "x"
            },
            "_meta": true
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// The sampling options that are objects are held to that
TEST(input_required_result_rejects_sampling_metadata_that_is_not_an_object) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [],
        "metadata": true
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// Drawing on every server needs the client to have offered
// that reach
TEST(
    input_required_result_rejects_an_all_servers_context_without_the_capability) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [],
        "includeContext": "allServers"
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_accepts_an_all_servers_context) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [],
        "includeContext": "allServers"
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 1,
            "messages": [],
            "includeContext": "allServers"
          }
        }
      }
    }
  })JSON"));
}

// A tool result answers one tool use by naming it, and
// carries its own content as a list
// https://modelcontextprotocol.io/specification/2026-07-28/schema#toolresultcontent
TEST(input_required_result_rejects_a_tool_result_without_a_tool_use_id) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use",
              "id": "c",
              "name": "t",
              "input": {}
            }
          },
          {
            "role": "user",
            "content": {
              "type": "tool_result",
              "content": []
            }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_tool_result_without_content) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use",
              "id": "c",
              "name": "t",
              "input": {}
            }
          },
          {
            "role": "user",
            "content": {
              "type": "tool_result",
              "toolUseId": "c"
            }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_rejects_a_tool_result_with_a_non_boolean_error) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use",
              "id": "c",
              "name": "t",
              "input": {}
            }
          },
          {
            "role": "user",
            "content": {
              "type": "tool_result",
              "toolUseId": "c",
              "content": [],
              "isError": 1
            }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A tool result belongs to the user message that follows the
// tool use it answers, so one standing alone answers nothing
TEST(input_required_result_rejects_a_tool_result_answering_nothing) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "user",
            "content": {
              "type": "tool_result",
              "toolUseId": "c",
              "content": []
            }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A peer descriptor is an object naming itself, and the fields a
// revision added to it are strings where they appear
// https://modelcontextprotocol.io/specification/2026-07-28/schema#implementation
TEST(make_initialize_result_rejects_client_info_that_is_not_an_object) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": true
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32602,
      "message": "Invalid params"
    }
  })JSON"));
}

TEST(make_initialize_result_rejects_a_non_string_client_description) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": {
        "name": "c",
        "version": "1",
        "description": 1
      }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32602,
      "message": "Invalid params"
    }
  })JSON"));
}

TEST(make_initialize_result_rejects_a_non_string_client_website_url) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": {
        "name": "c",
        "version": "1",
        "websiteUrl": 1
      }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32602,
      "message": "Invalid params"
    }
  })JSON"));
}

// A site carrying bytes no text holds leaves the client information
// unreadable, so the handshake answers it the way it answers any parameters it
// cannot read
// https://modelcontextprotocol.io/specification/2025-11-25/schema#implementation
TEST(make_initialize_result_rejects_a_client_website_url_no_message_holds) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": {
        "name": "c",
        "version": "1"
      }
    }
  })JSON")};
  request.at("params")
      .at("clientInfo")
      .assign("websiteUrl", sourcemeta::core::JSON{"https://x\xFF"});
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32602,
      "message": "Invalid params"
    }
  })JSON"));
}

// A received icon is asked only to carry strings, which a media
// type that is not one does not
TEST(make_initialize_result_rejects_a_non_string_client_icon_media_type) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": {
        "name": "c",
        "version": "1",
        "icons": [
          {
            "src": "i.svg",
            "mimeType": 1
          }
        ]
      }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32602,
      "message": "Invalid params"
    }
  })JSON"));
}

// A tool result carries its content as a list
TEST(input_required_result_rejects_a_tool_result_whose_content_is_not_a_list) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use",
              "id": "c",
              "name": "t",
              "input": {}
            }
          },
          {
            "role": "user",
            "content": {
              "type": "tool_result",
              "toolUseId": "c",
              "content": true
            }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A tool result only answers a tool use, which a client that did
// not offer sampling tools never receives
TEST(input_required_result_rejects_a_tool_result_the_client_cannot_take) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use",
              "id": "c",
              "name": "t",
              "input": {}
            }
          },
          {
            "role": "user",
            "content": {
              "type": "tool_result",
              "toolUseId": "c",
              "content": []
            }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_accepts_a_this_server_context) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_context = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_form = true;
  capabilities.elicitation_url = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [],
        "includeContext": "thisServer"
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 1,
            "messages": [],
            "includeContext": "thisServer"
          }
        }
      }
    }
  })JSON"));
}

// Naming a tool choice asks for sampling tools just as listing
// tools does
TEST(input_required_result_rejects_a_tool_choice_the_client_cannot_take) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [],
        "toolChoice": {
          "mode": "auto"
        }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A tool result only answers a tool use, and a client that did not offer
// sampling tools never issues one to answer
TEST(input_required_result_rejects_a_lone_tool_result_without_the_capability) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [
          {
            "role": "user",
            "content": {
              "type": "tool_result",
              "toolUseId": "c",
              "content": []
            }
          }
        ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// An extension capability maps a prefixed key to an object of its own
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(serialize_server_capabilities_rejects_a_non_object_extension_entry) {
  sourcemeta::core::MCPServerCapabilities capabilities;
  capabilities.extensions =
      sourcemeta::core::parse_json(R"JSON({ "a.b/x": true })JSON");
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2026-07-28"}};
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_server_discover_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{0}, capabilities, server,
                         SUPPORTED, "", {}),
                     "Invalid capability map");
}

// A prompt carries metadata on the same terms as anything else
TEST(prompts_list_result_rejects_a_prompt_with_bad_metadata) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_prompts_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(
              R"JSON([ { "name": "p", "_meta": { "bad key": 1 } } ])JSON"),
          std::nullopt, {}),
      "Invalid MCP prompt descriptor entry");
}

// The writer serves the cacheable operations alone
// https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/caching#cacheable-results
TEST(write_result_rejects_an_operation_that_is_not_cacheable) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "ping",
          sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Writer requires a cacheable operation");
}

TEST(write_result_rejects_a_result_that_is_not_an_object) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "tools/list", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON(true)JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid MCP result object");
}

// A cached result is a complete one
TEST(write_result_rejects_a_result_type_that_is_not_complete) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "tools/list", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({
    "tools": [],
    "resultType": "input_required"
  })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Writer requires a complete result");
}

// A discovery result advertises the revisions it serves and the
// capabilities it offers
// https://modelcontextprotocol.io/specification/2026-07-28/basic/versioning
TEST(write_result_rejects_a_discovery_without_supported_versions) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "server/discover", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({ "capabilities": {} })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid discovery result");
}

TEST(write_result_rejects_discovery_versions_that_are_not_an_array) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "server/discover", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({
    "supportedVersions": true,
    "capabilities": {}
  })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid discovery result");
}

TEST(write_result_rejects_an_empty_discovery_version_list) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "server/discover", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({
    "supportedVersions": [],
    "capabilities": {}
  })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid discovery result");
}

TEST(write_result_rejects_a_discovery_without_capabilities) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "server/discover", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({
    "supportedVersions": [
      "2026-07-28"
    ]
  })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid discovery result");
}

TEST(write_result_rejects_discovery_capabilities_that_do_not_validate) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "server/discover", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({
    "supportedVersions": [
      "2026-07-28"
    ],
    "capabilities": {
      "tools": true
    }
  })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid discovery result");
}

TEST(write_result_rejects_non_string_discovery_instructions) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "server/discover", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({
    "supportedVersions": [
      "2026-07-28"
    ],
    "capabilities": {},
    "instructions": 1
  })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid discovery instructions");
}

TEST(write_result_rejects_a_non_string_discovery_version) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "server/discover", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({
    "supportedVersions": [
      "2026-07-28",
      1
    ],
    "capabilities": {}
  })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid discovery protocol version");
}

TEST(write_result_rejects_an_unknown_discovery_version) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "server/discover", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({
    "supportedVersions": [
      "2026-07-28",
      "1999-01-01"
    ],
    "capabilities": {}
  })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid discovery protocol version");
}

// The revision the result is written for is one of the revisions it
// advertises
TEST(write_result_rejects_a_discovery_not_serving_its_own_revision) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "server/discover", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({
    "supportedVersions": [
      "2025-11-25"
    ],
    "capabilities": {}
  })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Discovery must include its serving revision");
}

// Each precomputed entry is held to the shape its operation lists
TEST(write_result_rejects_an_invalid_prompt_entry) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "prompts/list", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({
    "prompts": [
      true
    ]
  })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid precomputed MCP result entry");
}

TEST(write_result_rejects_an_invalid_resource_entry) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "resources/list", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({
    "resources": [
      true
    ]
  })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid precomputed MCP result entry");
}

TEST(write_result_rejects_an_invalid_resource_template_entry) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "resources/templates/list", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(R"JSON({
    "resourceTemplates": [
      true
    ]
  })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid precomputed MCP result entry");
}

// A media block carries annotations only where the caller asked for some
TEST(make_image_block_without_annotations) {
  const auto block{sourcemeta::core::mcp_make_image_block(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "AAAA", "image/png",
      {})};
  EXPECT_EQ(block, sourcemeta::core::parse_json(R"JSON({
    "type": "image",
    "data": "AAAA",
    "mimeType": "image/png"
  })JSON"));
}

// Only 2026-07-28 asks a result to name its type, so an earlier revision
// carries no server identification either
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#responses
TEST(decorate_result_leaves_a_legacy_revision_undecorated) {
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto result{sourcemeta::core::mcp_decorate_result(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
      sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON"), server)};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON"));
}

// The cache hints arrive with the one revision that describes them, so a
// result going out under an earlier one is handed back as it stands rather
// than held to anything that decoration asks
// https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/caching#cacheable-results
// A legacy revision has nothing to decorate, so the result goes back as it
// came, including a member the operation it belongs to never describes
TEST(decorate_cacheable_result_passes_a_legacy_read_through_untouched) {
  const auto result{sourcemeta::core::parse_json(
      R"JSON({ "contents": [], "nextCursor": false })JSON")};
  const sourcemeta::core::MCPCachePolicy policy{
      .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private};
  EXPECT_EQ(sourcemeta::core::mcp_decorate_cacheable_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, result,
                policy, "resources/read"),
            result);
  EXPECT_EQ(sourcemeta::core::mcp_decorate_cacheable_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18, result,
                policy, "resources/read"),
            result);
  EXPECT_EQ(sourcemeta::core::mcp_decorate_cacheable_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, result,
                policy, "resources/read"),
            result);
}

TEST(decorate_result_rejects_a_result_type_that_is_not_a_string) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_decorate_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(R"JSON({ "resultType": 1 })JSON"),
          std::nullopt),
      "The complete-result decorator cannot construct interim or extension "
      "results");
}

// Only a complete result may be cached, and the decoration a cacheable result
// goes through turns down a result that named another type
// https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/caching#cacheable-results
TEST(decorate_cacheable_result_rejects_a_non_string_result_type) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_decorate_cacheable_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(
              R"JSON({ "tools": [], "resultType": 1 })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public},
          "tools/list"),
      "The complete-result decorator cannot construct interim or extension "
      "results");
}

TEST(tool_call_arguments_ignores_a_fractional_identifier) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1.5,
    "method": "tools/call",
    "params": { "arguments": {} }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_tool_call_arguments(envelope), nullptr);
}

TEST(tool_call_arguments_ignores_a_response_envelope) {
  const auto envelope{sourcemeta::core::parse_json(
      R"JSON({ "jsonrpc": "2.0", "id": 1, "result": {} })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_tool_call_arguments(envelope), nullptr);
}

// The writer holds a precomputed entry to the shape its operation lists, which
// an empty list never reaches
TEST(write_result_accepts_a_precomputed_tool_entry) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      sourcemeta::core::JSON{1}, sourcemeta::core::parse_json(R"JSON({
    "tools": [ { "name": "t", "inputSchema": { "type": "object" } } ]
  })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public});
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"tools\":[{\"name\":"
            "\"t\",\"inputSchema\":{\"type\":\"object\"}}],\"resultType\":"
            "\"complete\",\"ttlMs\":1,\"cacheScope\":\"public\"}}");
}

TEST(write_result_accepts_string_discovery_instructions) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "server/discover", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(R"JSON({
    "supportedVersions": [ "2026-07-28", "2025-11-25" ],
    "capabilities": {},
    "instructions": "hello"
  })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public});
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"supportedVersions\":["
            "\"2026-07-28\",\"2025-11-25\"],\"capabilities\":{},"
            "\"instructions\":\"hello\",\"resultType\":\"complete\","
            "\"ttlMs\":1,\"cacheScope\":\"public\"}}");
}

// Structured content arrived in 2025-06-18 as an object, and only 2026-07-28
// widened it to any JSON value
// https://modelcontextprotocol.io/specification/2026-07-28/schema#calltoolresult
TEST(tool_success_rejects_non_object_structured_content_on_2025_11_25) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_success(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON{1}, sourcemeta::core::JSON{true},
          sourcemeta::core::parse_json(R"JSON([])JSON"), std::nullopt),
      "Legacy structuredContent must be an object");
}

// The handshake answers with the newest revision it supports that still uses
// The handshake answers with the newest revision the server serves that still
// uses a handshake, whichever order the list names them in. The request names
// a revision the list does not carry, so the answer is the server's own pick
// rather than an echo of what was asked for
// https://modelcontextprotocol.io/specification/2026-07-28/basic/versioning#protocol-version-negotiation
TEST(make_initialize_result_picks_the_newest_revision_listed_newest_first) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> SUPPORTED{
      {"2025-11-25", "2025-03-26"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-06-18",
      "capabilities": {},
      "clientInfo": { "name": "c", "version": "1" }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": {
        "name": "srv",
        "version": "1.0.0"
      }
    }
  })JSON"));
}

TEST(make_initialize_result_picks_the_newest_revision_listed_oldest_first) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> SUPPORTED{
      {"2025-03-26", "2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-06-18",
      "capabilities": {},
      "clientInfo": { "name": "c", "version": "1" }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": {
        "name": "srv",
        "version": "1.0.0"
      }
    }
  })JSON"));
}

TEST(make_initialize_result_rejects_a_fractional_identifier) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1.5,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "error": {
      "code": -32600,
      "message": "Invalid Request"
    }
  })JSON"));
}

TEST(make_initialize_result_rejects_a_response_envelope) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(
      R"JSON({ "jsonrpc": "2.0", "id": 1, "result": {} })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32600,
      "message": "Invalid Request"
    }
  })JSON"));
}

TEST(make_initialize_result_rejects_another_method) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "tools/list",
    "params": { "protocolVersion": "2025-11-25" }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32600,
      "message": "Invalid Request"
    }
  })JSON"));
}

TEST(make_initialize_result_rejects_params_without_capabilities) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "clientInfo": { "name": "c", "version": "1" }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "error": {
      "code": -32602,
      "message": "Invalid params"
    }
  })JSON"));
}

// A client may ask for a revision this server does not serve, which the
// handshake answers by naming what it does serve
// https://modelcontextprotocol.io/specification/2026-07-28/basic/versioning#protocol-version-negotiation
TEST(make_initialize_result_offers_its_own_revision_for_an_unserved_request) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2025-11-25"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-03-26",
      "capabilities": {},
      "clientInfo": { "name": "c", "version": "1" }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": {
        "name": "srv",
        "version": "1.0.0"
      }
    }
  })JSON"));
}

TEST(request_input_responses_ignores_an_envelope_without_parameters) {
  const auto envelope{sourcemeta::core::parse_json(
      R"JSON({ "jsonrpc": "2.0", "id": 1, "method": "tools/call" })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_input_responses(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            nullptr);
}

TEST(request_state_ignores_an_envelope_without_parameters) {
  const auto envelope{sourcemeta::core::parse_json(
      R"JSON({ "jsonrpc": "2.0", "id": 1, "method": "tools/call" })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_request_state(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope)
                   .has_value());
}

TEST(write_result_rejects_a_result_type_that_is_not_a_string) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "tools/list", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(
              R"JSON({ "tools": [], "resultType": 1 })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Writer requires a complete result");
}

TEST(prompts_get_result_rejects_a_message_without_a_role) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_get_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "",
                         sourcemeta::core::parse_json(R"JSON([
    { "content": { "type": "text", "text": "hi" } }
  ])JSON")),
                     "Invalid prompt message");
}

TEST(prompts_get_result_rejects_a_non_string_role) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_get_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "",
                         sourcemeta::core::parse_json(R"JSON([
    { "role": 1, "content": { "type": "text", "text": "hi" } }
  ])JSON")),
                     "Invalid prompt message");
}

TEST(prompts_get_result_rejects_a_message_without_content) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_get_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "",
                         sourcemeta::core::parse_json(R"JSON([
    { "role": "user" }
  ])JSON")),
                     "Invalid prompt message");
}

TEST(prompts_get_result_accepts_an_assistant_message) {
  const auto result{sourcemeta::core::mcp_make_prompts_get_result(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "",
      sourcemeta::core::parse_json(R"JSON([
    { "role": "assistant", "content": { "type": "text", "text": "hi" } }
  ])JSON"))};
  EXPECT_EQ(result, sourcemeta::core::parse_json(R"JSON({
    "messages": [
      {
        "role": "assistant",
        "content": {
          "type": "text",
          "text": "hi"
        }
      }
    ],
    "resultType": "complete"
  })JSON"));
}

// A tool error reports what went wrong in the block of text its result cannot
// go without, so bytes no message can hold leave nothing to report
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(tool_error_rejects_a_message_that_is_not_text) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_error(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         sourcemeta::core::JSON{7}, "a\xFF"),
                     "Text content must be text");
}

// Text a message can hold travels as it arrived however far beyond ASCII it
// reaches, and a control the writer can escape is one the response still
// carries
TEST(tool_error_accepts_text_beyond_ascii) {
  const auto identifier{sourcemeta::core::JSON{7}};
  const auto envelope{sourcemeta::core::mcp_make_tool_error(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, identifier,
      "café\u0001")};
  const auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 7,
    "result": {
      "content": [ { "type": "text", "text": "café\u0001" } ],
      "isError": true
    }
  })JSON")};
  EXPECT_EQ(envelope, expected);
}

// Instructions are carried only when there are any, so bytes no message can
// hold leave them out rather than leaving the handshake unreadable
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_initialize_result_omits_instructions_that_are_not_text) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  const auto envelope{sourcemeta::core::mcp_make_initialize_response(
      request, capabilities, server, SUPPORTED, "a\xFF")};
  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": {
        "name": "srv",
        "version": "1.0.0"
      }
    }
  })JSON"));
}

// A server names its title, description and site only when it has them, so
// bytes no message can hold leave those members out rather than leave the
// handshake unanswerable
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_initialize_result_omits_server_information_that_is_not_text) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = "a\xFF",
                                                   .description = "a\xFF",
                                                   .website_url = "a\xFF"};
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                request, capabilities, server, SUPPORTED),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "serverInfo": { "name": "srv", "version": "1.0.0" }
    }
  })JSON"));
}

// What a vendor hangs on a result under its own key is the vendor's to shape,
// so bytes the rest of the message would not carry stay where they were put
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(decorate_result_keeps_metadata_a_message_could_not_carry) {
  auto metadata{sourcemeta::core::JSON::make_object()};
  metadata.assign("example.com/text", sourcemeta::core::JSON{"a\xFF"});
  auto result{sourcemeta::core::parse_json(R"JSON({ "status": "ok" })JSON")};
  result.assign("_meta", metadata);
  auto expected{sourcemeta::core::parse_json(
      R"JSON({ "status": "ok", "resultType": "complete" })JSON")};
  expected.assign("_meta", metadata);
  EXPECT_EQ(sourcemeta::core::mcp_decorate_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                std::move(result)),
            expected);
}

// A member the revision describes nowhere belongs to whoever put it there, so
// the decoration hands it back as it stands even where its bytes are ones the
// rest of the message would not carry
// https://modelcontextprotocol.io/specification/2026-07-28/schema#result
TEST(decorate_result_keeps_members_a_message_could_not_carry) {
  auto result{sourcemeta::core::parse_json(R"JSON({ "status": "ok" })JSON")};
  result.assign("structuredContent", sourcemeta::core::JSON{"a\xFF"});
  result.assign("example.com/note", sourcemeta::core::JSON{"b\xFF"});
  const auto decorated{sourcemeta::core::mcp_decorate_result(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, result)};
  auto expected{sourcemeta::core::parse_json(
      R"JSON({ "status": "ok", "resultType": "complete" })JSON")};
  expected.assign("structuredContent", sourcemeta::core::JSON{"a\xFF"});
  expected.assign("example.com/note", sourcemeta::core::JSON{"b\xFF"});
  EXPECT_EQ(decorated, expected);
}

// The revisions before the one that states the format of a metadata key name
// ask nothing of what a key holds either, so a vendor's own value travels on
// those too
// https://modelcontextprotocol.io/specification/2025-06-18/basic/index#_meta
TEST(decorate_result_keeps_legacy_metadata_a_message_could_not_carry) {
  auto metadata{sourcemeta::core::JSON::make_object()};
  metadata.assign("example.com/text", sourcemeta::core::JSON{"a\xFF"});
  auto result{sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON")};
  result.assign("_meta", metadata);
  auto expected{sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON")};
  expected.assign("_meta", metadata);
  EXPECT_EQ(sourcemeta::core::mcp_decorate_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, result),
            expected);
}

// A cursor is what says the listing continues, so dropping one would report an
// end that never came, which leaves the result nothing to send
// https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/pagination
TEST(tools_list_result_rejects_a_cursor_that_is_not_text) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tools_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON::make_array(), "a\xFF",
          {.ttl_ms = 10000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid result cursor");
}

TEST(resources_list_result_rejects_a_cursor_that_is_not_text) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resources_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON::make_array(), "a\xFF",
          {.ttl_ms = 10000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid result cursor");
}

TEST(resource_templates_list_result_rejects_a_cursor_that_is_not_text) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_resource_templates_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON::make_array(), "a\xFF",
          {.ttl_ms = 10000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid result cursor");
}

TEST(prompts_list_result_rejects_a_cursor_that_is_not_text) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_prompts_list_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON::make_array(), "a\xFF",
          {.ttl_ms = 10000, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Invalid result cursor");
}

// A response names the request it answers, and "JSON-RPC messages MUST be
// UTF-8 encoded", so an identifier whose bytes no message holds leaves a
// success with nothing it could name. The identifier is what the response is
// for rather than an optional member it reports, so the call is turned down
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(empty_result_rejects_an_identifier_a_message_could_not_carry) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_empty_response(
                         version, sourcemeta::core::JSON{"a\xFF"}),
                     "MCP identifiers must be strings or integers");
}

TEST(tool_success_rejects_an_identifier_a_message_could_not_carry) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_success(
          version, sourcemeta::core::JSON{"a\xFF"},
          sourcemeta::core::parse_json(R"JSON({ "value": 1 })JSON")),
      "MCP identifiers must be strings or integers");
}

TEST(tool_success_from_blocks_rejects_an_identifier_a_message_could_not_carry) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_tool_success(
          version, sourcemeta::core::JSON{"a\xFF"},
          sourcemeta::core::JSON::make_object(),
          sourcemeta::core::parse_json(
              R"JSON([ { "type": "text", "text": "hello" } ])JSON")),
      "MCP identifiers must be strings or integers");
}

// An identifier a message can carry stays whatever it was given, so text
// beyond the characters an escape names is not what the check turns down
TEST(empty_result_accepts_an_identifier_beyond_ascii) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": { "resultType": "complete" }
  })JSON")};
  expected.assign("id", sourcemeta::core::JSON{"caf\xC3\xA9"});
  EXPECT_EQ(sourcemeta::core::mcp_make_empty_response(
                version, sourcemeta::core::JSON{"caf\xC3\xA9"}),
            expected);
}

// An initialization reply that has to report an error names the request it
// answers, so bytes no message can hold there turn the reply down rather than
// leaving it naming no request at all
TEST(initialize_rejects_an_identifier_that_is_not_text) {
  const std::array<sourcemeta::core::JSON::StringView, 1> only{{"2025-06-18"}};
  auto init{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "initialize",
    "params": {
      "protocolVersion": "unknown",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON")};
  init.assign("id", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_initialize_response(
                         init, {}, {.name = "server", .version = "1"}, only),
                     "This MCP revision requires a readable error identifier");
}

// A completion value is one of the choices the result offers, so bytes no
// message can hold would have it offer a choice the caller never gave rather
// than leave an entry out
// https://modelcontextprotocol.io/specification/2026-07-28/schema#completeresult
TEST(completion_result_rejects_a_value_that_is_not_text) {
  auto values{sourcemeta::core::JSON::make_array()};
  values.push_back(sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_completion_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         std::move(values), std::nullopt, std::nullopt),
                     "Completion values must be text");
}

// A completion value is text the result offers as a choice, and anything else
// is turned down by the words this call already gives that rather than by the
// ones it keeps for bytes no message can hold
// https://modelcontextprotocol.io/specification/2026-07-28/schema#completeresult
TEST(completion_result_rejects_a_value_that_is_not_a_string) {
  auto values{sourcemeta::core::JSON::make_array()};
  values.push_back(sourcemeta::core::JSON{1});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_completion_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         std::move(values), std::nullopt, std::nullopt),
                     "Completion values must be strings");
}

// An optional member whose bytes no message can hold is left out the way an
// empty one is, across the descriptor and contents builders alike
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_resource_omits_a_description_that_is_not_text) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "file:///a",
                "a", "text/plain", "a\xFF"),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "a",
    "mimeType": "text/plain"
  })JSON"));
}

TEST(make_resource_omits_a_media_type_that_is_not_text) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "file:///a",
                "a", "text/plain; name=\"a\xFF\"", "A resource"),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "a",
    "description": "A resource"
  })JSON"));
}

TEST(make_resource_template_omits_a_description_that_is_not_text) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_template(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "file:///{path}", "Files", "a\xFF", "text/plain"),
            sourcemeta::core::parse_json(R"JSON({
    "uriTemplate": "file:///{path}",
    "name": "Files",
    "mimeType": "text/plain"
  })JSON"));
}

TEST(make_resource_template_omits_a_media_type_that_is_not_text) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_template(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "file:///{path}", "Files", "Every file",
                "text/plain; name=\"a\xFF\""),
            sourcemeta::core::parse_json(R"JSON({
    "uriTemplate": "file:///{path}",
    "name": "Files",
    "description": "Every file"
  })JSON"));
}

TEST(make_tool_descriptor_omits_a_description_that_is_not_text) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_tool_descriptor(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "calc", "a\xFF",
          sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON")),
      sourcemeta::core::parse_json(R"JSON({
    "name": "calc",
    "inputSchema": { "type": "object" },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON"));
}

TEST(make_tool_descriptor_omits_an_annotation_title_that_is_not_text) {
  const sourcemeta::core::MCPToolAnnotations annotations{.title = "a\xFF"};
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "calc",
                "Calculator",
                sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON"),
                std::nullopt, annotations),
            sourcemeta::core::parse_json(R"JSON({
    "name": "calc",
    "description": "Calculator",
    "inputSchema": { "type": "object" },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON"));
}

TEST(make_tool_descriptor_omits_a_presented_title_that_is_not_text) {
  const sourcemeta::core::MCPDescriptorPresentation presentation{.title =
                                                                     "a\xFF"};
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "calc",
                "Calculator",
                sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON"),
                std::nullopt, {}, presentation),
            sourcemeta::core::parse_json(R"JSON({
    "name": "calc",
    "description": "Calculator",
    "inputSchema": { "type": "object" },
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON"));
}

// A tool's schemas describe what the caller's own tool takes and returns, so
// what stands inside one is left where the caller put it, member for member
// https://modelcontextprotocol.io/specification/2026-07-28/server/tools
TEST(make_tool_descriptor_keeps_a_schema_a_message_could_not_carry) {
  auto schema{sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON")};
  schema.assign("title", sourcemeta::core::JSON{"a\xFF"});
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "name": "calc",
    "description": "Calculator",
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON")};
  expected.assign("inputSchema", schema);
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_descriptor(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "calc",
                "Calculator", schema),
            expected);
}

TEST(tools_list_result_keeps_a_schema_a_message_could_not_carry) {
  auto schema{sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON")};
  schema.assign("title", sourcemeta::core::JSON{"a\xFF"});
  auto tools{sourcemeta::core::JSON::make_array()};
  tools.push_back(sourcemeta::core::mcp_make_tool_descriptor(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "calc", "Calculator",
      schema));
  auto descriptor{sourcemeta::core::parse_json(R"JSON({
    "name": "calc",
    "description": "Calculator",
    "annotations": {
      "readOnlyHint": false,
      "destructiveHint": true,
      "idempotentHint": false,
      "openWorldHint": true
    }
  })JSON")};
  descriptor.assign("inputSchema", schema);
  auto listed{sourcemeta::core::JSON::make_array()};
  listed.push_back(std::move(descriptor));
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON")};
  expected.assign("tools", std::move(listed));
  EXPECT_EQ(sourcemeta::core::mcp_make_tools_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                std::move(tools), std::nullopt, {}),
            expected);
}

TEST(make_resource_text_content_omits_a_media_type_that_is_not_text) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_text_content(
                "file:///a", "text/plain; name=\"a\xFF\"", "Hello"),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "text": "Hello"
  })JSON"));
}

TEST(make_resource_blob_content_omits_a_media_type_that_is_not_text) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_blob_content(
                "file:///a", "text/plain; name=\"a\xFF\"", "YWJj"),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "blob": "YWJj"
  })JSON"));
}

TEST(make_embedded_resource_omits_a_media_type_that_is_not_text) {
  auto resource{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "text": "Hello"
  })JSON")};
  resource.assign("mimeType",
                  sourcemeta::core::JSON{"text/plain; name=\"a\xFF\""});
  EXPECT_EQ(sourcemeta::core::mcp_make_embedded_resource(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                std::move(resource)),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource",
    "resource": {
      "uri": "file:///a",
      "text": "Hello"
    }
  })JSON"));
}

// A media type a message can hold is still asked for its format, which is what
// separates leaving a member out from letting anything through
TEST(make_embedded_resource_rejects_a_media_type_without_a_format) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_embedded_resource(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "text": "Hello",
    "mimeType": "text"
  })JSON")),
                     "Invalid embedded resource");
}

// A payload is what the entry carries, so one whose bytes no message can hold
// is turned down rather than dropped in favour of the payload beside it, which
// would report a resource the caller never gave
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_embedded_resource_rejects_a_text_that_is_not_text_beside_a_blob) {
  auto resource{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "blob": "YWJj"
  })JSON")};
  resource.assign("text", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_embedded_resource(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         std::move(resource)),
                     "Invalid embedded resource");
}

TEST(make_embedded_resource_rejects_a_blob_that_is_not_text_beside_a_text) {
  auto resource{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "text": "Hello"
  })JSON")};
  resource.assign("blob", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_embedded_resource(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         std::move(resource)),
                     "Invalid embedded resource");
}

// Leaving the only payload out would leave an entry reporting nothing, so
// there the bytes turn the block down instead
TEST(make_embedded_resource_rejects_contents_whose_only_payload_is_not_text) {
  auto resource{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a"
  })JSON")};
  resource.assign("text", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_embedded_resource(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         std::move(resource)),
                     "Invalid embedded resource");
}

// An encoding a reader can recover is a different question from bytes a
// message can hold, so a blob that is text in the wrong encoding turns the
// block down rather than leaving the member out
TEST(make_embedded_resource_rejects_a_blob_that_is_not_base64_beside_a_text) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_embedded_resource(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "text": "Hello",
    "blob": "binary?"
  })JSON")),
                     "Invalid embedded resource");
}

// Contents standing inside the object a call is given are deeper than what it
// leaves a member out of, so the same media type turns the result down there
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(resources_read_result_rejects_an_assembled_media_type_that_is_not_text) {
  auto entry{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "text": "Hello"
  })JSON")};
  entry.assign("mimeType",
               sourcemeta::core::JSON{"text/plain; name=\"a\xFF\""});
  auto contents{sourcemeta::core::JSON::make_array()};
  contents.push_back(std::move(entry));
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_read_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         std::move(contents), {}),
                     "Invalid MCP resource contents entry");
}

// Either payload a reader is handed is content the message carries, so bytes
// no message can hold in one of them leave an entry no response reports,
// however sound the other one is
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(resources_read_result_rejects_a_blob_that_is_not_text_with_a_text) {
  auto entry{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "text": "Hello"
  })JSON")};
  entry.assign("blob", sourcemeta::core::JSON{"a\xFF"});
  auto contents{sourcemeta::core::JSON::make_array()};
  contents.push_back(std::move(entry));
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_read_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         std::move(contents), {}),
                     "Invalid MCP resource contents entry");
}

TEST(resources_read_result_rejects_a_text_that_is_not_text_with_a_blob) {
  auto entry{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "blob": "AAAA"
  })JSON")};
  entry.assign("text", sourcemeta::core::JSON{"a\xFF"});
  auto contents{sourcemeta::core::JSON::make_array()};
  contents.push_back(std::move(entry));
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_read_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         std::move(contents), {}),
                     "Invalid MCP resource contents entry");
}

TEST(resources_read_result_keeps_a_text_and_a_blob_a_message_holds) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_read_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([
    {
      "uri": "file:///a",
      "text": "Hello",
      "blob": "AAAA"
    }
  ])JSON"),
                {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "contents": [ { "uri": "file:///a", "text": "Hello", "blob": "AAAA" } ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

// A precomputed entry is held to the same terms, so those bytes stop the
// write rather than reaching the stream
TEST(write_result_rejects_a_blob_that_is_not_text_with_a_text) {
  auto entry{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "text": "Hello"
  })JSON")};
  entry.assign("blob", sourcemeta::core::JSON{"a\xFF"});
  auto contents{sourcemeta::core::JSON::make_array()};
  contents.push_back(std::move(entry));
  auto result{sourcemeta::core::JSON::make_object()};
  result.assign("contents", std::move(contents));
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_write_result(
                         stream,
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "resources/read", sourcemeta::core::JSON{1},
                         std::move(result), sourcemeta::core::MCPCachePolicy{}),
                     "Invalid precomputed MCP result entry");
}

// A media block says what its data is, so a media type carrying bytes no
// message can hold leaves the block unable to report what it holds, which
// leaving the member out could not repair
// https://modelcontextprotocol.io/specification/2026-07-28/schema#imagecontent
TEST(make_image_block_rejects_a_media_type_that_is_not_text) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_image_block(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "YWJj", "image/png; name=\"a\xFF\""),
                     "Invalid media block");
}

TEST(make_audio_block_rejects_a_media_type_that_is_not_text) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_audio_block(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "YWJj", "audio/wav; name=\"a\xFF\""),
                     "Invalid media block");
}

// "The image data MUST be base64-encoded", and "The audio data MUST be
// base64-encoded", of the encoding that names itself: "This encoding may be
// referred to as "base64"". It asks for padding and for the bits a pad
// character stands in for of whoever refers to it, and MCP states nothing
// otherwise on either count
// https://www.rfc-editor.org/rfc/rfc4648#section-3.2
// https://modelcontextprotocol.io/specification/2026-07-28/server/prompts
TEST(make_image_block_rejects_data_without_padding) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_image_block(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "YWJjZA", "image/png"),
                     "Invalid media block");
}

TEST(make_audio_block_rejects_data_without_padding) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_audio_block(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "YWJjZA", "audio/wav"),
                     "Invalid media block");
}

TEST(make_image_block_rejects_data_outside_the_alphabet) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_image_block(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "YWJ!", "image/png"),
                     "Invalid media block");
}

// "These pad bits MUST be set to zero by conforming encoders", so a final
// character carrying bits the payload does not use is not the canonical
// encoding of anything
// https://www.rfc-editor.org/rfc/rfc4648#section-3.5
TEST(make_image_block_rejects_data_whose_pad_bits_are_set) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_image_block(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "YWJjZB==", "image/png"),
                     "Invalid media block");
}

TEST(make_image_block_accepts_padded_data) {
  EXPECT_EQ(sourcemeta::core::mcp_make_image_block(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "YWJjZA==", "image/png"),
            sourcemeta::core::parse_json(R"JSON({
    "type": "image",
    "data": "YWJjZA==",
    "mimeType": "image/png"
  })JSON"));
}

// A precomputed entry is on its way out, so it is held to the encoding a
// directly built one is held to rather than slipping past the builders
// https://www.rfc-editor.org/rfc/rfc4648#section-3.2
TEST(write_result_rejects_a_precomputed_blob_without_padding) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_write_result(
                         stream,
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "resources/read", sourcemeta::core::JSON{1},
                         sourcemeta::core::parse_json(R"JSON({
    "contents": [ { "uri": "file:///a", "blob": "aGVsbG8" } ]
  })JSON"),
                         sourcemeta::core::MCPCachePolicy{}),
                     "Invalid precomputed MCP result entry");
}

TEST(write_result_accepts_a_precomputed_blob_with_padding) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "resources/read", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(R"JSON({
    "contents": [ { "uri": "file:///a", "blob": "aGVsbG8=" } ]
  })JSON"),
      sourcemeta::core::MCPCachePolicy{});
  EXPECT_EQ(sourcemeta::core::parse_json(stream.str())
                .at("result")
                .at("contents")
                .at(0)
                .at("blob"),
            sourcemeta::core::JSON{"aGVsbG8="});
}

// A structured payload is the caller's to shape, so what stands inside one
// goes out as it arrived even beside content blocks the module built itself
// https://modelcontextprotocol.io/specification/2026-07-28/server/tools
TEST(tool_success_keeps_structured_content_a_message_could_not_carry) {
  auto nested{sourcemeta::core::JSON::make_object()};
  nested.assign("inner", sourcemeta::core::JSON{"a\xFF"});
  auto structured{sourcemeta::core::JSON::make_object()};
  structured.assign("payload", std::move(nested));
  auto blocks{sourcemeta::core::JSON::make_array()};
  blocks.push_back(sourcemeta::core::mcp_make_text_block("done"));
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "content": [ { "type": "text", "text": "done" } ],
      "isError": false,
      "resultType": "complete"
    }
  })JSON")};
  expected.at("result").assign("structuredContent", structured);
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{1}, structured, std::move(blocks)),
            expected);
}

// The payload is the caller's whatever shape it takes, so one that is not an
// object at all is carried the same way rather than read into
// https://modelcontextprotocol.io/specification/2026-07-28/server/tools
TEST(tool_success_keeps_a_structured_payload_of_bytes_no_message_holds) {
  const auto structured{sourcemeta::core::JSON{"a\xFF"}};
  auto blocks{sourcemeta::core::JSON::make_array()};
  blocks.push_back(sourcemeta::core::mcp_make_text_block("done"));
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "content": [ { "type": "text", "text": "done" } ],
      "isError": false,
      "resultType": "complete"
    }
  })JSON")};
  expected.at("result").assign("structuredContent", structured);
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{1}, structured, std::move(blocks)),
            expected);
}

// What stands directly in a structured payload is as much the caller's as what
// stands deeper in one, so a member no message could carry goes out beside the
// blocks the caller brought rather than being taken out of the payload
// https://modelcontextprotocol.io/specification/2026-07-28/server/tools
TEST(tool_success_from_blocks_keeps_a_structured_member_bytes_cannot_carry) {
  auto values{sourcemeta::core::JSON::make_array()};
  values.push_back(sourcemeta::core::JSON{"a\xFF"});
  auto structured{sourcemeta::core::JSON::make_object()};
  structured.assign("value", sourcemeta::core::JSON{"a\xFF"});
  structured.assign("values", std::move(values));
  structured.assign("na\xFFme", sourcemeta::core::JSON{"plain"});
  auto blocks{sourcemeta::core::JSON::make_array()};
  blocks.push_back(sourcemeta::core::mcp_make_text_block("done"));
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "content": [ { "type": "text", "text": "done" } ],
      "isError": false,
      "resultType": "complete"
    }
  })JSON")};
  expected.at("result").assign("structuredContent", structured);
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{1}, structured, std::move(blocks)),
            expected);
}

TEST(tool_success_from_blocks_keeps_a_structured_member_on_2025_11_25) {
  auto values{sourcemeta::core::JSON::make_array()};
  values.push_back(sourcemeta::core::JSON{"a\xFF"});
  auto structured{sourcemeta::core::JSON::make_object()};
  structured.assign("value", sourcemeta::core::JSON{"a\xFF"});
  structured.assign("values", std::move(values));
  structured.assign("na\xFFme", sourcemeta::core::JSON{"plain"});
  auto blocks{sourcemeta::core::JSON::make_array()};
  blocks.push_back(sourcemeta::core::mcp_make_text_block("done"));
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "content": [ { "type": "text", "text": "done" } ],
      "isError": false
    }
  })JSON")};
  expected.at("result").assign("structuredContent", structured);
  EXPECT_EQ(sourcemeta::core::mcp_make_tool_success(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::JSON{1}, structured, std::move(blocks)),
            expected);
}

// The text this call builds for a payload of its own is that whole payload
// written out, so one holding bytes no message carries leaves that text
// nothing to say rather than the payload with those members taken out
// https://modelcontextprotocol.io/specification/2026-07-28/server/tools
TEST(tool_success_refuses_a_payload_the_text_it_builds_cannot_carry) {
  auto structured{sourcemeta::core::JSON::make_object()};
  structured.assign("value", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{0}, structured),
                     "Text content must be text");
}

TEST(tool_success_refuses_a_payload_the_text_cannot_carry_on_2025_11_25) {
  auto structured{sourcemeta::core::JSON::make_object()};
  structured.assign("value", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         sourcemeta::core::JSON{0}, structured),
                     "Text content must be text");
}

// Text past the ascii range is text a message carries, so a payload spelled
// in it reaches both the reply and the text the call writes out as it arrived
// https://modelcontextprotocol.io/specification/2026-07-28/server/tools
TEST(tool_success_keeps_a_payload_beyond_ascii_in_the_text_it_builds) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_tool_success(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::JSON{0},
          sourcemeta::core::parse_json(R"JSON({ "value": "caf\u00e9" })JSON")),
      sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "complete",
      "content": [ { "type": "text", "text": "{\n  \"value\": \"caf\u00e9\"\n}" } ],
      "structuredContent": { "value": "caf\u00e9" },
      "isError": false
    }
  })JSON"));
}

// A prompt description is carried only when there is one, so bytes no message
// can hold leave it out rather than leaving the result unreadable
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_prompts_get_result_omits_a_description_that_is_not_text) {
  EXPECT_EQ(sourcemeta::core::mcp_make_prompts_get_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "a\xFF",
                sourcemeta::core::parse_json(R"JSON([
    {
      "role": "user",
      "content": { "type": "text", "text": "hello" }
    }
  ])JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "messages": [
      {
        "role": "user",
        "content": { "type": "text", "text": "hello" }
      }
    ]
  })JSON"));
}

TEST(make_server_discover_result_omits_instructions_that_are_not_text) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const sourcemeta::core::MCPImplementation server{.name = "server",
                                                   .version = "1"};
  EXPECT_EQ(sourcemeta::core::mcp_make_server_discover_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{0}, {}, server, SUPPORTED, "a\xFF", {}),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "complete",
      "supportedVersions": [
        "2025-03-26",
        "2025-06-18",
        "2025-11-25",
        "2026-07-28"
      ],
      "capabilities": {},
      "_meta": {
        "io.modelcontextprotocol/serverInfo": {
          "name": "server",
          "version": "1"
        }
      },
      "ttlMs": 0,
      "cacheScope": "private"
    }
  })JSON"));
}

// The client echoes the state back exactly to continue the exchange and sends
// none when the result carried none, so bytes no message can hold leave
// nothing to continue from rather than a member to leave out
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr#client-requirements-basic-workflow
TEST(make_input_required_result_rejects_a_state_that_is_not_text) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "resources/read", sourcemeta::core::JSON{0},
                         std::nullopt, "a\xFF", {}),
                     "Invalid request state");
}

TEST(make_input_required_result_accepts_a_state_beyond_ascii) {
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "resources/read", sourcemeta::core::JSON{0}, std::nullopt,
                "caf\xC3\xA9", {}),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "requestState": "café"
    }
  })JSON"));
}

// A state the result cannot report leaves nothing to continue from even where
// the requests standing beside it are sound
TEST(make_input_required_result_rejects_a_state_not_text_beside_requests) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "resources/read", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(
                             R"JSON({ "r": { "method": "roots/list" } })JSON"),
                         "a\xFF", capabilities),
                     "Invalid request state");
}

// The result names every request it asks for and the continuation answers each
// one by that name, so a name no message can hold leaves a request neither
// side can speak of rather than a member to leave out
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr#client-requirements-basic-workflow
TEST(make_input_required_result_rejects_a_request_name_that_is_not_text) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  auto requests{sourcemeta::core::JSON::make_object()};
  requests.assign("a\xFF", sourcemeta::core::parse_json(
                               R"JSON({ "method": "roots/list" })JSON"));
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "resources/read", sourcemeta::core::JSON{0},
                         std::move(requests), std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A request is named an object naming a method, so one standing there as a
// value of another type is read by the check that names the type however
// little of what it carries a message could hold, and a sound request beside
// it leaves the set no more answerable
TEST(make_input_required_result_rejects_a_request_of_bytes_no_message_holds) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  auto requests{sourcemeta::core::parse_json(
      R"JSON({ "r": { "method": "roots/list" } })JSON")};
  requests.assign("s", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "resources/read", sourcemeta::core::JSON{0},
                         std::move(requests), std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(make_input_required_result_rejects_a_request_list_of_unholdable_bytes) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  auto entry{sourcemeta::core::JSON::make_array()};
  entry.push_back(sourcemeta::core::JSON{"a\xFF"});
  auto requests{sourcemeta::core::parse_json(
      R"JSON({ "r": { "method": "roots/list" } })JSON")};
  requests.assign("s", std::move(entry));
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "resources/read", sourcemeta::core::JSON{0},
                         std::move(requests), std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(make_input_required_result_accepts_a_request_name_beyond_ascii) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  const auto requests{sourcemeta::core::parse_json(
      R"JSON({ "caf\u00e9": { "method": "roots/list" } })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "resources/read", sourcemeta::core::JSON{0}, requests,
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "café": {
          "method": "roots/list"
        }
      }
    }
  })JSON"));
}

// A modification time is carried only when there is one, so bytes no message
// can hold leave it out rather than leaving the annotations unreadable
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
// MCP writes "ISO 8601" for a timestamp while linking the term to section 5
// of RFC 3339, whose grammar spells both separators, so the calendar format
// ISO 8601 also admits is not the one the annotation names. A descriptor
// passing through a list builder is already held to this, so the typed struct
// is held to the same thing
// https://www.rfc-editor.org/rfc/rfc3339#section-5.6
// https://modelcontextprotocol.io/specification/2025-11-25/basic/utilities/tasks#ttl-and-resource-management
TEST(serialize_resource_annotations_rejects_a_basic_calendar_time) {
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .last_modified = "20250112T150058Z"};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_serialize_resource_annotations(
          sourcemeta::core::MCPProtocolVersion::V_2025_06_18, annotations),
      "Annotation last modified must be an RFC 3339 timestamp");
}

TEST(serialize_resource_annotations_accepts_an_rfc3339_time) {
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .last_modified = "2025-01-12T15:00:58Z"};
  EXPECT_EQ(
      sourcemeta::core::mcp_serialize_resource_annotations(
          sourcemeta::core::MCPProtocolVersion::V_2025_06_18, annotations),
      sourcemeta::core::parse_json(R"JSON({
    "lastModified": "2025-01-12T15:00:58Z"
  })JSON"));
}

TEST(serialize_resource_annotations_leaves_out_a_time_on_2025_03_26) {
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .last_modified = "20250112T150058Z"};
  EXPECT_EQ(
      sourcemeta::core::mcp_serialize_resource_annotations(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26, annotations),
      sourcemeta::core::JSON::make_object());
}

TEST(serialize_resource_annotations_omits_a_time_that_is_not_text) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 2> ROLES{
      {"user", "assistant"}};
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .audience = ROLES, .priority = 0.5, .last_modified = "a\xFF"};
  EXPECT_EQ(
      sourcemeta::core::mcp_serialize_resource_annotations(
          sourcemeta::core::MCPProtocolVersion::V_2025_06_18, annotations),
      sourcemeta::core::parse_json(R"JSON({
    "audience": [ "user", "assistant" ],
    "priority": 0.5
  })JSON"));
}

// A precomputed result carries the caller's schemas to the stream the same
// way, so the writer emits what stands inside one as it was handed over
// https://modelcontextprotocol.io/specification/2026-07-28/server/tools
TEST(write_result_keeps_a_schema_a_message_could_not_carry) {
  auto schema{sourcemeta::core::parse_json(R"JSON({ "type": "object" })JSON")};
  schema.assign("title", sourcemeta::core::JSON{"a\xFF"});
  auto tool{sourcemeta::core::parse_json(R"JSON({ "name": "calc" })JSON")};
  tool.assign("inputSchema", std::move(schema));
  auto tools{sourcemeta::core::JSON::make_array()};
  tools.push_back(std::move(tool));
  auto result{sourcemeta::core::JSON::make_object()};
  result.assign("tools", std::move(tools));
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      sourcemeta::core::JSON{1}, std::move(result),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Public});
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"tools\":[{\"name\":"
            "\"calc\",\"inputSchema\":{\"type\":\"object\",\"title\":"
            "\"a\xFF\"}}],\"resultType\":\"complete\",\"ttlMs\":0,"
            "\"cacheScope\":\"public\"}}");
}

// A read carries the resource in the one payload member the revision requires
// of it, so bytes no message can hold leave the writer nothing to send
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(write_result_resources_read_rejects_text_that_is_not_text) {
  std::ostringstream stream;
  auto result{sourcemeta::core::parse_json(
      R"JSON({ "contents": [ { "uri": "file:///a" } ] })JSON")};
  result.at("contents").at(0).assign("text", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          "resources/read", sourcemeta::core::JSON{1}, result, std::nullopt),
      "Invalid precomputed MCP result entry");
}

// Text a message can hold reaches the stream as it arrived however far beyond
// ASCII it reaches, with a control escaped rather than refused
TEST(write_result_resources_read_accepts_text_beyond_ascii) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
      "resources/read", sourcemeta::core::JSON{1},
      sourcemeta::core::parse_json(
          R"JSON({
            "contents": [ { "uri": "file:///a", "text": "café\u0001" } ]
          })JSON"),
      std::nullopt);
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"contents\":[{\"uri\":"
            "\"file:///a\",\"text\":\"café\\u0001\"}]}}");
}

// A member the revision describes nowhere is the vendor's to shape, so bytes
// the rest of the message would not carry stay where they were put, while the
// guidance the revision does describe leaves the copy that goes out
// https://modelcontextprotocol.io/specification/2026-07-28/schema#discoverresult
TEST(write_result_keeps_a_vendor_member_a_message_could_not_carry) {
  auto result{sourcemeta::core::parse_json(R"JSON({
    "supportedVersions": [ "2026-07-28" ],
    "capabilities": {}
  })JSON")};
  result.assign("instructions", sourcemeta::core::JSON{"a\xFF"});
  result.assign("example.com/extension", sourcemeta::core::JSON{"b\xFF"});
  std::ostringstream copied;
  sourcemeta::core::mcp_write_result(
      copied, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "server/discover", sourcemeta::core::JSON{1}, result,
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private});
  std::ostringstream moved;
  sourcemeta::core::mcp_write_result(
      moved, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "server/discover", sourcemeta::core::JSON{1}, std::move(result),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private});
  EXPECT_EQ(copied.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"supportedVersions\":["
            "\"2026-07-28\"],\"capabilities\":{},\"example.com/extension\":"
            "\"b\xFF\",\"resultType\":\"complete\",\"ttlMs\":0,"
            "\"cacheScope\":\"private\"}}");
  EXPECT_EQ(moved.str(), copied.str());
}

// A media type the entry goes out without is not asked for a format, so bytes
// no message can hold leave the member out whether or not they spell one
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(resource_text_content_omits_a_media_type_before_asking_its_format) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_text_content("file:///r",
                                                             "a\xFF", "hello"),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///r",
    "text": "hello"
  })JSON"));
}

// The payload is what the entry is for, so bytes no message can hold leave it
// with nothing to carry
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(resource_text_content_rejects_text_that_is_not_text) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource_text_content(
                         "file:///r", "text/plain", "a\xFF"),
                     "Invalid resource contents");
}

TEST(resource_blob_content_omits_a_media_type_before_asking_its_format) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_blob_content("file:///r",
                                                             "a\xFF", "AAAA"),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///r",
    "blob": "AAAA"
  })JSON"));
}

TEST(resource_blob_content_rejects_a_blob_that_is_not_text) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource_blob_content(
                         "file:///r", "image/png", "a\xFF"),
                     "Invalid resource contents");
}

// A root names the place it stands for in the member its own shape requires,
// and the continuation carrying it is a message, so bytes no message can hold
// name no root
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(validate_continuation_rejects_a_root_place_that_is_not_text) {
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "roots": { "roots": [ {} ] } }
  })JSON")};
  parameters.at("inputResponses")
      .at("roots")
      .at("roots")
      .at(0)
      .assign("uri", sourcemeta::core::JSON{"file:///a\xFF"});
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "roots": { "method": "roots/list" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
}

// A stop sequence is one of the strings generation stops on, so bytes no
// message can hold would have the request stop on something the caller never
// gave rather than leave an entry out
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(input_required_result_rejects_a_stop_sequence_that_is_not_text) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  auto requests{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": []
      }
    }
  })JSON")};
  auto sequences{sourcemeta::core::JSON::make_array()};
  sequences.push_back(sourcemeta::core::JSON{"stop"});
  sequences.push_back(sourcemeta::core::JSON{"a\xFF"});
  sequences.push_back(sourcemeta::core::JSON{"halt"});
  requests.at("r").at("params").assign("stopSequences", std::move(sequences));
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         std::move(requests), std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_accepts_a_stop_sequence_beyond_ascii) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "stopSequences": [ "café", "" ]
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 10,
            "messages": [],
            "stopSequences": [ "café", "" ]
          }
        }
      }
    }
  })JSON"));
}

// A cursor is what says the listing continues, so a precomputed one whose
// bytes no message can hold would have the writer report an end that never
// came rather than leave a member out
// https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/pagination
TEST(write_result_rejects_a_precomputed_cursor_that_is_not_text) {
  std::ostringstream stream;
  auto result{sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON")};
  result.assign("nextCursor", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_write_result(
                         stream,
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         "tools/list", sourcemeta::core::JSON{1},
                         std::move(result), std::nullopt),
                     "Invalid result cursor");
}

// Guidance is there to be read, so a precomputed one whose bytes no message
// can hold leaves the copy the writer emits without the member, as the
// builder for the same result does with the same bytes, and the result the
// caller still holds untouched
TEST(write_result_omits_precomputed_instructions_that_are_not_text) {
  std::ostringstream stream;
  auto result{sourcemeta::core::parse_json(R"JSON({
    "supportedVersions": [ "2026-07-28" ],
    "capabilities": {}
  })JSON")};
  result.assign("instructions", sourcemeta::core::JSON{"a\xFF"});
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "server/discover", sourcemeta::core::JSON{1}, result,
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private});
  EXPECT_EQ(sourcemeta::core::parse_json(stream.str()),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "supportedVersions": [ "2026-07-28" ],
      "capabilities": {},
      "resultType": "complete",
      "ttlMs": 0,
      "cacheScope": "private"
    }
  })JSON"));
  auto kept{sourcemeta::core::parse_json(R"JSON({
    "supportedVersions": [ "2026-07-28" ],
    "capabilities": {}
  })JSON")};
  kept.assign("instructions", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_EQ(result, kept);
}

// A descriptor already standing in a list the caller assembled is read as it
// stands, so bytes no message can hold there turn the result down rather than
// leave the member out, which is what the builder for that descriptor does
// with the same bytes
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(resources_list_result_rejects_an_assembled_description_that_is_not_text) {
  auto entries{sourcemeta::core::JSON::make_array()};
  auto entry{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "a"
  })JSON")};
  entry.assign("description", sourcemeta::core::JSON{"a\xFF"});
  entries.push_back(std::move(entry));
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         std::move(entries), std::nullopt,
                         sourcemeta::core::MCPCachePolicy{}),
                     "Invalid MCP resource descriptor entry");
}

TEST(write_result_rejects_an_assembled_description_that_is_not_text) {
  std::ostringstream stream;
  auto entry{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "a"
  })JSON")};
  entry.assign("description", sourcemeta::core::JSON{"a\xFF"});
  auto entries{sourcemeta::core::JSON::make_array()};
  entries.push_back(std::move(entry));
  auto result{sourcemeta::core::JSON::make_object()};
  result.assign("resources", std::move(entries));
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_write_result(
                         stream,
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         "resources/list", sourcemeta::core::JSON{1},
                         std::move(result), std::nullopt),
                     "Invalid precomputed MCP result entry");
}

// Which of the two a reader takes is whichever of them is there as text, so a
// member of another type standing beside it is carried as it came rather than
// turning down an entry a reader can still read
// https://modelcontextprotocol.io/specification/2026-07-28/schema#readresourceresult
TEST(resources_read_result_keeps_a_blob_beside_a_text_of_another_type) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_read_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([
    {
      "uri": "file:///a",
      "text": 1,
      "blob": "AAAA"
    }
  ])JSON"),
                {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "contents": [ { "uri": "file:///a", "text": 1, "blob": "AAAA" } ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(resources_read_result_keeps_a_text_beside_a_blob_of_another_type) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_read_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([
    {
      "uri": "file:///a",
      "text": "Hello",
      "blob": 1
    }
  ])JSON"),
                {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "contents": [ { "uri": "file:///a", "text": "Hello", "blob": 1 } ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

// The keys are the identifiers whoever answers reads each request back by, and
// the revision requires them to be unique within the request
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr
TEST(input_required_result_rejects_a_repeated_request_identifier) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": { "method": "roots/list" },
    "r": { "method": "roots/list" }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// Execution settings arrive with one revision and are gone by the next, and
// the one carrying them names the three values the support takes
// https://modelcontextprotocol.io/specification/2025-11-25/schema#toolexecution
TEST(tools_list_result_rejects_execution_settings_that_are_not_an_object) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         sourcemeta::core::parse_json(R"JSON([
    { "name": "t", "inputSchema": { "type": "object" }, "execution": true }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_rejects_task_support_that_is_not_text) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "execution": { "taskSupport": 1 }
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_rejects_a_task_support_the_revision_does_not_name) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tools_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "execution": { "taskSupport": "always" }
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP tool descriptor entry");
}

TEST(tools_list_result_keeps_execution_settings_without_a_task_support) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tools_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::parse_json(R"JSON([
    { "name": "t", "inputSchema": { "type": "object" }, "execution": {} }
  ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "tools": [
      { "name": "t", "inputSchema": { "type": "object" }, "execution": {} }
    ]
  })JSON"));
}

TEST(tools_list_result_keeps_task_support_that_is_forbidden) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tools_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "execution": { "taskSupport": "forbidden" }
    }
  ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "tools": [
      {
        "name": "t",
        "inputSchema": { "type": "object" },
        "execution": { "taskSupport": "forbidden" }
      }
    ]
  })JSON"));
}

TEST(tools_list_result_keeps_task_support_that_is_optional) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tools_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "execution": { "taskSupport": "optional" }
    }
  ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "tools": [
      {
        "name": "t",
        "inputSchema": { "type": "object" },
        "execution": { "taskSupport": "optional" }
      }
    ]
  })JSON"));
}

TEST(tools_list_result_keeps_task_support_that_is_required) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tools_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "execution": { "taskSupport": "required" }
    }
  ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "tools": [
      {
        "name": "t",
        "inputSchema": { "type": "object" },
        "execution": { "taskSupport": "required" }
      }
    ]
  })JSON"));
}

// The revision after the one that carries these settings describes no such
// member, which leaves what a caller puts there to the caller
TEST(tools_list_result_keeps_execution_settings_a_later_revision_drops) {
  EXPECT_EQ(sourcemeta::core::mcp_make_tools_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "execution": { "taskSupport": "always" }
    }
  ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "tools": [
      {
        "name": "t",
        "inputSchema": { "type": "object" },
        "execution": { "taskSupport": "always" }
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(write_result_rejects_a_precomputed_tool_with_an_unnamed_task_support) {
  auto result{sourcemeta::core::JSON::make_object()};
  result.assign("tools", sourcemeta::core::parse_json(R"JSON([
    {
      "name": "t",
      "inputSchema": { "type": "object" },
      "execution": { "taskSupport": "always" }
    }
  ])JSON"));
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_write_result(
                         stream,
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         "tools/list", sourcemeta::core::JSON{1},
                         std::move(result), sourcemeta::core::MCPCachePolicy{}),
                     "Invalid precomputed MCP result entry");
}

TEST(resources_list_result_rejects_a_malformed_key_on_2025_06_18) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "r",
      "uri": "file:///r",
      "_meta": { "invalid key": true }
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_a_malformed_key_on_2025_11_25) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "r",
      "uri": "file:///r",
      "_meta": { "invalid key": true }
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_rejects_non_object_metadata_on_2025_11_25) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         sourcemeta::core::parse_json(R"JSON([
    { "name": "r", "uri": "file:///r", "_meta": false }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP resource descriptor entry");
}

TEST(resources_list_result_accepts_a_well_formed_key_on_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18,
                sourcemeta::core::parse_json(R"JSON([
    {
      "name": "r",
      "uri": "file:///r",
      "_meta": { "org.example/data": true }
    }
  ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "resources": [
      {
        "name": "r",
        "uri": "file:///r",
        "_meta": { "org.example/data": true }
      }
    ]
  })JSON"));
}

// A result carries metadata of its own beside the entries it lists, and the
// revision that states the format of a key name asks it of every metadata
// member it describes
// https://modelcontextprotocol.io/specification/2025-06-18/basic/index#_meta
TEST(decorate_result_rejects_a_malformed_key_on_2025_11_25) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_decorate_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::parse_json(
              R"JSON({ "tools": [], "_meta": { "invalid key": 1 } })JSON")),
      "Invalid MCP result metadata");
}

TEST(decorate_result_accepts_a_malformed_key_on_2025_03_26) {
  const auto result{sourcemeta::core::parse_json(
      R"JSON({ "tools": [], "_meta": { "invalid key": 1 } })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_decorate_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, result),
            result);
}

// The reserved tracing values arrived with the revision that reads them, so
// what an earlier revision asks of this member is the format of its keys alone
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(decorate_result_accepts_a_reserved_tracing_value_on_2025_11_25) {
  const auto result{sourcemeta::core::parse_json(
      R"JSON({ "tools": [], "_meta": { "traceparent": false } })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_decorate_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, result),
            result);
}

// This revision reserves the key on the result that opens a stream and on the
// notifications delivered over one, and names nothing a result of any other
// operation may say under it, where "implementations MUST NOT make assumptions
// about values at these keys"
// https://modelcontextprotocol.io/specification/2026-07-28/schema#resultmetaobject
TEST(decorate_result_keeps_a_reserved_metadata_value_the_revision_leaves_open) {
  const auto version{sourcemeta::core::MCPProtocolVersion::V_2026_07_28};
  EXPECT_EQ(sourcemeta::core::mcp_decorate_result(
                version, sourcemeta::core::parse_json(R"JSON({
            "tools": [],
            "_meta": { "io.modelcontextprotocol/subscriptionId": false }
          })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "tools": [],
    "_meta": { "io.modelcontextprotocol/subscriptionId": false },
    "resultType": "complete"
  })JSON"));
  EXPECT_EQ(sourcemeta::core::mcp_decorate_result(
                version, sourcemeta::core::parse_json(R"JSON({
            "tools": [],
            "_meta": { "io.modelcontextprotocol/subscriptionId": null }
          })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "tools": [],
    "_meta": { "io.modelcontextprotocol/subscriptionId": null },
    "resultType": "complete"
  })JSON"));
  EXPECT_EQ(sourcemeta::core::mcp_decorate_result(
                version, sourcemeta::core::parse_json(R"JSON({
            "tools": [],
            "_meta": { "io.modelcontextprotocol/subscriptionId": { "a": 1 } }
          })JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "tools": [],
    "_meta": { "io.modelcontextprotocol/subscriptionId": { "a": 1 } },
    "resultType": "complete"
  })JSON"));
}

TEST(
    decorate_cacheable_result_keeps_a_reserved_value_the_revision_leaves_open) {
  EXPECT_EQ(
      sourcemeta::core::mcp_decorate_cacheable_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(R"JSON({
            "tools": [],
            "_meta": { "io.modelcontextprotocol/subscriptionId": null }
          })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private},
          "tools/list"),
      sourcemeta::core::parse_json(R"JSON({
    "tools": [],
    "_meta": { "io.modelcontextprotocol/subscriptionId": null },
    "resultType": "complete",
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(write_result_rejects_a_malformed_key_on_2025_11_25) {
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          "tools/list", sourcemeta::core::JSON{1},
          sourcemeta::core::parse_json(
              R"JSON({ "tools": [], "_meta": { "invalid key": 1 } })JSON"),
          std::nullopt),
      "Invalid precomputed metadata");
}

TEST(write_result_keeps_a_reserved_metadata_value_the_revision_leaves_open) {
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      sourcemeta::core::JSON{1}, sourcemeta::core::parse_json(R"JSON({
        "tools": [],
        "_meta": { "io.modelcontextprotocol/subscriptionId": { "a": 1 } }
      })JSON"),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private});
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"tools\":[],\"_meta\":{"
            "\"io.modelcontextprotocol/subscriptionId\":{\"a\":1}},"
            "\"resultType\":\"complete\",\"ttlMs\":0,\"cacheScope\":"
            "\"private\"}}");
}

TEST(prompts_list_result_rejects_a_malformed_argument_key_on_2025_11_25) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         sourcemeta::core::parse_json(R"JSON([
    {
      "name": "p",
      "arguments": [ { "name": "a", "_meta": { "invalid key": true } } ]
    }
  ])JSON"),
                         std::nullopt, {}),
                     "Invalid MCP prompt descriptor entry");
}

// A site is named as a URI, so one that addresses nothing leaves the handshake
// reporting a destination no client can reach, which leaving the member out
// could not repair
// https://modelcontextprotocol.io/specification/2026-07-28/schema#implementation
TEST(make_initialize_result_rejects_a_server_website_that_is_not_a_uri) {
  constexpr std::array<sourcemeta::core::JSON::StringView, 4> SUPPORTED{
      {"2025-03-26", "2025-06-18", "2025-11-25", "2026-07-28"}};
  const auto request{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
      "protocolVersion": "2025-11-25",
      "capabilities": {},
      "clientInfo": { "name": "client", "version": "1" }
    }
  })JSON")};
  const sourcemeta::core::MCPServerCapabilities capabilities;
  const sourcemeta::core::MCPImplementation server{
      .name = "srv", .version = "1.0.0", .website_url = "not a uri"};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_initialize_response(
                         request, capabilities, server, SUPPORTED),
                     "Invalid MCP implementation information");
}

// A link names the resource it points at by URI, so a reference to resolve
// against something else names nothing a client can follow
// https://modelcontextprotocol.io/specification/2026-07-28/schema#resourcelink
TEST(make_resource_link_rejects_a_relative_reference) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource_link(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         "foo/bar", "My File", "text/plain"),
                     "Invalid resource link");
}

TEST(make_resource_link_rejects_a_malformed_media_type) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resource_link(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         "file:///foo", "My File", "not a media type"),
                     "Invalid resource link");
}

// A link describes what it points at only when there is a description to
// give, so bytes no message can hold leave the member out rather than leave
// the link unsendable
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_resource_link_omits_a_description_that_is_not_text) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_link(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                "file:///foo", "My File", "text/plain", "a\xFF"),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource_link",
    "uri": "file:///foo",
    "name": "My File",
    "mimeType": "text/plain"
  })JSON"));
}

// A media type is named only when there is one to name, and a parameter of
// one may carry an octet a header admits and a message cannot, so what leaves
// the member out is the bytes rather than the shape
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_resource_link_omits_a_media_type_that_is_not_text) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_link(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                "file:///foo", "My File", "text/plain; name=\"a\xFF\""),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource_link",
    "uri": "file:///foo",
    "name": "My File"
  })JSON"));
}

// A block of text is the text it carries, so bytes no message can hold leave
// the block nothing to say, whichever call built it
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(make_text_block_rejects_text_that_is_not_text) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_text_block("a\xFF"),
                     "Text content must be text");
}

// The cache hints arrive with the one revision that describes them, so a
// result going out under an earlier one is handed back as it stands rather
// than held to anything that decoration asks
// https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/caching#cacheable-results
TEST(decorate_cacheable_result_leaves_a_legacy_revision_undecorated) {
  auto result{sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON")};
  result.assign("_meta", sourcemeta::core::JSON{false});
  EXPECT_EQ(
      sourcemeta::core::mcp_decorate_cacheable_result(
          sourcemeta::core::MCPProtocolVersion::V_2025_03_26, result,
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private},
          "tools/list"),
      result);
}

TEST(decorate_cacheable_result_rejects_a_result_type_that_is_not_text) {
  auto result{sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON")};
  result.assign("resultType", sourcemeta::core::JSON{"complete\xFF"});
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_decorate_cacheable_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, std::move(result),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public},
          "tools/list"),
      "The complete-result decorator cannot construct interim or extension "
      "results");
}

// A result names its own type and this decoration is for the complete one, so
// a type it cannot read is a type it cannot decorate, which a default standing
// in for it would hide
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(decorate_result_rejects_a_result_type_that_is_not_text) {
  auto result{sourcemeta::core::JSON::make_object()};
  result.assign("resultType", sourcemeta::core::JSON{"complete\xFF"});
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_decorate_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, std::move(result),
          std::nullopt),
      "The complete-result decorator cannot construct interim or extension "
      "results");
}

// A request that also names a member a response would use is still a request,
// and no revision closes the handshake request to further members, so it is
// answered as the same request without one is
// https://modelcontextprotocol.io/specification/2026-07-28/schema#jsonrpcrequest
TEST(initialize_accepts_a_request_that_also_carries_a_result) {
  const std::array<sourcemeta::core::JSON::StringView, 1> only{{"2025-03-26"}};
  const auto init{sourcemeta::core::parse_json(
      R"JSON({
        "jsonrpc": "2.0",
        "id": 0,
        "method": "initialize",
        "params": {
          "protocolVersion": "2025-03-26",
          "capabilities": {},
          "clientInfo": { "name": "client", "version": "1" }
        }
      })JSON")};
  auto mixed{init};
  mixed.assign("result", sourcemeta::core::JSON::make_object());
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                mixed, {}, {.name = "server", .version = "1"}, only),
            sourcemeta::core::mcp_make_initialize_response(
                init, {}, {.name = "server", .version = "1"}, only));
}

TEST(initialize_accepts_a_request_that_also_carries_an_error) {
  const std::array<sourcemeta::core::JSON::StringView, 1> only{{"2025-03-26"}};
  const auto init{sourcemeta::core::parse_json(
      R"JSON({
        "jsonrpc": "2.0",
        "id": 0,
        "method": "initialize",
        "params": {
          "protocolVersion": "2025-03-26",
          "capabilities": {},
          "clientInfo": { "name": "client", "version": "1" }
        }
      })JSON")};
  auto mixed{init};
  mixed.assign("error", sourcemeta::core::parse_json(
                            R"JSON({ "code": -1, "message": "a" })JSON"));
  EXPECT_EQ(sourcemeta::core::mcp_make_initialize_response(
                mixed, {}, {.name = "server", .version = "1"}, only),
            sourcemeta::core::mcp_make_initialize_response(
                init, {}, {.name = "server", .version = "1"}, only));
}

// A magnitude too small for a binary64 is still above zero, so a priority
// only a binary64 of it would flatten to zero is inside the bounds
TEST(input_required_result_accepts_a_priority_just_above_zero) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0},
                sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "modelPreferences": { "costPriority": 1e-400 }
      }
    }
  })JSON"),
                std::nullopt, capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 10,
            "messages": [],
            "modelPreferences": {
              "costPriority": 1e-400
            }
          }
        }
      }
    }
  })JSON"));
}

// What a tool's schema says inside a request is the caller's to shape, so
// bytes no message can hold there leave the request as it arrived
// https://modelcontextprotocol.io/specification/2026-07-28/schema#tool
TEST(input_required_result_keeps_a_sampling_schema_no_message_holds) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  auto requests{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 1,
        "messages": [],
        "tools": [
          {
            "name": "tool",
            "inputSchema": { "type": "object" }
          }
        ]
      }
    }
  })JSON")};
  requests.at("r")
      .at("params")
      .at("tools")
      .at(0)
      .at("inputSchema")
      .assign("title", sourcemeta::core::JSON{"a\xFF"});
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 1,
            "messages": [],
            "tools": [ { "name": "tool", "inputSchema": { "type": "object" } } ]
          }
        }
      }
    }
  })JSON")};
  expected.at("result")
      .at("inputRequests")
      .at("r")
      .at("params")
      .at("tools")
      .at(0)
      .at("inputSchema")
      .assign("title", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0}, requests, std::nullopt,
                capabilities),
            expected);
}

TEST(input_required_result_rejects_answered_audio_that_is_not_base64) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [
          {
            "role": "assistant",
            "content": {
              "type": "tool_use",
              "id": "call",
              "name": "tool",
              "input": {}
            }
          },
          {
            "role": "user",
            "content": {
              "type": "tool_result",
              "toolUseId": "call",
              "content": [
                {
                  "type": "audio",
                  "data": "not base64!",
                  "mimeType": "audio/wav"
                }
              ]
            }
          }
        ],
        "tools": [ { "name": "tool", "inputSchema": { "type": "object" } } ]
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

TEST(input_required_result_keeps_sampling_media_that_is_base64) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.roots = true;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  capabilities.elicitation = true;
  capabilities.elicitation_url = true;
  capabilities.elicitation_form = true;
  const auto requests{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [
          {
            "role": "user",
            "content": {
              "type": "image",
              "data": "aGVsbG8=",
              "mimeType": "image/png"
            }
          }
        ]
      }
    }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "tools/call", sourcemeta::core::JSON{0}, requests, std::nullopt,
                capabilities),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {
        "r": {
          "method": "sampling/createMessage",
          "params": {
            "maxTokens": 10,
            "messages": [
              {
                "role": "user",
                "content": {
                  "type": "image",
                  "data": "aGVsbG8=",
                  "mimeType": "image/png"
                }
              }
            ]
          }
        }
      }
    }
  })JSON"));
}

// The bound is held against the number as it reads, so a value that only a
// binary64 of it would round down to the bound is above the bound
TEST(input_required_result_rejects_a_priority_just_above_one) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "modelPreferences": { "costPriority": 1.00000000000000000001 }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A magnitude too small for a binary64 is still a sign, so a value that only
// a binary64 of it would flatten to zero is below the bound
TEST(input_required_result_rejects_a_priority_just_below_zero) {
  sourcemeta::core::MCPClientCapabilities capabilities;
  capabilities.sampling = true;
  capabilities.sampling_tools = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_input_required_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         "tools/call", sourcemeta::core::JSON{0},
                         sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "sampling/createMessage",
      "params": {
        "maxTokens": 10,
        "messages": [],
        "modelPreferences": { "costPriority": -1e-500 }
      }
    }
  })JSON"),
                         std::nullopt, capabilities),
                     "Invalid or unsupported nested input requests");
}

// A resource is held to the members the revision names for it, so a member
// standing beside them under a key of the caller's own goes out as it came,
// whatever it holds
// https://modelcontextprotocol.io/specification/2026-07-28/schema#embeddedresource
TEST(make_embedded_resource_keeps_opaque_members_it_does_not_name) {
  auto resource{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "text": "Hello",
    "mimeType": "text/plain",
    "example.com/object": {}
  })JSON")};
  resource.assign("example.com/text", sourcemeta::core::JSON{"a\xFF"});
  resource.at("example.com/object")
      .assign("inner", sourcemeta::core::JSON{"b\xFF"});
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "type": "resource",
    "resource": {
      "uri": "file:///a",
      "text": "Hello",
      "mimeType": "text/plain",
      "example.com/object": {}
    }
  })JSON")};
  expected.at("resource")
      .assign("example.com/text", sourcemeta::core::JSON{"a\xFF"});
  expected.at("resource")
      .at("example.com/object")
      .assign("inner", sourcemeta::core::JSON{"b\xFF"});
  EXPECT_EQ(sourcemeta::core::mcp_make_embedded_resource(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                std::move(resource)),
            expected);
}

TEST(make_image_block_keeps_data_that_is_base64) {
  EXPECT_EQ(sourcemeta::core::mcp_make_image_block(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "YWJjZA==", "image/png"),
            sourcemeta::core::parse_json(R"JSON({
    "type": "image",
    "data": "YWJjZA==",
    "mimeType": "image/png"
  })JSON"));
}

// An encoding is asked of the block however it was assembled, so one handed
// over whole is held to the same terms as one this module built
TEST(tool_success_rejects_a_precomputed_media_block_that_is_not_base64) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{1},
                         sourcemeta::core::JSON::make_object(),
                         sourcemeta::core::parse_json(R"JSON([
    {
      "type": "audio",
      "data": "binary?",
      "mimeType": "audio/wav"
    }
  ])JSON")),
                     "Invalid MCP content block");
}

// Every revision requires the block to carry its data as a string, so one
// carrying something else has no encoding to be read at all
// https://modelcontextprotocol.io/specification/2026-07-28/schema#audiocontent
TEST(
    tool_success_rejects_a_precomputed_media_block_whose_data_is_not_a_string) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_tool_success(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{1},
                         sourcemeta::core::JSON::make_object(),
                         sourcemeta::core::parse_json(R"JSON([
    {
      "type": "audio",
      "data": 1,
      "mimeType": "audio/wav"
    }
  ])JSON")),
                     "Invalid MCP content block");
}

// A request set with nothing in it is still a set the caller gave, so the
// result reports it rather than reading it as a set it was never given
TEST(make_input_required_result_accepts_requests_without_an_entry) {
  EXPECT_EQ(sourcemeta::core::mcp_make_input_required_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "resources/read", sourcemeta::core::JSON{0},
                sourcemeta::core::JSON::make_object(), std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 0,
    "result": {
      "resultType": "input_required",
      "inputRequests": {}
    }
  })JSON"));
}

TEST(make_resources_read_result_keeps_opaque_members_it_does_not_name) {
  auto entry{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "mimeType": "text/plain",
    "text": "Hello"
  })JSON")};
  entry.assign("example.com/text", sourcemeta::core::JSON{"a\xFF"});
  auto contents{sourcemeta::core::JSON::make_array()};
  contents.push_back(std::move(entry));
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "contents": [
      {
        "uri": "file:///a",
        "mimeType": "text/plain",
        "text": "Hello"
      }
    ]
  })JSON")};
  expected.at("contents")
      .at(0)
      .assign("example.com/text", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_read_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                std::move(contents),
                sourcemeta::core::MCPCachePolicy{
                    .ttl_ms = 30000,
                    .scope = sourcemeta::core::MCPCacheScope::Public}),
            expected);
}

// An extension capability maps a prefixed key to an object of its own
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(make_server_discover_result_rejects_a_non_object_extension_entry) {
  sourcemeta::core::MCPServerCapabilities capabilities;
  capabilities.extensions =
      sourcemeta::core::parse_json(R"JSON({ "a.b/x": true })JSON");
  constexpr std::array<sourcemeta::core::JSON::StringView, 1> SUPPORTED{
      {"2026-07-28"}};
  const sourcemeta::core::MCPImplementation server{.name = "srv",
                                                   .version = "1.0.0",
                                                   .title = {},
                                                   .description = {},
                                                   .website_url = {}};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_server_discover_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{0}, capabilities, server,
                         SUPPORTED, "", {}),
                     "Invalid capability map");
}

// A request is read by the members it names, so one it does not name leaves
// every accessor reading what it read before
TEST(mrtr_request_accessors_read_past_a_member_no_request_names) {
  const auto continuation{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 51,
    "method": "tools/call",
    "params": {
      "name": "my-tool",
      "arguments": { "x": 1 },
      "requestState": "token-xyz",
      "inputResponses": { "confirm": { "value": true } }
    },
    "result": { "resultType": "complete" }
  })JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_request_state(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, continuation),
      "token-xyz");
  EXPECT_EQ(
      *sourcemeta::core::mcp_request_input_responses(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, continuation),
      sourcemeta::core::parse_json(
          R"JSON({ "confirm": { "value": true } })JSON"));
  EXPECT_EQ(*sourcemeta::core::mcp_tool_call_arguments(continuation),
            sourcemeta::core::parse_json(R"JSON({ "x": 1 })JSON"));
}

// A state token is the client's to hand back unchanged, and the format checks
// apply to what this module builds rather than to what a peer sends, so a
// token carrying bytes no message can hold still reads back as it arrived
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr#client-requirements-basic-workflow
TEST(mrtr_request_accessors_read_a_state_a_message_could_not_carry) {
  auto continuation{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 51,
    "method": "tools/call",
    "params": {
      "name": "my-tool"
    }
  })JSON")};
  continuation.at("params").assign("requestState",
                                   sourcemeta::core::JSON{"token\xFF"});
  EXPECT_EQ(
      sourcemeta::core::mcp_request_state(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, continuation),
      "token\xFF");
}

// A prompt message names a role and the content that goes with it and every
// revision describes no other member of one, so what a caller puts beside them
// is the caller's and travels as it came
// https://modelcontextprotocol.io/specification/2026-07-28/schema#promptmessage
TEST(prompts_get_result_keeps_members_no_revision_describes) {
  EXPECT_EQ(sourcemeta::core::mcp_make_prompts_get_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, "",
                sourcemeta::core::parse_json(R"JSON([
    {
      "role": "user",
      "content": { "type": "text", "text": "hi" },
      "_meta": false
    },
    {
      "role": "assistant",
      "content": { "type": "text", "text": "ho" },
      "_meta": { "invalid key": 1 }
    }
  ])JSON")),
            sourcemeta::core::parse_json(R"JSON({
    "messages": [
      {
        "role": "user",
        "content": { "type": "text", "text": "hi" },
        "_meta": false
      },
      {
        "role": "assistant",
        "content": { "type": "text", "text": "ho" },
        "_meta": { "invalid key": 1 }
      }
    ]
  })JSON"));
}

TEST(prompts_get_result_rejects_content_metadata_a_revision_describes) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_prompts_get_result(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "",
                         sourcemeta::core::parse_json(R"JSON([
    {
      "role": "user",
      "content": { "type": "text", "text": "hi", "_meta": false }
    }
  ])JSON")),
                     "Invalid prompt message");
}

// The interval is closed at both ends, so a priority too small for a double to
// tell apart from zero is still a priority inside it
// https://modelcontextprotocol.io/specification/2026-07-28/schema#annotations
TEST(resources_list_result_keeps_a_priority_too_small_to_represent) {
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([
    {
      "uri": "file:///a",
      "name": "a",
      "annotations": { "priority": 1e-400 }
    }
  ])JSON"),
                std::nullopt, {}),
            sourcemeta::core::parse_json(R"JSON({
    "resultType": "complete",
    "resources": [
      {
        "uri": "file:///a",
        "name": "a",
        "annotations": { "priority": 1e-400 }
      }
    ],
    "ttlMs": 0,
    "cacheScope": "private"
  })JSON"));
}

TEST(resources_list_result_keeps_an_assembled_priority_at_each_bound) {
  auto entries{sourcemeta::core::JSON::make_array()};
  entries.push_back(sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "a",
    "annotations": { "priority": 0 }
  })JSON"));
  entries.push_back(sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///b",
    "name": "b",
    "annotations": { "priority": 1 }
  })JSON"));
  EXPECT_EQ(sourcemeta::core::mcp_make_resources_list_result(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                std::move(entries), "", {}),
            sourcemeta::core::parse_json(R"JSON({
    "resources": [
      {
        "uri": "file:///a",
        "name": "a",
        "annotations": { "priority": 0 }
      },
      {
        "uri": "file:///b",
        "name": "b",
        "annotations": { "priority": 1 }
      }
    ],
    "nextCursor": ""
  })JSON"));
}

// A priority is bounded by the number the revision names rather than by what a
// binary floating point value rounds that number to, so a value the two round
// alike is still above the bound
// https://modelcontextprotocol.io/specification/2026-07-28/schema#annotations
TEST(resources_list_result_rejects_an_assembled_priority_above_one) {
  auto entries{sourcemeta::core::JSON::make_array()};
  entries.push_back(sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "a",
    "annotations": { "priority": 1.00000000000000000001 }
  })JSON"));
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_resources_list_result(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         std::move(entries), "", {}),
                     "Invalid MCP resource descriptor entry");
}

// The writer reads the names it is given before it changes anything, so a
// caller may take the request it answers and the operation it answers with out
// of the very result it hands over, and a member leaving that result leaves
// both reading as they did
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#responses
TEST(write_result_keeps_a_borrowed_identifier_and_operation) {
  std::ostringstream stream;
  auto result{sourcemeta::core::JSON::make_object()};
  result.assign("instructions", sourcemeta::core::JSON{"a\xFF"});
  result.assign("example.com/request", sourcemeta::core::JSON{7});
  result.assign("example.com/operation",
                sourcemeta::core::JSON{"server/discover"});
  auto versions{sourcemeta::core::JSON::make_array()};
  versions.push_back(sourcemeta::core::JSON{"2026-07-28"});
  result.assign("supportedVersions", std::move(versions));
  result.assign("capabilities", sourcemeta::core::JSON::make_object());
  const sourcemeta::core::JSON &identifier{result.at("example.com/request")};
  const sourcemeta::core::JSON::StringView operation{
      result.at("example.com/operation").to_string()};
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, operation,
      identifier, std::move(result),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private});
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":7,\"result\":{\"example.com/"
            "request\":7,\"example.com/operation\":\"server/discover\","
            "\"supportedVersions\":[\"2026-07-28\"],\"capabilities\":{},"
            "\"resultType\":\"complete\",\"ttlMs\":0,\"cacheScope\":"
            "\"private\"}}");
}

// Server information may be borrowed from the result it goes out beside, and
// a member leaving an object shifts what the rest of it holds, so a cache
// member the writer replaces keeps its place rather than leaving and
// returning, which is what keeps a short value borrowed from further along
// readable when the copy is taken
TEST(write_result_keeps_borrowed_server_info_across_a_cache_replacement) {
  std::ostringstream stream;
  auto result{sourcemeta::core::parse_json(R"JSON({
    "ttlMs": 1,
    "cacheScope": "public",
    "srv": "s",
    "ver": "1",
    "tools": []
  })JSON")};
  const sourcemeta::core::MCPImplementation server{
      .name = result.at("srv").to_string(),
      .version = result.at("ver").to_string()};
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      sourcemeta::core::JSON{1}, std::move(result),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 7, .scope = sourcemeta::core::MCPCacheScope::Private},
      server);
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"ttlMs\":7,"
            "\"cacheScope\":\"private\",\"srv\":\"s\",\"ver\":\"1\","
            "\"tools\":[],\"resultType\":\"complete\",\"_meta\":{\"io."
            "modelcontextprotocol/serverInfo\":{\"name\":\"s\",\"version\":"
            "\"1\"}}}}");
}

// The writer copies what it is handed before it changes anything, so a caller
// may name its server out of the very result it hands over, and a member
// leaving that result leaves those names reading as they did
TEST(write_result_keeps_borrowed_server_information) {
  std::ostringstream stream;
  auto result{sourcemeta::core::JSON::make_object()};
  auto versions{sourcemeta::core::JSON::make_array()};
  versions.push_back(sourcemeta::core::JSON{"2026-07-28"});
  result.assign("supportedVersions", std::move(versions));
  result.assign("capabilities", sourcemeta::core::JSON::make_object());
  result.assign("instructions", sourcemeta::core::JSON{"a\xFF"});
  result.assign("serverName", sourcemeta::core::JSON{"srv"});
  result.assign("serverVersion", sourcemeta::core::JSON{"1.0.0"});
  const sourcemeta::core::MCPImplementation server{
      .name = result.at("serverName").to_string(),
      .version = result.at("serverVersion").to_string()};
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      "server/discover", sourcemeta::core::JSON{1}, std::move(result),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private},
      server);
  const auto envelope{sourcemeta::core::parse_json(stream.str())};
  EXPECT_EQ(envelope, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "supportedVersions": [ "2026-07-28" ],
      "capabilities": {},
      "serverName": "srv",
      "serverVersion": "1.0.0",
      "resultType": "complete",
      "_meta": {
        "io.modelcontextprotocol/serverInfo": {
          "name": "srv",
          "version": "1.0.0"
        }
      },
      "ttlMs": 0,
      "cacheScope": "private"
    }
  })JSON"));
}

// The revision names this member on the discovery result alone, so on every
// other operation it is a member the revision describes nowhere and goes out
// as it arrived, bytes the rest of the message would not carry included
// https://modelcontextprotocol.io/specification/2026-07-28/schema#listtoolsresult
TEST(write_result_keeps_guidance_an_operation_does_not_name) {
  auto result{sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON")};
  result.assign("instructions", sourcemeta::core::JSON{"a\xFF"});
  std::ostringstream copied;
  sourcemeta::core::mcp_write_result(
      copied, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      sourcemeta::core::JSON{1}, result,
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private});
  std::ostringstream moved;
  sourcemeta::core::mcp_write_result(
      moved, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      sourcemeta::core::JSON{1}, std::move(result),
      sourcemeta::core::MCPCachePolicy{
          .ttl_ms = 0, .scope = sourcemeta::core::MCPCacheScope::Private});
  EXPECT_EQ(copied.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"tools\":[],"
            "\"instructions\":\"a\xFF\",\"resultType\":\"complete\","
            "\"ttlMs\":0,\"cacheScope\":\"private\"}}");
  EXPECT_EQ(moved.str(), copied.str());
}

TEST(write_result_keeps_guidance_an_operation_does_not_name_2025_11_25) {
  auto result{sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON")};
  result.assign("instructions", sourcemeta::core::JSON{"a\xFF"});
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2025_11_25, "tools/list",
      sourcemeta::core::JSON{1}, std::move(result), std::nullopt);
  EXPECT_EQ(stream.str(), "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"tools\""
                          ":[],\"instructions\":\"a\xFF\"}}");
}

TEST(write_result_keeps_opaque_members_inside_resource_contents) {
  auto entry{sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "mimeType": "text/plain",
    "text": "Hello"
  })JSON")};
  entry.assign("example.com/text", sourcemeta::core::JSON{"a\xFF"});
  auto contents{sourcemeta::core::JSON::make_array()};
  contents.push_back(std::move(entry));
  auto result{sourcemeta::core::JSON::make_object()};
  result.assign("contents", std::move(contents));
  std::ostringstream stream;
  sourcemeta::core::mcp_write_result(
      stream, sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
      "resources/read", sourcemeta::core::JSON{1}, std::move(result),
      std::nullopt);
  EXPECT_EQ(stream.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"contents\":[{\"uri\":"
            "\"file:///a\",\"mimeType\":\"text/plain\",\"text\":\"Hello\","
            "\"example.com/text\":\"a\xFF\"}]}}");
}

// The policy a caller hands over is the one the result goes out carrying, so
// whatever the result already said about caching is replaced rather than read
// https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/caching
TEST(decorate_cacheable_result_replaces_cache_hints_it_does_not_read) {
  EXPECT_EQ(
      sourcemeta::core::mcp_decorate_cacheable_result(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::parse_json(R"JSON({
            "tools": [],
            "ttlMs": -1,
            "cacheScope": "whenever"
          })JSON"),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 7, .scope = sourcemeta::core::MCPCacheScope::Private},
          "tools/list"),
      sourcemeta::core::parse_json(R"JSON({
    "tools": [],
    "ttlMs": 7,
    "cacheScope": "private",
    "resultType": "complete"
  })JSON"));
}

TEST(write_result_replaces_cache_hints_it_does_not_read) {
  const auto result{sourcemeta::core::parse_json(R"JSON({
    "tools": [],
    "ttlMs": "soon",
    "cacheScope": 1.5
  })JSON")};
  const sourcemeta::core::MCPCachePolicy policy{
      .ttl_ms = 7, .scope = sourcemeta::core::MCPCacheScope::Private};
  std::ostringstream copied;
  sourcemeta::core::mcp_write_result(
      copied, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      sourcemeta::core::JSON{1}, result, policy);
  std::ostringstream moved;
  sourcemeta::core::mcp_write_result(
      moved, sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "tools/list",
      sourcemeta::core::JSON{1}, sourcemeta::core::JSON{result}, policy);
  EXPECT_EQ(copied.str(),
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"tools\":[],\"ttlMs\":"
            "7,\"cacheScope\":\"private\",\"resultType\":\"complete\"}}");
  EXPECT_EQ(moved.str(), copied.str());
}

// A timestamp is the one annotation a message reports only when it has one to
// report, so bytes no message carries leave it out while the annotations
// beside it go out as they came
// https://modelcontextprotocol.io/specification/2026-07-28/schema#annotations
TEST(make_image_block_omits_a_timestamp_it_could_not_carry) {
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .priority = 0.5, .last_modified = "a\xFF"};
  EXPECT_EQ(sourcemeta::core::mcp_make_image_block(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "aGVsbG8=", "image/png", annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "image",
    "data": "aGVsbG8=",
    "mimeType": "image/png",
    "annotations": { "priority": 0.5 }
  })JSON"));
}

TEST(make_audio_block_omits_a_timestamp_it_could_not_carry) {
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .priority = 0.5, .last_modified = "a\xFF"};
  EXPECT_EQ(sourcemeta::core::mcp_make_audio_block(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "aGVsbG8=", "audio/wav", annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "audio",
    "data": "aGVsbG8=",
    "mimeType": "audio/wav",
    "annotations": { "priority": 0.5 }
  })JSON"));
}

TEST(make_embedded_resource_omits_a_timestamp_it_could_not_carry) {
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .priority = 0.5, .last_modified = "a\xFF"};
  EXPECT_EQ(sourcemeta::core::mcp_make_embedded_resource(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON({
            "uri": "file:///a",
            "text": "Hello",
            "mimeType": "text/plain"
          })JSON"),
                annotations),
            sourcemeta::core::parse_json(R"JSON({
    "type": "resource",
    "resource": {
      "uri": "file:///a",
      "text": "Hello",
      "mimeType": "text/plain"
    },
    "annotations": { "priority": 0.5 }
  })JSON"));
}

TEST(make_resource_omits_a_timestamp_it_could_not_carry) {
  const sourcemeta::core::MCPResourceAnnotations annotations{.last_modified =
                                                                 "a\xFF"};
  EXPECT_EQ(sourcemeta::core::mcp_make_resource(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "file:///a",
                "a", "text/plain", {}, std::nullopt, 0.5, {}, annotations),
            sourcemeta::core::parse_json(R"JSON({
    "uri": "file:///a",
    "name": "a",
    "mimeType": "text/plain",
    "annotations": { "priority": 0.5 }
  })JSON"));
}

TEST(make_resource_template_omits_a_timestamp_it_could_not_carry) {
  const sourcemeta::core::MCPResourceAnnotations annotations{
      .priority = 0.5, .last_modified = "a\xFF"};
  EXPECT_EQ(sourcemeta::core::mcp_make_resource_template(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                "file:///{a}", "a", {}, "text/plain", {}, annotations),
            sourcemeta::core::parse_json(R"JSON({
    "uriTemplate": "file:///{a}",
    "name": "a",
    "mimeType": "text/plain",
    "annotations": { "priority": 0.5 }
  })JSON"));
}

TEST(write_result_rejects_a_result_type_that_is_not_text) {
  auto result{sourcemeta::core::parse_json(R"JSON({ "tools": [] })JSON")};
  result.assign("resultType", sourcemeta::core::JSON{"complete\xFF"});
  std::ostringstream stream;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_write_result(
          stream, sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          "tools/list", sourcemeta::core::JSON{1}, std::move(result),
          sourcemeta::core::MCPCachePolicy{
              .ttl_ms = 1, .scope = sourcemeta::core::MCPCacheScope::Public}),
      "Writer requires a complete result");
}
