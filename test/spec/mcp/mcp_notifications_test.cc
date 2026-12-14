#include <sourcemeta/core/json.h>
#include <sourcemeta/core/mcp.h>
#include <sourcemeta/core/test.h>

#include "mcp_helpers.h"

#include <optional> // std::optional, std::nullopt
#include <utility>  // std::move
#include <vector>   // std::vector

TEST(parse_subscription_filter_all_events) {
  // The parsed filter borrows the resource URIs from the parameters, so the
  // parameters outlive it here
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "notifications": {
      "toolsListChanged": true,
      "promptsListChanged": true,
      "resourcesListChanged": true,
      "resourceSubscriptions": [ "file:///a", "file:///b" ]
    }
  })JSON")};
  const auto filter{sourcemeta::core::mcp_parse_subscription_filter(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters)};
  EXPECT_TRUE(filter.has_value());
  EXPECT_TRUE(filter->tools_list_changed.value());
  EXPECT_TRUE(filter->prompts_list_changed.value());
  EXPECT_TRUE(filter->resources_list_changed.value());
  EXPECT_EQ(filter->resource_subscriptions->size(), 2);
  EXPECT_EQ(filter->resource_subscriptions->at(0), "file:///a");
  EXPECT_EQ(filter->resource_subscriptions->at(1), "file:///b");
}

// Omitting a field is equivalent to not subscribing to that notification type
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/subscriptions
TEST(parse_subscription_filter_empty_notifications) {
  const auto filter{sourcemeta::core::mcp_parse_subscription_filter(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "notifications": {}
  })JSON"))};
  EXPECT_TRUE(filter.has_value());
  EXPECT_FALSE(filter->tools_list_changed.has_value());
  EXPECT_FALSE(filter->prompts_list_changed.has_value());
  EXPECT_FALSE(filter->resources_list_changed.has_value());
  EXPECT_FALSE(filter->resource_subscriptions.has_value());
}

TEST(parse_subscription_filter_preserves_explicit_false) {
  const auto filter{sourcemeta::core::mcp_parse_subscription_filter(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "notifications": { "toolsListChanged": false }
  })JSON"))};
  EXPECT_TRUE(filter.has_value());
  EXPECT_TRUE(filter->tools_list_changed.has_value());
  EXPECT_FALSE(filter->tools_list_changed.value());
}

TEST(parse_subscription_filter_preserves_empty_resource_subscriptions) {
  const auto filter{sourcemeta::core::mcp_parse_subscription_filter(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
      sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "notifications": { "resourceSubscriptions": [] }
  })JSON"))};
  EXPECT_TRUE(filter.has_value());
  EXPECT_FALSE(filter->tools_list_changed.has_value());
  EXPECT_FALSE(filter->prompts_list_changed.has_value());
  EXPECT_FALSE(filter->resources_list_changed.has_value());
  EXPECT_TRUE(filter->resource_subscriptions.has_value());
  EXPECT_TRUE(filter->resource_subscriptions->empty());
}

// Subscriptions replaced the former resource subscribe request and the HTTP GET
// endpoint in 2026-07-28
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/subscriptions
TEST(parse_subscription_filter_rejects_2025_11_25) {
  EXPECT_FALSE(sourcemeta::core::mcp_parse_subscription_filter(
                   sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                   sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "notifications": { "toolsListChanged": true }
  })JSON"))
                   .has_value());
}

TEST(parse_subscription_filter_rejects_missing_metadata) {
  EXPECT_FALSE(sourcemeta::core::mcp_parse_subscription_filter(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                   sourcemeta::core::parse_json(
                       R"JSON({
                         "notifications": { "toolsListChanged": true }
                       })JSON"))
                   .has_value());
}

TEST(parse_subscription_filter_rejects_missing_notifications) {
  EXPECT_FALSE(sourcemeta::core::mcp_parse_subscription_filter(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                   sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    }
  })JSON"))
                   .has_value());
}

TEST(parse_subscription_filter_rejects_non_object_notifications) {
  EXPECT_FALSE(sourcemeta::core::mcp_parse_subscription_filter(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                   sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "notifications": []
  })JSON"))
                   .has_value());
}

TEST(parse_subscription_filter_rejects_non_boolean_tools_list_changed) {
  EXPECT_FALSE(sourcemeta::core::mcp_parse_subscription_filter(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                   sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "notifications": { "toolsListChanged": 1 }
  })JSON"))
                   .has_value());
}

TEST(parse_subscription_filter_rejects_non_boolean_prompts_list_changed) {
  EXPECT_FALSE(sourcemeta::core::mcp_parse_subscription_filter(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                   sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "notifications": { "promptsListChanged": "yes" }
  })JSON"))
                   .has_value());
}

TEST(parse_subscription_filter_rejects_non_boolean_resources_list_changed) {
  EXPECT_FALSE(sourcemeta::core::mcp_parse_subscription_filter(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                   sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "notifications": { "resourcesListChanged": null }
  })JSON"))
                   .has_value());
}

TEST(parse_subscription_filter_rejects_non_array_resource_subscriptions) {
  EXPECT_FALSE(sourcemeta::core::mcp_parse_subscription_filter(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                   sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "notifications": { "resourceSubscriptions": "file:///a" }
  })JSON"))
                   .has_value());
}

TEST(parse_subscription_filter_rejects_non_string_resource_subscription) {
  EXPECT_FALSE(sourcemeta::core::mcp_parse_subscription_filter(
                   sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                   sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "notifications": { "resourceSubscriptions": [ false ] }
  })JSON"))
                   .has_value());
}

TEST(intersect_subscription_filters_both_opted_in) {
  sourcemeta::core::MCPSubscriptionFilter requested;
  requested.tools_list_changed = true;
  sourcemeta::core::MCPSubscriptionFilter supported;
  supported.tools_list_changed = true;
  const auto result{sourcemeta::core::mcp_intersect_subscription_filters(
      requested, supported)};
  EXPECT_TRUE(result.tools_list_changed.has_value());
  EXPECT_TRUE(result.tools_list_changed.value());
  EXPECT_FALSE(result.prompts_list_changed.has_value());
  EXPECT_FALSE(result.resources_list_changed.has_value());
  EXPECT_FALSE(result.resource_subscriptions.has_value());
}

// A notification type the server does not support is omitted from the honored
// subset rather than carried as false
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/subscriptions
TEST(intersect_subscription_filters_omits_unsupported_event) {
  sourcemeta::core::MCPSubscriptionFilter requested;
  requested.tools_list_changed = true;
  const sourcemeta::core::MCPSubscriptionFilter supported;
  const auto result{sourcemeta::core::mcp_intersect_subscription_filters(
      requested, supported)};
  EXPECT_FALSE(result.tools_list_changed.has_value());
}

TEST(intersect_subscription_filters_omits_declined_event) {
  sourcemeta::core::MCPSubscriptionFilter requested;
  requested.tools_list_changed = true;
  sourcemeta::core::MCPSubscriptionFilter supported;
  supported.tools_list_changed = false;
  const auto result{sourcemeta::core::mcp_intersect_subscription_filters(
      requested, supported)};
  EXPECT_FALSE(result.tools_list_changed.has_value());
}

TEST(intersect_subscription_filters_omits_unrequested_event) {
  sourcemeta::core::MCPSubscriptionFilter requested;
  requested.tools_list_changed = false;
  sourcemeta::core::MCPSubscriptionFilter supported;
  supported.tools_list_changed = true;
  const auto result{sourcemeta::core::mcp_intersect_subscription_filters(
      requested, supported)};
  EXPECT_FALSE(result.tools_list_changed.has_value());
}

TEST(intersect_subscription_filters_omits_absent_event) {
  const sourcemeta::core::MCPSubscriptionFilter requested;
  sourcemeta::core::MCPSubscriptionFilter supported;
  supported.tools_list_changed = true;
  const auto result{sourcemeta::core::mcp_intersect_subscription_filters(
      requested, supported)};
  EXPECT_FALSE(result.tools_list_changed.has_value());
}

TEST(intersect_subscription_filters_resource_subscriptions_overlap) {
  sourcemeta::core::MCPSubscriptionFilter requested;
  requested.resource_subscriptions =
      std::vector<sourcemeta::core::JSON::StringView>{"file:///a", "file:///b"};
  sourcemeta::core::MCPSubscriptionFilter supported;
  supported.resource_subscriptions =
      std::vector<sourcemeta::core::JSON::StringView>{"file:///b", "file:///c"};
  const auto result{sourcemeta::core::mcp_intersect_subscription_filters(
      requested, supported)};
  EXPECT_FALSE(result.tools_list_changed.has_value());
  EXPECT_FALSE(result.prompts_list_changed.has_value());
  EXPECT_FALSE(result.resources_list_changed.has_value());
  EXPECT_EQ(result.resource_subscriptions,
            std::vector<sourcemeta::core::JSON::StringView>{"file:///b"});
}

TEST(intersect_subscription_filters_resource_subscriptions_without_overlap) {
  sourcemeta::core::MCPSubscriptionFilter requested;
  requested.resource_subscriptions =
      std::vector<sourcemeta::core::JSON::StringView>{"file:///a"};
  sourcemeta::core::MCPSubscriptionFilter supported;
  supported.resource_subscriptions =
      std::vector<sourcemeta::core::JSON::StringView>{"file:///b"};
  const auto result{sourcemeta::core::mcp_intersect_subscription_filters(
      requested, supported)};
  EXPECT_FALSE(result.tools_list_changed.has_value());
  EXPECT_FALSE(result.prompts_list_changed.has_value());
  EXPECT_FALSE(result.resources_list_changed.has_value());
  EXPECT_TRUE(result.resource_subscriptions.has_value());
  EXPECT_TRUE(result.resource_subscriptions->empty());
}

TEST(intersect_subscription_filters_omits_unsupported_resource_subscriptions) {
  sourcemeta::core::MCPSubscriptionFilter requested;
  requested.resource_subscriptions =
      std::vector<sourcemeta::core::JSON::StringView>{"file:///a"};
  const sourcemeta::core::MCPSubscriptionFilter supported;
  const auto result{sourcemeta::core::mcp_intersect_subscription_filters(
      requested, supported)};
  EXPECT_FALSE(result.resource_subscriptions.has_value());
}

TEST(make_subscription_acknowledged_notification_with_string_identifier) {
  sourcemeta::core::MCPSubscriptionFilter filter;
  filter.tools_list_changed = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_subscription_acknowledged_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "sub-42",
                filter, filter),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/subscriptions/acknowledged",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": "sub-42" },
      "notifications": { "toolsListChanged": true }
    }
  })JSON"));
}

// The acknowledgement is the list of what the subscription carries, so a
// resource dropped from it would report a subscription the client never got,
// which leaves the notification nothing to send
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(
    make_subscription_acknowledged_notification_rejects_an_unreadable_resource) {
  sourcemeta::core::MCPSubscriptionFilter filter;
  filter.resource_subscriptions =
      std::vector<sourcemeta::core::JSON::StringView>{"file:///a\xFF"};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_subscription_acknowledged_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, "sub-42", filter,
          filter),
      "Invalid acknowledged resource");
}

TEST(make_subscription_acknowledged_notification_with_integer_identifier) {
  sourcemeta::core::MCPSubscriptionFilter filter;
  filter.prompts_list_changed = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_subscription_acknowledged_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{123}, filter, filter),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/subscriptions/acknowledged",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 123 },
      "notifications": { "promptsListChanged": true }
    }
  })JSON"));
}

