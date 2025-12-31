find_package(PkgConfig)

PKG_CHECK_MODULES(PC_GR_ANIS gnuradio-anis)

FIND_PATH(
    GR_ANIS_INCLUDE_DIRS
    NAMES gnuradio/anis/api.h
    HINTS $ENV{ANIS_DIR}/include
        ${PC_ANIS_INCLUDEDIR}
    PATHS ${CMAKE_INSTALL_PREFIX}/include
          /usr/local/include
          /usr/include
)

FIND_LIBRARY(
    GR_ANIS_LIBRARIES
    NAMES gnuradio-anis
    HINTS $ENV{ANIS_DIR}/lib
        ${PC_ANIS_LIBDIR}
    PATHS ${CMAKE_INSTALL_PREFIX}/lib
          ${CMAKE_INSTALL_PREFIX}/lib64
          /usr/local/lib
          /usr/local/lib64
          /usr/lib
          /usr/lib64
          )

include("${CMAKE_CURRENT_LIST_DIR}/gnuradio-anisTarget.cmake")

INCLUDE(FindPackageHandleStandardArgs)
FIND_PACKAGE_HANDLE_STANDARD_ARGS(GR_ANIS DEFAULT_MSG GR_ANIS_LIBRARIES GR_ANIS_INCLUDE_DIRS)
MARK_AS_ADVANCED(GR_ANIS_LIBRARIES GR_ANIS_INCLUDE_DIRS)
