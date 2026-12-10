// MATHBOX + COMUNICACAO SERIAL/BLUETOOTH (P4)

// CONSTANTES DE PINOS (mapeamento do hardware no Arduino Uno)
const int POT_DEZ     = A0;  // Potenciometro das dezenas (entrada analogica)
const int POT_UNI     = A1;  // Potenciometro das unidades (entrada analogica)
const int LDR         = A2;  // Sensor de luminosidade LDR (entrada analogica)
const int PIR         = 2;   // Sensor de presenca PIR (entrada digital)
const int PINO_CHAVE  = 3;   // Chave deslizante Bluetooth (entrada digital)
const int BOTAO       = 4;   // Botao fisico de confirmacao (entrada de usuario)
const int PINO_LED_BT = 8;   // LED azul controlado pelo app via 'A'/'a' (saida digital)
const int LED_PWM     = 9;   // LED amarelo de progresso por acertos (saida PWM)
const int LED_VERDE   = 12;  // LED verde de feedback para acerto (saida digital)
const int LED_VERM    = 13;  // LED vermelho de feedback para erro (saida digital)

// CONSTANTES DE CALIBRACAO DOS SENSORES
const int POT_MIN        = 0;     // Leitura minima do conversor analogico (0 V)
const int POT_MAX        = 1023;  // Leitura maxima do conversor analogico (5 V)
const int LDR_MIN        = 0;     // Limite minimo calibrado do LDR (escuro)
const int LDR_MAX        = 1023;  // Limite maximo calibrado do LDR (claro)
const int LIMITE_LUZ_PCT = 50;    // < 50% = escuro (soma); >= 50% = claro (subtracao)
const int DEZ_MIN        = 0;     // Dezena minima selecionavel
const int DEZ_MAX        = 10;    // Dezena maxima (permite formar o numero 100)
const int UNI_MIN        = 0;     // Unidade minima selecionavel
const int UNI_MAX        = 9;     // Unidade maxima selecionavel
const int PWM_MIN        = 0;     // Brilho minimo do LED PWM (apagado)
const int PWM_MAX        = 255;   // Brilho maximo do LED PWM (100% aceso)

// CONSTANTES DE FILTRAGEM E TEMPORIZACAO (millis)
const int AMOSTRAS_FILTRO          = 10;    // Quantidade de leituras para media analogica
const unsigned long DEBOUNCE_MS    = 40;    // Tempo de estabilizacao do botao e da chave (ms)
const unsigned long FILTRO_PIR_MS  = 80;    // Tempo de confirmacao de presenca no PIR (ms)
const unsigned long TEMPO_FEEDBACK = 1500;  // Tempo que os LEDs de acerto/erro ficam acesos (ms)
const unsigned long TEMPO_FIM_JOGO = 5000;  // Pausa apos o ranking antes de nova partida (ms)

// CONSTANTES DO JOGO
const int RODADAS       = 5;  // Quantidade de contas por jogador
const int MAX_JOGADORES = 4;  // Limite maximo de jogadores por partida

// VARIAVEIS DE ESTADO
String nomes[MAX_JOGADORES];  // Vetor com os nomes dos jogadores
int pontos[MAX_JOGADORES];    // Vetor com a pontuacao de cada jogador
int totalJogadores = 0;       // Numero de jogadores cadastrados na partida atual

char buf;                             // Buffer para armazenar o caractere recebido pela Serial
int estadoAnteriorChave;              // Guarda o estado anterior da chave para evitar envios repetidos
unsigned long ultimoTempoChave = 0;   // Registra o ultimo instante de mudanca da chave (debounce)

// SETUP E LOOP PRINCIPAL
// Executado uma unica vez ao ligar ou resetar o Arduino
void setup() {
  configurarPinos();       // Define entradas, saidas e estados iniciais
  Serial.begin(9600);      // Inicia a comunicacao Serial (9600 baud, padrao do HC-06)
  Serial.setTimeout(200);  // Define tempo limite para leitura de texto na Serial
  exibirCabecalho();       // Mostra o titulo e as instrucoes iniciais
}

