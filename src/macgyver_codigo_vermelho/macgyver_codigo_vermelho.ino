/*
  Tivemos que usar o Timer2 para a contagem regressiva das fases e o
  buzzer porque os outros timers ja estavam ocupados
  
  Nao usamos o tone() porque ele tambem usa o Timer2

  Pesquisamos e achamos a solucao de usar o Timer2 em modo CTC gerando uma
  interrupcao a cada 1 ms (16 MHz / prescaler 64 = 250 kHz, 250 contagens
  de 4 microsegundos = 1 ms). A interrupcao conta o tempo da fase (a cada 1000 ms tira 1 segundo)
  e gera o som do buzzer invertendo o pino 13 pra gerar o som.
*/

#include <Servo.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x20, 16, 2);
Servo servo;
int pos = 0; //angulo servo
unsigned long tempoAnt = 0; //referencia de tempo usada no sensor de distancia
volatile bool estadoLed = LOW;
volatile bool reiniciou = false; //variaveis de controle de jogo
volatile bool gameAtivo = false;

//Input
int pinoPot1 = A0; //potenciometro 1
int pinoPot2 = A1; //potenciometro 2
int pinoFoto = A3; //fotoresistor (luminosidade)
int pinoTemp = A2; //sensor de temperatura (TMP36)
int pinoIncl = 4; // sensor de inclinacao
int pinosInput[5] = {pinoPot1, pinoPot2, pinoFoto, pinoTemp, pinoIncl};

int pinoDist = 5; //sensor ultrassonico (distancia)

//Botoes 
int botao01 = 10;
int botao02 = 9;
int botao03 = 8;
int botao04 = 3; 
int botaoStart = 2; //Iniciar/Reiniciar

//Output
int pinoLedRodando = 12;
int pinoLedAcerto = 11;
int pinosOutput[2] = {pinoLedRodando, pinoLedAcerto};

//etc
int pinoLed01 = 7;
int pinoBuzzer = 13;

//seeds
struct seed{
  int quantElementos = 0;
  int elementos[8];
};

seed seedlvl1;
seed seedlvl2;
seed seedlvl3;

bool estadoIncl = 0; //estado do sensor de inclinacao

//qual lvl
int levelAtual = 0; //fase zero antes do start

//TIMER
volatile int tempoRestante = -1; //segundos que faltam no lvl
const int TEMPO_FASE[4] = {0, 10, 15, 20}; //tempos de fase o 0 nao eh usado (coloquei apenas pra simplificar os indices com o numero da fase)
// alternativa considerada: {0, 5, 8, 10}

volatile bool cronometroAtivo = false;
volatile unsigned int msNoSegundo = 0; //ms acumulados ate fechar 1 segundo 
volatile bool tempoEsgotou = false; 

//BUZZER
volatile unsigned int somMs = 0; //quantos milisec do som faltam
volatile byte somDivisor = 1; //a cada quantos ms inverte (HIGH LOW)
volatile byte somConta = 0; //contador desde ultma inversao
volatile bool nivelBuzzer = LOW; //inicial 

//RECORDE

unsigned long tempoTotalMs = 0; //soma do tempo total
unsigned long recordeMs = 0; //recorde na run
bool novoRecorde = 0; //se tem novo recorde
int restanteFinal = 0; //segundos que sobraram na ultima fase 3

const unsigned long TEMPO_TELA_FINAL = 2000; //ms de duracao da tela
bool mostrandoResultado = false; //controle pra mostrar ou nao tela final
byte telaFinal = 0; //controle de tela 0, 1, 2
unsigned long instanteTela = 0; //qnd tela apareceu


const unsigned long LCD_TEMPO_OK = 300;    //ms de OK
const unsigned long LCD_TEMPO_FASE = 1000; //ms aviso conclusao
unsigned long instanteOk = 0;              //qnd o ultimo aviso apareceu
unsigned long esperaLcd = 0; //temp antes do proxiimo comando

const int BOTAO_APERTADO = HIGH; //pull down
volatile byte botaoApertado = 0; //o ultimo botao que foi apertado segundo as interrupcoes
//SENSORES
bool potenciometro1(int valor){
  
  int valorLido1 = analogRead(pinoPot1);
  
  if (valorLido1 >= (valor - 50) && valorLido1 <= (valor + 50)){
    return true;
  }
  return false;
}
bool potenciometro2(int valor){
  int valorLido2 = analogRead(pinoPot2);
  
  if (valorLido2 >= (valor - 50) && valorLido2 <= (valor + 50)){
    return true;
  }
  return false;
}

