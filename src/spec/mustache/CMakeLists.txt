sourcemeta_library(NAMESPACE sourcemeta PROJECT core NAME mustache
  PRIVATE_HEADERS error.h token.h template.h context.h render.h json.h
  SOURCES mustache.cc mustache_json.cc)

if(SOURCEMETA_CORE_INSTALL)
  sourcemeta_library_install(NAMESPACE sourcemeta PROJECT core NAME mustache)
endif()

target_link_libraries(sourcemeta_core_mustache PUBLIC sourcemeta::core::error)
target_link_libraries(sourcemeta_core_mustache PUBLIC sourcemeta::core::html)
target_link_libraries(sourcemeta_core_mustache PUBLIC sourcemeta::core::json)
