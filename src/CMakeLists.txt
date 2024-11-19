set(library_name rt_lib)
add_src_lib(
    ${library_name} ecat_master.cpp ecat_slave.cpp
    # ecat_utils.cpp fft.cpp
    rt_thread.cpp timer_rt_thread.cpp)
add_src_exe(${CMAKE_CURRENT_LIST_DIR} ${library_name} LINK_LIBS rt_lib)

target_link_libraries(${library_name} PUBLIC libevl::libevl libigh::libigh)
