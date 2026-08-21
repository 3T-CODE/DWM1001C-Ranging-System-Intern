cmake_minimum_required(VERSION 3.20.0) 

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE}) 
project(DWM1001C_UWB_ANCHOR1) 

# Khai báo đường dẫn chứa thư mục lib (chứa cả test.h và DW1000_I.h)
target_include_directories(app PRIVATE lib) 

# Thêm mã nguồn của thư viện vào danh sách biên dịch chung với main.c
target_sources(app PRIVATE 
    src/main.c 
    src/test.c
    src/DW1000_I.c
)