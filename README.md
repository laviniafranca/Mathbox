# MathBox — Mini Game de Matemática em Arduino

> **Trabalho Final (P4) — Projeto Integrador**  
> Pontifícia Universidade Católica de Minas Gerais (PUC Minas) — Ciência da Computação | TI I Programação (2026/2)

## Sobre o Projeto e ODS 4
O **MathBox** é um mini game físico de cálculo mental desenvolvido em Arduino Uno para estimular o aprendizado de matemática de forma lúdica, tátil e competitiva (1 a 4 jogadores, 5 rodadas por turno e ranking final).

O projeto conecta-se diretamente à **ODS 4 (Educação de Qualidade)** da ONU, oferecendo uma ferramenta de reforço escolar esquemática de baixo custo que transforma o treino de soma e subtração em uma experiência interativa para estudantes e professores.

---

## Vídeos e Simulação
- **Pitch:** [---]
- **Demonstração do Protótipo:** https://drive.google.com/file/d/1a6KZrANBuLvDIJ1vd8LEhnGEVrkanU4i/view?usp=sharing
- **Circuito no Tinkercad:** https://www.tinkercad.com/things/37mPHl8RGrA/editel?returnTo=%2Fdashboard%2Fdesigns%2Fcircuits&sharecode=VnQF58FVTb9NNAXZavLtdktlj9SYlMs3Wm5dQ70q77w&sharecode=VnQF58FVTb9NNAXZavLtdktlj9SYlMs3Wm5dQ70q77w

---

## Hardware e Pinagem

| Componente | Pino no Arduino | Função |
| :--- | :---: | :--- |
| Potenciômetro 1 (Dezenas) | `A0` | Seleciona o dígito das dezenas (`0` a `10`) |
| Potenciômetro 2 (Unidades) | `A1` | Seleciona o dígito das unidades (`0` a `9`) |
| Sensor de Luminosidade (LDR) | `A2` | Define o modo: escuro (<50%) = soma; claro (>=50%) = subtração |
| Sensor de Presença (PIR) | `2` | Detecta aproximação do jogador para iniciar a partida |
| Chave Deslizante (Bluetooth) | `3` | Envia `'B'`/`'b'` ao aplicativo na mudança de estado |
| Botão (Pushbutton) | `4` | Inicia o turno e confirma cada resposta |
| LED Azul (Bluetooth) | `8` | Acionado remotamente pelo celular (`'A'` liga / `'a'` desliga) |
| LED Amarelo (PWM) | `~9` | Barra de progresso luminosa proporcional aos acertos |
| LED Verde | `12` | Feedback visual de acerto |
| LED Vermelho | `13` | Feedback visual de erro |
| Módulo Bluetooth | `0 (RX)` / `1 (TX)` | Comunicação Serial nativa (9600 baud) com o celular |

---

## Funcionalidades Técnicas (Firmware)
- **Modularidade:** código dividido em funções de responsabilidade única [`src/mathbox.cpp`](./src/mathbox.cpp/).
- **Filtragem e Calibração:** média de 10 leituras analógicas, conversão de luminosidade para porcentagem (`0–100%`), *debounce* por `millis()` no botão e na chave, e confirmação de sinal no PIR.
- **Temporização não bloqueante:** uso de `millis()` no lugar de `delay()` longos, mantendo a comunicação Bluetooth responsiva.
- **Gamificação:** modo multijogador (1 a 4), feedback imediato, progresso visual em PWM, adaptação por luminosidade e ranking com empates.

---

## Estrutura do Repositório
- [`src/`](./src/) — Código-fonte Arduino (`.cpp`) comentado.
- [`docs/`](./docs/) — Relatório final, slides da apresentação, proposta de MVP e algoritmo (PDFs).
- [`hardware/`](./hardware/) — Esquemático do Tinkercad e simulação.

---

## Equipe
- Álvaro Marinho da Silva Oliveira
- João Pedro Dias Nascimento Silva
- Júlia Camilo Neves
- Lavínia França da Silva
