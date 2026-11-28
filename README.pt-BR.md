# MacGyver: Missão Código Vermelho

[English](README.md) | Português (Brasil)

Jogo de reflexo e coordenação feito em Arduino Uno e simulado no Tinkercad, desenvolvido em grupo para a disciplina de Sistemas Embarcados (SENAI CIMATEC). O jogador precisa "desarmar" módulos: a cada passo, o LCD pede uma ação (ajustar um potenciômetro, mudar a luz, a temperatura ou a distância, inclinar o sensor ou apertar um botão) e o tempo da fase está correndo.

<!-- Para adicionar a demonstração, coloque docs/demo.gif e descomente a linha abaixo -->
<!-- ![Demonstração do jogo](docs/demo.gif) -->

<!-- Para adicionar a simulação, cole aqui o link compartilhável do Tinkercad -->

## Como o jogo funciona

| Fase | Passos | Tempo | Posição do servo |
|------|--------|-------|------------------|
| 1 | 4 | 10 s | 50° |
| 2 | 6 | 15 s | 100° |
| 3 | 8 | 20 s | 150° |

- O botão **Start** (D2) inicia e reinicia a partida. Cada partida sorteia uma nova sequência de módulos.
- Em cada passo, o LCD 16x2 mostra o comando e o tempo restante. Exemplos: `POT1 -> 45%`, `LUZ -> 120`, `TEMP -> 25C`, `DIST -> 100cm`, `INCLINE AGORA`, `APERTE B2`.
- O jogador vence o passo ao colocar o sensor correspondente dentro da tolerância do valor pedido. O buzzer e os LEDs sinalizam acerto, fase concluída e falha.
- Se o tempo acaba, a partida termina e o LCD mostra `B5 - REINICIAR`.
- Ao concluir as 3 fases, o jogo mostra o tempo total e guarda o recorde da sessão.

Os módulos sorteados por passo são: potenciômetros, fotossensor, temperatura, distância, inclinação e botões. Nas fases 1 e 2 os módulos não se repetem, e na fase 3 podem se repetir.

## Destaque técnico: Timer2 em modo CTC

O cronômetro das fases e o som do buzzer rodam em uma interrupção do **Timer2**, configurada em modo CTC para disparar a cada 1 ms (16 MHz com prescaler 64 gera 250 kHz, e 250 contagens de 4 µs formam 1 ms). Como a função `tone()` também usa o Timer2, o buzzer foi controlado direto na interrupção, invertendo o pino 13. Os outros timers já estavam em uso (por exemplo, pela biblioteca `Servo`).

Os botões usam interrupções externas e de mudança de pino, para que um aperto nunca seja perdido enquanto o jogo lê os sensores.

## Hardware

Lista completa em [`docs/lista_de_pecas.csv`](docs/lista_de_pecas.csv).

| Componente | Qtd |
|------------|-----|
| Arduino Uno R3 | 1 |
| Potenciômetro 250 kΩ | 2 |
| Sensor de temperatura TMP36 | 1 |
| Sensor de distância ultrassônico (PING) | 1 |
| Sensor de inclinação | 1 |
| Fotossensor (listado como Fotodiodo no Tinkercad) | 1 |
| Botão | 5 |
| LED (vermelho, verde e amarelo) | 3 |
| Micro servo posicional | 1 |
| Display LCD 16x2 I2C (PCF8574, endereço 0x20) | 1 |
| Piezo (buzzer) | 1 |
| Resistores (10 kΩ x7, 330 Ω x2, 150 Ω x1) | 10 |
| Placas de ensaio | 2 |

### Mapa de pinos

| Pino | Componente | Função |
|------|------------|--------|
| A0 | Potenciômetro 1 | Entrada analógica |
| A1 | Potenciômetro 2 | Entrada analógica |
| A2 | TMP36 | Temperatura |
| A3 | Fotossensor | Luminosidade |
| D2 | Botão Start | Iniciar e reiniciar |
| D3 | Botão 4 | Resposta |
| D4 | Sensor de inclinação | Entrada digital |
| D5 | Sensor ultrassônico | Distância |
| D6 | Servo | Indicador da fase |
| D7 | LED vermelho | Sinalização |
| D8 | Botão 3 | Resposta |
| D9 | Botão 2 | Resposta |
| D10 | Botão 1 | Resposta |
| D11 | LED verde (acerto) | Sinalização |
| D12 | LED amarelo (partida rodando) | Sinalização |
| D13 | Buzzer | Som via Timer2 |
| SDA e SCL | LCD I2C | Display |

![Circuito no Tinkercad](docs/circuito.png)

### Esquemático

![Esquemático, folha 1](docs/esquematico-1.png)

![Esquemático, folha 2](docs/esquematico-2.png)

O esquemático também está disponível em [PDF](docs/esquematico.pdf).

## Como rodar

**No Tinkercad:** abra o projeto, cole o código do arquivo `.ino` no editor de código e clique em *Iniciar simulação*.

**Na Arduino IDE:** abra `src/macgyver_codigo_vermelho/macgyver_codigo_vermelho.ino`, instale a biblioteca `LiquidCrystal I2C` (a `Servo` já vem com a IDE) e carregue em um Arduino Uno com os componentes ligados conforme o mapa de pinos.

## Autoria

Trabalho em grupo da disciplina de Sistemas Embarcados, SENAI CIMATEC.

- Henri Salarolli Santana ([@intkasako](https://github.com/intkasako))
- Luiz Fernando Cunha ([@Luizinho-Com-Z](https://github.com/Luizinho-Com-Z))

<!-- Adicione aqui os demais colegas do grupo -->