TEST(
    make_subscription_acknowledged_notification_with_integral_real_identifier) {
  sourcemeta::core::MCPSubscriptionFilter filter;
  const sourcemeta::core::JSON identifier{42.0};
  const auto notification{
      sourcemeta::core::mcp_make_subscription_acknowledged_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, identifier,
          filter, filter)};
  EXPECT_EQ(notification.at("params").at("_meta").at(
                "io.modelcontextprotocol/subscriptionId"),
            identifier);
}

TEST(make_subscription_acknowledged_notification_with_every_event) {
  sourcemeta::core::MCPSubscriptionFilter filter;
  filter.tools_list_changed = true;
  filter.prompts_list_changed = true;
  filter.resources_list_changed = true;
  filter.resource_subscriptions =
      std::vector<sourcemeta::core::JSON::StringView>{"file:///a"};
  EXPECT_EQ(sourcemeta::core::mcp_make_subscription_acknowledged_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{1}, filter, filter),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/subscriptions/acknowledged",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 1 },
      "notifications": {
        "toolsListChanged": true,
        "promptsListChanged": true,
        "resourcesListChanged": true,
        "resourceSubscriptions": [ "file:///a" ]
      }
    }
  })JSON"));
}

// The acknowledged filter reflects the subset the server agreed to honor, and
// notification types the server does not support are omitted
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/subscriptions
TEST(make_subscription_acknowledged_notification_omits_unsupported_event) {
  sourcemeta::core::MCPSubscriptionFilter requested;
  requested.tools_list_changed = true;
  requested.prompts_list_changed = true;
  sourcemeta::core::MCPSubscriptionFilter supported;
  supported.tools_list_changed = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_subscription_acknowledged_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{1}, requested, supported),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/subscriptions/acknowledged",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 1 },
      "notifications": { "toolsListChanged": true }
    }
  })JSON"));
}

TEST(make_subscription_acknowledged_notification_omits_declined_event) {
  sourcemeta::core::MCPSubscriptionFilter requested;
  requested.tools_list_changed = true;
  sourcemeta::core::MCPSubscriptionFilter supported;
  supported.tools_list_changed = false;
  EXPECT_EQ(sourcemeta::core::mcp_make_subscription_acknowledged_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{1}, requested, supported),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/subscriptions/acknowledged",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 1 },
      "notifications": {}
    }
  })JSON"));
}

TEST(make_subscription_acknowledged_notification_narrows_resource_uris) {
  sourcemeta::core::MCPSubscriptionFilter requested;
  requested.resource_subscriptions =
      std::vector<sourcemeta::core::JSON::StringView>{"file:///a", "file:///b"};
  sourcemeta::core::MCPSubscriptionFilter supported;
  supported.resource_subscriptions =
      std::vector<sourcemeta::core::JSON::StringView>{"file:///b"};
  EXPECT_EQ(sourcemeta::core::mcp_make_subscription_acknowledged_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{1}, requested, supported),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/subscriptions/acknowledged",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 1 },
      "notifications": { "resourceSubscriptions": [ "file:///b" ] }
    }
  })JSON"));
}

TEST(make_subscription_acknowledged_notification_rejects_2025_11_25) {
  const sourcemeta::core::MCPSubscriptionFilter filter;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_subscription_acknowledged_notification(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
          sourcemeta::core::JSON{1}, filter, filter),
      "Subscriptions require MCP 2026-07-28");
}

TEST(make_subscription_acknowledged_notification_rejects_null_identifier) {
  const sourcemeta::core::MCPSubscriptionFilter filter;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_subscription_acknowledged_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
          sourcemeta::core::JSON{nullptr}, filter, filter),
      "Invalid subscription identifier");
}

// A graceful close answers the long-lived listen request and names the
// subscription it ends
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/subscriptions
TEST(make_subscription_close_result) {
  EXPECT_EQ(sourcemeta::core::mcp_make_subscription_close_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{60}),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 60,
    "result": {
      "resultType": "complete",
      "_meta": { "io.modelcontextprotocol/subscriptionId": 60 }
    }
  })JSON"));
}

TEST(make_subscription_close_result_with_string_identifier) {
  EXPECT_EQ(sourcemeta::core::mcp_make_subscription_close_response(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{"listen"}),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": "listen",
    "result": {
      "resultType": "complete",
      "_meta": { "io.modelcontextprotocol/subscriptionId": "listen" }
    }
  })JSON"));
}

TEST(make_subscription_close_result_rejects_2025_11_25) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_subscription_close_response(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         sourcemeta::core::JSON{1}),
                     "Subscriptions require MCP 2026-07-28");
}

TEST(make_subscription_close_result_rejects_null_identifier) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_subscription_close_response(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         sourcemeta::core::JSON{nullptr}),
                     "Invalid subscription identifier");
}

TEST(request_subscription_id_from_notification) {
  const auto notification{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/subscriptions/acknowledged",
    "params": {
      "_meta": {
        "io.modelcontextprotocol/subscriptionId": "stream-99"
      }
    }
  })JSON")};
  const auto *identifier{sourcemeta::core::mcp_request_subscription_id(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, notification)};
  EXPECT_NE(identifier, nullptr);
  EXPECT_EQ(*identifier, sourcemeta::core::JSON{"stream-99"});
}

TEST(request_subscription_id_from_result) {
  const auto response{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "id": 1,
    "result": {
      "resultType": "complete",
      "_meta": {
        "io.modelcontextprotocol/subscriptionId": "stream-99"
      }
    }
  })JSON")};
  const auto *identifier{sourcemeta::core::mcp_request_subscription_id(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, response)};
  EXPECT_NE(identifier, nullptr);
  EXPECT_EQ(*identifier, sourcemeta::core::JSON{"stream-99"});
}

TEST(request_subscription_id_integer) {
  const auto notification{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 42 }
    }
  })JSON")};
  const auto *identifier{sourcemeta::core::mcp_request_subscription_id(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, notification)};
  EXPECT_NE(identifier, nullptr);
  EXPECT_EQ(*identifier, sourcemeta::core::JSON{42});
}

TEST(request_subscription_id_integral_real) {
  const auto notification{sourcemeta::core::parse_json(R"JSON({
    "params": { "_meta": { "io.modelcontextprotocol/subscriptionId": 42.0 } }
  })JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_request_subscription_id(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, notification),
      &notification.at("params").at("_meta").at(
          "io.modelcontextprotocol/subscriptionId"));
}

TEST(request_subscription_id_integral_decimal) {
  const auto response{sourcemeta::core::parse_json(R"JSON({
    "result": { "_meta": {
      "io.modelcontextprotocol/subscriptionId": 18446744073709551617
    } }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_subscription_id(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, response),
            &response.at("result").at("_meta").at(
                "io.modelcontextprotocol/subscriptionId"));
}

TEST(request_subscription_id_rejects_fractional_decimal) {
  const auto metadata{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/subscriptionId": 42.00000000000000000001
    }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_subscription_id(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, metadata),
            nullptr);
}

TEST(request_subscription_id_from_bare_metadata) {
  const auto metadata{sourcemeta::core::parse_json(
      R"JSON({
        "_meta": { "io.modelcontextprotocol/subscriptionId": 7 }
      })JSON")};
  const auto *identifier{sourcemeta::core::mcp_request_subscription_id(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, metadata)};
  EXPECT_NE(identifier, nullptr);
  EXPECT_EQ(*identifier, sourcemeta::core::JSON{7});
}

TEST(request_subscription_id_on_2025_11_25) {
  const auto notification{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 42 }
    }
  })JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_request_subscription_id(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, notification),
      nullptr);
}

TEST(request_subscription_id_absent) {
  const auto notification{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/tools/list_changed",
    "params": {}
  })JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_request_subscription_id(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, notification),
      nullptr);
}

TEST(request_subscription_id_of_wrong_type) {
  const auto notification{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": false }
    }
  })JSON")};
  EXPECT_EQ(
      sourcemeta::core::mcp_request_subscription_id(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, notification),
      nullptr);
}

TEST(request_subscription_id_of_non_object) {
  EXPECT_EQ(sourcemeta::core::mcp_request_subscription_id(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::parse_json(R"JSON([])JSON")),
            nullptr);
}

TEST(make_notification_client_cancellation_2026_07_28) {
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, false,
                "notifications/cancelled",
                sourcemeta::core::parse_json(
                    R"JSON({ "requestId": 0, "reason": "done" })JSON"),
                std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/cancelled",
    "params": { "requestId": 0, "reason": "done" }
  })JSON"));
}

TEST(make_notification_client_cancellation_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, false,
                "notifications/cancelled",
                sourcemeta::core::parse_json(
                    R"JSON({ "requestId": 0, "reason": "done" })JSON"),
                std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/cancelled",
    "params": { "requestId": 0, "reason": "done" }
  })JSON"));
}

TEST(make_notification_cancellation_without_reason) {
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, false,
                "notifications/cancelled",
                sourcemeta::core::parse_json(R"JSON({ "requestId": 0 })JSON"),
                std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/cancelled",
    "params": { "requestId": 0 }
  })JSON"));
}

TEST(make_notification_cancellation_rejects_missing_request_id) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         false, "notifications/cancelled",
                         sourcemeta::core::parse_json(R"JSON({})JSON"),
                         std::nullopt),
                     "Invalid cancellation notification");
}

TEST(make_notification_cancellation_rejects_unreadable_request_id) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, false,
          "notifications/cancelled",
          sourcemeta::core::parse_json(R"JSON({ "requestId": null })JSON"),
          std::nullopt),
      "Invalid cancellation notification");
}

TEST(make_notification_cancellation_rejects_non_string_reason) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         false, "notifications/cancelled",
                         sourcemeta::core::parse_json(
                             R"JSON({ "requestId": 0, "reason": 1 })JSON"),
                         std::nullopt),
                     "Invalid cancellation notification");
}

// A server may only cancel the listen request that opened the stream it is
// serving
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/subscriptions
TEST(make_notification_server_cancellation_names_its_subscription) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
          "notifications/cancelled",
          sourcemeta::core::parse_json(R"JSON({ "requestId": "listen" })JSON"),
          sourcemeta::core::JSON{"listen"}),
      sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/cancelled",
    "params": {
      "requestId": "listen",
      "_meta": { "io.modelcontextprotocol/subscriptionId": "listen" }
    }
  })JSON"));
}

TEST(make_notification_server_cancellation_rejects_other_subscription) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
          "notifications/cancelled",
          sourcemeta::core::parse_json(R"JSON({ "requestId": 1 })JSON"),
          sourcemeta::core::JSON{2}),
      "Servers may only cancel the originating listen request");
}

TEST(make_notification_server_cancellation_rejects_missing_subscription) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
          "notifications/cancelled",
          sourcemeta::core::parse_json(R"JSON({ "requestId": 1 })JSON"),
          std::nullopt),
      "Servers may only cancel the originating listen request");
}

// Only clients announce that their roots changed, and the notification is gone
// from 2026-07-28 altogether
// https://modelcontextprotocol.io/specification/2026-07-28/deprecated
TEST(make_notification_roots_list_changed_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, false,
                "notifications/roots/list_changed",
                sourcemeta::core::parse_json(R"JSON({})JSON"), std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/roots/list_changed",
    "params": {}
  })JSON"));
}

TEST(make_notification_roots_list_changed_rejects_2026_07_28) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         false, "notifications/roots/list_changed",
                         sourcemeta::core::parse_json(R"JSON({})JSON"),
                         std::nullopt),
                     "Notification has an invalid revision or direction");
}

