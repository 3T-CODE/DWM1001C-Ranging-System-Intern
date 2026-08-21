# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/DWM1001C_Blinky")
  file(MAKE_DIRECTORY "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/DWM1001C_Blinky")
endif()
file(MAKE_DIRECTORY
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/DWM1001C_Blinky/build/DWM1001C_Blinky"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/DWM1001C_Blinky/build/_sysbuild/sysbuild/images/DWM1001C_Blinky-prefix"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/DWM1001C_Blinky/build/_sysbuild/sysbuild/images/DWM1001C_Blinky-prefix/tmp"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/DWM1001C_Blinky/build/_sysbuild/sysbuild/images/DWM1001C_Blinky-prefix/src/DWM1001C_Blinky-stamp"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/DWM1001C_Blinky/build/_sysbuild/sysbuild/images/DWM1001C_Blinky-prefix/src"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/DWM1001C_Blinky/build/_sysbuild/sysbuild/images/DWM1001C_Blinky-prefix/src/DWM1001C_Blinky-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/DWM1001C_Blinky/build/_sysbuild/sysbuild/images/DWM1001C_Blinky-prefix/src/DWM1001C_Blinky-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/DWM1001C_Blinky/build/_sysbuild/sysbuild/images/DWM1001C_Blinky-prefix/src/DWM1001C_Blinky-stamp${cfgdir}") # cfgdir has leading slash
endif()
