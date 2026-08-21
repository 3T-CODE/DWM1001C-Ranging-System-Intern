# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/my_blinky")
  file(MAKE_DIRECTORY "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/my_blinky")
endif()
file(MAKE_DIRECTORY
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/my_blinky/build/my_blinky"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/my_blinky/build/_sysbuild/sysbuild/images/my_blinky-prefix"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/my_blinky/build/_sysbuild/sysbuild/images/my_blinky-prefix/tmp"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/my_blinky/build/_sysbuild/sysbuild/images/my_blinky-prefix/src/my_blinky-stamp"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/my_blinky/build/_sysbuild/sysbuild/images/my_blinky-prefix/src"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/my_blinky/build/_sysbuild/sysbuild/images/my_blinky-prefix/src/my_blinky-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/my_blinky/build/_sysbuild/sysbuild/images/my_blinky-prefix/src/my_blinky-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/my_blinky/build/_sysbuild/sysbuild/images/my_blinky-prefix/src/my_blinky-stamp${cfgdir}") # cfgdir has leading slash
endif()
