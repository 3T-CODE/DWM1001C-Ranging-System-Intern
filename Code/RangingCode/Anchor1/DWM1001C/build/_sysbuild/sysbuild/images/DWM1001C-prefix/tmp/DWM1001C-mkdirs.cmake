# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/RangingCode/Anchor1/DWM1001C")
  file(MAKE_DIRECTORY "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/RangingCode/Anchor1/DWM1001C")
endif()
file(MAKE_DIRECTORY
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/RangingCode/Anchor1/DWM1001C/build/DWM1001C"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/RangingCode/Anchor1/DWM1001C/build/_sysbuild/sysbuild/images/DWM1001C-prefix"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/RangingCode/Anchor1/DWM1001C/build/_sysbuild/sysbuild/images/DWM1001C-prefix/tmp"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/RangingCode/Anchor1/DWM1001C/build/_sysbuild/sysbuild/images/DWM1001C-prefix/src/DWM1001C-stamp"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/RangingCode/Anchor1/DWM1001C/build/_sysbuild/sysbuild/images/DWM1001C-prefix/src"
  "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/RangingCode/Anchor1/DWM1001C/build/_sysbuild/sysbuild/images/DWM1001C-prefix/src/DWM1001C-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/RangingCode/Anchor1/DWM1001C/build/_sysbuild/sysbuild/images/DWM1001C-prefix/src/DWM1001C-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "C:/Users/Crypt/Documents/InternProject/UWB_Propject/Code/RangingCode/Anchor1/DWM1001C/build/_sysbuild/sysbuild/images/DWM1001C-prefix/src/DWM1001C-stamp${cfgdir}") # cfgdir has leading slash
endif()