bool fotoresis(int valor){
  int valorLido = analogRead(pinoFoto);
  
  if (valorLido >= (valor - 10) && valorLido <= (valor + 10)){
    return true;
  }
  return false;
}

bool temperatura(int valor){
  int valorLido = analogRead(pinoTemp);
  float valorTensao = valorLido * (5.0f/1023.0f);
  float temp = (valorTensao - 0.5f) * 100.0f;
  
  if (temp >= (valor - 2) && temp <= (valor + 2)){
    return true;
  }
  return false;
}

bool distancia(int valor){
  pinMode(pinoDist, OUTPUT);
  
  digitalWrite(pinoDist, HIGH);
  if (micros() - tempoAnt == 10){
    digitalWrite(pinoDist, LOW);
    pinMode(pinoDist, INPUT);
  }
  digitalWrite(pinoDist, LOW);
  pinMode(pinoDist, INPUT);
  
  long duracao = pulseIn(pinoDist, HIGH, 30000);
  
  float dist = duracao * 0.034f / 2.0f;
  
  if(dist >= (valor - 20) && dist <= (valor + 20)){
    return true;
  }
  return false;
}

bool inclinacao(int valor){
  int valorLido = digitalRead(pinoIncl);
  
  if (valor == valorLido){
    estadoIncl = valorLido;
    return true;
  }
  return false;
}

void lcdLinha(int linha, const char* texto){ //funcao pra facilitar escrita do lcd
  char buf[17]; //16 letras + \0 
  snprintf(buf, sizeof(buf), "%-16s", texto); //snprintf alinhado a esquerda 
  lcd.setCursor(0, linha); //set o cursor na pos 0 e na linha linha
  lcd.print(buf); 
}
int lerTempoRestante(){
  noInterrupts(); //desliga interrupcao para ler os 2 byte de int sem cortar
  int t = tempoRestante; 
  interrupts(); // liga interrupcao
  return t;
}

void lcdCabecalho(int fase, int passo, int total, int t){ //funcao de template pra lcd para facilitar 
  char buf[17];
  if (t >= 0){
    snprintf(buf, sizeof(buf), "F%d %d/%d T:%02d", fase, passo, total, t);
  }
  else {
    snprintf(buf, sizeof(buf), "F%d %d/%d", fase, passo, total);//se o timer nao comecar printa sem tempo
  }
  lcdLinha(0, buf);
}
//TIMER comeca a contagem regressiva do level 
void iniciarCronometro(int segundos){
  noInterrupts(); // mesma logica de desligar as interrupcoes pra nao atrapalhar e cortar leitura
  tempoRestante = segundos; //tempo full
  msNoSegundo = 0; //ms zerados
  tempoEsgotou = false;
  cronometroAtivo = true; //liga
  interrupts();//liga interrup
}
//TIMER congela
void pararCronometro(){
  noInterrupts(); //desliga interrup
  cronometroAtivo = false;
  tempoEsgotou = false;
  interrupts(); //liga interrup
}
//BUZZER 
void tocar(unsigned int duracaoMs, byte divisor){ //nao toca nada aqui so guarda as variaveis
  noInterrupts(); //desliga interrup pra leitura
  somMs = duracaoMs;
  somDivisor = divisor;
  somConta = 0;
  interrupts();//liga interrup
}

void somAcerto(){ 
  tocar(100, 1); 
}    //curto agudo (500 Hz)
void somFase(){ 
  tocar(400, 2);
}     // medio (250 Hz)
void somVitoria(){
  tocar(1000, 1); 
} // longo agudo (500 Hz)
void somFalha(){
  tocar(1000, 4);
}    // longo grave (125 Hz)

//TIMER falha
void falhar(int fase){ //funcao depois de falhar 
  pararCronometro();
  char buf[17];
  snprintf(buf, sizeof(buf), "PERDEU PLAYBOY-%d", fase);
  lcdLinha(0, buf);
  lcdLinha(1, "B5 - REINICIAR");
  somFalha();
  digitalWrite(pinoLedAcerto, LOW);   //apaga o verde
  estadoLed = HIGH;                   //acende o vermelho (no loop)
  gameAtivo = false;//para o jogo
  //Serial.println("O TEMPO ACABOU");
}