// Ciclo principal do jogo, organizado em 5 etapas modulares
void loop() {
  aguardarJogador();                    // 1. Espera aproximacao no PIR
  cadastrarJogadores();                 // 2. Cadastra quantidade e nomes
  executarTurnos();                     // 3. Executa as rodadas de cada jogador
  mostrarRanking();                     // 4. Ordena e exibe o ranking final
  aguardarComBluetooth(TEMPO_FIM_JOGO); // 5. Pausa antes de reiniciar o ciclo
}

// CONFIGURACAO E TEMPORIZACAO NAO BLOQUEANTE
// Configura os pinos de entrada/saida e inicializa o LED PWM e a chave
void configurarPinos() {
  pinMode(PIR, INPUT);
  pinMode(BOTAO, INPUT);             // Usa resistor externo de pull-down (10 kOhm)
  pinMode(PINO_CHAVE, INPUT_PULLUP); // Pull-up interno: acionada = LOW, desligada = HIGH

  pinMode(PINO_LED_BT, OUTPUT);
  pinMode(LED_PWM, OUTPUT);
  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_VERM, OUTPUT);

  analogWrite(LED_PWM, PWM_MIN);                 // Inicia o LED de progresso apagado
  estadoAnteriorChave = digitalRead(PINO_CHAVE); // Evita disparo falso ao ligar
}

// Exibe o cabecalho e as regras basicas no Monitor Serial / App
void exibirCabecalho() {
  Serial.println("       MINI GAME DE MATEMATICA          ");
  Serial.println("Escuro (<50%): Soma | Claro (>=50%): Subtracao");
  Serial.println("Bluetooth: 'A' liga LED azul | 'a' desliga");
}

// Substitui delay() longos usando millis() e mantem o Bluetooth responsivo
void aguardarComBluetooth(unsigned long duracao) {
  unsigned long inicio = millis();
  while (millis() - inicio < duracao) {
    verificarBluetooth();
  }
}

// Remove caracteres antigos ou sobras de quebra de linha do buffer Serial
void limparBufferSerial() {
  while (Serial.available() > 0) {
    Serial.read();
  }
}

// COMUNICACAO SERIAL / BLUETOOTH (App <-> Arduino)
// Monitora a chave fisica e envia 'B' (ligada) ou 'b' (desligada) apenas na mudanca de estado
void verificarChaveBluetooth() {
  int estadoAtual = digitalRead(PINO_CHAVE);
  if (estadoAtual != estadoAnteriorChave && (millis() - ultimoTempoChave >= DEBOUNCE_MS)) {
    if (estadoAtual == LOW) {
      Serial.println("B"); // Chave acionada (INPUT_PULLUP)
    } else {
      Serial.println("b"); // Chave desligada
    }
    estadoAnteriorChave = estadoAtual;
    ultimoTempoChave = millis();
  }
}

// Gerencia a comunicacao bidirecional: recebe 'A'/'a' do app e verifica a chave fisica
void verificarBluetooth() {
  // App -> Arduino: 'A' liga LED azul, 'a' desliga; outros caracteres sao ignorados
  if (Serial.available() > 0) {
    buf = Serial.read();
    if (buf == 'A') {
      digitalWrite(PINO_LED_BT, HIGH);
    } else if (buf == 'a') {
      digitalWrite(PINO_LED_BT, LOW);
    }
  }

  // Arduino -> App: envia 'B' ou 'b' apenas quando o estado da chave mudar
  verificarChaveBluetooth();
}

// FILTRAGEM E CALIBRACAO DE SENSORES
// Media de varias leituras para reduzir ruido nos sensores analogicos
int lerMediaAnalogica(int pino) {
  long soma = 0;
  for (int i = 0; i < AMOSTRAS_FILTRO; i++) {
    soma += analogRead(pino);
  }
  return soma / AMOSTRAS_FILTRO;
}

// Converte a leitura filtrada do LDR para porcentagem (0 a 100%)
int lerLuminosidadePct() {
  int leituraBruta = constrain(lerMediaAnalogica(LDR), LDR_MIN, LDR_MAX);
  return map(leituraBruta, LDR_MIN, LDR_MAX, 0, 100);
}