TEST(make_notification_roots_list_changed_rejects_server_direction) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         true, "notifications/roots/list_changed",
                         sourcemeta::core::parse_json(R"JSON({})JSON"),
                         std::nullopt),
                     "Notification has an invalid revision or direction");
}

// The initialization handshake is gone in the stateless revision
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#statelessness
TEST(make_notification_initialized_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, false,
                "notifications/initialized",
                sourcemeta::core::parse_json(R"JSON({})JSON"), std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/initialized",
    "params": {}
  })JSON"));
}

TEST(make_notification_initialized_rejects_2026_07_28) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         false, "notifications/initialized",
                         sourcemeta::core::parse_json(R"JSON({})JSON"),
                         std::nullopt),
                     "Notification has an invalid revision or direction");
}

TEST(make_notification_rejects_non_object_parameters) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         false, "notifications/cancelled",
                         sourcemeta::core::parse_json(R"JSON([])JSON"),
                         std::nullopt),
                     "Invalid notification parameters");
}

TEST(make_notification_rejects_non_object_metadata) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         false, "notifications/cancelled",
                         sourcemeta::core::parse_json(
                             R"JSON({ "requestId": 1, "_meta": [] })JSON"),
                         std::nullopt),
                     "Invalid notification parameters");
}

// Bytes no message can hold leave a member out where the notification reports
// that member only when there is something to report, which metadata named as
// an object is not, so a value of another type carrying them is read by the
// check that names the type
TEST(make_notification_rejects_metadata_of_bytes_no_message_holds) {
  auto parameters{
      sourcemeta::core::parse_json(R"JSON({ "requestId": 1 })JSON")};
  parameters.assign("_meta", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         false, "notifications/cancelled",
                         std::move(parameters), std::nullopt),
                     "Invalid notification parameters");
}

TEST(make_notification_rejects_malformed_metadata_key_on_2026_07_28) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         false, "notifications/cancelled",
                         sourcemeta::core::parse_json(
                             R"JSON({
                               "requestId": 1,
                               "_meta": { "invalid key": 1 }
                             })JSON"),
                         std::nullopt),
                     "Invalid notification metadata");
}

TEST(make_notification_rejects_empty_metadata_key_on_2026_07_28) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         false, "notifications/cancelled",
                         sourcemeta::core::parse_json(
                             R"JSON({
                               "requestId": 1,
                               "_meta": { "": 1 }
                             })JSON"),
                         std::nullopt),
                     "Invalid notification metadata");
}

TEST(make_notification_rejects_subscription_identifier_on_2025_11_25) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         true, "notifications/tools/list_changed",
                         sourcemeta::core::parse_json(R"JSON({})JSON"),
                         sourcemeta::core::JSON{1}),
                     "Invalid subscription notification context");
}

TEST(make_notification_rejects_subscription_identifier_from_client) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, false,
          "notifications/cancelled",
          sourcemeta::core::parse_json(R"JSON({ "requestId": 1 })JSON"),
          sourcemeta::core::JSON{1}),
      "Invalid subscription notification context");
}

TEST(make_notification_rejects_unreadable_subscription_identifier) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.tools_list_changed = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         true, "notifications/tools/list_changed",
                         sourcemeta::core::parse_json(R"JSON({})JSON"),
                         sourcemeta::core::JSON{nullptr}, &acknowledged),
                     "Invalid subscription notification context");
}

TEST(make_notification_tools_list_changed_on_an_acknowledged_subscription) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.tools_list_changed = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
                "notifications/tools/list_changed",
                sourcemeta::core::parse_json(R"JSON({})JSON"),
                sourcemeta::core::JSON{5}, &acknowledged),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/tools/list_changed",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 5 }
    }
  })JSON"));
}

TEST(make_notification_prompts_list_changed_on_an_acknowledged_subscription) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.prompts_list_changed = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
                "notifications/prompts/list_changed",
                sourcemeta::core::parse_json(R"JSON({})JSON"),
                sourcemeta::core::JSON{5}, &acknowledged),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/prompts/list_changed",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 5 }
    }
  })JSON"));
}

TEST(make_notification_resources_list_changed_on_an_acknowledged_subscription) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.resources_list_changed = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
                "notifications/resources/list_changed",
                sourcemeta::core::parse_json(R"JSON({})JSON"),
                sourcemeta::core::JSON{5}, &acknowledged),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/resources/list_changed",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 5 }
    }
  })JSON"));
}

TEST(make_notification_resources_updated_on_an_acknowledged_uri) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.resource_subscriptions =
      std::vector<sourcemeta::core::JSON::StringView>{"file:///a"};
  EXPECT_EQ(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
          "notifications/resources/updated",
          sourcemeta::core::parse_json(R"JSON({ "uri": "file:///a" })JSON"),
          sourcemeta::core::JSON{5}, &acknowledged),
      sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/resources/updated",
    "params": {
      "uri": "file:///a",
      "_meta": { "io.modelcontextprotocol/subscriptionId": 5 }
    }
  })JSON"));
}

// The server must not send notification types the client has not explicitly
// requested
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/subscriptions
TEST(make_notification_rejects_unacknowledged_tools_list_changed) {
  const sourcemeta::core::MCPSubscriptionFilter acknowledged;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         true, "notifications/tools/list_changed",
                         sourcemeta::core::parse_json(R"JSON({})JSON"),
                         sourcemeta::core::JSON{5}, &acknowledged),
                     "Notification was not acknowledged");
}

TEST(make_notification_rejects_unacknowledged_resource_uri) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.resource_subscriptions =
      std::vector<sourcemeta::core::JSON::StringView>{"file:///b"};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
          "notifications/resources/updated",
          sourcemeta::core::parse_json(R"JSON({ "uri": "file:///a" })JSON"),
          sourcemeta::core::JSON{5}, &acknowledged),
      "Notification was not acknowledged");
}

TEST(make_notification_list_changed_requires_a_subscription) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.tools_list_changed = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         true, "notifications/tools/list_changed",
                         sourcemeta::core::parse_json(R"JSON({})JSON"),
                         std::nullopt, &acknowledged),
                     "Updates require an acknowledged subscription");
}

TEST(make_notification_list_changed_requires_an_acknowledged_filter) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         true, "notifications/tools/list_changed",
                         sourcemeta::core::parse_json(R"JSON({})JSON"),
                         sourcemeta::core::JSON{5}),
                     "Updates require an acknowledged subscription");
}

TEST(make_notification_resources_updated_requires_a_uri) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.resource_subscriptions =
      std::vector<sourcemeta::core::JSON::StringView>{"file:///a"};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         true, "notifications/resources/updated",
                         sourcemeta::core::parse_json(R"JSON({})JSON"),
                         sourcemeta::core::JSON{5}, &acknowledged),
                     "Resource update requires a URI");
}

TEST(make_notification_resources_updated_rejects_non_string_uri) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.resource_subscriptions =
      std::vector<sourcemeta::core::JSON::StringView>{"file:///a"};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
          "notifications/resources/updated",
          sourcemeta::core::parse_json(R"JSON({ "uri": 1 })JSON"),
          sourcemeta::core::JSON{5}, &acknowledged),
      "Resource update requires a URI");
}

// Lists changed freely on legacy connections, where a client subscribed by
// capability rather than per request
// https://modelcontextprotocol.io/specification/2025-11-25/server/tools#list-changed-notification
TEST(make_notification_tools_list_changed_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
                "notifications/tools/list_changed",
                sourcemeta::core::parse_json(R"JSON({})JSON"), std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/tools/list_changed",
    "params": {}
  })JSON"));
}

TEST(make_notification_resources_updated_2025_11_25) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
          "notifications/resources/updated",
          sourcemeta::core::parse_json(R"JSON({ "uri": "file:///a" })JSON"),
          std::nullopt),
      sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/resources/updated",
    "params": { "uri": "file:///a" }
  })JSON"));
}

TEST(make_notification_elicitation_complete_2025_11_25) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
          "notifications/elicitation/complete",
          sourcemeta::core::parse_json(R"JSON({ "elicitationId": "e1" })JSON"),
          std::nullopt),
      sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/elicitation/complete",
    "params": { "elicitationId": "e1" }
  })JSON"));
}

TEST(make_notification_elicitation_complete_requires_an_identifier) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         true, "notifications/elicitation/complete",
                         sourcemeta::core::parse_json(R"JSON({})JSON"),
                         std::nullopt),
                     "Elicitation completion requires an ID");
}

TEST(make_notification_elicitation_complete_rejects_2025_06_18) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2025_06_18, true,
          "notifications/elicitation/complete",
          sourcemeta::core::parse_json(R"JSON({ "elicitationId": "e1" })JSON"),
          std::nullopt),
      "Notification has an invalid revision or direction");
}

// The acknowledgment has its own builder because the filter it carries is the
// negotiated subset rather than caller-supplied parameters
TEST(make_notification_rejects_acknowledgment_method) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         true, "notifications/subscriptions/acknowledged",
                         sourcemeta::core::parse_json(R"JSON({})JSON"),
                         std::nullopt),
                     "Use the specialized builder for this notification");
}

TEST(make_notification_rejects_task_status_method) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         true, "notifications/tasks/status",
                         sourcemeta::core::parse_json(R"JSON({})JSON"),
                         std::nullopt),
                     "Use the specialized builder for this notification");
}

TEST(make_notification_rejects_unknown_method) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         true, "notifications/unknown",
                         sourcemeta::core::parse_json(R"JSON({})JSON"),
                         std::nullopt),
                     "Notification has an invalid revision or direction");
}

// Progress is scoped to the request that opted in with a progress token
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/progress
TEST(make_notification_progress_2026_07_28) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {},
      "progressToken": 7
    }
  })JSON")};
  const auto context{
      sourcemeta::core::mcp_validate_request_parameters(parameters)};
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
                "notifications/progress", sourcemeta::core::parse_json(R"JSON({
    "progressToken": 7,
    "progress": 1,
    "total": 2,
    "message": "working"
  })JSON"),
                std::nullopt, nullptr, &context.second.value()),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/progress",
    "params": {
      "progressToken": 7,
      "progress": 1,
      "total": 2,
      "message": "working"
    }
  })JSON"));
}

TEST(make_notification_progress_without_total_and_message) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {},
      "progressToken": "token"
    }
  })JSON")};
  const auto context{
      sourcemeta::core::mcp_validate_request_parameters(parameters)};
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
                "notifications/progress",
                sourcemeta::core::parse_json(
                    R"JSON({
                      "progressToken": "token",
                      "progress": 0.5
                    })JSON"),
                std::nullopt, nullptr, &context.second.value()),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/progress",
    "params": { "progressToken": "token", "progress": 0.5 }
  })JSON"));
}

// Progress has carried "An optional message describing the current progress"
// since well before the revisions that mirror their metadata, so a readable
// description reaches the peer on those earlier revisions too rather than
// being dropped as though the member arrived later than it did
// https://modelcontextprotocol.io/specification/2025-03-26/basic/utilities/progress
TEST(make_notification_progress_keeps_a_message_on_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, false,
                "notifications/progress",
                sourcemeta::core::parse_json(
                    R"JSON({
                      "progressToken": "token",
                      "progress": 0.5,
                      "message": "working"
                    })JSON"),
                std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/progress",
    "params": {
      "progressToken": "token",
      "progress": 0.5,
      "message": "working"
    }
  })JSON"));
}

