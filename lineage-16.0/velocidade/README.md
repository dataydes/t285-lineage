# Velocidade: compilar os aplicativos mais usados

A ROM traz 101 aplicativos e nenhum dos principais (interface, tela inicial, teclado, configurações,
navegador) vem com código compilado. O Android os traduz enquanto rodam, o que pesa neste processador.

`t285-velocidade.sh` roda uma vez, 2 minutos depois de ligar. Ele compila 11 aplicativos com o
compilador do próprio Android (`cmd package compile -m speed`). O resultado fica em
`t285-velocidade.txt`, na memória interna.

Até o teste 8, ele também abria Configurações, navegador e Galeria três vezes cada, antes e depois, para
medir o ganho. Numa instalação do zero, parecia que o tablet abria telas sozinho. A medição foi retirada.

Para desfazer: crie a pasta `t285-velocidade-desfazer` na memória interna e reinicie.

O outro peso encontrado no relatório foi o Bluetooth reiniciando a cada 8 segundos (45 vezes no
registro), tratado em `hal-shims/`. Não havia sinal de falta de memória (748 MB livres) nem de
processador preso em frequência baixa (chega a 1,5 GHz).