unsigned long tempoGastoFase(int fase){
  noInterrupts();//desliga interrupcoes para nao atrapalhar
  unsigned long gasto = (unsigned long)(TEMPO_FASE[fase] - tempoRestante) * 1000UL + msNoSegundo;
  //a conta de cima serve para calcular os gastos na fase com os contadores
  // (tempogasto) * 1000MS + ms sobrando antes de bater 1 seg = resultado em milisegundos
  interrupts();//liga interrupcao
  return gasto;
}
void formatarTempo(char* buf, int tamanho, const char* prefixo, unsigned long ms){
  snprintf(buf, tamanho, "%s%lu.%lus", prefixo, ms / 1000, (ms % 1000) / 100);
} //o snprintf do AVR nao formata float, entao o valor e separado em parte inteira e decimal
  
void desenharTelaFinal(byte tela){ //desenhar as telas de fim dependendo da variavel tela passada
  char buf[17];
  if (tela == 0){ //primeira tela
    lcdLinha(0, "MISSAO COMPLETA");
    snprintf(buf, sizeof(buf), "RESTANTE: %02ds", restanteFinal);
    lcdLinha(1, buf);
  }
  else if (tela == 1){
    if (novoRecorde){//tela de novo recorde
      lcdLinha(0, "NEW RECORD!");
      formatarTempo(buf, sizeof(buf), "TEMPO: ", tempoTotalMs);
      lcdLinha(1, buf);
    }
    else {//se nao bateu recorde tb
      formatarTempo(buf, sizeof(buf), "TEMPO: ", tempoTotalMs);
      lcdLinha(0, buf);
      formatarTempo(buf, sizeof(buf), "RECORDE: ", recordeMs);
      lcdLinha(1, buf);
    }
  }
  else {//de reiniciar
    lcdLinha(0, "B5 - REINICIAR");
    lcdLinha(1, "");
  }
}


void alternarTelaFinal(){
  if (millis() - instanteTela >= TEMPO_TELA_FINAL){
    telaFinal++;                     
    desenharTelaFinal(telaFinal);
    instanteTela = millis();
    if (telaFinal == 2){ //quando bate tela 2           
      mostrandoResultado = false;    
    }
  }
}
//interrupcao do B4
void apertouB4(){
  botaoApertado = 4;
}

//ve se o botao pedido foi apertado
bool botoes(int qual){
  return botaoApertado == qual;
}
void AlterarLed(){
 estadoLed = !estadoLed;
}

void MoverServo(){
  if (levelAtual == 1){
    pos = 50;
  }
  else if (levelAtual == 2){
    pos = 100;
  }
  else if (levelAtual == 3){
    pos = 150;
  }
  
  servo.write(pos);
}

void gerarSeed(){
  seedlvl1.quantElementos = 0;
  seedlvl2.quantElementos = 0;
  seedlvl3.quantElementos = 0;
  
  for (int i = 0 ; i < 8 ; i++){
    if(seedlvl1.elementos[i] < 4){
      seedlvl1.elementos[i] = 0;
    }
    if(seedlvl2.elementos[i] < 6){
      seedlvl2.elementos[i] = 0;
    }
    seedlvl3.elementos[i] = 0;
  }
  
  int lvl = 1;
  while(lvl != 4){
    int valor = random(1, 7);
    
    if (lvl == 1){
      bool tem = false;
      for (int i = 0 ; i < seedlvl1.quantElementos ; i++){
        if (valor == seedlvl1.elementos[i]){
          tem = true;
        }
      }
      
      if (tem == false){
        seedlvl1.elementos[seedlvl1.quantElementos] = valor;
        seedlvl1.quantElementos++;
      }
      
      if (seedlvl1.quantElementos == 4) lvl++;
    }
    
    if (lvl == 2){
      bool tem = false;
      for (int i = 0 ; i < seedlvl2.quantElementos ; i++){
        if (valor == seedlvl2.elementos[i]){
          tem = true;
        }
      }
      
      if (tem == false){
        seedlvl2.elementos[seedlvl2.quantElementos] = valor;
        seedlvl2.quantElementos++;
      }
      
      if (seedlvl2.quantElementos == 6) lvl++;
    }
    
    if (lvl == 3){
        seedlvl3.elementos[seedlvl3.quantElementos] = valor;
        seedlvl3.quantElementos++;
      
      if (seedlvl3.quantElementos == 8) lvl++;
    }
  }
  
  Serial.print("SEED 1: ");
  for (int i = 0 ; i < 4; i++){
    Serial.print(seedlvl1.elementos[i]);
    Serial.print(" ");
    //seedlvl1.quantElementos--;
    //seedlvl1.elementos[i] = 0;
  }
  Serial.println("");
  Serial.print("SEED 2: ");
  for (int i = 0 ; i < 6; i++){
    Serial.print(seedlvl2.elementos[i]);
    Serial.print(" ");
    //seedlvl2.quantElementos--;
    //seedlvl2.elementos[i] = 0;
  }
  Serial.println("");
  Serial.print("SEED 3: ");
  for (int i = 0 ; i < 8; i++){
    Serial.print(seedlvl3.elementos[i]);
    Serial.print(" ");
    //seedlvl3.quantElementos--;
    //seedlvl3.elementos[i] = 0;
  }
  Serial.println("");
  Serial.println("---");
}

