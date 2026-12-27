#include <sourcemeta/core/oauth.h>
#include <sourcemeta/core/test.h>

#include <chrono>      // std::chrono
#include <memory>      // std::make_shared
#include <optional>    // std::optional, std::nullopt
#include <stdexcept>   // std::runtime_error
#include <string>      // std::string
#include <string_view> // std::string_view

namespace {

using Fetch =
    std::optional<sourcemeta::core::OAuthMetadataProvider::FetchResult>;

constexpr std::string_view SERVER_DOCUMENT{R"JSON({
  "issuer": "https://example.com",
  "response_types_supported": [ "code" ],
  "token_endpoint": "https://example.com/token"
})JSON"};

using ResourceFetch =
    std::optional<sourcemeta::core::OAuthResourceMetadataProvider::FetchResult>;

constexpr std::string_view RESOURCE_DOCUMENT{R"JSON({
  "resource": "https://api.example.com",
  "authorization_servers": [ "https://example.com" ]
})JSON"};

} // namespace

TEST(metadata_provider_fetches_on_first_call) {
  int fetch_count{0};
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [&fetch_count](std::string_view) -> Fetch {
        fetch_count += 1;
        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = std::string{SERVER_DOCUMENT}, .max_age = std::nullopt};
      }};
  const auto metadata{provider.metadata()};
  EXPECT_NE(metadata, nullptr);
  EXPECT_EQ(metadata->issuer(), "https://example.com");
  EXPECT_EQ(metadata->token_endpoint().value(), "https://example.com/token");
  EXPECT_EQ(fetch_count, 1);
}

TEST(metadata_provider_derives_the_authorization_server_url) {
  std::string seen;
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [&seen](std::string_view url) -> Fetch {
        seen = std::string{url};
        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = std::string{SERVER_DOCUMENT}, .max_age = std::nullopt};
      }};
  const auto metadata{provider.metadata()};
  EXPECT_NE(metadata, nullptr);
  EXPECT_EQ(seen, "https://example.com/.well-known/oauth-authorization-server");
}

TEST(metadata_provider_caches_within_the_ttl) {
  int fetch_count{0};
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [&fetch_count](std::string_view) -> Fetch {
        fetch_count += 1;
        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = std::string{SERVER_DOCUMENT}, .max_age = std::nullopt};
      }};
  const auto first{provider.metadata()};
  const auto second{provider.metadata()};
  EXPECT_NE(first, nullptr);
  EXPECT_NE(second, nullptr);
  EXPECT_EQ(fetch_count, 1);
}

TEST(metadata_provider_refreshes_after_the_ttl) {
  int fetch_count{0};
  const auto clock_now{std::make_shared<std::chrono::system_clock::time_point>(
      std::chrono::system_clock::time_point{})};
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [&fetch_count](std::string_view) -> Fetch {
        fetch_count += 1;
        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = std::string{SERVER_DOCUMENT}, .max_age = std::nullopt};
      },
      sourcemeta::core::OAuthMetadataProvider::Options{},
      [clock_now] { return *clock_now; }};
  const auto first{provider.metadata()};
  EXPECT_EQ(fetch_count, 1);
  *clock_now += std::chrono::hours{2};
  const auto second{provider.metadata()};
  EXPECT_NE(second, nullptr);
  EXPECT_EQ(fetch_count, 2);
}

TEST(metadata_provider_refresh_forces_a_refetch) {
  int fetch_count{0};
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [&fetch_count](std::string_view) -> Fetch {
        fetch_count += 1;
        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = std::string{SERVER_DOCUMENT}, .max_age = std::nullopt};
      }};
  const auto first{provider.metadata()};
  EXPECT_EQ(fetch_count, 1);
  const auto refreshed{provider.refresh()};
  EXPECT_NE(refreshed, nullptr);
  EXPECT_EQ(fetch_count, 2);
}

TEST(metadata_provider_returns_null_when_the_fetch_fails) {
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [](std::string_view) -> Fetch { return std::nullopt; }};
  EXPECT_EQ(provider.metadata(), nullptr);
}

TEST(metadata_provider_serves_stale_after_a_failed_refresh) {
  bool succeed{true};
  const auto clock_now{std::make_shared<std::chrono::system_clock::time_point>(
      std::chrono::system_clock::time_point{})};
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [&succeed](std::string_view) -> Fetch {
        if (!succeed) {
          return std::nullopt;
        }

        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = std::string{SERVER_DOCUMENT}, .max_age = std::nullopt};
      },
      sourcemeta::core::OAuthMetadataProvider::Options{},
      [clock_now] { return *clock_now; }};
  const auto first{provider.metadata()};
  EXPECT_NE(first, nullptr);
  succeed = false;
  *clock_now += std::chrono::hours{2};
  const auto stale{provider.metadata()};
  EXPECT_NE(stale, nullptr);
  EXPECT_EQ(stale->issuer(), "https://example.com");
}

