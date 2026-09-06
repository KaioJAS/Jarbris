# Todos os alvos de teste do projeto. Começam como stubs na E01 (ver E01 T01.5) e
# são preenchidos na etapa do módulo. Ao criar um novo test_*.c numa etapa
# futura, acrescente o nome nesta lista — senão ele nunca compila nem roda.
foreach(t board piece srs bag scoring gravity lock input game tween shake particles)
  add_executable(test_${t} test_${t}.c)
  target_link_libraries(test_${t} PRIVATE jarbris_core)
  add_test(NAME ${t} COMMAND test_${t})
endforeach()

# storage.c vive em jarbris_storage (não jarbris_core) — ver CMakeLists.txt
# raiz. Só ele, sem SDL, pra rodar em ctest puro (E11 T11.6).
add_executable(test_storage test_storage.c)
target_link_libraries(test_storage PRIVATE jarbris_storage)
add_test(NAME storage COMMAND test_storage)
