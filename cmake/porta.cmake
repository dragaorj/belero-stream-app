# Linux e Mac: o mesmo código do Windows em cima da camada src/porta.
# Linux: precisa de libobs-dev, libsdl3-dev e libcairo2-dev. Mac: do OBS.app, e de sdl3 e cairo pelo pkg-config.
option(FYW_MEDIR "Ligar as medidas e as imagens de mentira dos testes" OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
pkg_check_modules(SDL3 REQUIRED IMPORTED_TARGET sdl3)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo-ft)

include(cmake/recursos.cmake)
# 200 e 201: as redes que recortam a pessoa. Voltam quando o fundo_px.cpp souber usar.
belero_recursos("${CMAKE_SOURCE_DIR}/src/app.rc" "${CMAKE_BINARY_DIR}/recursos.cpp" PULAR 200 201)

set(COMUNS main engine chat conta numeros nitido troca atraso arte caixa)
set(PORTA gdip janela sistema rede motor apps_px vidro_px musica_px fundo_px voice_px uso_px imagens_px editar_px)
list(TRANSFORM COMUNS PREPEND src/)
list(TRANSFORM COMUNS APPEND .cpp)
list(TRANSFORM PORTA PREPEND src/porta/)
list(TRANSFORM PORTA APPEND .cpp)
add_executable(BeleroStream ${COMUNS} ${PORTA} "${CMAKE_BINARY_DIR}/recursos.cpp")
# Os cabeçalhos com nome do Windows vêm antes de tudo.
target_include_directories(BeleroStream BEFORE PRIVATE src/porta/inc)
target_include_directories(BeleroStream PRIVATE src src/porta)
target_compile_definitions(BeleroStream PRIVATE UNICODE _UNICODE $<$<BOOL:${FYW_MEDIR}>:FYW_MEDIR>)
# O número do Belero Stream no login do Google. Fica num arquivo fora do repositório; sem ele, o botão não aparece.
include("${CMAKE_SOURCE_DIR}/deps/google.cmake" OPTIONAL)
if(GOOGLE_ID)
  target_compile_definitions(BeleroStream PRIVATE GOOGLE_ID="${GOOGLE_ID}" GOOGLE_CHAVE="${GOOGLE_CHAVE}")
endif()
# O compilador do Windows não aproveita estas duas regras do C++, e o código comum foi feito com ele.
target_compile_options(BeleroStream PRIVATE -fno-strict-aliasing -fwrapv -Wall -Wno-parentheses -Wno-unused-function
  -Wno-unused-variable -Wno-unused-but-set-variable -Wno-sign-compare -Wno-switch -Wno-reorder -Wno-unknown-pragmas -Wno-misleading-indentation)
target_link_libraries(BeleroStream PRIVATE PkgConfig::SDL3 PkgConfig::CAIRO Threads::Threads ${CMAKE_DL_LIBS})

if(APPLE)
  enable_language(OBJCXX)
  set(OBS_APP "/Applications/OBS.app" CACHE PATH "OBS.app com o motor")
  set(OBS_INC "${CMAKE_SOURCE_DIR}/deps/obs-studio/libobs" CACHE PATH "Cabeçalhos do libobs da mesma versão")
  # O libobs do Mac fala em objetos do sistema (id), que só existem em Objective-C++.
  set_source_files_properties(${COMUNS} ${PORTA} PROPERTIES LANGUAGE OBJCXX)
  set_target_properties(BeleroStream PROPERTIES OBJCXX_STANDARD 17 OBJCXX_STANDARD_REQUIRED ON MACOSX_BUNDLE ON OUTPUT_NAME "Belero Stream"
    BUILD_RPATH "${OBS_APP}/Contents/Frameworks" INSTALL_RPATH "@executable_path/../Frameworks"
    MACOSX_BUNDLE_BUNDLE_NAME "Belero Stream" MACOSX_BUNDLE_GUI_IDENTIFIER "com.belero.stream")
  target_compile_options(BeleroStream PRIVATE -ferror-limit=0)
  target_include_directories(BeleroStream PRIVATE "${OBS_INC}")
  target_compile_definitions(BeleroStream PRIVATE OBS_DIR_U8="${OBS_APP}")
  target_link_options(BeleroStream PRIVATE "-F${OBS_APP}/Contents/Frameworks")
  target_link_libraries(BeleroStream PRIVATE "-framework libobs" "-framework Cocoa" "-framework AVFoundation" "-framework CoreAudio" "-framework Carbon")
else()
  pkg_check_modules(OBS REQUIRED libobs)
  find_path(OBS_INC obs.h PATHS ${OBS_INCLUDE_DIRS} PATH_SUFFIXES obs REQUIRED)
  set(OBS_DIR "/usr" CACHE PATH "Onde o OBS está instalado")
  # Só a pasta e a biblioteca: as opções do pkg-config do libobs trazem -Werror e trocam o padrão do C++.
  target_include_directories(BeleroStream PRIVATE "${OBS_INC}")
  target_compile_definitions(BeleroStream PRIVATE OBS_DIR_U8="${OBS_DIR}")
  target_link_directories(BeleroStream PRIVATE ${OBS_LIBRARY_DIRS})
  target_link_libraries(BeleroStream PRIVATE ${OBS_LIBRARIES} atomic) # atomic: std::atomic<DockBox> tem 16 bytes
  # Setinha, janelas dos outros programas, atalhos e teclas no X11. Sem estas peças o janela.cpp avisa que não há.
  foreach(p x11 xext xfixes xtst xi xrandr xcomposite)
    string(TOUPPER ${p} P)
    pkg_check_modules(${P} IMPORTED_TARGET ${p})
    if(${P}_FOUND)
      target_link_libraries(BeleroStream PRIVATE PkgConfig::${P})
      target_compile_definitions(BeleroStream PRIVATE TEM_${P})
    endif()
  endforeach()
  set_target_properties(BeleroStream PROPERTIES OUTPUT_NAME belero-stream INSTALL_RPATH "$ORIGIN/motor/lib:$ORIGIN/../lib/belero-stream")
endif()
