# Projeto Microcontroladores 2

Dupla: 
Henrique Isonaka - NUSP:17972455
Pedro Domingues - NUSP:17918742 

OBS: O VSCODE do Pedro não está funcionando apropriadamente, então, para esta atividade, todos os testes e commits foram feitos a partir do VSCODE do Henrique, mesmo todos os testes tendo sido feitos em dupla.

Todos os códigos do projeto estão na página “CodigosDoProjeto” no github

Link github: https://github.com/HenriqueIsonaka/Atividade-UART

OBS: gifs dos testes disponíveis no github

## Atividade Controle de LEDs pela UART

O código foi feito a partir de um modo orientado à interrupção da UART0. Como a função de leitura da UART0 só conseguia ler 1 byte a cada vez que era chamada, foi necessário fazer com que a cada byte que fosse recebido,  a função de interrupção fosse executada uma vez, sendo que quando fossem completados 6 bytes, seria  executado um trecho de compreensão desses dados enviados, que seriam tratados como um pacote, sendo eles armazenados em um buffer.

O ID escolhido pela placa foi 3 (ou 0b10)

Os LEDs e seus estados no pacote foram armazenados em dois buffers, LEDs[] e cores[], para ser possível saber se um LED executaria ou não a ação selecionada no pacote na hora que em que ela fosse executada.

Na parte de compreensão do pacote  são determinados os estados de cada LED e o valor esperado pelo CHECK. Na primeira etapa, se o valor do byte do LED for zero, ele não responderá à ação selecionada no pacote, mas se ele for  qualquer outro valor, ele a realizará. Na segunda etapa, é calculado valor esperado de checagem na hora de terminar de escrever o pacote, que, em binário, são 3 zeros seguidos do xor do quinto byte, seguido do xor do quarto byte, seguido do xor do terceiro byte, seguido do xor do segundo byte, seguido do xor do primeiro byte do pacote. Para determinar é necessário verificar se o valor do byte é 0 ou 256. Se ele for, o valor do xor é 0, e se ele não for, o valor do xor é 1.


Se o ID não for o da placa, a placa não terá alterações no LED e será imprimida a mensagem "ERRO: ID não identificado!". Se o CHECK estiver incorreto, a placa também não terá alterações no LED e será imprimida a mensagem "ERRO: CHECK incorreto!".
Caso nenhum desses casos aconteça, os LEDs com bytes de valores diferentes de zero realizarão a ação selecionada, sendo isso feito a partir de um for que só executa a ação dos LEDs que tiverem o valor de 1 em seu correspondente no vetor cores[]. É importante destacar que se o valor do byte da ação não corresponder a nenhum dos valores de 1 a 5, a placa também não terá alterações no LED, porém não aparecerá nenhuma mensagem de erro.

Alguns exemplos de funcionamento:

<img width="426" height="240" alt="id" src="https://github.com/user-attachments/assets/ccca4c11-3353-4853-b337-214820dceea6" />

ERRO de ID não identificado.

<img width="426" height="240" alt="CHECK" src="https://github.com/user-attachments/assets/5e80fda9-803d-4d02-9703-3e75c644e8e3" />

ERRO de CHECK incorreto.

<img width="426" height="240" alt="Ligar" src="https://github.com/user-attachments/assets/1b08ae44-8292-45f4-9249-d6b71b3b9dbf" />

Ação de ligar com LEDs azul e verde selecionados.

<img width="426" height="240" alt="toggle" src="https://github.com/user-attachments/assets/491b4595-0586-4215-aa9b-8bb96c42ccc3" />

Ação de toggle com LEDs vermelho e azul selecionados.

<img width="426" height="240" alt="1s" src="https://github.com/user-attachments/assets/605322b9-a986-4471-af97-10eefff1501e" />

Ação de piscar por 1 segundo com todos os LEDs selecionados (por problemas da câmera, LED branco ficou muito rosa).

### Refacção por meio de pooling

