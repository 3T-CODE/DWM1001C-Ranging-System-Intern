cmake_minimum_required(VERSION 3.20.0) #[cite: 2]

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE}) #[cite: 2]
project(DWM1001C_UWB_Test) #[cite: 2]

# Khai báo đường dẫn chứa file header thư viện của bạn
target_include_directories(app PRIVATE lib/test) #[cite: 2]

# Thêm file mã nguồn (source) của thư viện vào danh sách biên dịch chung với main.c
target_sources(app PRIVATE 
    src/main.c #[cite: 2]
    src/test.c
)