TEST(metadata_provider_returns_null_on_a_validation_failure) {
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [](std::string_view) -> Fetch {
        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = R"JSON({
              "issuer": "https://evil.example",
              "response_types_supported": [ "code" ]
            })JSON",
            .max_age = std::nullopt};
      }};
  EXPECT_EQ(provider.metadata(), nullptr);
}

TEST(metadata_provider_falls_back_to_the_appended_openid_form) {
  std::string appended_url;
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com/issuer1",
      sourcemeta::core::OAuthWellKnownKind::OpenIDConfigurationInserted,
      [&appended_url](std::string_view url) -> Fetch {
        // The inserted form is tried first and fails, so only the appended
        // form yields a document
        if (url ==
            "https://example.com/issuer1/.well-known/openid-configuration") {
          appended_url = std::string{url};
          return sourcemeta::core::OAuthMetadataProvider::FetchResult{
              .body = R"JSON({
                "issuer": "https://example.com/issuer1",
                "response_types_supported": [ "code" ]
              })JSON",
              .max_age = std::nullopt};
        }

        return std::nullopt;
      }};
  const auto metadata{provider.metadata()};
  EXPECT_NE(metadata, nullptr);
  EXPECT_EQ(metadata->issuer(), "https://example.com/issuer1");
  EXPECT_EQ(appended_url,
            "https://example.com/issuer1/.well-known/openid-configuration");
}

TEST(metadata_provider_clamps_a_tiny_ttl_to_the_minimum) {
  int fetch_count{0};
  const auto clock_now{std::make_shared<std::chrono::system_clock::time_point>(
      std::chrono::system_clock::time_point{})};
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [&fetch_count](std::string_view) -> Fetch {
        fetch_count += 1;
        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = std::string{SERVER_DOCUMENT},
            .max_age = std::chrono::seconds{1}};
      },
      sourcemeta::core::OAuthMetadataProvider::Options{},
      [clock_now] { return *clock_now; }};
  const auto first{provider.metadata()};
  EXPECT_EQ(fetch_count, 1);
  // The advertised one second is clamped up to the five minute minimum, so a
  // read ten seconds later is still cached
  *clock_now += std::chrono::seconds{10};
  const auto second{provider.metadata()};
  EXPECT_NE(second, nullptr);
  EXPECT_EQ(fetch_count, 1);
}

TEST(metadata_provider_openid_inserted_success_skips_appended) {
  int fetch_count{0};
  std::string seen;
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com/issuer1",
      sourcemeta::core::OAuthWellKnownKind::OpenIDConfigurationInserted,
      [&fetch_count, &seen](std::string_view url) -> Fetch {
        fetch_count += 1;
        seen = std::string{url};
        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = R"JSON({
              "issuer": "https://example.com/issuer1",
              "response_types_supported": [ "code" ]
            })JSON",
            .max_age = std::nullopt};
      }};
  const auto metadata{provider.metadata()};
  EXPECT_NE(metadata, nullptr);
  EXPECT_EQ(fetch_count, 1);
  EXPECT_EQ(seen,
            "https://example.com/.well-known/openid-configuration/issuer1");
}

TEST(metadata_provider_openid_both_forms_fail) {
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com/issuer1",
      sourcemeta::core::OAuthWellKnownKind::OpenIDConfigurationInserted,
      [](std::string_view) -> Fetch { return std::nullopt; }};
  EXPECT_EQ(provider.metadata(), nullptr);
}

TEST(metadata_provider_of_a_kind_no_enumerator_names_uses_the_inserted_form) {
  int fetch_count{0};
  std::string seen;
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com/issuer1",
      static_cast<sourcemeta::core::OAuthWellKnownKind>(255),
      [&fetch_count, &seen](std::string_view url) -> Fetch {
        fetch_count += 1;
        seen = std::string{url};
        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = R"JSON({
              "issuer": "https://example.com/issuer1",
              "response_types_supported": [ "code" ],
              "token_endpoint": "https://example.com/token"
            })JSON",
            .max_age = std::nullopt};
      }};
  const auto metadata{provider.metadata()};
  EXPECT_NE(metadata, nullptr);
  EXPECT_EQ(metadata->issuer(), "https://example.com/issuer1");
  EXPECT_EQ(metadata->token_endpoint().value(), "https://example.com/token");
  EXPECT_EQ(seen,
            "https://example.com/.well-known/openid-configuration/issuer1");
  EXPECT_EQ(fetch_count, 1);
}

