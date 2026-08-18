#include <Arduino.h>
#include <Wire.h> // Comunicação I2C 
#include <LiquidCrystal_I2C.h> // Controle dos Displays 

#define ADDR_PERGUNTA 0x27 // Display central (pergunta) tamanho da placa: 16x4
#define ADDR_ALT_A    0x26 // Display lateral (opção de resposta A) tamanho da placa: 16x2
#define ADDR_ALT_B    0x25 // Display lateral (opção de resposta B) tamanho da placa: 16x2
#define ADDR_ALT_C    0x24 // Display lateral (opção de resposta C) tamanho da placa: 16x2
#define ADDR_ALT_D    0x23 // Display lateral (opção de resposta D) tamanho da placa: 16x2

LiquidCrystal_I2C lcdPergunta(ADDR_PERGUNTA, 16, 4); 
LiquidCrystal_I2C lcdAltA(ADDR_ALT_A, 16, 2);  // Vetor de ponteiro paras as alternativas (controlo das 4 telas de alterativas com FOR)
LiquidCrystal_I2C lcdAltB(ADDR_ALT_B, 16, 2);
LiquidCrystal_I2C lcdAltC(ADDR_ALT_C, 16, 2);
LiquidCrystal_I2C lcdAltD(ADDR_ALT_D, 16, 2);

LiquidCrystal_I2C* lcdsAlt[4] = {&lcdAltA, &lcdAltB, &lcdAltC, &lcdAltD};

const int PIN_JOY_X = 99; // Mudar os números dos pinos
const int PIN_JOY_Y = 88; // Mudar os números dos pinos
const int PIN_BTN_CONFIRMA = 77; // Mudar os números dos pinos
const int PIN_BTN_INICIAR  = 66; // Mudar os números dos pinos

const int PINS_LEDS[4] = {25, 26, 27, 14}; // LEDs de contorno para as Alt A, B, C, D (// Mudar os números dos pinos)



// Banco de pergunta

struct Pergunta {     // Pergunta + matriz de respostas (4 opções)
  char texto[65];     // Usa até 64 caracteres
  char opcoes[4][17]; // As 4 opções de até 16 caracteres
  int correta;        // Lógica de answer 0=A, 1=B, 2=C, 3=D
};

Pergunta faceis[10] = { ... };  // Cria 3 vetores, sendo as referidas categorias: Fácil, Médio e Díficil; onde cada nível conta com 10 perguntas que serão sorteadas aleatóriamente
Pergunta medias[10] = { ... };
Pergunta dificeis[10] = { ... };

// Estrutura do "JOGO"

const long PONTUACAO[6]   = {1000, 5000, 50000, 100000, 500000, 1000000}; // Valor adquirido 
const long ERRO_PERDA[6]  = {0, 500, 2500, 25000, 50000, 0};  // Valor adquirido até o momento da falha (Vulgo, valor que a pessoa levaria pra casa se tivesse errado determinada pergunta)

enum EstadoJogo { AGUARDANDO_INICIO, EM_JOGO, GAME_OVER, VITORIA };
EstadoJogo estadoAtual = AGUARDANDO_INICIO;

Pergunta perguntasJogo[6]; // Vetor que guarda as perguntas sorteadas aleatóriamente no inicio do jogo
int perguntaAtualIndice = 0;
int selecaoAtual = 0; 
unsigned long ultimoTempoLeitura = 0;

// FUNCAO DO SETUP
void setup() {
  Serial.begin(115200);

  pinMode(PIN_JOY_X, INPUT);
  pinMode(PIN_JOY_Y, INPUT);
  pinMode(PIN_BTN_CONFIRMA, INPUT_PULLUP); // Botão de confirmação
  pinMode(PIN_BTN_INICIAR, INPUT_PULLUP); // Botão de iniciar

  for (int i = 0; i < 4; i++) {
    pinMode(PINS_LEDS[i], OUTPUT);  // define os pinos dos LED'S como saídas pra iniciar eles desligados
    digitalWrite(PINS_LEDS[i], LOW); //
  }

  lcdPergunta.init();
  lcdPergunta.backlight(); // inicia os displays e liga a luz de fundo
  
  for (int i = 0; i < 4; i++) {
    lcdsAlt[i]->init();
    lcdsAlt[i]->backlight();
  }

  randomSeed(analogRead(36)); // Só para garantir a aleátoriedade 
  exibirMensagemCentral(" SHOW DO MILHAO "," Pressione START", "  para iniciar  ", "@botcem");
} 


// FUNCAO LOOP

void loop() {
  if (estadoAtual == AGUARDANDO_INICIO) {
    if (digitalRead(PIN_BTN_INICIAR) == LOW) {
      delay(200); // Debounce para controlar a frequência da função
      inicializarJogo();
    }
  } 
  else if (estadoAtual == EM_JOGO) {
    atualizarSelecaoJoystick();
    atualizarLeds();

    if (digitalRead(PIN_BTN_CONFIRMA) == LOW) {
      delay(200); // Debounce rpaa controlar a frequência da função
      confirmarResposta();
    }
  }
}