// The revision after it says the same of the same member
// https://modelcontextprotocol.io/specification/2025-06-18/schema#progressnotification
TEST(make_notification_progress_keeps_a_message_on_2025_06_18) {
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_06_18, false,
                "notifications/progress",
                sourcemeta::core::parse_json(
                    R"JSON({
                      "progressToken": "token",
                      "progress": 0.5,
                      "message": "working"
                    })JSON"),
                std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/progress",
    "params": {
      "progressToken": "token",
      "progress": 0.5,
      "message": "working"
    }
  })JSON"));
}

TEST(make_notification_progress_requires_the_request_context_on_2026_07_28) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
          "notifications/progress",
          sourcemeta::core::parse_json(
              R"JSON({ "progressToken": 0, "progress": 1 })JSON"),
          std::nullopt),
      "Progress must echo the current request's token");
}

TEST(make_notification_progress_rejects_a_foreign_token_on_2026_07_28) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {},
      "progressToken": 7
    }
  })JSON")};
  const auto context{
      sourcemeta::core::mcp_validate_request_parameters(parameters)};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
          "notifications/progress",
          sourcemeta::core::parse_json(
              R"JSON({ "progressToken": 8, "progress": 1 })JSON"),
          std::nullopt, nullptr, &context.second.value()),
      "Progress must echo the current request's token");
}

// The transport states the same scope for progress that the logging page
// states for a log message, and names both together: "Request-scoped
// notifications like notifications/progress and notifications/message are
// not delivered on the listen stream, they flow only on the response stream
// of the request they relate to"
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/streamable-http#receiving-messages
TEST(make_notification_progress_rejects_a_subscription_argument) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {},
      "progressToken": 7
    }
  })JSON")};
  const auto context{
      sourcemeta::core::mcp_validate_request_parameters(parameters)};
  const sourcemeta::core::JSON subscription{3};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
          "notifications/progress",
          sourcemeta::core::parse_json(
              R"JSON({ "progressToken": 7, "progress": 1 })JSON"),
          subscription, nullptr, &context.second.value()),
      "Progress cannot be sent on a subscription stream");
}

TEST(make_notification_progress_rejects_a_subscription_in_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {},
      "progressToken": 7
    }
  })JSON")};
  const auto context{
      sourcemeta::core::mcp_validate_request_parameters(parameters)};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         true, "notifications/progress",
                         sourcemeta::core::parse_json(R"JSON({
    "progressToken": 7,
    "progress": 1,
    "_meta": { "io.modelcontextprotocol/subscriptionId": 3 }
  })JSON"),
                         std::nullopt, nullptr, &context.second.value()),
                     "Progress cannot be sent on a subscription stream");
}

TEST(make_notification_progress_rejects_a_request_that_did_not_opt_in) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    }
  })JSON")};
  const auto context{
      sourcemeta::core::mcp_validate_request_parameters(parameters)};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
          "notifications/progress",
          sourcemeta::core::parse_json(
              R"JSON({ "progressToken": 7, "progress": 1 })JSON"),
          std::nullopt, nullptr, &context.second.value()),
      "Progress must echo the current request's token");
}

TEST(make_notification_progress_2025_11_25) {
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
                "notifications/progress",
                sourcemeta::core::parse_json(
                    R"JSON({ "progressToken": 0, "progress": 1 })JSON"),
                std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/progress",
    "params": { "progressToken": 0, "progress": 1 }
  })JSON"));
}

TEST(make_notification_progress_rejects_an_unreadable_token) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
          "notifications/progress",
          sourcemeta::core::parse_json(
              R"JSON({ "progressToken": false, "progress": 1 })JSON"),
          std::nullopt),
      "Invalid progress notification");
}

TEST(make_notification_progress_rejects_a_missing_progress_value) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
          "notifications/progress",
          sourcemeta::core::parse_json(R"JSON({ "progressToken": 0 })JSON"),
          std::nullopt),
      "Invalid progress notification");
}

TEST(make_notification_progress_rejects_a_non_numeric_progress_value) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
          "notifications/progress",
          sourcemeta::core::parse_json(
              R"JSON({ "progressToken": 0, "progress": "1" })JSON"),
          std::nullopt),
      "Invalid progress notification");
}

TEST(make_notification_progress_rejects_a_non_numeric_total) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         true, "notifications/progress",
                         sourcemeta::core::parse_json(
                             R"JSON({
                               "progressToken": 0,
                               "progress": 1,
                               "total": "2"
                             })JSON"),
                         std::nullopt),
                     "Invalid progress notification");
}

// "The progress and the total values MAY be floating point" names both as
// numbers, so a total holding bytes no message can hold is a value of another
// type rather than a description the notification leaves out, and it reaches
// the check that names the type
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/progress
TEST(make_notification_progress_rejects_a_total_of_bytes_no_message_holds) {
  auto parameters{sourcemeta::core::parse_json(
      R"JSON({ "progressToken": 0, "progress": 1 })JSON")};
  parameters.assign("total", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         true, "notifications/progress", std::move(parameters),
                         std::nullopt),
                     "Invalid progress notification");
}

TEST(make_notification_progress_rejects_a_non_string_message) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         true, "notifications/progress",
                         sourcemeta::core::parse_json(
                             R"JSON({
                               "progressToken": 0,
                               "progress": 1,
                               "message": 2
                             })JSON"),
                         std::nullopt),
                     "Invalid progress notification");
}

TEST(make_notification_progress_rejects_a_message_list_that_is_not_text) {
  auto message{sourcemeta::core::JSON::make_array()};
  message.push_back(sourcemeta::core::JSON{"a\xFF"});
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "progressToken": 0,
    "progress": 1
  })JSON")};
  parameters.assign("message", std::move(message));
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         true, "notifications/progress", std::move(parameters),
                         std::nullopt),
                     "Invalid progress notification");
}

TEST(make_notification_message_2025_11_25) {
  EXPECT_EQ(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
          "notifications/message",
          sourcemeta::core::parse_json(
              R"JSON({ "level": "info", "data": { "message": "ok" } })JSON"),
          std::nullopt),
      sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/message",
    "params": { "level": "info", "data": { "message": "ok" } }
  })JSON"));
}

TEST(make_notification_message_with_a_logger_name) {
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
                "notifications/message",
                sourcemeta::core::parse_json(
                    R"JSON({
                      "level": "info",
                      "logger": "db",
                      "data": null
                    })JSON"),
                std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/message",
    "params": { "level": "info", "logger": "db", "data": null }
  })JSON"));
}

TEST(make_notification_message_rejects_an_unknown_level) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         true, "notifications/message",
                         sourcemeta::core::parse_json(
                             R"JSON({
                               "level": "invalid",
                               "data": null
                             })JSON"),
                         std::nullopt),
                     "Invalid logging notification");
}

TEST(make_notification_message_rejects_missing_data) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
          "notifications/message",
          sourcemeta::core::parse_json(R"JSON({ "level": "info" })JSON"),
          std::nullopt),
      "Invalid logging notification");
}

TEST(make_notification_message_rejects_a_non_string_logger) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
          "notifications/message",
          sourcemeta::core::parse_json(
              R"JSON({ "level": "info", "logger": 1, "data": null })JSON"),
          std::nullopt),
      "Invalid logging notification");
}

TEST(make_notification_message_rejects_a_logger_list_that_is_not_text) {
  auto logger{sourcemeta::core::JSON::make_array()};
  logger.push_back(sourcemeta::core::JSON{"a\xFF"});
  auto parameters{sourcemeta::core::parse_json(
      R"JSON({ "level": "info", "data": null })JSON")};
  parameters.assign("logger", std::move(logger));
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         true, "notifications/message", std::move(parameters),
                         std::nullopt),
                     "Invalid logging notification");
}

// Logging in 2026-07-28 is opted into per request through the log level in
// `_meta`, since there is no session to carry a level
// https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/logging
TEST(make_notification_message_requires_the_request_context_on_2026_07_28) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         true, "notifications/message",
                         sourcemeta::core::parse_json(
                             R"JSON({
                               "level": "info",
                               "data": "hello"
                             })JSON"),
                         std::nullopt),
                     "Logging requires an explicit per-request opt-in");
}

TEST(make_notification_message_requires_a_requested_level_on_2026_07_28) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    }
  })JSON")};
  const auto context{
      sourcemeta::core::mcp_validate_request_parameters(parameters)};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         true, "notifications/message",
                         sourcemeta::core::parse_json(
                             R"JSON({
                               "level": "info",
                               "data": "hello"
                             })JSON"),
                         std::nullopt, nullptr, &context.second.value()),
                     "Logging requires an explicit per-request opt-in");
}

TEST(make_notification_message_cannot_use_a_subscription_stream) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {},
      "io.modelcontextprotocol/logLevel": "info"
    }
  })JSON")};
  const auto context{
      sourcemeta::core::mcp_validate_request_parameters(parameters)};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         true, "notifications/message",
                         sourcemeta::core::parse_json(
                             R"JSON({
                               "level": "info",
                               "data": "hello"
                             })JSON"),
                         sourcemeta::core::JSON{1}, nullptr,
                         &context.second.value()),
                     "Logging cannot be sent on a subscription stream");
}

// A client that was given no state token must not include one on the retry
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr#client-requirements-basic-workflow
TEST(validate_continuation_requires_an_absent_state_when_none_was_issued) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "form": { "action": "decline" } }
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_an_unsolicited_state_token) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "invented",
    "inputResponses": { "form": { "action": "decline" } }
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_requires_a_present_empty_state_for_an_empty_echo) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": ""
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      ""));
}

// A tool result block names the call it answers and carries the content that
// answers it, so a block missing either names no result
// https://modelcontextprotocol.io/specification/2026-07-28/client/sampling
TEST(validate_continuation_rejects_a_tool_result_without_content) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "s1": {
      "role": "assistant",
      "model": "a-model",
      "content": { "type": "tool_result", "toolUseId": "t1" }
    } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s1": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_a_tool_result_holding_a_bad_block) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "s1": {
      "role": "assistant",
      "model": "a-model",
      "content": {
        "type": "tool_result",
        "toolUseId": "t1",
        "content": [ { "type": "text" } ]
      }
    } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s1": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// The prior request a response answers is an object naming the method it was
// sent for, so an entry that is anything else describes no request to match
// the response against
TEST(validate_continuation_rejects_a_prior_request_that_is_not_an_object) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "s1": { "action": "decline" } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({ "s1": 42 })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// A listing of roots is an array of them, so a response that carries no such
// listing answers nothing that was asked
TEST(validate_continuation_rejects_a_roots_response_without_roots) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "r": {} }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "r": { "method": "roots/list" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// What a form comes back with is a flat answer per field, so a field answered
// with a structure is not an answer the form asked for
TEST(validate_continuation_rejects_a_structured_elicitation_answer) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "form": { "action": "accept", "content": { "x": { "y": 1 } } }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "form": {
      "method": "elicitation/create",
      "params": { "mode": "form", "message": "ask" }
    }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// What a form asks for is the caller's to name, so an answer to one is read as
// the value it arrives as and asked only for a shape the answer may take
// https://modelcontextprotocol.io/specification/2026-07-28/client/elicitation
TEST(validate_continuation_keeps_a_form_value_whose_bytes_are_not_text) {
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "form": { "action": "accept", "content": {} }
    }
  })JSON")};
  parameters.at("inputResponses")
      .at("form")
      .at("content")
      .assign("value", sourcemeta::core::JSON{"a\xFF"});
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "form": {
      "method": "elicitation/create",
      "params": { "mode": "form", "message": "ask" }
    }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// A form answer may name several choices at once, and each of them is the