TEST(metadata_provider_of_a_kind_no_enumerator_names_does_not_fall_back) {
  int fetch_count{0};
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com/issuer1",
      static_cast<sourcemeta::core::OAuthWellKnownKind>(255),
      [&fetch_count](std::string_view) -> Fetch {
        fetch_count += 1;
        return std::nullopt;
      }};
  EXPECT_EQ(provider.metadata(), nullptr);
  EXPECT_EQ(fetch_count, 1);
}

TEST(metadata_provider_clamps_a_huge_ttl_to_the_maximum) {
  int fetch_count{0};
  const auto clock_now{std::make_shared<std::chrono::system_clock::time_point>(
      std::chrono::system_clock::time_point{})};
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [&fetch_count](std::string_view) -> Fetch {
        fetch_count += 1;
        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = std::string{SERVER_DOCUMENT},
            .max_age = std::chrono::hours{24 * 365}};
      },
      sourcemeta::core::OAuthMetadataProvider::Options{},
      [clock_now] { return *clock_now; }};
  const auto first{provider.metadata()};
  EXPECT_EQ(fetch_count, 1);
  // A one-year advertised lifetime is clamped to the 24 hour maximum, so 25
  // hours later a refresh is due
  *clock_now += std::chrono::hours{25};
  const auto second{provider.metadata()};
  EXPECT_NE(second, nullptr);
  EXPECT_EQ(fetch_count, 2);
}

TEST(metadata_provider_rejects_a_malformed_json_body) {
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [](std::string_view) -> Fetch {
        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = "{not valid json", .max_age = std::nullopt};
      }};
  EXPECT_EQ(provider.metadata(), nullptr);
}

TEST(metadata_provider_recovers_after_a_failure) {
  bool succeed{false};
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [&succeed](std::string_view) -> Fetch {
        if (!succeed) {
          return std::nullopt;
        }

        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = std::string{SERVER_DOCUMENT}, .max_age = std::nullopt};
      }};
  EXPECT_EQ(provider.metadata(), nullptr);
  succeed = true;
  const auto recovered{provider.refresh()};
  EXPECT_NE(recovered, nullptr);
  EXPECT_EQ(recovered->issuer(), "https://example.com");
}

TEST(metadata_provider_returns_the_same_snapshot_within_the_ttl) {
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [](std::string_view) -> Fetch {
        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = std::string{SERVER_DOCUMENT}, .max_age = std::nullopt};
      }};
  const auto first{provider.metadata()};
  const auto second{provider.metadata()};
  EXPECT_EQ(first, second);
}

TEST(metadata_provider_backs_off_after_a_failed_fetch) {
  int fetch_count{0};
  const auto clock_now{std::make_shared<std::chrono::system_clock::time_point>(
      std::chrono::system_clock::time_point{})};
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [&fetch_count](std::string_view) -> Fetch {
        fetch_count += 1;
        return std::nullopt;
      },
      sourcemeta::core::OAuthMetadataProvider::Options{},
      [clock_now] { return *clock_now; }};
  EXPECT_EQ(provider.metadata(), nullptr);
  EXPECT_EQ(fetch_count, 1);
  // A second call within the minimum lifetime does not re-fetch during the
  // outage, even though the document has never been retrieved
  *clock_now += std::chrono::seconds{10};
  EXPECT_EQ(provider.metadata(), nullptr);
  EXPECT_EQ(fetch_count, 1);
  // Once the minimum lifetime elapses the fetch is retried
  *clock_now += std::chrono::minutes{6};
  EXPECT_EQ(provider.metadata(), nullptr);
  EXPECT_EQ(fetch_count, 2);
}

TEST(metadata_provider_treats_a_throwing_fetcher_as_a_failure) {
  sourcemeta::core::OAuthMetadataProvider provider{
      "https://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [](std::string_view) -> Fetch {
        throw std::runtime_error{"transport failure"};
      }};
  EXPECT_EQ(provider.metadata(), nullptr);
}

