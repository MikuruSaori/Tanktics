cmake_minimum_required(VERSION 3.22)
project(TankticsAndroid LANGUAGES C CXX)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory("${TANKTICS_SDL_SOURCE}" "${CMAKE_BINARY_DIR}/sdl")
add_library(main SHARED ../native-prototype/main.cpp ../native-prototype/world-preview.cpp ../native-prototype/platform-mobile.cpp ../native-prototype/platform-android-media.cpp)
target_compile_features(main PRIVATE cxx_std_17)
target_compile_definitions(main PRIVATE TANKTICS_WORLD_LIBRARY)
target_compile_options(main PRIVATE -O2 -gline-tables-only)
target_link_libraries(main PRIVATE SDL3::SDL3 android log)

option(TANKTICS_COOP_LAN "Compile LAN campaign co-op" OFF)
include("${CMAKE_CURRENT_SOURCE_DIR}/../native-prototype/coop-lan-build.cmake")
tanktics_enable_coop(main)

if(TANKTICS_COOP_INVITE_ORIGIN)
    if(NOT TANKTICS_COOP_LAN)
        message(FATAL_ERROR "Internet invites require the co-op campaign build")
    endif()
    set(rtc "${TANKTICS_COOP_DEPS}/libdatachannel-0.25.0")
    set(deps "${TANKTICS_COOP_DEPS}/coop-webrtc-build")
    set(tls "${deps}/android-prefix")
    target_compile_definitions(main PRIVATE TANKTICS_COOP_INVITES TANKTICS_COOP_DEFLATE RTC_STATIC CURL_STATICLIB
        TANKTICS_COOP_DEFAULT_INVITE_ORIGIN="${TANKTICS_COOP_INVITE_ORIGIN}")
    target_include_directories(main PRIVATE "${rtc}/include" "${rtc}/deps/json/include"
        "${TANKTICS_COOP_DEPS}/curl-8.24.0/include" "${tls}/include")
    set(rtc_build "${deps}/android-rtc")
    if(TANKTICS_COOP_MEDIA_BUILD)
        set(rtc_build "${TANKTICS_COOP_MEDIA_BUILD}")
        target_compile_definitions(main PRIVATE TANKTICS_COOP_MEDIA RTC_ENABLE_MEDIA=1)
        set(rtc_media_libraries "${rtc_build}/deps/libsrtp/libsrtp2.a")
    endif()
    target_link_libraries(main PRIVATE z
        "${rtc_build}/libdatachannel-static.a"
        ${rtc_media_libraries}
        "${rtc_build}/deps/libjuice/libjuice-static.a"
        "${rtc_build}/deps/usrsctp/usrsctplib/libusrsctp.a"
        "${deps}/android-curl/lib/libcurl.a"
        "${tls}/lib/libmbedtls.a" "${tls}/lib/libmbedx509.a" "${tls}/lib/libmbedcrypto.a"
        "${tls}/lib/libeverest.a" "${tls}/lib/libp256m.a")
endif()