// caller's own value read as it arrives
// https://modelcontextprotocol.io/specification/2026-07-28/client/elicitation
TEST(validate_continuation_keeps_a_form_choice_whose_bytes_are_not_text) {
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "form": { "action": "accept", "content": {} }
    }
  })JSON")};
  auto choices{sourcemeta::core::JSON::make_array()};
  choices.push_back(sourcemeta::core::JSON{"a\xFF"});
  parameters.at("inputResponses")
      .at("form")
      .at("content")
      .assign("choices", std::move(choices));
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "form": {
      "method": "elicitation/create",
      "params": { "mode": "form", "message": "ask" }
    }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior));
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// Only the three operations that may ask for input have an answer to read, so
// anything else has no answer to be held against
TEST(validate_continuation_rejects_a_response_to_an_unknown_request) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "r": {} }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "r": { "method": "tools/list" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// What a tool handed back may point at a resource, and a link arriving from
// the client is read as the text it is rather than being resolved here
TEST(validate_continuation_accepts_a_received_resource_link) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "tool_result",
          "toolUseId": "t",
          "content": [
            {
              "type": "resource_link",
              "uri": "file:///a",
              "name": "a",
              "mimeType": "text/plain"
            }
          ]
        }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// Contents carry what they hold in either of two members and a message carries
// whichever of them is there, so each one a peer sent is asked on its own
// whether a message can carry it rather than one of them answering for the
// other
// https://modelcontextprotocol.io/specification/2026-07-28/schema#blobresourcecontents
TEST(validate_continuation_rejects_a_received_resource_text_that_is_not_text) {
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "tool_result",
          "toolUseId": "t",
          "content": [
            {
              "type": "resource",
              "resource": {
                "uri": "file:///a",
                "mimeType": "text/plain",
                "text": "Hello",
                "blob": "blob"
              }
            }
          ]
        }
      }
    }
  })JSON")};
  parameters.at("inputResponses")
      .at("s")
      .at("content")
      .at("content")
      .at(0)
      .at("resource")
      .assign("text", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_a_received_resource_blob_that_is_not_text) {
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "tool_result",
          "toolUseId": "t",
          "content": [
            {
              "type": "resource",
              "resource": {
                "uri": "file:///a",
                "mimeType": "text/plain",
                "text": "Hello",
                "blob": "blob"
              }
            }
          ]
        }
      }
    }
  })JSON")};
  parameters.at("inputResponses")
      .at("s")
      .at("content")
      .at("content")
      .at(0)
      .at("resource")
      .assign("blob", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// A blob this module writes carries the encoding the revision names for it,
// while one arriving from a peer is read as the text it is, so contents a
// client sent are taken with both members as they stand
// https://modelcontextprotocol.io/specification/2026-07-28/schema#blobresourcecontents
TEST(
    validate_continuation_accepts_a_received_resource_blob_that_is_not_base64) {
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "tool_result",
          "toolUseId": "t",
          "content": [
            {
              "type": "resource",
              "resource": {
                "uri": "file:///a",
                "mimeType": "text/plain",
                "text": "Hello",
                "blob": "not base64 at all"
              }
            }
          ]
        }
      }
    }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_version_2025_03_26) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2025_03_26, input, prior,
      "state"));
}

TEST(validate_continuation_version_2025_06_18) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2025_06_18, input, prior,
      "state"));
}

TEST(validate_continuation_version_2025_11_25) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, input, prior,
      "state"));
}

TEST(validate_continuation_version_2026_07_28) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "state"));
}

TEST(validate_continuation_echo_empty_with_empty) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": ""
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior, ""));
}

TEST(validate_continuation_echo_empty_with_plain) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior, ""));
}

TEST(validate_continuation_echo_empty_with_uppercase) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "STATE"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior, ""));
}

TEST(validate_continuation_echo_empty_with_padded) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": " state "
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior, ""));
}

TEST(validate_continuation_echo_empty_with_unicode) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "état"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior, ""));
}

TEST(validate_continuation_echo_plain_with_empty) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": ""
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "state"));
}

TEST(validate_continuation_echo_plain_with_plain) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "state"));
}

TEST(validate_continuation_echo_plain_with_uppercase) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "STATE"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "state"));
}

TEST(validate_continuation_echo_plain_with_padded) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": " state "
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "state"));
}

TEST(validate_continuation_echo_plain_with_unicode) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "état"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "state"));
}

TEST(validate_continuation_echo_uppercase_with_empty) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": ""
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "STATE"));
}

TEST(validate_continuation_echo_uppercase_with_plain) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "STATE"));
}

TEST(validate_continuation_echo_uppercase_with_uppercase) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "STATE"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "STATE"));
}

TEST(validate_continuation_echo_uppercase_with_padded) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": " state "
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "STATE"));
}

TEST(validate_continuation_echo_uppercase_with_unicode) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "état"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "STATE"));
}

TEST(validate_continuation_echo_padded_with_empty) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": ""
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      " state "));
}

TEST(validate_continuation_echo_padded_with_plain) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      " state "));
}

TEST(validate_continuation_echo_padded_with_uppercase) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "STATE"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      " state "));
}

TEST(validate_continuation_echo_padded_with_padded) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": " state "
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      " state "));
}

TEST(validate_continuation_echo_padded_with_unicode) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "état"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      " state "));
}

TEST(validate_continuation_echo_unicode_with_empty) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": ""
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "état"));
}

TEST(validate_continuation_echo_unicode_with_plain) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "état"));
}

TEST(validate_continuation_echo_unicode_with_uppercase) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "STATE"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "état"));
}

TEST(validate_continuation_echo_unicode_with_padded) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": " state "
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "état"));
}

TEST(validate_continuation_echo_unicode_with_unicode) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "état"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "état"));
}

TEST(validate_continuation_rejects_unsolicited_empty_state) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": ""
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_unsolicited_plain_state) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_unsolicited_uppercase_state) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "STATE"
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      std::nullopt));
}

TEST(validate_continuation_root_https) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "r": {
        "roots": [
          {
            "uri": "https://example.com"
          }
        ]
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "roots/list"
    }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "state"));
}

TEST(validate_continuation_root_relative) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "r": {
        "roots": [
          {
            "uri": "relative/path"
          }
        ]
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "roots/list"
    }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "state"));
}

TEST(validate_continuation_root_uppercase_scheme) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "r": {
        "roots": [
          {
            "uri": "FILE:///tmp"
          }
        ]
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "roots/list"
    }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "state"));
}

TEST(validate_continuation_root_file_path) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "r": {
        "roots": [
          {
            "uri": "file:///tmp"
          }
        ]
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "roots/list"
    }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "state"));
}

// Characterizes current receive policy, not URI validity. Stricter parsing
// requires maintainer agreement; the receiver currently checks file:// only.
TEST(validate_continuation_root_space_in_authority) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "r": {
        "roots": [
          {
            "uri": "file://bad space"
          }
        ]
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "roots/list"
    }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "state"));
}

// Characterizes current receive policy, not URI validity. Stricter parsing
// requires maintainer agreement; the receiver currently checks file:// only.
TEST(validate_continuation_root_empty_file_authority) {
  const auto input{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "state",
    "inputResponses": {
      "r": {
        "roots": [
          {
            "uri": "file://"
          }
        ]
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "r": {
      "method": "roots/list"
    }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, input, prior,
      "state"));
}

// Validation has no replay memory; consuming state belongs to the application.
TEST(validate_continuation_does_not_consume_expected_state) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "opaque-token",
    "inputResponses": {
      "roots": { "roots": [{ "uri": "file:///reports" }] }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "roots": { "method": "roots/list" }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      "opaque-token"));
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      "opaque-token"));
}

TEST(validate_continuation_matching_state_does_not_bypass_response_validation) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "requestState": "opaque-token",
    "inputResponses": {
      "roots": { "roots": "invalid" }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "roots": { "method": "roots/list" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      "opaque-token"));
}

// The level names the threshold the entry is weighed against, so an entry that
// names none, or names one that is not a string, carries no level at all
TEST(make_notification_message_rejects_a_missing_level) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
          "notifications/message",
          sourcemeta::core::parse_json(R"JSON({ "data": "hello" })JSON"),
          std::nullopt),
      "Invalid logging notification");
}

TEST(make_notification_message_rejects_a_non_string_level) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         true, "notifications/message",
                         sourcemeta::core::parse_json(
                             R"JSON({ "level": 1, "data": "hello" })JSON"),
                         std::nullopt),
                     "Invalid logging notification");
}

// A per-request opt-in belongs to the revision the request was made under, so
// a context carried over from another revision does not stand in for one
TEST(make_notification_message_rejects_a_context_from_another_revision) {
  const auto capabilities{sourcemeta::core::JSON::make_object()};
  const auto meta{sourcemeta::core::JSON::make_object()};
  const sourcemeta::core::MCPRequestMeta context{
      .protocol_version = sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
      .client_capabilities = capabilities,
      .client_info = std::nullopt,
      .log_level = "info",
      .meta_object = meta};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         true, "notifications/message",
                         sourcemeta::core::parse_json(
                             R"JSON({ "level": "info", "data": "hello" })JSON"),
                         std::nullopt, nullptr, &context),
                     "Logging requires an explicit per-request opt-in");
}

TEST(make_notification_progress_rejects_a_context_from_another_revision) {
  const auto capabilities{sourcemeta::core::JSON::make_object()};
  const auto meta{sourcemeta::core::JSON::make_object()};
  const sourcemeta::core::JSON token{7};
  const sourcemeta::core::MCPRequestMeta context{
      .protocol_version = sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
      .client_capabilities = capabilities,
      .client_info = std::nullopt,
      .log_level = std::nullopt,
      .meta_object = meta,
      .progress_token = &token};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
          "notifications/progress",
          sourcemeta::core::parse_json(
              R"JSON({ "progressToken": 7, "progress": 1 })JSON"),
          std::nullopt, nullptr, &context),
      "Progress must echo the current request's token");
}

// A progress notification that names no token echoes nothing, so it cannot
// stand for the token the request opted in with
TEST(make_notification_progress_rejects_an_absent_token_on_2026_07_28) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {},
      "progressToken": 7
    }
  })JSON")};
  const auto context{
      sourcemeta::core::mcp_validate_request_parameters(parameters)};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
          "notifications/progress",
          sourcemeta::core::parse_json(R"JSON({ "progress": 1 })JSON"),
          std::nullopt, nullptr, &context.second.value()),
      "Progress must echo the current request's token");
}

TEST(make_notification_progress_rejects_an_absent_token_on_2025_11_25) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
          "notifications/progress",
          sourcemeta::core::parse_json(R"JSON({ "progress": 1 })JSON"),
          std::nullopt),
      "Invalid progress notification");
}

// An elicitation completion names the elicitation it finishes, so an
// identifier that is not a string names none
TEST(make_notification_elicitation_complete_rejects_a_non_string_id) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
          "notifications/elicitation/complete",
          sourcemeta::core::parse_json(R"JSON({ "elicitationId": 1 })JSON"),
          std::nullopt),
      "Elicitation completion requires an ID");
}

