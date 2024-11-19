function(package_import_libevl)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(evl REQUIRED IMPORTED_TARGET evl)
    add_library(libevl::libevl ALIAS PkgConfig::evl)
endfunction()

package_import_libevl()

if(NOT TARGET libevl::libevl)
    add_library(libevl::libevl INTERFACE IMPORTED)
    target_compile_definitions(libevl::libevl INTERFACE NO_EVL_THREAD)
    message("no libevl")
endif()