O código foi posteriormente refeito trocando a implementação da UART com interrupção para uma implementação com pooling.  A refacção visou fazer com que o microcontrolador só reagisse ao envio de pacotes com 6 bytes de uma vez, sendo que os bytes que não participassem de um pacote desses seriam tratados como pacotes a serem descartados.  Esse descarte faria com que eles não afetassem os pacotes que seriam enviados em seguida, problema grave que ocorria no código anterior.

O protocolo de interpretação dos pacotes permaneceu o mesmo, sendo que só a forma de identificar se um pacote chegou ao microcontrolador foi aprimorada.

Os motivos para a refacção por meio de pooling foram a descoberta de problemas de implementação do timeout na implementação por interrupção e a constatação de que a UART0 da placa frdm kl25z não tinha FIFO de hardware, ou seja, uart_fifo_read, só conseguiria ler um byte por vez, o que dificultaria a leitura de pacotes completos em uma ISR.

No código atual, a função main fica em um looping de esperar os dados serem recebidos por pooling até que o buffer de 6  bytes, que é o pacote de dados, seja preenchido. Se o pooling ficar mais de 50ms sem receber dados enquanto um pacote estiver sendo preenchido, ou seja, se um envio de dados não estiver com um número de bytes de um pacote completo, o pacote é descartado e a mensagem “ERRO: Pacote incompleto descartado” é impressa. Caso o pacote esteja completo, ele é interpretado pelo microcontrolador, que manipula os seus LEDs de acordo com os dados dele da mesma forma que no código anterior.

## Atividade Echo Bot

Nesta atividade era necessário realizar a implementação de um código baseado no código do Echo Bot, que foi fornecido. O código original tratava da comunicação entre o computador e o microcontrolador, sendo que a implementação deveria envolver a comunicação entre dois microcontroladores.

Configurações necessárias: Foi necessário habilitar a porta E do microcontrolador e habilitar a UART 1 no .overlay para utilizar os pinos  RX e TX dessa UART. Para realizar os testes, é necessário conectar as duas placas frdm ao computador e ligá-las por meio de jumpers, conectando o TX(PTE0) no RX(PTE1) da outra e conectando os terras de ambas.

Foram realizadas duas implementações, uma vez que o enunciado da atividade ficou ambíguo para os membros do grupo: uma com 2 microcontroladores principais e outra com 1 microcontrolador principal e outro de suporte.

### Primeira implementação: dois microcontroladores principais (2 main)

Foi criado um código, que foi denominado como principal (main), que recebe as informações passadas pela UART0 no canal RX, formata elas em mensagens de no máximo 32 caracteres, armazena elas em uma fila de 10 mensagens e manda elas para o canal TX da UART1. Nesse mesmo código, de modo semelhante, as informações passadas pela UART1 no canal RX são formatadas em mensagens de no máximo 32 caracteres, armazenadas em uma fila de 10 mensagens e mandadas para o canal TX da UART0. Também foi programado para o LED da placa trocar de estado quando o RX da UART1 colocar alguma mensagem na fila, para facilitar a identificação de problemas no funcionamento.

Além disso, para que linhas vazias fossem ignoradas, foi necessário modificar levemente os critérios de leitura das mensagens do código original.

Esse código foi implementado em ambos os microcontroladores, sendo que o funcionamento normal dele seria: enviar os dados do computador para um dos microcontroladores; esse microcontrolador converte esses dados em uma mensagem de no máximo 32 caracteres e coloca ela em um fila de no máximo 10 mensagens; essa mensagem é enviada para o outro microcontrolador; esse último microcontrolador converte esses dados em uma mensagem de no máximo 32 caracteres e coloca ela em uma fila de no máximo 10 mensagens e envia de volta para o computador. Dessa forma, a mensagem enviada pelo serial monitor de um microcontrolador retorna pelo serial monitor do outro.