// A resource update is acknowledged by naming the resource, so an
// acknowledgement that requested no subscription at all acknowledges none
TEST(make_notification_rejects_an_update_with_no_subscriptions_requested) {
  const sourcemeta::core::MCPSubscriptionFilter acknowledged;
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
          "notifications/resources/updated",
          sourcemeta::core::parse_json(R"JSON({ "uri": "file:///a" })JSON"),
          sourcemeta::core::JSON{5}, &acknowledged),
      "Notification was not acknowledged");
}

// RFC 9110 aside, the progress specification bounds neither value: "The
// progress and the total values MAY be floating point". A number too wide for
// a binary64 is still a number the notification may carry
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/progress
TEST(make_notification_progress_accepts_a_number_wider_than_binary64) {
  auto parameters{sourcemeta::core::JSON::make_object()};
  parameters.assign("progressToken", sourcemeta::core::JSON{0});
  parameters.assign("progress", sourcemeta::core::parse_json("1e400"));
  parameters.assign("total", sourcemeta::core::parse_json("1e400"));
  const auto notification{sourcemeta::core::mcp_make_notification(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
      "notifications/progress", std::move(parameters), std::nullopt)};
  EXPECT_EQ(notification.at("method"),
            sourcemeta::core::JSON{"notifications/progress"});
  EXPECT_EQ(notification.at("params").at("progress"),
            sourcemeta::core::parse_json("1e400"));
  EXPECT_EQ(notification.at("params").at("total"),
            sourcemeta::core::parse_json("1e400"));
}

// Caller-supplied metadata may already be there, in which case the
// subscription is named within it rather than alongside a second one
TEST(make_notification_names_the_subscription_inside_existing_metadata) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.tools_list_changed = true;
  const auto notification{sourcemeta::core::mcp_make_notification(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
      "notifications/tools/list_changed",
      sourcemeta::core::parse_json(R"JSON({ "_meta": { "a": 1 } })JSON"),
      sourcemeta::core::JSON{5}, &acknowledged)};
  EXPECT_EQ(notification, sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/tools/list_changed",
    "params": {
      "_meta": {
        "a": 1,
        "io.modelcontextprotocol/subscriptionId": 5
      }
    }
  })JSON"));
}

// The prior requests are read as a map of identifiers, so anything else names
// no request to continue
TEST(validate_continuation_rejects_prior_requests_that_are_not_an_object) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "form": { "action": "decline" } }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters,
      sourcemeta::core::JSON{true}, std::nullopt));
}

TEST(validate_continuation_rejects_parameters_without_request_metadata) {
  const auto parameters{sourcemeta::core::parse_json(
      R"JSON({ "inputResponses": { "form": { "action": "decline" } } })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_input_responses_that_are_not_an_object) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": true
  })JSON")};
  const auto prior{sourcemeta::core::JSON::make_object()};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// A prior request names the operation its answer belongs to, so one that names
// none, or names it with something other than a string, cannot be answered
TEST(validate_continuation_rejects_a_prior_request_without_a_method) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "form": { "action": "decline" } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({ "form": {} })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_a_prior_request_with_a_non_string_method) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "form": { "action": "decline" } }
  })JSON")};
  const auto prior{
      sourcemeta::core::parse_json(R"JSON({ "form": { "method": 1 } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// Every input response is an object carrying the answer to one request
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/mrtr
TEST(validate_continuation_rejects_a_response_that_is_not_an_object) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "s": true }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "roots/list" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// A root names a directory by a file URI and may carry a display name
// https://modelcontextprotocol.io/specification/2026-07-28/schema#root
TEST(validate_continuation_rejects_a_root_without_a_uri) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "s": { "roots": [ {} ] } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "roots/list" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_a_root_with_a_non_string_uri) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "s": { "roots": [ { "uri": 1 } ] } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "roots/list" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_a_root_with_a_non_string_name) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": { "roots": [ { "uri": "file:///a", "name": 1 } ] }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "roots/list" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_accepts_a_named_root) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": { "roots": [ { "uri": "file:///a", "name": "a" } ] }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "roots/list" } })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// An elicitation answer names one of three actions
// https://modelcontextprotocol.io/specification/2026-07-28/schema#elicitresult
TEST(validate_continuation_rejects_an_elicitation_without_an_action) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "s": {} }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "elicitation/create" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_an_elicitation_with_a_non_string_action) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "s": { "action": 1 } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "elicitation/create" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_accepts_a_cancelled_elicitation) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "s": { "action": "cancel" } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "elicitation/create" } })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// Content answers a form, so a request that asked for anything else
// is not answered with one
TEST(validate_continuation_rejects_content_answering_a_url_elicitation) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "s": { "action": "accept", "content": {} } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({
    "s": {
      "method": "elicitation/create",
      "params": {
        "mode": "url"
      }
    }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_elicitation_content_that_is_not_an_object) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "s": { "action": "accept", "content": true } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({
    "s": {
      "method": "elicitation/create",
      "params": {
        "mode": "form"
      }
    }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// A form answer is a flat map of primitives and string lists
// https://modelcontextprotocol.io/specification/2026-07-28/schema#elicitrequestformparams
TEST(validate_continuation_rejects_an_elicitation_answer_of_an_object) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "s": { "action": "accept", "content": { "a": {} } } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({
    "s": {
      "method": "elicitation/create",
      "params": {
        "mode": "form"
      }
    }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_accepts_every_elicitation_answer_shape) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "action": "accept",
        "content": { "a": "x", "b": 1, "c": true, "d": [ "y" ] }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({
    "s": {
      "method": "elicitation/create",
      "params": {
        "mode": "form"
      }
    }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// A sampling answer names the role that produced it, the model that
// did, and carries the content it produced
// https://modelcontextprotocol.io/specification/2026-07-28/schema#createmessageresult
TEST(validate_continuation_rejects_a_sampling_response_without_a_role) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": { "model": "m", "content": { "type": "text", "text": "x" } }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_a_sampling_response_with_a_non_string_role) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": 1,
        "model": "m",
        "content": { "type": "text", "text": "x" }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_a_sampling_response_with_an_unknown_role) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "system",
        "model": "m",
        "content": { "type": "text", "text": "x" }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_accepts_a_sampling_response_from_the_user) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "user",
        "model": "m",
        "content": { "type": "text", "text": "x" }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_a_sampling_response_without_content) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "s": { "role": "assistant", "model": "m" } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// "JSON-RPC messages MUST be UTF-8 encoded" holds of what a peer sends as
// much as of what this library builds, so content arriving from one is asked
// to be text whichever direction it travelled
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(validate_continuation_rejects_received_text_that_is_not_text) {
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": { "type": "text", "text": "x" }
      }
    }
  })JSON")};
  parameters.at("inputResponses")
      .at("s")
      .at("content")
      .assign("text", sourcemeta::core::JSON{"a\xFF"});
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_a_sampling_response_without_a_model) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": { "role": "assistant", "content": { "type": "text", "text": "x" } }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_a_non_string_stop_reason) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "stopReason": 1,
        "content": { "type": "text", "text": "x" }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(
      R"JSON({ "s": { "method": "sampling/createMessage" } })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// The mode a request asked in decides whether content answers it, so a mode
// that is not even a string names no form
TEST(validate_continuation_rejects_content_for_a_non_string_mode) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": { "s": { "action": "accept", "content": {} } }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "elicitation/create", "params": { "mode": 1 } }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// A cancellation gives a reason only when there is one to give, so bytes no
// message can hold leave the notification without the member while the
// request it cancels is named as it was
TEST(make_notification_cancellation_omits_a_reason_that_is_not_text) {
  auto parameters{
      sourcemeta::core::parse_json(R"JSON({ "requestId": 0 })JSON")};
  parameters.assign("reason", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, false,
                "notifications/cancelled", std::move(parameters), std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/cancelled",
    "params": { "requestId": 0 }
  })JSON"));
}

// A reason leaving the parameters shifts what they hold, so the request a
// subscription is weighed against is the one that stayed
TEST(make_notification_server_cancellation_omits_a_reason_standing_first) {
  auto parameters{sourcemeta::core::JSON::make_object()};
  parameters.assign("reason", sourcemeta::core::JSON{"a\xFF"});
  parameters.assign("requestId", sourcemeta::core::JSON{"listen"});
  parameters.assign("_meta", sourcemeta::core::JSON::make_object());
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
                "notifications/cancelled", std::move(parameters),
                sourcemeta::core::JSON{"listen"}),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/cancelled",
    "params": {
      "requestId": "listen",
      "_meta": { "io.modelcontextprotocol/subscriptionId": "listen" }
    }
  })JSON"));
}

// What a member leaves out is a value of the type the method names for it, so
// a member of another type is still there for the check that names the type to
// turn down
// https://modelcontextprotocol.io/specification/2025-11-25/schema#cancellednotificationparams
TEST(make_notification_cancellation_rejects_a_reason_of_the_wrong_type) {
  auto reason{sourcemeta::core::JSON::make_array()};
  reason.push_back(sourcemeta::core::JSON{"shutting down"});
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "requestId": 1
  })JSON")};
  parameters.assign("reason", std::move(reason));
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         false, "notifications/cancelled",
                         std::move(parameters), std::nullopt),
                     "Invalid cancellation notification");
}

TEST(make_notification_cancellation_rejects_a_reason_list_that_is_not_text) {
  auto reason{sourcemeta::core::JSON::make_array()};
  reason.push_back(sourcemeta::core::JSON{"a\xFF"});
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "requestId": 1
  })JSON")};
  parameters.assign("reason", std::move(reason));
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         false, "notifications/cancelled",
                         std::move(parameters), std::nullopt),
                     "Invalid cancellation notification");
}

// The notification names the elicitation that finished in a member the
// server must include, so bytes no message can hold leave it nothing to
// report rather than a member to leave out
// https://modelcontextprotocol.io/specification/2025-11-25/client/elicitation
TEST(make_notification_elicitation_complete_rejects_an_id_that_is_not_text) {
  auto parameters{sourcemeta::core::JSON::make_object()};
  parameters.assign("elicitationId", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         true, "notifications/elicitation/complete",
                         std::move(parameters), std::nullopt),
                     "Elicitation completion requires an ID");
}

// Progress reports a description only when there is one to report, so bytes
// no message can hold leave the notification without the member while what it
// is there to say goes out unchanged
TEST(make_notification_progress_omits_a_message_that_is_not_text) {
  auto parameters{sourcemeta::core::parse_json(
      R"JSON({ "progressToken": 0, "progress": 1 })JSON")};
  parameters.assign("message", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
                "notifications/progress", std::move(parameters), std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/progress",
    "params": { "progressToken": 0, "progress": 1 }
  })JSON"));
}

// A description leaving the notification shifts what the parameters hold, so
// the fields the revision requires are read where they stand once it has gone
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/progress
TEST(make_notification_progress_omits_a_leading_message_that_is_not_text) {
  auto parameters{sourcemeta::core::JSON::make_object()};
  parameters.assign("message", sourcemeta::core::JSON{"a\xFF"});
  parameters.assign("progressToken", sourcemeta::core::JSON{7});
  parameters.assign("progress", sourcemeta::core::JSON{1});
  parameters.assign("total", sourcemeta::core::JSON{2});
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
                "notifications/progress", std::move(parameters), std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/progress",
    "params": { "progressToken": 7, "progress": 1, "total": 2 }
  })JSON"));
}

TEST(make_notification_progress_omits_a_leading_message_without_a_total) {
  auto parameters{sourcemeta::core::JSON::make_object()};
  parameters.assign("message", sourcemeta::core::JSON{"a\xFF"});
  parameters.assign("progressToken", sourcemeta::core::JSON{7});
  parameters.assign("progress", sourcemeta::core::JSON{1});
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
                "notifications/progress", std::move(parameters), std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/progress",
    "params": { "progressToken": 7, "progress": 1 }
  })JSON"));
}

