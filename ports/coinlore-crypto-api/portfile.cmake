vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO coinlore/coinlore-crypto-api-cpp
    REF "v${VERSION}"
    SHA512 566f361c02613748ba4874eb439b2252ab73f4544633dd0714d699decfebe603280d2db4653fdbbcea8dd41e7e6c1a1c6d0a8f3aae27d1d34777e36abe074b03
    HEAD_REF main
)

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        -DCOINLORE_BUILD_TESTS=OFF
        -DCOINLORE_BUILD_EXAMPLES=OFF
)
vcpkg_cmake_install()
vcpkg_cmake_config_fixup(CONFIG_PATH lib/cmake/coinlore-crypto-api)

file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include")
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/usage" DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE")