<ins> CT1 - Eco Básico (TEB) 1->2<ins> 
- Entrada: pato\r (pelo serial monitor do microcontrolador 1)
- Saída: Echo: pato (pelo serial monitor do microcontrolador 2)
- Critério de aceitação: Mensagem que é imprimida pelo serial monitor do microcontrolador 2 é “Echo: ” com a mesma mensagem enviada pelo serial monitor do microcontrolador 1.

<ins> CT1 - Eco Básico (TEB) 2->1 <ins>
- Entrada: ganso\r (pelo serial monitor do microcontrolador 2)
- Saída: Echo: ganso (pelo serial monitor do microcontrolador 1)
- Critério de aceitação: Mensagem que é imprimida pelo serial monitor do microcontrolador 1 é “Echo: ” com a mesma mensagem enviada pelo serial monitor do microcontrolador 2.

<ins>CT2 - Linha Vazia (TLV) 1->2 ou 2->1 <ins>
- Entrada: \r
- Saída: (nada)
- Critério de aceitação: Nenhuma mensagem é imprimida em nenhum dos serial monitors.


<ins> CT3 - Linha Longa (TLL) 1->2 <ins>
- Entrada: abcdefghijklmnopqrstuvwxyz0123456789\r (pelo serial monitor do microcontrolador 1)
- Saída: Echo: abcdefghijklmnopqrstuvwxyz01234 (pelo serial monitor do microcontrolador 2)
- Critérios de aceitação: Mensagem que é imprimida pelo serial monitor do microcontrolador 2 é “Echo: ” com a mesma mensagem enviada pelo serial monitor do microcontrolador 1 até o 32º  caractere. Os caracteres depois dele são perdidos, pois estouram o limite de tamanho da mensagem.

<ins> CT3 - Linha Longa (TLL) 2->1 <ins>
- Entrada: 1234567890qwertyuiopasdfghjklçzxcvbnm\r (pelo serial monitor do microcontrolador 2)
- Saída: Echo: 1234567890qwertyuiopasdfghjklç (pelo serial monitor do microcontrolador 1)
- Critérios de aceitação: Mensagem que é imprimida pelo serial monitor do microcontrolador 1 é “Echo: ” com a mesma mensagem enviada pelo serial monitor do microcontrolador 2 até o 32º  caractere. Os caracteres depois dele são perdidos, pois estouram o limite de tamanho da mensagem.

### Segunda implementação: um microcontrolador principal e um secundário (1 main 1 sup)

Foi criado um segundo código, determinado como secundário ou de suporte, para o segundo microcontrolador para que ele trabalhe em conjunto com o primeiro microcontrolador, que tem o código principal descrito anteriormente. Esse microcontrolador de suporte  recebe a mensagem pela UART1 e transmite os seus caracteres pela UART0 e UART1, atuando como um echo bot para o microcontrolador primário ao mesmo tempo que também envia essas informações para o seu serial monitor no computador. É importante destacar que esse microcontrolador secundário não recebe dados diretamente da UART0, apenas da UART1.

O funcionamento normal desse código, portanto, seria: o computador envia dados para o microcontrolador principal através da UART0; o microcontrolador principal converte esses dados em uma mensagem de no máximo 32 caracteres e coloca ela em uma fila de no máximo 10 mensagens; o microcontrolador principal envia essa mensagem para o microcontrolador de suporte através da UART1; o microcontrolador de suporte envia cada um desses caracteres da mensagem tanto para o computador pela UART0 como para o microcontrolador principal através da UART1; o microcontrolador principal novamente converte esses caracteres em uma mensagem e coloca ela em uma fila de mensagem; o microcontrolador principal envia essa mensagem para o computador através da UART0.

<ins> CT1 - Eco Básico (TEB) <ins>
- Entrada: abacaxi\r
- Saída: abacaxi (serial monitor do microcontrolador de suporte) | Echo: abacaxi(serial monitor do microcontrolador principal)
- Critérios de aceitação: Mensagem que é imprimida pelo serial monitor do microcontrolador secundário é a mesma mensagem enviada ao microcontrolador principal.  Mensagem que é imprimida pelo serial monitor do microcontrolador principal é “Echo: ” com a mesma mensagem enviada a ele.