void RestartJogo(){
  estadoLed = LOW;          //apaga o led verm. do erro atual 
  cronometroAtivo = false;  //para a contagem da partida
  tempoEsgotou = false; 
  gerarSeed(); //gera as sequencias (seeds)
  levelAtual = 1;
  reiniciou = true;
  gameAtivo = true;
}

void resolverMod(){
  //
}

void jogo(){
  int quantIteracao = -1;
  
  if(levelAtual == 1){ //move o servo de acordo com a fase
    MoverServo();
    quantIteracao = 3;
  }
  if(levelAtual == 2){
    MoverServo();
    quantIteracao = 5;
  }
  if(levelAtual == 3){
    MoverServo();
    quantIteracao = 7;
  }
    
    
    for (int i = quantIteracao ; i >= 0 ; i--){
  
      int qualModulo;
      int qualDeles;
      int valorAlvo;
      bool resolvido = false;
      
      int fase = levelAtual;
      int passo = quantIteracao - i + 1;   //
      int total = quantIteracao + 1;
      char linha2[17] = "";                //linha 2 do lcd 
      bool comandoNaTela = false;
      int tempoMostrado = 0;
      
      if (levelAtual == 1){
        qualModulo = seedlvl1.elementos[i]; //Seed 1
      }
      if (levelAtual == 2){
        qualModulo = seedlvl2.elementos[i]; //Seed 2
      }
      if (levelAtual == 3){
        qualModulo = seedlvl3.elementos[i]; //Seed 3
      }
      
      if (qualModulo == 1){
        qualDeles = random(1, 3);
        valorAlvo = random(0, 1024);
  		Serial.print("Coloque o potenciometro ");
        Serial.print(qualDeles);
        Serial.print(" em: ");
  		Serial.println(valorAlvo); //snprintf guarda o texto da linha 2 do LCD
        snprintf(linha2, sizeof(linha2), "POT%d -> %d%%", qualDeles, (int)map(valorAlvo, 0, 1023, 0, 100));
   
      }
      if (qualModulo == 2){
        valorAlvo = random(10, 214);
  		Serial.print("Coloque o Fotodiodo em: ");
  		Serial.println(valorAlvo);
        snprintf(linha2, sizeof(linha2), "LUZ -> %d", valorAlvo); //LCD
      }
      if (qualModulo == 3){
        valorAlvo = random(-40, 126);
  		Serial.print("Coloque a temp em: ");
  		Serial.println(valorAlvo);
        snprintf(linha2, sizeof(linha2), "TEMP -> %dC", valorAlvo);  //LCD
        
      }
      if (qualModulo == 4){
        valorAlvo = random(1, 331);
  		Serial.print("Coloque a distancia em: ");
  		Serial.println(valorAlvo);
        snprintf(linha2, sizeof(linha2), "DIST -> %dcm", valorAlvo); //LCD
      }
      if (qualModulo == 5){
        valorAlvo = !estadoIncl;
  		if (valorAlvo == 1)Serial.println("Incline o sensor.");
  		else Serial.println("Volte o sensor para pos normal.");
        strcpy(linha2, valorAlvo == 1 ? "INCLINE AGORA" : "NIVELE AGORA");
      }
        if (qualModulo == 6){
        qualDeles = random(1, 5);   //sorteia B1 ate B4
        Serial.print("Aperte o botao ");
        Serial.println(qualDeles);
        snprintf(linha2, sizeof(linha2), "APERTE B%d", qualDeles);
      }
      
      
      while(resolvido == false){ //loop do passo: roda ate o passo ser resolvido
        
        if (reiniciou == true){
          reiniciou = false;
          return;
        }
        
         if (tempoEsgotou){
         falhar(fase);
         return;
        }
        
        int t = lerTempoRestante();
        
        if (!comandoNaTela){ //se nao tiver comando
          if (millis() - instanteOk < esperaLcd){
            continue;
          }
           if (passo == 1){
           	iniciarCronometro(TEMPO_FASE[fase]);
            t = lerTempoRestante();
              if (fase == 1){                 //partida nova = soma zerada de tempo
              	tempoTotalMs = 0;
              	mostrandoResultado = false;
            }
           }
          lcdCabecalho(fase, passo, total, t);//lcd
          lcdLinha(1, linha2);// a linha 2 que tinha sido salva la em cima
          tempoMostrado = t;
          comandoNaTela = true;
          botaoApertado = 0; //zera o ultimo botao apertado pra nao ativar comando sem querer
        }
        else if (t != tempoMostrado){ //redesenha a linha 0 so se t muda
        lcdCabecalho(fase, passo, total, t);
        tempoMostrado = t;
      	}
        
        if (qualModulo == 1){ //potenciometros
          if (qualDeles == 1){
            resolvido = potenciometro1(valorAlvo);
          }
          else if (qualDeles == 2){
            resolvido = potenciometro2(valorAlvo);
          }
        }
        if (qualModulo == 2){ //fotodiodo
          resolvido = fotoresis(valorAlvo);
        }
        if (qualModulo == 3){ //temperatura
          resolvido = temperatura(valorAlvo);
        }
        if (qualModulo == 4){ //distancia
          resolvido = distancia(valorAlvo);
        }
        if (qualModulo == 5){ //inclinação
          resolvido = inclinacao(valorAlvo);
        }
        if (qualModulo == 6){ //botões
          resolvido = botoes(qualDeles);
        }
      	
        if (micros() - tempoAnt > 2000000){
          digitalWrite(pinoLedAcerto, LOW);
        }
        
      }
      digitalWrite(pinoLedAcerto, HIGH);
      lcdLinha(1, "OK!");
      somAcerto();
  	  instanteOk = millis(); //300ms
      esperaLcd = LCD_TEMPO_OK;
  
      if (levelAtual == 1){
    	seedlvl1.elementos[i] = 0;
        seedlvl1.quantElementos--;
        if(seedlvl1.quantElementos == 0){
          levelAtual += 1;
          Serial.println("LEVEL 2");
          pararCronometro();
          tempoTotalMs += tempoGastoFase(fase);
          lcdLinha(1, "FASE 1 OK!");
          esperaLcd = LCD_TEMPO_FASE;
          somFase();
        }
      }
      else if (levelAtual == 2){
    	seedlvl2.elementos[i] = 0;
        seedlvl2.quantElementos--;
        if(seedlvl2.quantElementos == 0){
          levelAtual += 1;
          Serial.println("LEVEL 3");
          pararCronometro();
          tempoTotalMs += tempoGastoFase(fase);
          lcdLinha(1, "FASE 2 OK!");
          esperaLcd = LCD_TEMPO_FASE;
          somFase();
        }
      }
      else if (levelAtual == 3){
    	seedlvl3.elementos[i] = 0;
        seedlvl3.quantElementos--;
        if(seedlvl3.quantElementos == 0){
          levelAtual += 1;
          Serial.println("FIM");
          
          pararCronometro();                 
          tempoTotalMs += tempoGastoFase(fase);   
          restanteFinal = lerTempoRestante();

          //a primeira vitoria sempre vira o recorde
          novoRecorde = (recordeMs == 0 || tempoTotalMs < recordeMs);
          if (novoRecorde){
            recordeMs = tempoTotalMs;
          }
          Serial.print("TEMPO TOTAL (ms): ");
          Serial.println(tempoTotalMs);

          mostrandoResultado = true;         
          telaFinal = 0;
          instanteTela = millis();
          desenharTelaFinal(0);

          somVitoria();                      
          gameAtivo = false;   //encerra partida			
        }
      }
      else if (levelAtual == 4){
        gameAtivo = false;
      }
    }
  }


