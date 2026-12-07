cmake_minimum_required(VERSION 3.16)

# Nome do projeto
project(ImageSegmentation LANGUAGES CXX)

# Padrão C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Localizar OpenCV
find_package(OpenCV REQUIRED COMPONENTS
    core
    imgcodecs
    imgproc
)

# Diretório dos headers
include_directories(
    ${PROJECT_SOURCE_DIR}/include
    ${OpenCV_INCLUDE_DIRS}
)

# Arquivos-fonte
set(SOURCES
    src/main.cpp
    src/Image.cpp
    src/Graph.cpp
    src/DSU.cpp
    src/Felzenszwalb.cpp
    src/SegmentationUtils.cpp
    src/Cousty.cpp
)

# Executável
add_executable(${PROJECT_NAME} ${SOURCES})

# Vincular OpenCV
target_link_libraries(${PROJECT_NAME}
    PRIVATE
    ${OpenCV_LIBS}
)

# Executavel da IFT
add_executable(IFTSegmentation
    src/main_IFT.cpp
    src/Image.cpp
    src/Graph.cpp
    src/SegmentationUtils.cpp
    src/IFT.cpp
    src/SeedGenerator.cpp
)

target_link_libraries(IFTSegmentation
    PRIVATE
    ${OpenCV_LIBS}
)