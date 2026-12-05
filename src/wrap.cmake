# Usage cmake -P wrap.cmake infile.glsl outfile.glsl.h
file(READ "${CMAKE_ARGV3}" FILE_CONTENT)
file(WRITE "${CMAKE_ARGV4}" "R\"\(\n${FILE_CONTENT}\)\"\n")