void setup()
{
  lcd.init();
  lcd.backlight();
  lcdLinha(0, "MISSAO MACGYVER");
  lcdLinha(1, "APERTE START");
  
  Serial.begin(9600);
  for (int pino : pinosInput){
   pinMode(pino, INPUT);
}
  for (int pino : pinosOutput){
    pinMode(pino, OUTPUT);
  }
  
  //Servo
  servo.attach(6);
  servo.write(0); //alinhamento inicial
  
  //LED
  pinMode(pinoLed01, OUTPUT);
  //BUZZER
  pinMode(pinoBuzzer, OUTPUT);
  digitalWrite(pinoBuzzer, LOW);

  //Timer2 interrupcao a cada 1 ms
  noInterrupts();
  TCCR2A = (1 << WGM21);   //contador volta a 0 ao chegar em OCR2A
  TCCR2B = (1 << CS22);    //prescaler 64: 16 MHz / 64 = 250 kHz (1 contagem = 4 micros)
  OCR2A = 249;             //0 a 249 = 250 contagens = 1 ms
  TCNT2 = 0;               //zera cont
  TIMSK2 = (1 << OCIE2A);  //liga a interrupcao qnd chega em OCRA2
  interrupts();
  
  int modoBotao;
  int bordaAperto;

  if (BOTAO_APERTADO == HIGH){   //botão no 5V resistor para o GND (pull-down)
    modoBotao = INPUT;
    bordaAperto = RISING;        //apertar faz pino subir de LOW para HIGH
  }
  else {                         //botão no GND sem resistor (pull-up interno)
    modoBotao = INPUT_PULLUP;
    bordaAperto = FALLING;       //apertar faz o pino descer de HIGH para LOW
  }

  //START interrupcao externa INT0 (pino 2)
  pinMode(botaoStart, modoBotao);//o botao de start
  attachInterrupt(digitalPinToInterrupt(botaoStart), RestartJogo, bordaAperto);

  //B4 interrupcao externa INT1 (pino 3)
  pinMode(botao04, modoBotao);
  attachInterrupt(digitalPinToInterrupt(botao04), apertouB4, bordaAperto);
//chama a funcao de anotar o botao04 apertado que eh separada
  //B1, B2, B3 interrupcao por mudanca de pino via registradores (PCINT0)
  pinMode(botao03, modoBotao);
  pinMode(botao02, modoBotao);
  pinMode(botao01, modoBotao);

  PCICR |= (1 << PCIE0);
  PCMSK0 |= (1 << PCINT0);//8
  PCMSK0 |= (1 << PCINT1);//9
  PCMSK0 |= (1 << PCINT2);//10
  
}