<ins>CT2 - Linha Vazia (TLV) <ins>
- Entrada: \r
- Saída: (nada)
- Critérios de aceitação: Nenhuma mensagem é imprimida em nenhum dos serial monitors.

<ins>CT3 - Linha Longa (TLL) <ins>
- Entrada: abcdefghijklmnopqrstuvwxyz0123456789\r
- Saída:  abcdefghijklmnopqrstuvwxyz01234 (serial monitor do microcontrolador de suporte) | Echo:  abcdefghijklmnopqrstuvwxyz01234 (serial monitor do microcontrolador principal)
- Critérios de aceitação: Mensagem que é imprimida pelo serial monitor do microcontrolador secundário é a mesma mensagem enviada ao microcontrolador principal até o 32º  caractere (os caracteres depois dele são perdidos, pois estouram o limite de tamanho da mensagem).  Mensagem que é imprimida pelo serial monitor do microcontrolador principal é “Echo: ” com a mesma mensagem enviada a ele até o 32º  caractere (os caracteres depois dele são perdidos, pois estouram o limite de tamanho da mensagem).

## Atividade Async API

Não foi possível realizar a atividade Async API porque, apesar de a UART0 da FRDM-KL25Z suportar o modo assíncrono,  o driver no Zephyr desse microcontrolador não possui suporte implementado para a UART_ASYNC_API. Dessa forma não é possível utilizar o modo assíncrono nessa placa por meio zephyr.

Evidência da falha: 
<img width="1600" height="1200" alt="WhatsApp Image 2026-12-07 at 18 22 36 (2)" src="https://github.com/user-attachments/assets/574fc4be-a6a7-4596-92d9-2c51249f0d86" />


Ao tentar rodar o código original do Async API no microcontrolador, o serial monitor registra esses logs de erro -134, ou seja, erros de -ENOTSUP/ Operation not supported, que indicam que o driver da KL25Z no zephyr não consegue executar uart_tx.

Além disso, a placa FRDM-KL25Z não consta como uma das placas suportadas para o código fornecido do Async API (não aparece em boards ao verificar a pasta do código no github), o que suporta a ideia de que ela não é capaz de utilizar esse modo de UART.

## Atividade Sincronismo por Botão

Nesta atividade foi desenvolvido um código para uma situação em que as duas placas frdm possuem um barramento compartilhado, sendo que elas devem ser sincronizadas para que uma transmita dados enquanto a outra recebe e essa outra transmita dados enquanto a primeira recebe.

Na implementação, foi estabelecido que o microcontrolador, determinado como microcontrolador 2 enviaria dados (a mensagem “Enviando dados”) para o outro microcontrolador, estabelecido como microcontrolador 1,  infinitamente até que o botão fosse apertado. Quando isso acontecesse, o microcontrolador 2 pararia de enviar dados e o microcontrolador 1 enviaria uma mensagem “Botão apertado”, que seria recebida para o microcontrolador 2. Depois disso, o código voltaria ao seu funcionamento padrão, com o microcontrolador 2 enviando dados infinitamente para o microcontrolador 1. Esse comportamento seria observado por meio do serial monitor dos dois microcontroladores, já que, cada mensagem recebida por cada microcontrolador também seria enviada pela UART0 para o computador.

OBS: Por compartilharem o mesmo barramento e o código não ter um mecanismo de sincronismo mais completo, acaba que às vezes uma mensagem de um microcontrolador acaba interferindo em outra.

<img width="1200" height="1600" alt="WhatsApp Image 2026-12-07 at 23 25 31" src="https://github.com/user-attachments/assets/79a2dba0-ab99-49ab-8616-73808e37196f" />
Foto da montagem com botão