// A log message names its logger only when it has one to name, so bytes no
// message can hold leave the notification without the member while the data
// it carries goes out unchanged
TEST(make_notification_message_omits_a_logger_that_is_not_text) {
  auto parameters{sourcemeta::core::parse_json(
      R"JSON({ "level": "info", "data": null })JSON")};
  parameters.assign("logger", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
                "notifications/message", std::move(parameters), std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/message",
    "params": { "level": "info", "data": null }
  })JSON"));
}

// What a log record carries is the caller's to shape, so the same bytes that
// leave the logger name out stay as they are in the record itself
TEST(make_notification_message_keeps_data_a_logger_could_not_carry) {
  auto parameters{
      sourcemeta::core::parse_json(R"JSON({ "level": "info" })JSON")};
  parameters.assign("logger", sourcemeta::core::JSON{"a\xFF"});
  parameters.assign("data", sourcemeta::core::JSON{"a\xFF"});
  const auto notification{sourcemeta::core::mcp_make_notification(
      sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
      "notifications/message", std::move(parameters), std::nullopt)};
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/message",
    "params": { "level": "info" }
  })JSON")};
  expected.at("params").assign("data", sourcemeta::core::JSON{"a\xFF"});
  EXPECT_EQ(notification, expected);
}

// What a client encoded is the client's, so media data arriving from it is
// read as the text it is rather than decoded here to check the encoding
TEST(validate_continuation_accepts_received_media_data_that_is_not_base64) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "audio",
          "data": "binary?",
          "mimeType": "audio/wav"
        }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// "JSON-RPC messages MUST be UTF-8 encoded" holds of what a peer sends, so a
// payload arriving from one is asked to be text even where the encoding it
// carries on the way out is not asked of it
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(validate_continuation_rejects_received_media_data_that_is_not_text) {
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "audio",
          "data": "binary?",
          "mimeType": "audio/wav"
        }
      }
    }
  })JSON")};
  parameters.at("inputResponses")
      .at("s")
      .at("content")
      .assign("data", sourcemeta::core::JSON{"a\xFF"});
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// What a media type names is a format, and a value arriving from a peer is
// asked for the format only where the module already holds that one to it,
// which leaves a received media type asked to be text
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(validate_continuation_rejects_a_received_audio_media_type_not_text) {
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "audio",
          "data": "binary?",
          "mimeType": "audio/wav"
        }
      }
    }
  })JSON")};
  parameters.at("inputResponses")
      .at("s")
      .at("content")
      .assign("mimeType", sourcemeta::core::JSON{"audio/wav\xFF"});
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_rejects_a_received_image_media_type_not_text) {
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "image",
          "data": "binary?",
          "mimeType": "image/png"
        }
      }
    }
  })JSON")};
  parameters.at("inputResponses")
      .at("s")
      .at("content")
      .assign("mimeType", sourcemeta::core::JSON{"image/png\xFF"});
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// A descriptor a peer sends names its media type the same way a block does, so
// the same bytes leave the continuation nothing to read there either
TEST(validate_continuation_rejects_a_received_link_media_type_not_text) {
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "tool_result",
          "toolUseId": "t",
          "content": [
            {
              "type": "resource_link",
              "uri": "file:///a",
              "name": "a",
              "mimeType": "text/plain"
            }
          ]
        }
      }
    }
  })JSON")};
  parameters.at("inputResponses")
      .at("s")
      .at("content")
      .at("content")
      .at(0)
      .assign("mimeType", sourcemeta::core::JSON{"text/plain\xFF"});
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// Text is all a received media type is asked for, so one a message can hold
// stands however far it is from a format and however far beyond ASCII it goes
TEST(validate_continuation_accepts_a_received_block_with_a_loose_media_type) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "image",
          "data": "binary?",
          "mimeType": "caf\u00e9"
        }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_accepts_a_received_blob_that_is_not_base64) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "tool_result",
          "toolUseId": "t",
          "content": [
            {
              "type": "resource",
              "resource": {
                "uri": "file:///a",
                "blob": "binary?"
              }
            }
          ]
        }
      }
    }
  })JSON")};
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// The same holds of a payload reached through a result a tool returned, since
// "JSON-RPC messages MUST be UTF-8 encoded" says nothing of how deeply the
// bytes sit in the message
// https://modelcontextprotocol.io/specification/2026-07-28/basic/transports
TEST(validate_continuation_rejects_a_received_blob_that_is_not_text) {
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "tool_result",
          "toolUseId": "t",
          "content": [
            {
              "type": "resource",
              "resource": {
                "uri": "file:///a",
                "blob": "binary?"
              }
            }
          ]
        }
      }
    }
  })JSON")};
  parameters.at("inputResponses")
      .at("s")
      .at("content")
      .at("content")
      .at(0)
      .at("resource")
      .assign("blob", sourcemeta::core::JSON{"a\xFF"});
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  EXPECT_FALSE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// The parameters a notification goes out with carry metadata of their own,
// and the revision that states the format of a key name asks it of every
// metadata member it describes
// https://modelcontextprotocol.io/specification/2025-06-18/basic/index#_meta
TEST(make_notification_rejects_a_malformed_metadata_key_on_2025_11_25) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         false, "notifications/roots/list_changed",
                         sourcemeta::core::parse_json(
                             R"JSON({ "_meta": { "invalid key": 1 } })JSON"),
                         std::nullopt),
                     "Invalid notification metadata");
}

TEST(make_notification_reports_a_metadata_key_once_the_progress_is_sound) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2025_11_25,
                         false, "notifications/progress",
                         sourcemeta::core::parse_json(
                             R"JSON({
                               "progressToken": 1,
                               "progress": 1,
                               "_meta": { "invalid key": 1 }
                             })JSON"),
                         std::nullopt),
                     "Invalid notification metadata");
}

TEST(make_notification_accepts_a_malformed_metadata_key_on_2025_03_26) {
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_03_26, false,
                "notifications/roots/list_changed",
                sourcemeta::core::parse_json(
                    R"JSON({ "_meta": { "invalid key": 1 } })JSON"),
                std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/roots/list_changed",
    "params": { "_meta": { "invalid key": 1 } }
  })JSON"));
}

// The key that names a subscription arrived with subscriptions themselves, so
// on a revision without them it is a key of the caller's own and goes out as
// it came rather than naming a stream that revision cannot open
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/subscriptions
TEST(make_notification_keeps_a_metadata_key_the_revision_does_not_reserve) {
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
                "notifications/tools/list_changed",
                sourcemeta::core::parse_json(R"JSON({
            "_meta": { "io.modelcontextprotocol/subscriptionId": 1 }
          })JSON"),
                std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/tools/list_changed",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 1 }
    }
  })JSON"));
}

// A resource is addressed by scheme, and every revision asks the update to
// name one, so a reference to resolve against something else names no resource
// https://modelcontextprotocol.io/specification/2026-07-28/server/resources#security-considerations
TEST(make_notification_resources_updated_rejects_a_relative_uri) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.resource_subscriptions =
      std::vector<sourcemeta::core::JSON::StringView>{"/relative"};
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
          "notifications/resources/updated",
          sourcemeta::core::parse_json(R"JSON({ "uri": "/relative" })JSON"),
          sourcemeta::core::JSON{5}, &acknowledged),
      "Resource update requires a URI");
}

TEST(make_notification_resources_updated_rejects_a_relative_uri_2025_11_25) {
  EXPECT_MCP_REJECTS(
      sourcemeta::core::mcp_make_notification(
          sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
          "notifications/resources/updated",
          sourcemeta::core::parse_json(R"JSON({ "uri": "/relative" })JSON"),
          std::nullopt),
      "Resource update requires a URI");
}

// A logging notification names no subscription however the name got there, so
// the caller's own metadata is held to the same rule as the explicit argument
TEST(make_notification_message_cannot_name_a_subscription_in_metadata) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {},
      "io.modelcontextprotocol/logLevel": "info"
    }
  })JSON")};
  const auto context{
      sourcemeta::core::mcp_validate_request_parameters(parameters)};
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         true, "notifications/message",
                         sourcemeta::core::parse_json(R"JSON({
            "level": "info",
            "data": "hello",
            "_meta": { "io.modelcontextprotocol/subscriptionId": 1 }
          })JSON"),
                         std::nullopt, nullptr, &context.second.value()),
                     "Logging cannot be sent on a subscription stream");
}

TEST(make_notification_rejects_a_metadata_subscription_from_client) {
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         false, "notifications/cancelled",
                         sourcemeta::core::parse_json(R"JSON({
            "requestId": 1,
            "_meta": { "io.modelcontextprotocol/subscriptionId": 1 }
          })JSON"),
                         std::nullopt),
                     "Invalid subscription notification context");
}

// The explicit identifier is the one a notification goes out naming, so a
// subscription the caller's own metadata already named gives way to it
TEST(make_notification_replaces_the_subscription_its_metadata_already_named) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.tools_list_changed = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
                "notifications/tools/list_changed",
                sourcemeta::core::parse_json(R"JSON({
            "_meta": { "io.modelcontextprotocol/subscriptionId": 9 }
          })JSON"),
                sourcemeta::core::JSON{5}, &acknowledged),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/tools/list_changed",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 5 }
    }
  })JSON"));
}

// The explicit identifier is the one the notification goes out naming, so what
// the caller's own metadata said under that key is replaced rather than read,
// whatever it was
TEST(make_notification_replaces_a_subscription_its_metadata_left_unnamed) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.tools_list_changed = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
                "notifications/tools/list_changed",
                sourcemeta::core::parse_json(R"JSON({
            "_meta": { "io.modelcontextprotocol/subscriptionId": null }
          })JSON"),
                sourcemeta::core::JSON{5}, &acknowledged),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/tools/list_changed",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 5 }
    }
  })JSON"));
}

// The explicit identifier is the one the notification goes out naming, so what
// the caller's metadata said under that key is replaced rather than read, and
// bytes no message carries in a value being discarded leave nothing to refuse
TEST(
    make_notification_replaces_a_subscription_the_wire_could_not_have_carried) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.tools_list_changed = true;
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": { "io.modelcontextprotocol/subscriptionId": "" }
  })JSON")};
  parameters.at("_meta").assign("io.modelcontextprotocol/subscriptionId",
                                sourcemeta::core::JSON{"a\xFF"});
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
                "notifications/tools/list_changed", std::move(parameters),
                sourcemeta::core::JSON{5}, &acknowledged),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/tools/list_changed",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 5 }
    }
  })JSON"));
}

// What a vendor hangs on a notification under its own key is the vendor's to
// shape, whatever it holds, so the bytes that leave the reason out stay as
// they are everywhere the caller owns what they say
// https://modelcontextprotocol.io/specification/2026-07-28/basic/index#_meta
TEST(make_notification_cancellation_keeps_metadata_of_its_own) {
  auto nested{sourcemeta::core::JSON::make_object()};
  nested.assign("inner", sourcemeta::core::JSON{"a\xFF"});
  auto list{sourcemeta::core::JSON::make_array()};
  list.push_back(sourcemeta::core::JSON{"a\xFF"});
  auto metadata{sourcemeta::core::JSON::make_object()};
  metadata.assign("example.com/text", sourcemeta::core::JSON{"a\xFF"});
  metadata.assign("example.com/object", std::move(nested));
  metadata.assign("example.com/array", std::move(list));
  auto parameters{
      sourcemeta::core::parse_json(R"JSON({ "requestId": 5 })JSON")};
  parameters.assign("reason", sourcemeta::core::JSON{"a\xFF"});
  parameters.assign("_meta", metadata);
  const auto notification{sourcemeta::core::mcp_make_notification(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, false,
      "notifications/cancelled", std::move(parameters), std::nullopt)};
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/cancelled",
    "params": { "requestId": 5 }
  })JSON")};
  expected.at("params").assign("_meta", metadata);
  EXPECT_EQ(notification, expected);
}

