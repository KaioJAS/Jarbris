# Todos os alvos de teste do projeto. Começam como stubs na E01 (ver E01 T01.5) e
# são preenchidos na etapa do módulo. Ao criar um novo test_*.c numa etapa
# futura, acrescente o nome nesta lista — senão ele nunca compila nem roda.
foreach(t board piece srs bag scoring gravity lock input game)
  add_executable(test_${t} test_${t}.c)
  target_link_libraries(test_${t} PRIVATE jarbris_core)
  add_test(NAME ${t} COMMAND test_${t})
endforeach()