TEST(resource_metadata_provider_fetches_on_first_call) {
  int fetch_count{0};
  sourcemeta::core::OAuthResourceMetadataProvider provider{
      "https://api.example.com",
      [&fetch_count](std::string_view) -> ResourceFetch {
        fetch_count += 1;
        return sourcemeta::core::OAuthResourceMetadataProvider::FetchResult{
            .body = std::string{RESOURCE_DOCUMENT}, .max_age = std::nullopt};
      }};
  const auto metadata{provider.metadata()};
  EXPECT_NE(metadata, nullptr);
  EXPECT_EQ(metadata->resource(), "https://api.example.com");
  EXPECT_EQ(metadata->first_authorization_server().value(),
            "https://example.com");
  EXPECT_EQ(fetch_count, 1);
}

TEST(resource_metadata_provider_derives_the_protected_resource_url) {
  std::string seen;
  sourcemeta::core::OAuthResourceMetadataProvider provider{
      "https://api.example.com",
      [&seen](std::string_view url) -> ResourceFetch {
        seen = std::string{url};
        return sourcemeta::core::OAuthResourceMetadataProvider::FetchResult{
            .body = std::string{RESOURCE_DOCUMENT}, .max_age = std::nullopt};
      }};
  const auto metadata{provider.metadata()};
  EXPECT_NE(metadata, nullptr);
  EXPECT_EQ(seen,
            "https://api.example.com/.well-known/oauth-protected-resource");
}

TEST(resource_metadata_provider_caches_within_the_ttl) {
  int fetch_count{0};
  sourcemeta::core::OAuthResourceMetadataProvider provider{
      "https://api.example.com",
      [&fetch_count](std::string_view) -> ResourceFetch {
        fetch_count += 1;
        return sourcemeta::core::OAuthResourceMetadataProvider::FetchResult{
            .body = std::string{RESOURCE_DOCUMENT}, .max_age = std::nullopt};
      }};
  const auto first{provider.metadata()};
  const auto second{provider.metadata()};
  EXPECT_NE(first, nullptr);
  EXPECT_NE(second, nullptr);
  EXPECT_EQ(fetch_count, 1);
}

TEST(resource_metadata_provider_refreshes_after_the_ttl) {
  int fetch_count{0};
  const auto clock_now{std::make_shared<std::chrono::system_clock::time_point>(
      std::chrono::system_clock::time_point{})};
  sourcemeta::core::OAuthResourceMetadataProvider provider{
      "https://api.example.com",
      [&fetch_count](std::string_view) -> ResourceFetch {
        fetch_count += 1;
        return sourcemeta::core::OAuthResourceMetadataProvider::FetchResult{
            .body = std::string{RESOURCE_DOCUMENT}, .max_age = std::nullopt};
      },
      sourcemeta::core::OAuthResourceMetadataProvider::Options{},
      [clock_now] { return *clock_now; }};
  const auto first{provider.metadata()};
  EXPECT_EQ(fetch_count, 1);
  *clock_now += std::chrono::hours{2};
  const auto second{provider.metadata()};
  EXPECT_NE(second, nullptr);
  EXPECT_EQ(fetch_count, 2);
}

TEST(resource_metadata_provider_serves_stale_on_a_failed_refresh) {
  int fetch_count{0};
  const auto clock_now{std::make_shared<std::chrono::system_clock::time_point>(
      std::chrono::system_clock::time_point{})};
  sourcemeta::core::OAuthResourceMetadataProvider provider{
      "https://api.example.com",
      [&fetch_count](std::string_view) -> ResourceFetch {
        fetch_count += 1;
        if (fetch_count == 1) {
          return sourcemeta::core::OAuthResourceMetadataProvider::FetchResult{
              .body = std::string{RESOURCE_DOCUMENT}, .max_age = std::nullopt};
        }

        return std::nullopt;
      },
      sourcemeta::core::OAuthResourceMetadataProvider::Options{},
      [clock_now] { return *clock_now; }};
  const auto first{provider.metadata()};
  EXPECT_NE(first, nullptr);
  *clock_now += std::chrono::hours{2};
  const auto second{provider.metadata()};
  EXPECT_NE(second, nullptr);
  EXPECT_EQ(second->resource(), "https://api.example.com");
  EXPECT_EQ(fetch_count, 2);
}

TEST(resource_metadata_provider_returns_null_before_any_success) {
  sourcemeta::core::OAuthResourceMetadataProvider provider{
      "https://api.example.com",
      [](std::string_view) -> ResourceFetch { return std::nullopt; }};
  EXPECT_EQ(provider.metadata(), nullptr);
}