// Sorteio das perguntas em random

void Carregar_Perguntas_Aleatorias() {
  int indicesUsados[10];
  
  // 2 Fáceis
  memset(indicesUsados, 0, sizeof(indicesUsados));
  for (int i = 0; i < 2; i++) {
    int idx;
    do { idx = random(0, 10); } while (indicesUsados[idx]); // laço de sorteio aleatório (entre 0 e 9 perguntas)
    indicesUsados[idx] = 1; // garantia de que não irá repetir duas vezes a mesma pergunta
    perguntasJogo[i] = faceis[idx];
  }
  // 2 Médias 
  memset(indicesUsados, 0, sizeof(indicesUsados));
  for (int i = 0; i < 2; i++) {
    int idx;
    do { idx = random(0, 10); } while (indicesUsados[idx]); // laço de sorteio aleatório (entre 0 e 9 perguntas)
    indicesUsados[idx] = 1; // garantia de que não irá repetir duas vezes a mesma pergunta
    perguntasJogo[i] = medias[idx];
  }
// 2 Díficeis
  memset(indicesUsados, 0, sizeof(indicesUsados));
  for (int i = 0; i < 2; i++) {
    int idx;
    do { idx = random(0, 10); } while (indicesUsados[idx]); // laço de sorteio aleatório (entre 0 e 9 perguntas)
    indicesUsados[idx] = 1; // garantia de que não irá repetir duas vezes a mesma pergunta
    perguntasJogo[i] = dificeis[idx];
  }
}

// Pergunta no Display
void Exibir_Pergunta_Atual() {
  Pergunta p = perguntasJogo[perguntaAtualIndice];

  lcdPergunta.clear();
  for (int i = 0; i < 4; i++) {
    lcdPergunta.setCursor(0, i);
    char linha[17];
    strncpy(linha, p.texto + (i * 16), 16);  // Fatia a linha (Vulgo quebra de texto)
    linha[16] = '\0';
    lcdPergunta.print(linha);
  }

  for (int i = 0; i < 4; i++) {  // Adiciona A); B); C); D); na frente (para indicar que alternativa cada display está representando)
    lcdsAlt[i]->clear();
    lcdsAlt[i]->backlight();
    lcdsAlt[i]->setCursor(0, 0);
    lcdsAlt[i]->print((char)('A' + i));
    lcdsAlt[i]->print(") ");
    lcdsAlt[i]->print(p.opcoes[i]);
  }
}

// Movimento do JoyStick

// void atualizarSelecaoJoystick() {
//  if (millis() - ultimoTempoLeitura < 150) return;

//  int x = analogRead(PIN_JOY_X); // Perguntar pra Millena como ela configurou na rasp os gpios do Joystick
//  int y = analogRead(PIN_JOY_Y);
//
  //if (y < 1000)      selecaoAtual = 0; // Frente (A)
  //else if (x > 3000) selecaoAtual = 1; // Direita (B)
 // else if (y > 3000) selecaoAtual = 2; // Trás (C)
//  else if (x < 1000) selecaoAtual = 3; // Esquerda (D)

  //ultimoTempoLeitura = millis();
//}

void atualizarLeds() {
  for (int i = 0; i < 4; i++) {
    digitalWrite(PINS_LEDS[i], (i == selecaoAtual) ? HIGH : LOW); // Apaga os LEDs das alternativas não selecionadas e liga só o LED correspondente ao display selecionado pelo joystick.
  }
}

// FUNCAO CONFIRMAR RESPOSTA (PEGUEI DO GEMINI ESSA PARTE, NÃO SEI AJUSTAR O BRILHO DO DISPLAY SEM USAR O POTENCIOMENTRO)
void ConfirmarResposta() {
  Pergunta p = perguntasJogo[perguntaAtualIndice];
  int respostaCorreta = p.correta;

  ajustarBrilhoDisplays(selecaoAtual, respostaCorreta);

  if (selecaoAtual == respostaCorreta) {
    delay(2000); 
    if (perguntaAtualIndice == 5) {
      estadoAtual = VITORIA;
      exibirMensagemCentral(" PARABENS! ", " VOCE GANHOU ", "   R$ 1.000.000  ", "!!!");
    } else {
      animacaoContagemRegressiva();
      perguntaAtualIndice++;
      exibirPerguntaAtual();
    }
  } else {
    delay(2000);
    estadoAtual = GAME_OVER;
    long premio = ERRO_PERDA[perguntaAtualIndice];
    char buf[17];
    snprintf(buf, sizeof(buf), "R$ %ld", premio);
    exibirMensagemCentral("   VOCE ERROU!   ", "  FIM DE JOGO  ", "Premio acumulado:", buf);
  }
}