// Converte as leituras filtradas dos potenciometros para o intervalo 0 a 100
int lerRespostaCalibrada() {
  int brutoDez = constrain(lerMediaAnalogica(POT_DEZ), POT_MIN, POT_MAX);
  int brutoUni = constrain(lerMediaAnalogica(POT_UNI), POT_MIN, POT_MAX);

  int dez = map(brutoDez, POT_MIN, POT_MAX + 1, DEZ_MIN, DEZ_MAX + 1);
  int uni = map(brutoUni, POT_MIN, POT_MAX + 1, UNI_MIN, UNI_MAX + 1);

  // Trava a unidade em 0 quando a dezena chega a 10 para nao passar de 100
  if (dez >= DEZ_MAX) {
    dez = DEZ_MAX;
    uni = 0;
  }
  return (dez * 10) + uni;
}

// Leitura do botao com debounce baseado em millis()
bool botaoConfirmado() {
  if (digitalRead(BOTAO) == HIGH) {
    unsigned long inicio = millis();
    while (millis() - inicio < DEBOUNCE_MS) {
      if (digitalRead(BOTAO) == LOW) {
        return false; // Ruido eletrico descartado
      }
    }
    while (digitalRead(BOTAO) == HIGH) {
      verificarBluetooth(); // Aguarda soltar o botao sem travar o Bluetooth
    }
    aguardarComBluetooth(DEBOUNCE_MS);
    return true;
  }
  return false;
}

// Aguarda presenca no PIR com confirmacao para evitar disparos falsos
void aguardarJogador() {
  Serial.println("\nAproxime-se para jogar...");
  while (true) {
    verificarBluetooth();
    if (digitalRead(PIR) == HIGH) {
      aguardarComBluetooth(FILTRO_PIR_MS);
      if (digitalRead(PIR) == HIGH) {
        break; // Presenca confirmada
      }
    }
  }
  randomSeed(millis()); // Gera semente aleatoria diferente a cada partida
  limparBufferSerial(); // Limpa o buffer antes de pedir os dados dos jogadores
}

// CADASTRO E LOGICA DO JOGO
// Aguarda e le uma linha de texto enviada pela Serial, mantendo a chave ativa
String lerTexto() {
  while (Serial.available() == 0) {
    verificarChaveBluetooth();
  }
  String texto = Serial.readStringUntil('\n');
  texto.trim(); // Remove espacos extras e quebras de linha (\r, \n)
  return texto;
}

// Solicita e valida a quantidade de jogadores (entre 1 e MAX_JOGADORES)
int lerQuantidadeJogadores() {
  int n = 0;
  while (n < 1 || n > MAX_JOGADORES) {
    Serial.print("Quantos jogadores? (1 a ");
    Serial.print(MAX_JOGADORES);
    Serial.println(")");
    n = lerTexto().toInt();
  }
  return n;
}

// Solicita o nome do jogador; se vier vazio, define "Jogador X" como padrao
String lerNomeJogador(int j) {
  Serial.print("Nome do jogador ");
  Serial.print(j + 1);
  Serial.println(":");
  String nome = lerTexto();
  if (nome.length() == 0) {
    nome = "Jogador " + String(j + 1);
  }
  return nome;
}

// Cadastra todos os participantes da partida e zera suas pontuacoes
void cadastrarJogadores() {
  totalJogadores = lerQuantidadeJogadores();
  for (int j = 0; j < totalJogadores; j++) {
    nomes[j] = lerNomeJogador(j);
    pontos[j] = 0;
  }
}

// Espera o jogador apertar o botao para iniciar seu turno
void esperarInicioTurno() {
  while (!botaoConfirmado()) {
    verificarBluetooth();
  }
}

// Executa sequencialmente o turno completo (5 rodadas) de cada jogador
void executarTurnos() {
  for (int j = 0; j < totalJogadores; j++) {
    Serial.print("\nVez de ");
    Serial.println(nomes[j]);
    Serial.println("Aperte o botao para comecar...");
    esperarInicioTurno();
    atualizarProgressoPWM(0); // Zera o brilho do LED de progresso para o novo turno

    for (int r = 1; r <= RODADAS; r++) {
      jogarRodada(r, j);
    }

    Serial.print("\nFim do turno! ");
    Serial.print(nomes[j]);
    Serial.print(" fez ");
    Serial.print(pontos[j]);
    Serial.print("/");
    Serial.println(RODADAS);
  }
}

