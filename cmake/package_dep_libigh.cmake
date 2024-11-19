function(package_import_libigh)
    find_package(ethercat CONFIG REQUIRED)
    add_library(libigh::libigh ALIAS EtherLab::ethercat)
endfunction()

package_import_libigh()
