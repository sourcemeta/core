function(sourcemeta_msvc_analyze_attempt_enable)
  cmake_parse_arguments(SOURCEMETA_MSVC_ANALYZE_ATTEMPT_ENABLE "" "TARGET" "" ${ARGN})
  if(NOT SOURCEMETA_MSVC_ANALYZE_ATTEMPT_ENABLE_TARGET)
    message(FATAL_ERROR "You must pass the target name using the TARGET option")
  endif()

  # Whether to analyse at all is the caller's to decide, while whether this
  # project can is decided here. A project that vendors this without declaring
  # the option keeps the behaviour it had before the option existed, so only an
  # explicit refusal turns the analysis off
  if(DEFINED SOURCEMETA_CORE_MSVC_ANALYZE AND NOT SOURCEMETA_CORE_MSVC_ANALYZE)
    return()
  endif()

  # A target that carries nothing but headers compiles no sources of its own,
  # and takes no private options at all. What those headers declare is analysed
  # anyway, in every target that includes them
  get_target_property(SOURCEMETA_MSVC_ANALYZE_ATTEMPT_ENABLE_TYPE
    "${SOURCEMETA_MSVC_ANALYZE_ATTEMPT_ENABLE_TARGET}" TYPE)
  if(SOURCEMETA_MSVC_ANALYZE_ATTEMPT_ENABLE_TYPE STREQUAL "INTERFACE_LIBRARY")
    return()
  endif()

  # A shared build compiles the same sources as a static one, differing only in
  # linkage, so analysing both finds the same things twice at full price
  if(SOURCEMETA_COMPILER_MSVC AND NOT BUILD_SHARED_LIBS)
    message(STATUS "Enabling MSVC code analysis alongside compilation for target ${SOURCEMETA_MSVC_ANALYZE_ATTEMPT_ENABLE_TARGET}")
  else()
    return()
  endif()

  # See https://learn.microsoft.com/en-us/cpp/build/reference/analyze-code-analysis
  # See https://learn.microsoft.com/en-us/cpp/build/reference/external-external-headers-diagnostics
  target_compile_options("${SOURCEMETA_MSVC_ANALYZE_ATTEMPT_ENABLE_TARGET}" PRIVATE
    $<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:/analyze>

    # The analysis walks into every header a translation unit pulls in, the
    # standard library included, and reports on code that is not ours to fix.
    # The search paths the compiler brings along on its own are the ones named
    # as external here, as the paths this project adds arrive as ordinary
    # include arguments instead and so stay subject to analysis. The warning
    # level restates the one every other file already gets, because without a
    # level the compiler discards the rest of these options, and because the
    # diagnostics that are not from the analysis should not change at all
    $<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:/external:env:INCLUDE>
    $<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:/external:W4>
    $<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:/analyze:external->

    # A report file per translation unit is written alongside the object files
    # by default, which nothing here reads, as the findings are taken from the
    # build output the same way every other diagnostic is
    $<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:/analyze:autolog->

    # TODO: Remove this once the existing findings are addressed, so that a new
    # one fails the build like every other diagnostic this project turns on
    #
    # Promoting these to errors right away stops the build at the first library
    # that reports one, and the libraries that depend on it are then never
    # compiled, which hides the rest of the findings behind several rounds of
    # fixes before the first full list can be seen
    $<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:/analyze:WX->)
endfunction()