ISR(PCINT0_vect) {//ve os botoes apertados (o 4 eh separado)
  if (digitalRead(botao01) == BOTAO_APERTADO) {
    botaoApertado = 1;
  }
  else if (digitalRead(botao02) == BOTAO_APERTADO){
    botaoApertado = 2;
  }
  else if (digitalRead(botao03) == BOTAO_APERTADO){
    botaoApertado = 3;
  }
}

ISR(TIMER2_COMPA_vect){
  if (cronometroAtivo){
    msNoSegundo++; //soma 1 ms
    if (msNoSegundo >= 1000){          //fechou 1 segundo
      msNoSegundo = 0; //zera ms
      tempoRestante--; //tira tempo restante
      if (tempoRestante <= 0){ //esgota tempo
        tempoRestante = 0;
        cronometroAtivo = false;
        tempoEsgotou = true;           
      }
      else if (somMs == 0){            //bip da contagem se nada estiver tocando
        somMs = 40;
        if (tempoRestante <= 3) { //ajusta a frequencia quando falta pouco tempo, para indicar urgencia
          somDivisor = 1;
        }
      else somDivisor = 2;
      }
    }
  }

  //Buzzer gera a onda invertendo o pino //tone() nao foi usado, pois tambem usa o Timer2
  if (somMs > 0){
    somMs--; //gasta ms
    somConta++; //conta mais 1ms desde inversao
    if (somConta >= somDivisor){ //zera o contador desde ultm inversao e inverte estado
      somConta = 0;
      nivelBuzzer = !nivelBuzzer;
      digitalWrite(pinoBuzzer, nivelBuzzer);
    }
  }
  else if (nivelBuzzer == HIGH){       //acabou o som todo ent deixa o pino LOW
    nivelBuzzer = LOW;
    digitalWrite(pinoBuzzer, LOW);
  }
}

void loop()
{
  //potenciometro();
  //fotoresis(52);
  //temperatura();
  //distancia();
  //inclinacao();
  if(gameAtivo == true){
    digitalWrite(pinoLedRodando, HIGH);
    jogo();
  }
  else{
    digitalWrite(pinoLedRodando, LOW);
    if (mostrandoResultado){
      alternarTelaFinal();   //RECORDE
    }
  }
  
  tempoAnt = micros();
  digitalWrite(pinoLed01, estadoLed);
}
