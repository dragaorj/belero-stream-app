cmake_minimum_required(VERSION 3.20)
project(BeleroStream LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT WIN32)
  include(cmake/porta.cmake)
  return()
endif()
enable_language(RC)

# OBS instalado no PC: o app usa o obs.dll e os plugins dele.
set(OBS_DIR "C:/Program Files/obs-studio" CACHE PATH "Pasta do OBS instalado")
set(OBS_SRC "${CMAKE_SOURCE_DIR}/deps/obs-studio/libobs")

add_executable(BeleroStream WIN32 src/main.cpp src/engine.cpp src/chat.cpp src/conta.cpp src/numeros.cpp src/musica.cpp src/apps.cpp src/uso.cpp src/imagens.cpp src/fundo.cpp src/nitido.cpp src/vidro.cpp src/troca.cpp src/atraso.cpp src/arte.cpp src/caixa.cpp src/voice.cpp src/editar.cpp src/app.rc src/app.manifest)
target_include_directories(BeleroStream PRIVATE "${OBS_SRC}")
target_compile_definitions(BeleroStream PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN
  OBS_DIR_U8="${OBS_DIR}")
target_compile_options(BeleroStream PRIVATE /utf-8 /W3 /wd4996 /EHsc /MP /bigobj)
target_link_libraries(BeleroStream PRIVATE "${CMAKE_SOURCE_DIR}/deps/lib/obs.lib"
  delayimp pdh psapi comdlg32 crypt32 dwmapi gdiplus ws2_32 ole32 shell32 shlwapi strmiids windowsapp)
# O número do Belero Stream no login do Google. Fica num arquivo fora do repositório; sem ele, o botão não aparece.
include("${CMAKE_SOURCE_DIR}/deps/google.cmake" OPTIONAL)
if(GOOGLE_ID)
  target_compile_definitions(BeleroStream PRIVATE GOOGLE_ID="${GOOGLE_ID}" GOOGLE_CHAVE="${GOOGLE_CHAVE}")
endif()
# obs.dll só é carregado depois que o app aponta para a pasta do OBS.
target_link_options(BeleroStream PRIVATE /DELAYLOAD:obs.dll /MAP)

# O OBS procura estes ajudantes ao lado do programa: clipes e codificação na placa de vídeo.
foreach(helper obs-ffmpeg-mux obs-nvenc-test obs-amf-test obs-qsv-test)
  if(EXISTS "${OBS_DIR}/bin/64bit/${helper}.exe")
    add_custom_command(TARGET BeleroStream POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${OBS_DIR}/bin/64bit/${helper}.exe" "$<TARGET_FILE_DIR:BeleroStream>")
  endif()
endforeach()

# A Simone com IA: um programa à parte, na pasta "simone" ao lado do app. As bibliotecas vêm de deps/simone/bin.
add_executable(BeleroSimone WIN32 src/simone/simone.cpp src/simone/simone.rc src/simone/simone.manifest)
target_include_directories(BeleroSimone PRIVATE deps/simone/include src)
target_compile_definitions(BeleroSimone PRIVATE UNICODE _UNICODE)
target_compile_options(BeleroSimone PRIVATE /utf-8 /W3 /EHsc /O2)
target_link_libraries(BeleroSimone PRIVATE ole32 winmm winhttp bcrypt normaliz user32 advapi32)
target_link_options(BeleroSimone PRIVATE /ENTRY:wmainCRTStartup)
set_target_properties(BeleroSimone PROPERTIES RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/Release/simone")
add_custom_command(TARGET BeleroSimone POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
  "${CMAKE_SOURCE_DIR}/deps/simone/bin" "$<TARGET_FILE_DIR:BeleroSimone>")