TEST(resource_metadata_provider_treats_a_throwing_fetcher_as_a_failure) {
  sourcemeta::core::OAuthResourceMetadataProvider provider{
      "https://api.example.com", [](std::string_view) -> ResourceFetch {
        throw std::runtime_error{"transport failure"};
      }};
  EXPECT_EQ(provider.metadata(), nullptr);
}

TEST(resource_metadata_provider_rejects_a_mismatched_resource) {
  sourcemeta::core::OAuthResourceMetadataProvider provider{
      "https://other.example.com", [](std::string_view) -> ResourceFetch {
        return sourcemeta::core::OAuthResourceMetadataProvider::FetchResult{
            .body = std::string{RESOURCE_DOCUMENT}, .max_age = std::nullopt};
      }};
  EXPECT_EQ(provider.metadata(), nullptr);
}

TEST(resource_metadata_provider_refresh_forces_a_refetch) {
  int fetch_count{0};
  sourcemeta::core::OAuthResourceMetadataProvider provider{
      "https://api.example.com",
      [&fetch_count](std::string_view) -> ResourceFetch {
        fetch_count += 1;
        return sourcemeta::core::OAuthResourceMetadataProvider::FetchResult{
            .body = std::string{RESOURCE_DOCUMENT}, .max_age = std::nullopt};
      }};
  const auto first{provider.metadata()};
  EXPECT_EQ(fetch_count, 1);
  const auto refreshed{provider.refresh()};
  EXPECT_NE(refreshed, nullptr);
  EXPECT_EQ(fetch_count, 2);
}

TEST(resource_metadata_provider_rejects_a_malformed_json_body) {
  sourcemeta::core::OAuthResourceMetadataProvider provider{
      "https://api.example.com", [](std::string_view) -> ResourceFetch {
        return sourcemeta::core::OAuthResourceMetadataProvider::FetchResult{
            .body = "{not valid json", .max_age = std::nullopt};
      }};
  EXPECT_EQ(provider.metadata(), nullptr);
}

TEST(resource_metadata_provider_returns_null_on_a_validation_failure) {
  sourcemeta::core::OAuthResourceMetadataProvider provider{
      "https://api.example.com", [](std::string_view) -> ResourceFetch {
        return sourcemeta::core::OAuthResourceMetadataProvider::FetchResult{
            .body = R"JSON({
              "resource": "https://api.example.com",
              "resource_signing_alg_values_supported": [ "none" ]
            })JSON",
            .max_age = std::nullopt};
      }};
  EXPECT_EQ(provider.metadata(), nullptr);
}

TEST(resource_metadata_provider_derives_a_url_for_a_resource_with_a_path) {
  std::string seen;
  sourcemeta::core::OAuthResourceMetadataProvider provider{
      "https://api.example.com/tenant",
      [&seen](std::string_view url) -> ResourceFetch {
        seen = std::string{url};
        return sourcemeta::core::OAuthResourceMetadataProvider::FetchResult{
            .body = R"JSON({
              "resource": "https://api.example.com/tenant"
            })JSON",
            .max_age = std::nullopt};
      }};
  const auto metadata{provider.metadata()};
  EXPECT_NE(metadata, nullptr);
  EXPECT_EQ(
      seen,
      "https://api.example.com/.well-known/oauth-protected-resource/tenant");
}

// An issuer that is not a usable https identifier names no well known
// document, so nothing is fetched and no metadata is produced
TEST(metadata_provider_without_a_usable_issuer_fetches_nothing) {
  int fetch_count{0};
  sourcemeta::core::OAuthMetadataProvider provider{
      "http://example.com",
      sourcemeta::core::OAuthWellKnownKind::AuthorizationServer,
      [&fetch_count](std::string_view) -> Fetch {
        fetch_count += 1;
        return sourcemeta::core::OAuthMetadataProvider::FetchResult{
            .body = std::string{SERVER_DOCUMENT}, .max_age = std::nullopt};
      }};
  EXPECT_EQ(provider.metadata(), nullptr);
  EXPECT_EQ(fetch_count, 0);
}

TEST(resource_metadata_provider_without_a_usable_resource_fetches_nothing) {
  int fetch_count{0};
  sourcemeta::core::OAuthResourceMetadataProvider provider{
      "http://api.example.com",
      [&fetch_count](std::string_view) -> ResourceFetch {
        fetch_count += 1;
        return sourcemeta::core::OAuthResourceMetadataProvider::FetchResult{
            .body = std::string{RESOURCE_DOCUMENT}, .max_age = std::nullopt};
      }};
  EXPECT_EQ(provider.metadata(), nullptr);
  EXPECT_EQ(fetch_count, 0);
}