// The revision before the reserved tracing values arrived asks a key for its
// format and nothing of what it names, so a record's own metadata goes out
// unchanged there too
// https://modelcontextprotocol.io/specification/2025-11-25/basic/index#_meta
TEST(make_notification_message_keeps_metadata_of_its_own) {
  auto metadata{sourcemeta::core::JSON::make_object()};
  metadata.assign("example.com/text", sourcemeta::core::JSON{"a\xFF"});
  auto parameters{sourcemeta::core::parse_json(
      R"JSON({ "level": "info", "data": null })JSON")};
  parameters.assign("_meta", metadata);
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/message",
    "params": { "level": "info", "data": null }
  })JSON")};
  expected.at("params").assign("_meta", metadata);
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
                "notifications/message", std::move(parameters), std::nullopt),
            expected);
}

// A member the revision describes nowhere is the caller's to shape, so the
// check that leaves a named member out does not reach one, nor anything an
// unnamed member holds
// https://modelcontextprotocol.io/specification/2025-11-25/schema#cancellednotificationparams
TEST(make_notification_keeps_an_extension_member_a_message_could_not_carry) {
  auto nested{sourcemeta::core::parse_json(R"JSON({})JSON")};
  nested.assign("inner", sourcemeta::core::JSON{"b\xFF"});
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "requestId": 4
  })JSON")};
  parameters.assign("reason", sourcemeta::core::JSON{"a\xFF"});
  parameters.assign("example.com/extra", sourcemeta::core::JSON{"c\xFF"});
  parameters.assign("example.com/nested", std::move(nested));
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/cancelled",
    "params": {
      "requestId": 4,
      "example.com/nested": {}
    }
  })JSON")};
  expected.at("params").assign("example.com/extra",
                               sourcemeta::core::JSON{"c\xFF"});
  expected.at("params")
      .at("example.com/nested")
      .assign("inner", sourcemeta::core::JSON{"b\xFF"});
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, false,
                "notifications/cancelled", std::move(parameters), std::nullopt),
            expected);
}

// Each optional member a notification reports belongs to the method that names
// it, so on a method naming none of them the same names are the caller's and
// go out as they arrived
// https://modelcontextprotocol.io/specification/2025-11-25/schema
TEST(make_notification_keeps_members_the_method_does_not_name) {
  auto parameters{sourcemeta::core::parse_json(R"JSON({})JSON")};
  parameters.assign("message", sourcemeta::core::JSON{"a\xFF"});
  parameters.assign("logger", sourcemeta::core::JSON{"b\xFF"});
  parameters.assign("reason", sourcemeta::core::JSON{"c\xFF"});
  auto expected{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/tools/list_changed",
    "params": {}
  })JSON")};
  expected.at("params").assign("message", sourcemeta::core::JSON{"a\xFF"});
  expected.at("params").assign("logger", sourcemeta::core::JSON{"b\xFF"});
  expected.at("params").assign("reason", sourcemeta::core::JSON{"c\xFF"});
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
                "notifications/tools/list_changed", std::move(parameters),
                std::nullopt),
            expected);
}

// Neither field is bounded, so a number wider or finer than a binary64 could
// stand in for is reported as the number it was given
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/progress
TEST(make_notification_progress_keeps_numbers_beyond_binary64) {
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "progressToken": 0,
    "progress": 1e400,
    "total": 1e-400
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2025_11_25, true,
                "notifications/progress", parameters, std::nullopt),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/progress",
    "params": {
      "progressToken": 0,
      "progress": 1e+400,
      "total": 1e-400
    }
  })JSON"));
}

// This revision holds a subscription entry to being a string and marks no
// other form on it, so an entry that names no locator is still one a client may
// ask for
// https://modelcontextprotocol.io/specification/2026-07-28/schema#subscriptionfilter
TEST(parse_subscription_filter_keeps_an_entry_that_names_no_locator) {
  // The parsed filter borrows the resource URIs from the parameters, so the
  // parameters outlive it here
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "notifications": {
      "resourceSubscriptions": [ "relative/path" ]
    }
  })JSON")};
  const auto filter{sourcemeta::core::mcp_parse_subscription_filter(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters)};
  EXPECT_TRUE(filter.has_value());
  EXPECT_EQ(filter->resource_subscriptions->size(), 1);
  EXPECT_EQ(filter->resource_subscriptions->front(), "relative/path");
  EXPECT_EQ(sourcemeta::core::mcp_make_subscription_acknowledged_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                sourcemeta::core::JSON{1}, *filter, *filter),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/subscriptions/acknowledged",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 1 },
      "notifications": { "resourceSubscriptions": [ "relative/path" ] }
    }
  })JSON"));
}

// What a client asks to be told about is read as the client sent it, and the
// format checks apply to what this module builds rather than to what arrives,
// so an entry carrying bytes no message can hold is still read as it arrived
// https://modelcontextprotocol.io/specification/2026-07-28/schema#subscriptionfilter
TEST(parse_subscription_filter_keeps_an_entry_a_message_could_not_carry) {
  // The parsed filter borrows the resource URIs from the parameters, so the
  // parameters outlive it here
  auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "notifications": {
      "resourceSubscriptions": []
    }
  })JSON")};
  parameters.at("notifications")
      .at("resourceSubscriptions")
      .push_back(sourcemeta::core::JSON{"file:///a\xFF"});
  const auto filter{sourcemeta::core::mcp_parse_subscription_filter(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters)};
  EXPECT_TRUE(filter.has_value());
  EXPECT_FALSE(filter->tools_list_changed.has_value());
  EXPECT_FALSE(filter->prompts_list_changed.has_value());
  EXPECT_FALSE(filter->resources_list_changed.has_value());
  EXPECT_EQ(filter->resource_subscriptions,
            std::vector<sourcemeta::core::JSON::StringView>{"file:///a\xFF"});
}

TEST(request_subscription_id_ignores_a_fractional_identifier) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "_meta": { "io.modelcontextprotocol/subscriptionId": 1.5 }
  })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_subscription_id(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            nullptr);
}

TEST(request_subscription_id_ignores_an_absent_identifier) {
  const auto envelope{sourcemeta::core::parse_json(
      R"JSON({ "jsonrpc": "2.0", "_meta": {} })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_subscription_id(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            nullptr);
}

TEST(request_subscription_id_ignores_metadata_that_is_not_an_object) {
  const auto envelope{sourcemeta::core::parse_json(
      R"JSON({ "jsonrpc": "2.0", "_meta": 1 })JSON")};
  EXPECT_EQ(sourcemeta::core::mcp_request_subscription_id(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            nullptr);
}

// A subscription identifier is read out of whichever member of an envelope
// carries metadata, and it names a request the way any identifier does
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/subscriptions
TEST(request_subscription_id_reads_metadata_beside_the_envelope) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "_meta": { "io.modelcontextprotocol/subscriptionId": 7 }
  })JSON")};
  EXPECT_EQ(*sourcemeta::core::mcp_request_subscription_id(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            sourcemeta::core::JSON{7});
}

TEST(request_subscription_id_reads_past_a_result_that_is_not_an_object) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "result": true,
    "_meta": { "io.modelcontextprotocol/subscriptionId": 7 }
  })JSON")};
  EXPECT_EQ(*sourcemeta::core::mcp_request_subscription_id(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            sourcemeta::core::JSON{7});
}

// The identifier is read out of whichever member carries metadata, so a
// member that is not an object sends the search on to the next one
TEST(request_subscription_id_reads_past_positional_parameters) {
  const auto envelope{sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "params": [],
    "_meta": { "io.modelcontextprotocol/subscriptionId": 7 }
  })JSON")};
  EXPECT_EQ(*sourcemeta::core::mcp_request_subscription_id(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, envelope),
            sourcemeta::core::JSON{7});
}

TEST(validate_continuation_accepts_a_received_link_with_a_loose_media_type) {
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "tool_result",
          "toolUseId": "t",
          "content": [
            {
              "type": "resource_link",
              "uri": "file:///a",
              "name": "a",
              "mimeType": "not a media type"
            }
          ]
        }
      }
    }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_accepts_a_received_link_with_a_loose_timestamp) {
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "tool_result",
          "toolUseId": "t",
          "content": [
            {
              "type": "resource_link",
              "uri": "file:///a",
              "name": "a",
              "mimeType": "text/plain",
              "annotations": { "lastModified": "whenever" }
            }
          ]
        }
      }
    }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

TEST(validate_continuation_accepts_a_received_link_with_a_loose_uri) {
  const auto prior{sourcemeta::core::parse_json(R"JSON({
    "s": { "method": "sampling/createMessage" }
  })JSON")};
  const auto parameters{sourcemeta::core::parse_json(R"JSON({
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "inputResponses": {
      "s": {
        "role": "assistant",
        "model": "m",
        "content": {
          "type": "tool_result",
          "toolUseId": "t",
          "content": [
            {
              "type": "resource_link",
              "uri": "not a uri at all",
              "name": "a",
              "mimeType": "text/plain"
            }
          ]
        }
      }
    }
  })JSON")};
  EXPECT_TRUE(sourcemeta::core::mcp_validate_continuation(
      sourcemeta::core::MCPProtocolVersion::V_2026_07_28, parameters, prior,
      std::nullopt));
}

// An update names a subscription the way every rule beside it reads one, so an
// identifier the caller's own metadata already carries names the stream just as
// the explicit argument does, and travels as it came
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/subscriptions
TEST(make_notification_accepts_an_update_named_only_in_metadata) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.tools_list_changed = true;
  EXPECT_EQ(sourcemeta::core::mcp_make_notification(
                sourcemeta::core::MCPProtocolVersion::V_2026_07_28, true,
                "notifications/tools/list_changed",
                sourcemeta::core::parse_json(R"JSON({
            "_meta": { "io.modelcontextprotocol/subscriptionId": 9 }
          })JSON"),
                std::nullopt, &acknowledged),
            sourcemeta::core::parse_json(R"JSON({
    "jsonrpc": "2.0",
    "method": "notifications/tools/list_changed",
    "params": {
      "_meta": { "io.modelcontextprotocol/subscriptionId": 9 }
    }
  })JSON"));
}

// An update still has to name a subscription, so one named nowhere is turned
// down however its filter reads
// https://modelcontextprotocol.io/specification/2026-07-28/basic/patterns/subscriptions
TEST(make_notification_rejects_an_update_naming_no_subscription) {
  sourcemeta::core::MCPSubscriptionFilter acknowledged;
  acknowledged.tools_list_changed = true;
  EXPECT_MCP_REJECTS(sourcemeta::core::mcp_make_notification(
                         sourcemeta::core::MCPProtocolVersion::V_2026_07_28,
                         true, "notifications/tools/list_changed",
                         sourcemeta::core::JSON::make_object(), std::nullopt,
                         &acknowledged),
                     "Updates require an acknowledged subscription");
}
