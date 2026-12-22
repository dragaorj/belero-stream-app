# Põe dentro do programa os arquivos que o app.rc lista (letras, textos, idiomas e ícones) e gera PxRecurso.
# O app.rc continua sendo a única lista; no Windows quem lê é o compilador de recursos.
function(belero_recursos rc saida)
  cmake_parse_arguments(R "" "" "PULAR" ${ARGN})
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${rc}")
  get_filename_component(pasta "${rc}" DIRECTORY)
  file(STRINGS "${rc}" linhas REGEX "^[0-9]+ (ICON|RCDATA) \"" ENCODING UTF-8)
  set(asm "")
  set(fora "")
  set(casos "")
  set(deps "")
  foreach(l IN LISTS linhas)
    if(NOT l MATCHES "^([0-9]+) (ICON|RCDATA) \"([^\"]+)\"")
      message(FATAL_ERROR "app.rc: linha que não entendi: ${l}")
    endif()
    set(id ${CMAKE_MATCH_1})
    get_filename_component(f "${CMAKE_MATCH_3}" ABSOLUTE BASE_DIR "${pasta}")
    if(id IN_LIST R_PULAR)
      continue()
    endif()
    if(NOT EXISTS "${f}")
      message(FATAL_ERROR "app.rc: falta o arquivo ${f}")
    endif()
    list(APPEND deps "${f}")
    string(APPEND asm "ARQ(${id}, \"${f}\")\n")
    string(APPEND casos "\tcase ${id}: n = px_r${id}_fim - px_r${id}; return px_r${id};\n")
  endforeach()
  set(txt "// Gerado por cmake/recursos.cmake a partir do app.rc. Não edite.
#include <cstddef>
#ifdef __APPLE__
#define SEC \".section __DATA,__const\\n\"
#define NOME(s) \"_\" s
#define FIM \".text\\n\"
#else
#define SEC \".section .rodata,\\\"a\\\"\\n\"
#define NOME(s) s
#define FIM \".previous\\n\"
#endif
#define ARQ(i, f) \\
	__asm__(SEC \".balign 16\\n.globl \" NOME(\"px_r\" #i) \"\\n\" NOME(\"px_r\" #i) \":\\n.incbin \\\"\" f \"\\\"\\n.globl \" NOME(\"px_r\" #i \"_fim\") \"\\n\" NOME(\"px_r\" #i \"_fim\") \":\\n.byte 0\\n\" FIM); \\
	extern \"C\" __attribute__((visibility(\"hidden\"))) const unsigned char px_r##i[], px_r##i##_fim[];
${asm}const void *PxRecurso(int id, size_t &n)
{
	switch (id) {
${casos}	}
	n = 0;
	return nullptr;
}
")
  file(CONFIGURE OUTPUT "${saida}" CONTENT "${txt}" @ONLY)
  set_source_files_properties("${saida}" PROPERTIES OBJECT_DEPENDS "${deps}")
endfunction()
