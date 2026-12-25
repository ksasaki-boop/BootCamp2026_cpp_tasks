# CMakeのバージョンを設定
cmake_minimum_required(VERSION 3.17)

# プロジェクト名と使用する言語を設定
project(BootCamp2026_cpp)
set(CMAKE_CXX_STANDARD 14)

# 実行ファイルの作成（1つ目は実行ファイルの名前，2つ目以降はソースファイルやヘッダファイルなど）
add_executable(
        Hello_world #実行ファイル名
        Hello_world/HelloWorld.cpp #ソースファイルのパス
)

#Todo 課題2　実行ファイルをコンパイルできるようにしてください(上記を参考に)


#Todo 課題3　実行ファイルをコンパイルできるようにしてください(上記を参考に)
add_executable(
        csv_Output
        csv_Output/csv_Output.cpp
        csv_Output/crlserial2026.hpp
)
# std::threadを使うためのライブラリ
find_package(Threads REQUIRED)
target_link_libraries(csv_Output Threads::Threads)
# VisualStudioでUTF-8の日本語コメントを正しく読むための設定
if(MSVC)
    target_compile_options(csv_Output PRIVATE /utf-8)
endif()