// Sorteia soma (escuro) ou subtracao (claro) sempre com resultado entre 0 e 100
void gerarContaPorLuminosidade(int &a, int &b, char &op, int &certo, int &luzPct) {
  luzPct = lerLuminosidadePct();

  if (luzPct < LIMITE_LUZ_PCT) { // Ambiente escuro: soma (0 <= a + b <= 100)
    a = random(0, 101);
    b = random(0, 101 - a);
    op = '+';
    certo = a + b;
  } else {                       // Ambiente claro: subtracao (0 <= a - b <= 100)
    a = random(0, 101);
    b = random(0, a + 1);
    op = '-';
    certo = a - b;
  }
}

// Controla uma rodada: exibe a conta, acompanha os potenciometros e avalia ao clicar
void jogarRodada(int rodada, int j) {
  int a, b, certo, luzPct;
  char op;
  gerarContaPorLuminosidade(a, b, op, certo, luzPct);

  Serial.print("\n[Luz: ");
  Serial.print(luzPct);
  Serial.print("%] Rodada ");
  Serial.print(rodada);
  Serial.print("/");
  Serial.print(RODADAS);
  Serial.print(" -> ");
  Serial.print(a);
  Serial.print(" ");
  Serial.print(op);
  Serial.print(" ");
  Serial.print(b);
  Serial.println(" = ?");

  int resp = 0;
  int ultimaResp = -1; // Evita repetir a mesma resposta na tela

  while (!botaoConfirmado()) {
    verificarBluetooth();
    resp = lerRespostaCalibrada();
    if (resp != ultimaResp) {
      Serial.print("Resposta: ");
      Serial.println(resp);
      ultimaResp = resp;
    }
  }

  avaliarResposta(resp, certo, j);
}

// Confere se o jogador acertou, aciona os LEDs de feedback e atualiza o LED PWM
void avaliarResposta(int resp, int certo, int j) {
  Serial.print("Voce respondeu: ");
  Serial.println(resp);

  if (resp == certo) {
    pontos[j]++;
    digitalWrite(LED_VERDE, HIGH);
    Serial.println("Acertou!");
  } else {
    digitalWrite(LED_VERM, HIGH);
    Serial.print("Errou! Era ");
    Serial.println(certo);
  }

  atualizarProgressoPWM(pontos[j]);
  aguardarComBluetooth(TEMPO_FEEDBACK);
  digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_VERM, LOW);
}

// Ajusta o brilho do LED PWM proporcionalmente aos acertos do jogador no turno
void atualizarProgressoPWM(int acertosJogador) {
  int brilho = map(acertosJogador, 0, RODADAS, PWM_MIN, PWM_MAX);
  analogWrite(LED_PWM, brilho);
}

// RANKING FINAL
// Ordena os jogadores por pontuacao (Bubble Sort) e exibe o ranking com tratamento de empates
void mostrarRanking() {
  int ordem[MAX_JOGADORES];
  for (int i = 0; i < totalJogadores; i++) {
    ordem[i] = i;
  }

  // Ordenacao decrescente dos indices conforme a pontuacao
  for (int i = 0; i < totalJogadores - 1; i++) {
    for (int k = 0; k < totalJogadores - 1 - i; k++) {
      if (pontos[ordem[k]] < pontos[ordem[k + 1]]) {
        int troca = ordem[k];
        ordem[k] = ordem[k + 1];
        ordem[k + 1] = troca;
      }
    }
  }

  Serial.println("\n========= RANKING =========");
  int posicao = 1;
  for (int i = 0; i < totalJogadores; i++) {
    // Mantem a mesma colocacao se a pontuacao empatar com a do jogador anterior
    if (i > 0 && pontos[ordem[i]] < pontos[ordem[i - 1]]) {
      posicao = i + 1;
    }
    Serial.print(posicao);
    Serial.print("o lugar: ");
    Serial.print(nomes[ordem[i]]);
    Serial.print(" - ");
    Serial.print(pontos[ordem[i]]);
    Serial.print("/");
    Serial.println(RODADAS);
  }
}
