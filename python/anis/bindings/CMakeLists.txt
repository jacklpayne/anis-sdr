# Copyright 2020 Free Software Foundation, Inc.
#
# This file is part of GNU Radio
#
# SPDX-License-Identifier: GPL-3.0-or-later
#

########################################################################
# Check if there is C++ code at all
########################################################################
if(NOT anis_sources)
    MESSAGE(STATUS "No C++ sources... skipping python bindings")
    return()
endif(NOT anis_sources)

########################################################################
# Check for pygccxml
########################################################################
GR_PYTHON_CHECK_MODULE_RAW(
    "pygccxml"
    "import pygccxml"
    PYGCCXML_FOUND
    )

include(GrPybind)

########################################################################
# Python Bindings
########################################################################

list(APPEND anis_python_files
    narrowband_interference_source_python.cc
    adaptive_notch_filter_python.cc python_bindings.cc)

GR_PYBIND_MAKE_OOT(anis
   ../../..
   gr::anis
   "${anis_python_files}")

# copy in bindings .so file for use in QA test module
add_custom_target(
  copy_bindings_for_tests ALL
  COMMAND
    ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_BINARY_DIR}/*.so"
    ${CMAKE_BINARY_DIR}/test_modules/gnuradio/anis/
  DEPENDS anis_python)

install(TARGETS anis_python DESTINATION ${GR_PYTHON_DIR}/gnuradio/anis COMPONENT pythonapi)
