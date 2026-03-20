# Lab GPIO e NVIC STM32 - Protocolo de Comunicação Customizado

Este projeto implementa um protocolo de comunicação digital entre duas placas STM32 utilizando apenas GPIO e interrupções externas, sem o uso de periféricos de comunicação dedicados como UART, SPI ou I²C.

O sistema foi desenvolvido como parte do laboratório GPIO e NVIC do curso Formação em Sistemas Embarcados – Virtus-CC.

## Requisitos e Características
* __Modo de Transmissão:__ Half-duplex de palavras de 8 bits.
* __Dependências:__ Utilização exclusiva de GPIO e interrupções externas (NVIC)
* __Placa utilizada:__ STM32F446RE
* __Critério de Otimização Escolhido:__ Custo (Menor consumo e recursos utilizados).

## Descrição do Protocolo
O protocolo implementa uma comunicação serial assíncrona simples.

### A comunicação ocorre através de dois pinos GPIO:
* TX (PC4) – transmissão de dados
* RX (PC5) – recepção de dados via interrupção externa (EXTI)

### Transmissão:
* __Estado de Idle:__ A linha de comunicação se mantém em nível lógico ALTO (1)
* __Sincronização:__ O transmissor puxa a linha de dados para o nível lógico BAIXO (0), esse é o START BIT.

* __Transmissão de Dados:__ São enviados 8 bits úteis, com uma duração configurada pelo TEMPO_BIT (20 µs por bit).

* __Finalização:__ A linha retorna ao nível ALTO (1) para indicar o fim do pacote, esse é o (Stop Bit).


### Recepção:
* __Estado de Idle:__ A linha de comunicação se mantém em nível lógico ALTO (1)
* __Sincronização (Start Bit):__ O receptor detecta essa borda de descida via interrupção (EXTI) e desabilita novas interrupções para evitar conflitos.

* __Amostragem:__ Para garantir confiabilidade, o receptor realiza a leitura exatamente no centro de cada um dos 8 bits recebidos e reconstroi o dado.

* __Finalização:__ A linha retorna ao nível ALTO (1) para indicando o fim do pacote, esse é o (Stop Bit). O receptor limpa as flags e reabilita a interrupção para aguardar o próximo byte.

### Diagrama de Tempo e Formato do Frame

* Formato do frame
```
Start Bit | D0 | D1 | D2 | D3 | D4 | D5 | D6 | D7 | Stop Bit
```

* Linha do tempo

![alt text](<docs/diagrama de tempo.png>)

## Funcionamento do Sistema
Para realizar a comunicação de dados entre as placas é necessário realizar a conexão do pino RX (PC5) de uma placa com pino TX (PC4) da outra, e vice-versa, além da utilização de um push-button em pull-up interno no pino PC13.

A função responsável pela transmissão é:
```
envia_byte(uint8_t dado);
```

A função responsável pela recepção é:
```
uint8_t dado = recebe_byte();
```

## Teste de Validação
O teste mínimo proposto no laboratório consiste em transmitir 100 bytes de um módulo A para um módulo B

Cada valor enviado é exibido no terminal via conexão usb da placa com o computador:
```
enviado 100
enviado 99
...
```

A placa receptora imprime:
```
recebido 100
recebido 99
...
```

## Demonstração em Vídeo
<a href="https://youtu.be/w-SIXHXOSIw">
  <img src="https://img.youtube.com/vi/w-SIXHXOSIw/hqdefault.jpg" alt="Título do Vídeo">
</a>