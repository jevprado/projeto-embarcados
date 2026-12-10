# DeckMacro BLE — Estudo do Adafruit MacroPad RP2040 e proposta de reprodução com ESP32

**Disciplina:** Fundamentos de Sistemas Embarcados (FSE) — Trabalho 2 — 2026/2
**Produto estudado:** Adafruit MacroPad RP2040 (Product ID 5100)
**Proposta de protótipo:** DeckMacro BLE — teclado de macros/controlador multimídia sem fio em ESP32 (BLE HID)

### Integrantes

| Nome completo | Matrícula |
| ------------- | --------- |
| Eduardo de Almeida | 221008632 |
| José Eduardo Prado | 221008202 |


---

## SUMÁRIO

- [Resumo e status do documento](#resumo-e-status-do-documento)
- [1. Objetivos e escopo](#1-objetivos-e-escopo)
- [2. Seleção do sistema embarcado](#2-seleção-do-sistema-embarcado)
- [3. Informações levantadas sobre o sistema](#3-informações-levantadas-sobre-o-sistema)
  - [3.1 Descrição do produto selecionado](#31-descrição-do-produto-selecionado)
  - [3.2 Análise técnica detalhada: listagem de características](#32-análise-técnica-detalhada-listagem-de-características)
  - [3.3 Proposta de reprodução com ESP32](#33-proposta-de-reprodução-com-esp32)
  - [3.4 Pesquisa bibliográfica e tecnológica](#34-pesquisa-bibliográfica-e-tecnológica)
  - [3.5 Comparativo com produtos similares](#35-comparativo-com-produtos-similares)
- [4. Conclusão e atividades pendentes](#4-conclusão-e-atividades-pendentes)
- [Organização do repositório](#organização-do-repositório)
- [Referências bibliográficas e técnicas](#referências-bibliográficas-e-técnicas)

---

## RESUMO E STATUS DO DOCUMENTO

**Resumo.** Este documento estuda o **Adafruit MacroPad RP2040**, um teclado de macros comercial (12 teclas mecânicas, encoder rotativo, display OLED, LEDs RGB por tecla e alto-falante) que se conecta ao computador como dispositivo **USB HID**. O produto foi escolhido por ser um *hardware* aberto: esquemático, layout da placa, pinagem e exemplos de firmware estão publicados pelo fabricante, o que permite documentar quase todas as características pedidas com fonte primária. A partir dessa análise, propõe-se o **DeckMacro BLE**: um teclado de macros e controlador multimídia construído com **ESP32**, que substitui o cabo USB por **Bluetooth Low Energy usando o perfil HID over GATT (HOGP)**, mantendo teclas programáveis, encoder de volume, display e retorno visual/sonoro.

**Status.**

| Item | Situação |
| ---- | -------- |
| 3.1 Descrição do produto | Completo — figuras da Adafruit baixadas para `imagens/produto/`; fotos próprias opcionais |
| 3.2 Listagem de características | Completa — 2 itens marcados como "não identificado" (regulador e modelo do chip de Flash) |
| 3.3 Proposta ESP32 | Completa em nível conceitual — **pinagem e componentes precisam ser conferidos com a `Lista_de_Sensores.md` do professor** |
| 3.4 Artigos | 8 artigos de periódicos selecionados e resumidos + leitura complementar |
| 3.5 Comparativo | 6 produtos comparados + matriz de qualidade documental |
| Identificação do grupo | **Pendente** |

> **Atenção à data:** o README do enunciado indica entrega em **03/11/2026**. Confirmar com o professor se esta é a data vigente.

---

## 1. OBJETIVOS E ESCOPO

**Objetivo geral.** Realizar o estudo teórico de um produto embarcado comercial — funções, construção, componentes de hardware e software — e propor um modelo conceitual para reproduzi-lo, total ou parcialmente, com ESP32 e componentes do ecossistema ESP-IDF, servindo de base para o Trabalho Final.

**Objetivos específicos.**

1. Descrever o Adafruit MacroPad RP2040: funções, público, mercado e tecnologias de comunicação e controle.
2. Levantar, com fonte para cada item, as 12 categorias de características pedidas (processamento, memória, SO, sensores/atuadores, interfaces, I/O, energia, firmware, segurança, armazenamento e UI).
3. Identificar as tecnologias críticas do produto.
4. Propor a arquitetura de hardware e firmware do DeckMacro BLE em ESP32, mapeando cada característica do produto original a um recurso da ESP32.
5. Selecionar e resumir 8 artigos científicos publicados em periódicos (4 sobre tecnologias habilitadoras e 4 sobre aplicação/uso).
6. Comparar o produto com pelo menos 5 produtos similares.

**Escopo.**

- **Dentro do escopo:** pesquisa documental, análise técnica, diagramas conceituais, mapeamento de funções, plano de testes.
- **Fora do escopo nesta etapa:** montagem física, código-fonte final, medições de consumo e latência (planejadas para o Trabalho Final).

---

## 2. SELEÇÃO DO SISTEMA EMBARCADO

**Categoria:** periférico de entrada programável (teclado de macros / *macropad*), da família de dispositivos de automação de fluxo de trabalho no computador.

**Por que um teclado de macros?** É um sistema embarcado completo e de escala adequada à disciplina: tem sensores (chaves, encoder), atuadores (LEDs, display, alto-falante), um microcontrolador com firmware de tempo real (varredura, *debounce*, geração de relatórios HID) e uma interface de comunicação padronizada com o computador (USB HID). Ao mesmo tempo, pode ser reproduzido com os componentes simples disponíveis para a ESP32 (botões, encoder rotativo, display OLED, LEDs e buzzer).

**Por que o Adafruit MacroPad RP2040 e não o Elgato Stream Deck?** O Stream Deck é o produto mais conhecido da categoria, mas sua documentação de hardware é fechada: o fabricante informa apenas que usa um "microcontrolador ARM", sem identificar o chip [[22]](#ref22). O enunciado recomenda priorizar produtos com documentação aberta. O MacroPad RP2040, por outro lado, tem esquemático e arquivos de placa publicados no GitHub [[3]](#ref3), guia técnico completo [[1]](#ref1) e um microcontrolador com datasheet público [[4]](#ref4). O Stream Deck foi mantido como referência de mercado na comparação (Seção 3.5).

**Critérios usados na escolha.**

| Critério | Peso na decisão | MacroPad RP2040 | Stream Deck MK.2 |
| -------- | --------------- | --------------- | ---------------- |
| Esquemático público | Alto | Sim [[3]](#ref3) | Não |
| MCU identificado com datasheet | Alto | Sim (RP2040) [[4]](#ref4) | Não ("ARM MCU") [[22]](#ref22) |
| Firmware aberto/reprogramável | Médio | Sim (CircuitPython, Arduino, QMK) [[2]](#ref2) | Não (apenas SDK de plugins) |
| Componentes reproduzíveis com ESP32 | Alto | Sim (teclas, encoder, OLED, LEDs, buzzer) | Parcial (teclas com LCD individual) |
| Relevância de mercado | Médio | Nicho *maker* | Líder da categoria |

---

## 3. INFORMAÇÕES LEVANTADAS SOBRE O SISTEMA

### 3.1 Descrição do produto selecionado

#### Funções, público-alvo e contexto de uso

O MacroPad RP2040 é um teclado auxiliar de 3×4 teclas que o computador reconhece como teclado, mouse ou instrumento MIDI via USB. Cada tecla pode disparar uma tecla comum, uma combinação de atalho (ex.: `Ctrl+Shift+M`), uma sequência de texto ou um comando multimídia; o encoder rotativo costuma controlar volume, rolagem ou zoom; o display OLED mostra o perfil ativo e a função de cada tecla [[1]](#ref1)[[2]](#ref2).

**Principais funções**

- 12 teclas programáveis, cada uma ligada a um GPIO próprio (sem matriz), o que permite qualquer combinação de teclas simultâneas [[1]](#ref1).
- Encoder rotativo de 20 detentes por volta com botão de pressão [[2]](#ref2).
- Display OLED monocromático 128×64 (controlador SH1106) [[2]](#ref2).
- Um LED RGB endereçável (NeoPixel) por tecla [[1]](#ref1).
- Alto-falante de 8 mm com amplificador classe D para *feedback* sonoro [[2]](#ref2).
- Conector STEMMA QT (I2C) para expansão [[2]](#ref2).
- Atua como dispositivo USB HID (teclado, mouse, *consumer control*), MIDI ou serial [[2]](#ref2).

**Público-alvo:** *makers*, estudantes, programadores, criadores de conteúdo e profissionais que repetem atalhos (edição de vídeo/áudio, *streaming*, desenvolvimento de software). Uma análise especializada o descreve como uma das melhores opções de teclado programável para quem gosta de projetos DIY ou quer um segundo teclado flexível [[5]](#ref5).

**Contexto de uso:** sobre a mesa, ao lado do teclado principal, alimentado e conectado pelo mesmo cabo USB-C.

#### Segmento e tecnologias embarcadas

- **Segmento:** periféricos de produtividade e criação de conteúdo (*macro keypads* / *stream controllers*). No mesmo segmento estão o Elgato Stream Deck, o Logitech MX Creative Console e teclados numéricos programáveis como o Keychron Q0 Max (ver 3.5).
- **Aplicações:** atalhos de edição, controle de mídia, mudo de microfone em reuniões, troca de cenas em *streaming*, MIDI para produção musical, automação de tarefas repetitivas em ambientes profissionais (ver aplicações em 3.4.2).
- **Tecnologias de comunicação e controle:**
  - USB 1.1 Full Speed (controlador e PHY integrados ao RP2040) com classe **HID** e **MIDI** [[4]](#ref4)[[2]](#ref2);
  - barramentos internos **SPI** (OLED) e **I2C** (STEMMA QT) [[2]](#ref2);
  - **PIO** (*Programmable I/O*) do RP2040 para gerar o protocolo serial dos NeoPixels [[4]](#ref4);
  - *bootloader* **UF2** em ROM (atualização arrastando arquivo para uma unidade USB) [[1]](#ref1).
- **Preço de referência:** US$ 34,95 (versão *bare bones*, sem chaves e teclas) [[2]](#ref2).

#### Fotos, ilustrações e vistas internas

> As figuras 1 a 3 foram baixadas para [`imagens/produto/`](imagens/produto/) a partir do guia da Adafruit (licença Creative Commons BY-SA); a origem de cada uma está em [`imagens/produto/creditos-imagens.md`](imagens/produto/creditos-imagens.md).

**Figura 1 — MacroPad RP2040 (vista superior, sem teclas).** Fonte: Adafruit [[1]](#ref1).

![MacroPad RP2040 vista superior](imagens/produto/macropad-vista-superior.jpg)

**Figura 2 — Tour pela placa (componentes identificados).** Fonte: Adafruit [[1]](#ref1).

![Componentes da placa](imagens/produto/macropad-componentes.jpg)

**Figura 3 — Diagrama de pinagem oficial.** Fonte: Adafruit [[1]](#ref1).

![Pinagem MacroPad RP2040](imagens/produto/macropad-pinagem.png)

**Vista interna / esquemático:** o esquemático (duas folhas) está disponível em [learn.adafruit.com/assets/103270](https://learn.adafruit.com/assets/103270) e [learn.adafruit.com/assets/103272](https://learn.adafruit.com/assets/103272), e os arquivos EagleCAD (`.sch` e `.brd`, revisão D) estão em [github.com/adafruit/Adafruit-MacroPad-RP2040-PCB](https://github.com/adafruit/Adafruit-MacroPad-RP2040-PCB) [[3]](#ref3).

**Figura 4 — Diagrama de blocos do produto de referência (elaborado pelo grupo a partir de [1], [2] e [4]).**

```mermaid
flowchart LR
    USB[USB-C<br/>5 V + dados] --> REG[Regulador 3,3 V]
    USB <-->|USB 1.1 FS<br/>HID / MIDI / CDC| MCU
    REG --> MCU
    subgraph MCU[RP2040 — 2× Cortex-M0+ · 264 KB SRAM]
        PIO[PIO]
        SPI1[SPI]
        I2C[I2C]
        GPIO[GPIO]
        PWM[PWM]
    end
    FLASH[(Flash QSPI 8 MB)] <-->|QSPI / XIP| MCU
    KEYS[12 chaves MX<br/>1 GPIO por tecla] --> GPIO
    ENC[Encoder 20 detentes<br/>+ botão / BOOT] --> GPIO
    PIO --> NEO[12 NeoPixels RGB]
    SPI1 --> OLED[OLED 128×64 SH1106]
    PWM --> AMP[Amp. classe D<br/>PAM8302] --> SPK[Alto-falante 8 mm]
    I2C <--> QT[STEMMA QT]
    RST[Botão RESET] --> MCU
```

---

### 3.2 Análise técnica detalhada: listagem de características

Legenda: **N/A** = não se aplica ao produto; **N/I** = não identificado nas fontes consultadas.

#### 1. Unidade de processamento

| Característica | Descrição no produto | Fonte |
| -------------- | -------------------- | ----- |
| 1.1 Fabricante e modelo | Raspberry Pi Ltd — **RP2040** (microcontrolador, MCU) | [[1]](#ref1) [[4]](#ref4) |
| 1.2 Arquitetura e núcleos | ARM **Cortex-M0+** (ARMv6-M), **2 núcleos** | [[4]](#ref4) |
| 1.3 Clock | Até 133 MHz pela especificação do chip; a Adafruit informa operação em ~130 MHz no MacroPad | [[4]](#ref4) [[1]](#ref1) |
| 1.4 Co-processadores / unidades dedicadas | **Sem FPU e sem DSP**. Possui 2 blocos **PIO** com 4 máquinas de estado cada (8 no total), controlador **DMA**, divisor inteiro e interpoladores no bloco SIO, e bibliotecas de ponto flutuante otimizadas na ROM | [[4]](#ref4) [[24]](#ref24) |

#### 2. Memória

| Característica | Descrição no produto | Fonte |
| -------------- | -------------------- | ----- |
| 2.1 RAM | **264 KB de SRAM** interna, em 6 bancos independentes | [[4]](#ref4) |
| 2.2 ROM / Flash | ROM interna com *bootloader* USB (UF2). **Flash externa QSPI de 8 MB** (execução direta via XIP; o RP2040 aceita até 16 MB). **Modelo do chip de Flash: N/I** nas páginas consultadas — verificar no `.sch` [[3]](#ref3) | [[1]](#ref1) [[4]](#ref4) |
| 2.3 EEPROM | **Não possui** EEPROM dedicada; persistência é feita na própria Flash (ex.: sistema de arquivos do CircuitPython) | [[4]](#ref4) [[1]](#ref1) |

#### 3. Sistema operacional

| Característica | Descrição no produto | Fonte |
| -------------- | -------------------- | ----- |
| 3.1 Tipo | **Sem SO fixo**: o produto é vendido como placa programável. As opções documentadas são **CircuitPython** (interpretador rodando *bare-metal*), **Arduino** (*bare-metal*, laço `loop()`), **MicroPython** e **QMK** (firmware de teclado). Também há suporte oficial no **Zephyr RTOS** | [[1]](#ref1) [[2]](#ref2) [[6]](#ref6) |
| 3.2 Versão | CircuitPython 10.2.1 é a versão estável listada para a placa no momento da consulta; QMK com suporte "básico/inicial" segundo a Adafruit (OLED não suportado no QMK) | [[7]](#ref7) [[2]](#ref2) |

#### 4. Sensores e atuadores

| Característica | Descrição no produto | Conexão com a MCU | Fonte |
| -------------- | -------------------- | ----------------- | ----- |
| 4.1 Sensor — teclas | 12 soquetes *hot-swap* compatíveis com chaves Cherry MX | **1 GPIO por tecla**, ativo em nível baixo (pressionar aterra o pino; *pull-up* interno) | [[1]](#ref1) [[2]](#ref2) |
| 4.1 Sensor — encoder | Encoder rotativo incremental, 20 detentes/volta, com chave de pressão (também usada como BOOT) | 2 GPIOs para quadratura (A/B) + 1 GPIO para a chave | [[1]](#ref1) [[2]](#ref2) |
| 4.1 Sensor — temperatura interna | Sensor de temperatura integrado ao ADC do RP2040 | Canal interno do ADC | [[4]](#ref4) |
| 4.2 Atuador — LEDs RGB | 12 NeoPixels (um por tecla), dados GRB a 800 kHz | 1 GPIO, sinal gerado por PIO | [[1]](#ref1) [[4]](#ref4) |
| 4.2 Atuador — display | OLED 128×64 monocromático, controlador SH1106 | **SPI** de hardware (+ DC, RST, CS) | [[1]](#ref1) [[2]](#ref2) |
| 4.2 Atuador — som | Alto-falante/buzzer de 8 mm com amplificador classe D e filtro RC. Amplificador trocado de PAM8301 para **PAM8302** em 06/09/2023 | 1 GPIO de áudio (PWM) + 1 GPIO de habilitação | [[2]](#ref2) |
| 4.2 Atuador — LED de status | LED vermelho na placa | GPIO | [[1]](#ref1) |
| 4.3 Expansão | Conector STEMMA QT/Qwiic com *pull-ups* de 10 kΩ para 3,3 V | **I2C** | [[1]](#ref1) |

#### 5. Interfaces de comunicação com fio

| Característica | Descrição no produto | Fonte |
| -------------- | -------------------- | ----- |
| USB | **USB-C**, USB 1.1 (controlador e PHY integrados ao RP2040, modo *device* e *host*); no produto atua como *device* HID / MIDI / CDC-serial | [[4]](#ref4) [[2]](#ref2) |
| SPI | 2 controladores no chip; um usado pelo OLED | [[4]](#ref4) [[1]](#ref1) |
| I2C | 2 controladores no chip; um exposto no STEMMA QT | [[4]](#ref4) [[1]](#ref1) |
| UART | 2 controladores no chip; disponível para depuração | [[4]](#ref4) [[8]](#ref8) |
| CAN, Ethernet, RS-485 | **N/A** | [[4]](#ref4) |

#### 6. Interfaces de comunicação sem fio

| Característica | Descrição no produto | Fonte |
| -------------- | -------------------- | ----- |
| 6.1 Wi-Fi, Bluetooth, Zigbee etc. | **N/A — o produto não tem rádio.** O RP2040 não possui interface sem fio | [[4]](#ref4) [[2]](#ref2) |
| 6.2 Protocolos de aplicação | N/A (a comunicação com o host é feita por USB HID/MIDI) | [[2]](#ref2) |

#### 7. Unidades de entrada/saída (I/O)

| Característica | Descrição no produto | Fonte |
| -------------- | -------------------- | ----- |
| 7.1 GPIO | RP2040 com 30 GPIOs; no MacroPad quase todos estão ocupados por teclas, encoder, OLED, NeoPixels, áudio e I2C | [[24]](#ref24) [[1]](#ref1) |
| 7.2 ADC / DAC | ADC de **12 bits**, 500 kS/s, 4 entradas externas + sensor de temperatura interno. **Sem DAC** — o áudio é sintetizado por PWM + filtro RC | [[4]](#ref4) [[2]](#ref2) |
| 7.3 PWM | 16 canais PWM; usado para gerar os tons do alto-falante (ex.: tons de 988 Hz e 1319 Hz no exemplo de inicialização) | [[4]](#ref4) [[1]](#ref1) |

#### 8. Fonte de energia e sistema de alimentação

| Característica | Descrição no produto | Fonte |
| -------------- | -------------------- | ----- |
| 8.1 Tipo | Alimentação pelo **USB-C (5 V do host)**; sem bateria | [[2]](#ref2) |
| 8.2 Gerenciamento (PMIC) | Sem PMIC dedicado. Regulador de 3,3 V na placa (**modelo N/I** — conferir no `.sch`); o RP2040 tem regulador LDO interno programável para o núcleo | [[3]](#ref3) [[4]](#ref4) |
| 8.3 Economia de energia | O RP2040 suporta modos *sleep* e *dormant*; os firmwares de demonstração não os exploram, pois o produto é alimentado por USB | [[24]](#ref24) |
| 8.4 Backup de energia | **N/A** (sem bateria ou supercapacitor) | [[2]](#ref2) |
| 8.5 Reset / watchdog | Botão de RESET lateral (duplo toque entra no *bootloader*); *watchdog* por hardware no RP2040 | [[1]](#ref1) [[4]](#ref4) |
| 8.6 Supervisor de energia | Circuito de *power-on reset* e detecção de *brown-out* integrados ao RP2040 (sem supervisor externo identificado) | [[4]](#ref4) |

#### 9. Firmware e atualizações

| Característica | Descrição no produto | Fonte |
| -------------- | -------------------- | ----- |
| 9.1 Firmware | Firmware de demonstração em CircuitPython/UF2; código de exemplo aberto em CircuitPython (`adafruit_macropad`, `adafruit_hid`, `adafruit_midi`) e Arduino (SH110X, NeoPixel, RotaryEncoder) | [[1]](#ref1) |
| 9.2 Atualização | **Sem OTA** (não há rádio). Atualização por USB: segurar o botão do encoder e apertar RESET faz surgir a unidade `RPI-RP2`, na qual se arrasta o arquivo `.uf2` | [[1]](#ref1) |

#### 10. Unidade de proteção e segurança

| Característica | Descrição no produto | Fonte |
| -------------- | -------------------- | ----- |
| 10.1 Criptografia por hardware | **N/A** — o RP2040 não tem aceleradores AES/SHA/RSA | [[4]](#ref4) |
| 10.2 HSM / Secure Element | **N/A** | [[3]](#ref3) |
| 10.3 Secure Boot / criptografia da Flash | **N/A** — qualquer `.uf2` pode ser gravado; recursos de *secure boot* só surgiram na geração seguinte (RP2350) | [[4]](#ref4) [[24]](#ref24) |
| 10.4 Outras | Nenhuma autenticação: o host confia em qualquer dispositivo HID conectado (característica da classe USB HID) | [[23]](#ref23) |

#### 11. Armazenamento externo

| Característica | Descrição no produto | Fonte |
| -------------- | -------------------- | ----- |
| 11.1 SD, eMMC etc. | **N/A**. No CircuitPython, parte da Flash de 8 MB é exposta ao PC como unidade USB `CIRCUITPY` para guardar código e arquivos | [[1]](#ref1) |

#### 12. Interface com o usuário (UI)

| Característica | Descrição no produto | Fonte |
| -------------- | -------------------- | ----- |
| 12.1 Displays | OLED 128×64 SH1106 + 12 LEDs RGB + LED vermelho | [[1]](#ref1) [[2]](#ref2) |
| 12.2 Botões / toque | 12 teclas mecânicas, encoder com botão, RESET | [[1]](#ref1) |
| 12.3 Outras | Alto-falante para *feedback* sonoro; configuração por edição de código (sem aplicativo dedicado) | [[1]](#ref1) [[2]](#ref2) |

#### Detalhe da comunicação USB HID

O ponto central do produto é ser reconhecido pelo computador **sem driver específico**. Isso é possível pela classe **HID** (*Human Interface Device*) do USB [[23]](#ref23):

1. **Enumeração.** Ao ser conectado, o dispositivo informa seus descritores (dispositivo, configuração, interface) e um **descritor de relatório** (*report descriptor*). Esse descritor diz ao sistema operacional o formato dos dados: quantos bits representam modificadores, quantas teclas simultâneas, que *usages* (códigos) existem.
2. **Dispositivo composto.** O MacroPad declara várias funções ao mesmo tempo — teclado, mouse, *consumer control* (teclas multimídia), MIDI e serial — e o sistema operacional cria um dispositivo lógico para cada uma [[1]](#ref1) [[2]](#ref2).
3. **Relatórios de entrada.** A cada evento, o firmware envia um relatório por um *endpoint* de interrupção:
   - **Teclado (formato *boot*, 8 bytes):** `[modificadores][reservado][tecla1..tecla6]`. Os modificadores são bits (Ctrl, Shift, Alt, GUI esquerdos e direitos); as teclas são códigos da página *Keyboard/Keypad* (0x07) das HID Usage Tables.
   - **Consumer control (16 bits):** um código da página *Consumer* (0x0C), ex.: *Volume Increment* = 0xE9, *Play/Pause* = 0xCD.
   - Para "soltar" a tecla, envia-se um novo relatório zerado.
4. **Varredura e *polling*.** O host consulta o *endpoint* em intervalos definidos pelo próprio dispositivo (até 1 ms em Full Speed). Como cada tecla do MacroPad tem GPIO próprio, não há *ghosting* e o firmware pode reportar qualquer combinação de teclas.
5. **Exemplos documentados.** O guia da Adafruit traz exemplos que enviam a letra "a", `Shift+B`, a frase "Hello, World!", um comando de abaixar volume e cliques/movimento de mouse a partir do encoder, além de mensagens MIDI de nota e *control change* [[1]](#ref1).

**Relevância para a proposta:** na ESP32, o mesmo descritor de relatório HID é reaproveitado, mas transportado pelo perfil **HID over GATT (HOGP)** do Bluetooth LE em vez do USB [[21]](#ref21). A lógica de "pressionar → relatório; soltar → relatório zerado" é idêntica.

#### Tecnologias críticas do produto

Sem as tecnologias abaixo o produto não seria viável:

| Tecnologia | Por que é crítica |
| ---------- | ----------------- |
| **USB HID (classe padrão)** | Permite funcionar em Windows, macOS e Linux sem driver, que é a proposta de valor do produto |
| **Controlador USB integrado + pilha USB do firmware** | Sem USB nativo no MCU seria necessário um chip ponte, encarecendo e limitando o produto |
| **GPIO individual por tecla + *debounce* em firmware** | Garante leitura confiável e sem *ghosting* das 12 teclas |
| **PIO do RP2040** | Gera o protocolo temporizado dos NeoPixels sem ocupar a CPU |
| **Bootloader UF2 em ROM** | Torna o dispositivo praticamente impossível de "bricar" e simplifica a reprogramação pelo usuário |
| **Firmware aberto (CircuitPython/Arduino/QMK)** | É o diferencial de mercado frente aos concorrentes fechados |

---

### 3.3 Proposta de reprodução com ESP32

#### Conceito do protótipo

O **DeckMacro BLE** é um teclado de macros e controlador multimídia **sem fio**. Ele reproduz as funções principais do MacroPad RP2040 — teclas programáveis, encoder de volume, display de status e *feedback* por LED/som — e acrescenta o que o produto original não tem: **conexão Bluetooth LE** e **operação a bateria**.

| Aspecto | MacroPad RP2040 (referência) | DeckMacro BLE (proposta) |
| ------- | ---------------------------- | ------------------------ |
| Enlace com o host | USB HID (com fio) | **BLE HID over GATT** (sem fio) |
| Teclas | 12 chaves MX | 8 botões táteis (escalável até 12) |
| Encoder | 20 detentes + botão | Módulo encoder incremental com botão (ex.: KY-040) |
| Display | OLED SH1106 SPI | OLED 128×64 (ex.: SSD1306) via **I2C** |
| LEDs | 12 NeoPixels | 1 LED RGB endereçável ou LED RGB comum (status) |
| Som | Alto-falante + amp. classe D | Buzzer passivo via PWM (LEDC) |
| Energia | USB 5 V | USB 5 V **ou** bateria Li-ion com carregador (opcional) |
| Perfis | Editando o código | 3 perfis salvos em NVS, troca por tecla dedicada |

**Requisitos funcionais (RF)**

- **RF01** — Parear com o computador/celular como teclado BLE e reconectar automaticamente aos dispositivos já pareados (*bonding*).
- **RF02** — Enviar atalhos de teclado (modificadores + tecla) e comandos multimídia (*consumer control*).
- **RF03** — Ajustar volume pelo encoder (horário = aumenta; anti-horário = diminui; pressão = mudo).
- **RF04** — Manter 3 perfis de mapeamento, trocados por uma tecla, com o perfil ativo mostrado no display.
- **RF05** — Exibir estado da conexão (anunciando / conectado / desconectado), perfil e bateria.
- **RF06** — Dar *feedback* por LED e bipe ao trocar de perfil e ao conectar.
- **RF07** — Entrar em modo de baixo consumo após um tempo sem uso e acordar ao pressionar o botão do encoder.

**Requisitos não funcionais (RNF)**

- **RNF01** — Latência tecla→ação percebida abaixo de 50 ms (meta a medir).
- **RNF02** — Nenhum acionamento duplo por trepidação mecânica (*bounce*).
- **RNF03** — Funcionar com Windows, Linux e Android sem driver adicional.
- **RNF04** — Firmware em ESP-IDF com FreeRTOS, organizado em tarefas.

#### Componentes e correspondência com a lista disponível

> ⚠️ **Pendência:** não foi possível acessar a `Lista_de_Sensores.md` do repositório da disciplina durante a pesquisa. A coluna "Na lista?" deve ser preenchida pelo grupo antes da entrega; os modelos abaixo são os mais comuns em kits para ESP32 e podem ser trocados por equivalentes da lista.

| Função | Componente proposto | Interface | Equivale a (no MacroPad) | Na lista? |
| ------ | ------------------- | --------- | ------------------------ | --------- |
| Processamento + rádio | ESP32 DevKit (módulo ESP32-WROOM-32) | — | RP2040 | _conferir_ |
| Teclas | 8 botões táteis 12×12 mm (ou teclado de membrana 4×4, como alternativa) | GPIO | 12 chaves MX | _conferir_ |
| Encoder | Módulo encoder rotativo KY-040 (ou equivalente) | GPIO (A/B + SW) | Encoder 20 detentes | _conferir_ |
| Display | OLED 0,96" 128×64 SSD1306 | I2C | OLED SH1106 (SPI) | _conferir_ |
| LED de status | LED RGB endereçável WS2812 **ou** LED RGB comum (3 resistores) | RMT / LEDC | NeoPixels | _conferir_ |
| Som | Buzzer passivo | LEDC (PWM) | Alto-falante + PAM8302 | _conferir_ |
| Bateria (opcional) | Célula Li-ion 18650 + módulo carregador TP4056 com proteção | — | (não existe no original) | _conferir_ |
| Medição de bateria (opcional) | Divisor resistivo 100 kΩ/100 kΩ | ADC1 | (não existe no original) | _conferir_ |

**Pinagem proposta (ESP32-WROOM-32 DevKit)**

A escolha evita os pinos de *strapping* (GPIO 0, 2, 5, 12, 15), os pinos ligados à Flash (GPIO 6–11) e os pinos 34–39 para botões (são apenas entrada e não têm *pull-up* interno) [[9]](#ref9).

| Sinal | GPIO | Observação |
| ----- | ---- | ---------- |
| Tecla K1 … K4 | 32, 33, 25, 26 | Entrada com *pull-up* interno, ativa em nível baixo |
| Tecla K5 … K8 | 27, 14, 13, 23 | Idem |
| Encoder CLK (A) | 18 | Quadratura lida pelo periférico **PCNT** |
| Encoder DT (B) | 19 | Idem |
| Encoder SW | 4 | Pino RTC: usado também para **acordar** do *deep sleep* (ext0) |
| OLED SDA / SCL | 21 / 22 | I2C padrão, 400 kHz |
| LED WS2812 (dados) | 16 | Periférico **RMT** (em módulos WROVER, 16/17 são da PSRAM — trocar) |
| Buzzer | 17 | **LEDC** (PWM) |
| Tensão da bateria | 35 | **ADC1**, via divisor resistivo |

#### Mapeamento de controles para comandos HID

Perfil padrão **"Mídia/Reuniões"** (os códigos seguem as HID Usage Tables [[23]](#ref23)):

| Controle | Ação | Tipo de relatório | Código HID |
| -------- | ---- | ----------------- | ---------- |
| K1 | Play/Pause | Consumer (página 0x0C) | 0x00CD |
| K2 | Faixa anterior | Consumer | 0x00B6 |
| K3 | Próxima faixa | Consumer | 0x00B5 |
| K4 | Mudo do sistema | Consumer | 0x00E2 |
| K5 | Mudo no Teams/Meet: `Ctrl+Shift+M` | Teclado (página 0x07) | mod = Ctrl+Shift (0x03), tecla `M` = 0x10 |
| K6 | Captura de tela (Windows): `Win+Shift+S` | Teclado | mod = GUI+Shift (0x0A), tecla `S` = 0x16 |
| K7 | Tecla livre para macro do usuário: `F13` | Teclado | 0x68 |
| K8 | **Trocar perfil** (ação local, nada é enviado ao host) | — | — |
| Encoder ↻ | Volume + | Consumer | 0x00E9 |
| Encoder ↺ | Volume − | Consumer | 0x00EA |
| Encoder (pressão) | Mudo | Consumer | 0x00E2 |

Perfil **"Edição"** (exemplo): K1 `Ctrl+C`, K2 `Ctrl+V`, K3 `Ctrl+Z`, K4 `Ctrl+Shift+Z`, K5 `Ctrl+S`; encoder = rolagem/zoom. Perfil **"Programação"**: atalhos do VS Code e macros de texto.

**Formato dos relatórios (descritor composto, com *Report ID*):**

```text
Report ID 1 — Teclado (8 bytes):
  [modificadores][0x00][k1][k2][k3][k4][k5][k6]
  bit0 LCtrl | bit1 LShift | bit2 LAlt | bit3 LGUI | bit4..7 = lado direito

Report ID 2 — Consumer control (2 bytes):
  [usage LSB][usage MSB]      ex.: 0xE9 0x00 = Volume +

Sequência de um toque:  relatório com a tecla  →  relatório zerado (soltar)
```

**Serviços BLE expostos (perfil HOGP)** [[21]](#ref21)

| Serviço | UUID | Papel |
| ------- | ---- | ----- |
| HID Service | 0x1812 | *Report Map* (descritor), *Reports* de entrada, *HID Information*, *Control Point*, *Protocol Mode* |
| Battery Service | 0x180F | Nível de bateria (obrigatório no HOGP) |
| Device Information | 0x180A | Fabricante, modelo, PnP ID (obrigatório no HOGP) |

#### Mapeamento do produto de referência para os recursos ESP32

| Característica (3.2) | MacroPad RP2040 | Recurso equivalente na ESP32 | Observação |
| -------------------- | --------------- | ---------------------------- | ---------- |
| 1. Processamento | 2× Cortex-M0+ @ 133 MHz, sem FPU | 2× Xtensa LX6 @ até 240 MHz, com FPU de precisão simples [[9]](#ref9) | Folga de processamento; núcleo 0 pode ficar com a pilha BLE |
| 1.4 Co-processadores | PIO, DMA | **ULP** (baixo consumo), **RMT** (WS2812), **PCNT** (encoder) [[9]](#ref9) | RMT substitui o PIO para os LEDs; PCNT lê o encoder em hardware |
| 2.1 RAM | 264 KB SRAM | 520 KB SRAM + 16 KB SRAM RTC [[9]](#ref9) | Suficiente para NimBLE + display |
| 2.2 Flash | 8 MB QSPI externa | 4 MB SPI no módulo (típico) [[9]](#ref9) | Perfis guardados em partição **NVS** |
| 2.3 EEPROM | Não tem | NVS (chave-valor na Flash) | Mesma ideia de persistência em Flash |
| 3. SO | CircuitPython / Arduino / QMK | **FreeRTOS** (ESP-IDF) | Tarefas com prioridades definidas |
| 4. Teclas | 12 GPIO, *pull-up* | 8 GPIO, *pull-up* interno | *Debounce* em firmware |
| 4. Encoder | GPIO + interrupção | **PCNT** com filtro de *glitch* | Menos carga na CPU |
| 4. Display | OLED SH1106 / SPI | OLED SSD1306 / I2C | Biblioteca de display via `esp_lcd` ou driver próprio |
| 4. LEDs | NeoPixel via PIO | WS2812 via **RMT** | Componente `led_strip` do ESP-IDF |
| 4. Som | PWM + amp. classe D | **LEDC** + buzzer passivo | Volume menor, suficiente para bipes |
| 5. USB | USB 1.1 HID nativo | **Não há USB nativo** na ESP32 clássica; o USB da DevKit é só alimentação/gravação via ponte serial | Ver "Alternativas" (ESP32-S3) |
| 6. Sem fio | Não tem | **Bluetooth 4.2 BR/EDR + BLE**, Wi-Fi 802.11 b/g/n [[9]](#ref9) | BLE HOGP é o novo enlace principal |
| 7. ADC/DAC | ADC 12 bits, sem DAC | ADC 12 bits (18 canais), 2 DACs de 8 bits [[9]](#ref9) | ADC1 para bateria |
| 7. PWM | 16 canais | LEDC com até 16 canais [[9]](#ref9) | — |
| 8. Energia | USB, sem modos de baixo consumo explorados | *Modem-sleep*, *light-sleep*, *deep-sleep* (~10 µA no chip) [[9]](#ref9) | Essencial com bateria |
| 8.5 Watchdog | Watchdog RP2040 | *Task WDT* + *Interrupt WDT* do ESP-IDF | — |
| 8.6 *Brown-out* | POR/BOD do RP2040 | Detector de *brown-out* da ESP32 | — |
| 9.2 Atualização | UF2 por USB, sem OTA | Gravação serial; **OTA** possível via Wi-Fi (partições `ota_0/ota_1`) | OTA fica como extensão opcional |
| 10. Segurança | Nenhuma | AES/SHA/RSA por hardware, **Secure Boot**, **Flash Encryption**, eFuse [[9]](#ref9); pareamento BLE com **LE Secure Connections** | Ver desafios |
| 12. UI | OLED + LEDs + som + teclas | OLED + LED + buzzer + teclas | Equivalente |

#### Arquitetura de firmware proposta

**Diagrama de blocos do protótipo**

```mermaid
flowchart LR
    subgraph ENTRADAS
        K[8 botões<br/>GPIO pull-up]
        E[Encoder KY-040<br/>A/B + SW]
    end
    subgraph ESP32[ESP32-WROOM-32 · FreeRTOS]
        GP[GPIO + debounce]
        PC[PCNT]
        LOG[Lógica de perfis<br/>+ macros]
        NVS[(NVS:<br/>perfis + bonding)]
        BLE[NimBLE<br/>HID over GATT]
        UI[UI: I2C / RMT / LEDC]
        PM[Energia: ADC1 +<br/>sleep]
    end
    K --> GP --> LOG
    E --> PC --> LOG
    LOG <--> NVS
    LOG --> BLE
    BLE <-.->|BLE 2,4 GHz| HOST[PC / notebook / celular]
    LOG --> UI
    UI --> OLED[OLED 128×64]
    UI --> LED[LED RGB]
    UI --> BZ[Buzzer]
    BAT[Bateria Li-ion<br/>+ TP4056] --> PM
    USB[USB 5 V] --> PM
```

**Tarefas FreeRTOS**

| Tarefa | Prioridade | Período / gatilho | Responsabilidade |
| ------ | ---------- | ----------------- | ---------------- |
| `input_task` | Alta | a cada 1 ms (timer) | Lê teclas, aplica *debounce* (estado estável por 5 ms), lê contador do PCNT, publica eventos em `q_events` |
| `logic_task` | Média | bloqueada em `q_events` | Consulta o perfil ativo, gera relatórios HID (incluindo sequências de macro com atrasos) e publica em `q_hid` |
| `hid_task` | Média | bloqueada em `q_hid` | Se conectado, envia o relatório pelo HOGP; se desconectado, descarta e sinaliza a UI |
| Host NimBLE | (definida pelo ESP-IDF) | eventos de rádio | Anúncio, conexão, pareamento/*bonding*, GATT |
| `ui_task` | Baixa | 10 Hz ou sob evento | Atualiza display, LED e bipes |
| `power_task` | Baixa | 1 Hz | Lê bateria (ADC1 + calibração), controla inatividade e entra em *sleep* |

Comunicação entre tarefas: **filas** (`q_events`, `q_hid`) e um **event group** com os bits `BLE_CONNECTED`, `PROFILE_CHANGED`, `LOW_BATTERY`.

**Máquina de estados da conexão**

```mermaid
stateDiagram-v2
    [*] --> Inicializacao
    Inicializacao --> Anunciando: pilha BLE pronta
    Anunciando --> Conectado: host conecta e criptografa o enlace
    Conectado --> Anunciando: desconexão
    Anunciando --> Sono: sem conexão por 2 min
    Conectado --> Sono: sem uso por 10 min
    Sono --> Inicializacao: botão do encoder (ext0)
```

#### Processamento, sistema operacional e recursos da ESP32

- **CPU:** a ESP32 tem 1 ou 2 núcleos Xtensa LX6 de 32 bits a até 240 MHz, 448 KB de ROM, 520 KB de SRAM e 16 KB de SRAM no domínio RTC [[9]](#ref9). A proposta fixa a pilha Bluetooth em um núcleo e a aplicação no outro.
- **FreeRTOS (ESP-IDF):** escalonamento preemptivo por prioridade, filas e *event groups*. É o equivalente ao laço principal do CircuitPython/Arduino do MacroPad, com a vantagem de separar tarefas de tempo crítico (varredura) das demais (display).
- **Pilha Bluetooth:** a ESP32 é compatível com Bluetooth v4.2 BR/EDR e BLE [[9]](#ref9). O ESP-IDF oferece duas pilhas (Bluedroid e NimBLE) e o componente `esp_hid`, cujo exemplo oficial cria dispositivos HID em modo BT clássico, BLE ou dual [[10]](#ref10). O exemplo `ble_hid_device_demo` já implementa os relatórios de mouse, teclado, *consumer control* e *vendor* [[11]](#ref11).
- **Periféricos usados:** GPIO, PCNT, I2C, RMT, LEDC, ADC1, timers e controladores de *sleep*.
- **Segurança disponível:** *secure boot*, *flash encryption*, 1024 bits de OTP e aceleração de AES, SHA-2, RSA e RNG por hardware [[9]](#ref9).

#### Alternativas de implementação

| Alternativa | Vantagens | Desvantagens | Decisão |
| ----------- | --------- | ------------ | ------- |
| **A. ESP-IDF + `esp_hid` + NimBLE** | Oficial, FreeRTOS explícito, menor uso de RAM que Bluedroid, controle fino de segurança e energia | Curva de aprendizado maior | **Escolhida** |
| B. ESP-IDF + Bluedroid (`ble_hid_device_demo`) | Exemplo pronto com 4 tipos de relatório [[11]](#ref11) | Pilha mais pesada | Plano B |
| C. Arduino + biblioteca de teclado BLE da comunidade | Protótipo em horas | Menos controle; não atende à exigência de ESP-IDF | Apenas para teste rápido de hardware |
| D. ESP32-S3 com USB OTG nativo (USB HID + BLE HID) | Reproduz **também** o modo com fio do MacroPad | Depende de haver ESP32-S3 disponível; a S3 não tem BT clássico | Extensão, se o hardware existir |
| E. Teclado de membrana 4×4 em matriz | 16 teclas com 8 GPIOs | *Ghosting* sem diodos; sensação tátil inferior | Alternativa se faltarem botões |

#### Limitações e desafios esperados

| # | Limitação / desafio | Impacto | Mitigação |
| - | ------------------- | ------- | --------- |
| 1 | **Sem USB nativo** na ESP32 clássica | O modo com fio do MacroPad não é reproduzido | Usar BLE; opcionalmente ESP32-S3 (alternativa D) |
| 2 | **Latência BLE** depende do intervalo de conexão negociado pelo host (mínimo de 7,5 ms na especificação) | Atraso maior e menos previsível que USB | Solicitar intervalo curto; medir latência (Teste T5) |
| 3 | **Pareamento e reconexão** variam entre Windows, Linux e Android | Falhas de reconexão após *sleep* | *Bonding* salvo em NVS; testar nos 3 sistemas |
| 4 | **Segurança do enlace**: teclados BLE com pareamento "Just Works" não têm proteção contra ataques de intermediário (MITM) [A3](#refA3) | Injeção ou captura de teclas | LE Secure Connections; avaliar *passkey* exibida no OLED |
| 5 | **Consumo da DevKit** em *deep sleep*: LED de energia, regulador e conversor USB-serial da placa consomem bem mais que o chip | Autonomia real menor que a teórica | Medir; documentar a diferença; usar módulo sem LED se necessário |
| 6 | **Despertar por várias teclas**: na ESP32 clássica, o modo ext1 só acorda com "todos em nível baixo" ou "qualquer em nível alto" | Teclas com *pull-up* não acordam o chip individualmente | Acordar pelo botão do encoder (ext0); ou religar teclas com *pull-down* e usar ext1 "qualquer em nível alto" |
| 7 | **Teclas com LCD individual** (estilo Stream Deck) | Não reproduzível com os componentes simples | Substituído por OLED único com legenda das teclas |
| 8 | **Áudio**: buzzer passivo tem volume e timbre limitados | Só bipes | Aceito |
| 9 | Configuração de perfis **sem aplicativo** no PC | Mudança de macro exige recompilar | Extensão futura: serviço GATT próprio ou página web via Wi-Fi |

#### Critérios de teste e aceitação

| ID | Teste | Procedimento | Critério de aceitação |
| -- | ----- | ------------ | --------------------- |
| T1 | Enumeração BLE | Parear com Windows, Linux e Android | Reconhecido como teclado nos 3 sistemas, sem driver |
| T2 | Relatórios de teclado | Acionar K5–K7 em um editor de texto/aplicativo | Atalho correto em 100% de 50 acionamentos |
| T3 | *Consumer control* | Acionar K1–K4 e o encoder com um player aberto | Play/pause, faixas e volume respondem |
| T4 | *Debounce* | 100 toques rápidos em cada tecla | Zero acionamentos duplos |
| T5 | Latência | Filmar tecla e tela em câmera lenta (ou GPIO de marcação + analisador lógico) | Mediana < 50 ms |
| T6 | Reconexão | Desligar/ligar o host e acordar o dispositivo | Reconecta sem novo pareamento em < 5 s |
| T7 | Perfis | Trocar perfil, desligar e religar | Perfil e mapeamento preservados (NVS) |
| T8 | Consumo | Multímetro em série: anunciando, conectado ocioso, *deep sleep* | Valores medidos e registrados |
| T9 | Robustez | Uso contínuo por 2 h | Sem reinicializações do *watchdog* |

---

### 3.4 Pesquisa bibliográfica e tecnológica

Todos os oito artigos abaixo foram publicados em **periódicos científicos** (*journals*). Os links levam ao texto completo quando ele é de acesso aberto ou à página da editora/DOI.

#### 3.4.1 Artigos sobre tecnologias habilitadoras

**A1 — GOMEZ, C.; OLLER, J.; PARADELLS, J. *Overview and Evaluation of Bluetooth Low Energy: An Emerging Low-Power Wireless Technology*. Sensors, v. 12, n. 9, p. 11734–11753, 2012.** DOI: [10.3390/s120911734](https://doi.org/10.3390/s120911734) — [texto completo (PMC)](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC3478807/)

*Resumo:* artigo de referência sobre a pilha do BLE (camada física, enlace, L2CAP, ATT/GATT, GAP e SMP). Os autores modelam e medem consumo, latência e tamanho de rede, mostrando que o BLE equilibra energia, latência e vazão principalmente por meio de dois parâmetros: o intervalo de conexão e a latência de escravo. Pela análise teórica, a autonomia de um nó alimentado por bateria de moeda varia de poucos dias a mais de uma década conforme esses parâmetros, e a menor latência para obter uma leitura fica abaixo de 1 ms em condições ideais.
*Relação com o projeto:* fundamenta a escolha do intervalo de conexão do DeckMacro BLE — o equilíbrio entre resposta rápida das teclas e autonomia da bateria é exatamente o *trade-off* descrito.

**A2 — TOSI, J.; TAFFONI, F.; SANTACATTERINA, M.; SANNINO, R.; FORMICA, D. *Performance Evaluation of Bluetooth Low Energy: A Systematic Review*. Sensors, v. 17, n. 12, 2898, 2017.** DOI: [10.3390/s17122898](https://doi.org/10.3390/s17122898) — [texto completo (PMC)](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC5751532/)

*Resumo:* revisão sistemática dos métodos usados para avaliar o desempenho do BLE. Depois de descrever o protocolo em detalhe, os autores organizam a literatura em torno de vazão, número máximo de dispositivos conectados, consumo, latência e alcance, e concluem que muitos resultados vêm de modelos analíticos, faltando avaliações experimentais rigorosas para conhecer os limites reais.
*Relação com o projeto:* orienta o plano de testes (T5 e T8): latência e consumo devem ser **medidos** no protótipo, e não apenas estimados pela especificação.

**A3 — KURT PEKER, Y.; BELLO, G.; PEREZ, A. J. *On the Security of Bluetooth Low Energy in Two Consumer Wearable Heart Rate Monitors/Sensing Devices*. Sensors, v. 22, n. 3, 988, 2022.** DOI: [10.3390/s22030988](https://doi.org/10.3390/s22030988) — [texto completo (PMC)](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC8839540/)

*Resumo:* o estudo analisa os recursos de segurança previstos nas versões do padrão Bluetooth LE e verifica, com um analisador de protocolo, quais deles são de fato implementados em dois vestíveis comerciais e **em um teclado BLE**. O trabalho discute modos de pareamento, criptografia do enlace e riscos de privacidade, mostrando que dispositivos de consumo nem sempre usam os mecanismos mais fortes disponíveis.
*Relação com o projeto:* é o artigo mais próximo do DeckMacro BLE, pois avalia um teclado BLE real. Justifica exigir LE Secure Connections e considerar pareamento com *passkey* (desafio 4 da Seção 3.3).

**A4 — HERCOG, D.; LERHER, T.; TRUNTIČ, M.; TEŽAK, O. *Design and Implementation of ESP32-Based IoT Devices*. Sensors, v. 23, n. 15, 6739, 2023.** DOI: [10.3390/s23156739](https://doi.org/10.3390/s23156739) — [texto completo (PMC)](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC10422462/)

*Resumo:* apresenta ferramentas e uma metodologia de ensino para projetar, implementar e testar dispositivos IoT baseados em ESP32, partindo de um curso introdutório e chegando a projetos desenvolvidos pelos estudantes, que incluem placa de circuito impresso e gabinete impresso em 3D. Os autores destacam a ESP32 como plataforma de baixo custo com dois núcleos, Wi-Fi e Bluetooth, e usam instrumentação (Analog Discovery) para testar o microcontrolador.
*Relação com o projeto:* serve de referência metodológica para o Trabalho Final (prototipagem → PCB → gabinete) e para a instrumentação dos testes do protótipo.

#### 3.4.2 Artigos sobre aplicações e uso de interfaces físicas

**B1 — LANE, D. M.; NAPIER, H. A.; PERES, S. C.; SÁNDOR, A. *Hidden Costs of Graphical User Interfaces: Failure to Make the Transition from Menus and Icon Toolbars to Keyboard Shortcuts*. International Journal of Human-Computer Interaction, v. 18, n. 2, p. 133–144, 2005.** Registro: [dblp](https://dblp.org/rec/journals/ijhci/LaneNPS05.html) — _inserir link do PDF/DOI na editora (Taylor & Francis)_

*Resumo:* o estudo investiga como usuários experientes emitem comandos em aplicativos de escritório e mostra que, mesmo após anos de uso, a maioria continua preferindo menus e ícones aos atalhos de teclado, embora os atalhos sejam mais rápidos. Os autores tratam esse comportamento como um "custo oculto" das interfaces gráficas: a eficiência potencial dos atalhos não é aproveitada porque eles são difíceis de descobrir e memorizar.
*Relação com o projeto:* é a motivação de uso de um teclado de macros — transformar atalhos difíceis de lembrar em teclas físicas visíveis e rotuladas (no DeckMacro, a legenda aparece no OLED).

**B2 — GRIGORIAN, A.; FANG, P.; KIRK, T.; EFENDIZADE, A.; JADIDI, J.; SIGHARY, M.; COHEN-ADDAD, D. I. *Learning from Gamers: Integrating Alternative Input Devices and AutoHotkey Scripts to Simplify Repetitive Tasks and Improve Workflow*. RadioGraphics (RSNA), 2020/2021.** DOI: [10.1148/rg.2020190077](https://doi.org/10.1148/rg.2020190077) — _conferir volume/páginas na página da editora_

*Resumo:* artigo voltado a radiologistas, que passam o dia em estações de trabalho com muitos comandos repetitivos. Os autores mostram como dispositivos de entrada alternativos com memória própria (mouses com muitos botões, teclados auxiliares programáveis) combinados com scripts AutoHotkey reduzem o número de ações do usuário, executando tarefas complexas com um único toque, com ganhos de ergonomia e produtividade.
*Relação com o projeto:* evidencia uma aplicação profissional fora do nicho *gamer/streamer*, em que a memória interna de perfis e as macros de várias etapas (RF02 e RF04) são o recurso decisivo.

**B3 — WATANABE, T.; TANIGUCHI, T. *Semi-automated image acquisition and analyses for broad users utilizing macro keyboards*. Microscopy (Oxford), v. 74, n. 6, p. 437–442, 2025.** DOI: [10.1093/jmicro/dfaf018](https://doi.org/10.1093/jmicro/dfaf018) — [texto completo (PMC)](https://pmc.ncbi.nlm.nih.gov/articles/PMC12687464)

*Resumo:* os autores usam teclados de macros da linha Stream Deck com teclas de múltiplas ações para automatizar operações de um software de microscopia (troca de objetiva, foco, aquisição multiponto e análise de imagens). Segundo o artigo, o tempo de aquisição em imunofluorescência caiu de 1–2 h para menos de 30 min e o de análise de 2–3 h para menos de 20 min; os autores também relatam menos erros de operação e aprendizado mais fácil por estudantes de graduação.
*Relação com o projeto:* demonstra, com números, o ganho de produtividade de macros de várias etapas — e confirma o Stream Deck como produto de referência do mercado (Seção 3.5).

**B4 — SUH, Y.; FERRIS, T. K. *On-Road Evaluation of In-Vehicle Interface Characteristics and Their Effects on Performance of Visual Detection on the Road and Manual Entry*. Human Factors, 2018 (publicação online).** DOI: [10.1177/0018720818790841](https://doi.org/10.1177/0018720818790841) — [PDF (repositório ROSA P / U.S. DOT)](https://rosap.ntl.bts.gov/view/dot/62506/dot_62506_DS1.pdf)

*Resumo:* em pista fechada, 29 motoristas digitaram sequências em um teclado físico ou em teclados de tela sensível ao toque com diferentes tamanhos de tecla e diferentes combinações de retorno visual, sonoro e vibratório, enquanto detectavam estímulos visuais na pista. Telas apenas com retorno visual tiveram pior detecção dos estímulos; com retorno multissensorial, o desempenho se aproximou ao do teclado físico.
*Relação com o projeto:* sustenta a decisão de usar **teclas físicas** e **retorno sonoro/luminoso** (RF06): o usuário consegue acionar comandos sem desviar a atenção visual da tarefa principal.

#### 3.4.3 Síntese dos achados e implicações para a proposta

| Achado | Artigos | Implicação no DeckMacro BLE |
| ------ | ------- | --------------------------- |
| Desempenho do BLE é controlado pelo intervalo de conexão; há conflito entre latência e consumo | A1, A2 | Parametrizar o intervalo de conexão; medir latência (T5) e consumo (T8) |
| Avaliações teóricas não bastam; é preciso medir | A2, A4 | Plano de testes com instrumentação |
| Dispositivos BLE de consumo, incluindo teclados, nem sempre usam a segurança disponível | A3 | LE Secure Connections + *bonding* criptografado em NVS |
| Usuários não adotam atalhos porque são difíceis de lembrar | B1 | Teclas físicas com legenda no OLED |
| Macros de várias etapas geram ganhos grandes em ambientes profissionais | B2, B3 | Suporte a sequências com atrasos na `logic_task` |
| Controles físicos com retorno não visual reduzem a distração | B4 | Teclas táteis, encoder com detentes e bipes |

---

### 3.5 Comparativo com produtos similares

Produtos escolhidos: cinco da mesma categoria (controladores de atalho/mídia para computador), de diferentes fabricantes e gerações, incluindo dois sem fio, por serem os mais próximos da proposta BLE.

| Característica | **Adafruit MacroPad RP2040** (estudado) | Elgato Stream Deck MK.2 | Elgato Stream Deck + | Logitech MX Creative Console | Keychron Q0 Max | Microsoft Surface Dial |
| -------------- | --------------------------------------- | ----------------------- | -------------------- | ---------------------------- | --------------- | ---------------------- |
| Geração | Lançado em 2021 [[2]](#ref2) | 2ª geração da linha Stream Deck, iniciada em 2017 [[20]](#ref20) | Linha atual | Linha atual | Linha atual (série Max) [[17]](#ref17) | Geração Windows 10 Anniversary Update [[18]](#ref18) |
| Processador | RP2040, 2× Cortex-M0+ [[4]](#ref4) | "MCU ARM" (modelo não divulgado) [[22]](#ref22) | N/I | N/I | ARM Cortex-M4 [[17]](#ref17) | N/I |
| Memória | 264 KB SRAM / 8 MB Flash [[1]](#ref1) | N/I | N/I | N/I | 256 KB de Flash no MCU [[17]](#ref17) | N/I |
| Firmware / SO | CircuitPython, Arduino, QMK (aberto) [[2]](#ref2) | Proprietário + SDK de plugins no PC [[22]](#ref22) | Proprietário | Proprietário (Logi Options+) [[15]](#ref15) | QMK/VIA [[17]](#ref17) | Proprietário (Windows) |
| Entradas | 12 teclas MX + encoder [[2]](#ref2) | 15 teclas LCD [[12]](#ref12) | 8 teclas LCD + 4 encoders + faixa de toque [[13]](#ref13) | 9 teclas LCD (Keypad) + dial e botões (Dialpad) [[15]](#ref15) | Teclado numérico + coluna de macros + knob [[17]](#ref17) | Dial rotativo + clique [[18]](#ref18) |
| Saídas / UI | OLED, 12 LEDs RGB, alto-falante [[2]](#ref2) | LCD 72×72 px por tecla [[22]](#ref22) | LCD por tecla + touch 800×100 [[13]](#ref13) | Painel LCD 480×480 sob as teclas [[15]](#ref15) | RGB por tecla [[17]](#ref17) | Vibração háptica [[18]](#ref18) |
| Interface com fio | USB-C, USB 1.1 FS [[4]](#ref4) | USB 2.0 [[12]](#ref12) | USB (versão N/I) | Keypad: USB 2.0 High Speed [[15]](#ref15) | USB-C [[17]](#ref17) | — |
| Interface sem fio | — | — | — | Dialpad: **BLE 5.1** + receptor Logi Bolt [[15]](#ref15) | **Bluetooth 5.1** + 2,4 GHz [[17]](#ref17) | **Bluetooth 4.0 LE** [[18]](#ref18) |
| Energia | USB | USB | USB | Keypad: USB; Dialpad: 2× AAA, até 18 meses [[16]](#ref16) | Li-po 1800 mAh, até 50 h [[17]](#ref17) | 2× AAA, ~12 meses [[18]](#ref18) |
| Taxa de *polling* | Definida pelo firmware | N/I | N/I | N/I | 1000 Hz (2,4 GHz/cabo); **90 Hz no Bluetooth** [[17]](#ref17) | N/I |
| Segurança | Nenhuma | N/I | N/I | N/I | N/I | N/I |
| Atualização | UF2 via USB [[1]](#ref1) | Pelo software do PC | Pelo software do PC | Pelo Logi Options+ | Firmware QMK | Windows Update |
| Preço de referência | US$ 34,95 [[2]](#ref2) | US$ 149,99 [[19]](#ref19) | — | — | US$ 129,99 [[17]](#ref17) | — |

#### Matriz de qualidade documental

Avalia o quanto de cada produto pode ser verificado com fontes públicas — critério que motivou a escolha do produto estudado.

| Critério | MacroPad RP2040 | Stream Deck MK.2 | Stream Deck + | MX Creative Console | Keychron Q0 Max | Surface Dial |
| -------- | --------------- | ---------------- | ------------- | ------------------- | --------------- | ------------ |
| Esquemático público | ✅ [[3]](#ref3) | ❌ | ❌ | ❌ | ❌ | ❌ |
| MCU identificado (modelo) | ✅ | ❌ (só "ARM") | ❌ | ❌ | ⚠️ (só núcleo) | ❌ |
| Firmware aberto | ✅ | ❌ | ❌ | ❌ | ✅ (QMK) | ❌ |
| Protocolo com o host documentado | ✅ (HID padrão) | ⚠️ (integração HID oferecida para OEM) [[22]](#ref22) | ⚠️ | ❌ | ✅ (HID padrão) | ⚠️ (Windows) |
| *Teardown* público | n/a (placa aberta) | ✅ iFixit (Stream Deck Classic) [[20]](#ref20) | ❌ | ⚠️ página iFixit sem desmontagem [[25]](#ref25) | ❌ | ✅ iFixit |
| Especificação técnica oficial | ✅ | ✅ [[12]](#ref12) | ✅ [[13]](#ref13) | ✅ [[15]](#ref15) | ✅ [[17]](#ref17) | ✅ [[18]](#ref18) |

✅ = disponível · ⚠️ = parcial · ❌ = não encontrado

#### Síntese comparativa

- **Duas linhas de produto convivem:** a dos *displays* por tecla (Stream Deck, MX Creative Console), em que cada tecla mostra um ícone, e a das **teclas mecânicas com encoder** (MacroPad, Keychron Q0 Max), mais baratas e com firmware aberto. O DeckMacro BLE se posiciona na segunda linha.
- **O sem fio ainda é minoria na categoria.** Entre os comparados, apenas o Dialpad da Logitech, o Keychron Q0 Max e o Surface Dial são sem fio — e todos usam Bluetooth LE. Isso confirma que o BLE é a tecnologia adequada para a proposta.
- **O BLE tem custo em latência:** o Keychron informa 1000 Hz de *polling* no rádio de 2,4 GHz proprietário e no cabo, mas só 90 Hz no Bluetooth [[17]](#ref17). O DeckMacro BLE deve aceitar esse limite e tratá-lo como requisito mensurável (RNF01).
- **Autonomia longa exige baixo consumo agressivo:** produtos com pilhas AAA declaram de 12 a 18 meses de uso [[16]](#ref16)[[18]](#ref18), o que só é possível com longos períodos de sono — reforçando a importância da `power_task`.
- **A documentação aberta é rara:** só o produto estudado permite rastrear todos os itens da listagem até o esquemático e o datasheet.

---

## 4. CONCLUSÃO E ATIVIDADES PENDENTES

O Adafruit MacroPad RP2040 mostrou ser um bom objeto de estudo: é um sistema embarcado completo, com sensores, atuadores, MCU e interface padronizada, e quase todas as suas características puderam ser verificadas em fontes primárias. As tecnologias críticas identificadas — USB HID, leitura confiável das teclas, geração de sinais para LEDs e *bootloader* simples — têm equivalentes diretos na ESP32, com uma diferença principal: a ESP32 clássica não tem USB nativo, mas oferece Bluetooth LE. Por isso o DeckMacro BLE troca o cabo pelo perfil **HID over GATT**, ganhando mobilidade e a possibilidade de usar bateria, ao custo de maior latência, de um processo de pareamento e de novos cuidados de segurança e consumo. A literatura levantada sustenta tanto a utilidade do produto (atalhos físicos, macros, retorno tátil) quanto os pontos técnicos que precisarão ser medidos no Trabalho Final.

**Atividades pendentes (para o Trabalho Final)**

1. Conferir os componentes na `Lista_de_Sensores.md` e ajustar a pinagem.
2. Montar o protótipo em protoboard e validar teclas, encoder e OLED isoladamente.
3. Implementar o HOGP com `esp_hid` + NimBLE e executar os testes T1–T3.
4. Implementar perfis em NVS, macros e UI (T4, T7).
5. Medir latência e consumo (T5, T8) e comparar com os artigos A1/A2.
6. Avaliar a configuração de segurança do pareamento (artigo A3).

### Lista de verificação antes da submissão

- [ ] Nome completo e matrícula de **todos** os integrantes (máx. 4)
- [ ] Pasta com o nome abreviado do produto, sem acentos ou espaços (sugestão: `MacroPadRP2040` ou `DeckMacroBLE` — confirmar qual nome o professor espera)
- [ ] Arquivo principal chamado `README.md`
- [x] Imagens baixadas para `imagens/` (JPG/PNG) com crédito à fonte
- [ ] Diagramas Mermaid renderizando no GitLab (ou exportados como PNG)
- [ ] Coluna "Na lista?" da Seção 3.3 preenchida
- [ ] Itens N/I (regulador 3,3 V e chip de Flash) conferidos no esquemático `.sch`
- [ ] Links dos PDFs dos 8 artigos testados (**sem** subir PDFs ao repositório)
- [ ] Volume/páginas dos artigos B1, B2 e B4 conferidos na editora
- [ ] Merge Request aberto no repositório da disciplina

---

## ORGANIZAÇÃO DO REPOSITÓRIO

Este `README.md` é o documento de entrega do Trabalho 2. As demais pastas guardam os artefatos de apoio e a base do protótipo do Trabalho Final; cada uma tem um `.md` com nome descritivo explicando o que vai nela.

```text
deckmacro-ble-2-404/
├── README.md                        ← relatório do Trabalho 2 (este documento)
├── imagens/
│   ├── produto/                     ← fotos e pinagem do MacroPad RP2040 (Adafruit, CC BY-SA)
│   │   └── creditos-imagens.md
│   └── diagramas/                   ← diagramas exportados em PNG, se o Mermaid não renderizar
│       └── exportacao-diagramas.md
├── hardware/                        ← pinagem, lista de materiais e esquemático
│   ├── hardware-prototipo.md
│   └── pinagem.md                   ← ligações usadas pelo firmware
├── implementacao/                   ← firmware ESP-IDF do DeckMacro BLE (Trabalho Final)
│   ├── arquitetura-firmware.md      ← tarefas, opções, como compilar e usar
│   ├── CMakeLists.txt
│   ├── sdkconfig.defaults
│   ├── main/                        ← app_main: NVS, filas e início dos componentes
│   └── components/
│       ├── common/                  ← tipos, filas, event group, pinagem, Kconfig
│       ├── input/                   ← input_task: teclas (debounce) e encoder (PCNT)
│       ├── profiles/                ← logic_task: perfis, macros e NVS
│       ├── ble_hid/                 ← hid_task: NimBLE + HID over GATT (esp_hid)
│       ├── ui/                      ← ui_task: OLED (I2C), LED RGB e buzzer (LEDC)
│       └── power/                   ← power_task: bateria, inatividade e deep sleep
└── testes/                          ← testes de bancada e T1–T9
    ├── roteiro-testes.md            ← como executar cada teste
    └── resultados-testes.md         ← tabelas para preencher
```

A divisão de `implementacao/components/` segue as tarefas FreeRTOS da Seção 3.3: cada componente é dono de uma tarefa e dos periféricos que ela usa, e os componentes conversam apenas pelas filas `q_events` e `q_hid` e pelo *event group*.

---

## REFERÊNCIAS BIBLIOGRÁFICAS E TÉCNICAS

### Documentação técnica do produto e dos componentes

<a id="ref1"></a>[1] ADAFRUIT INDUSTRIES. **Adafruit MacroPad RP2040** — guia completo (visão geral, pinagem, CircuitPython, Arduino, downloads). Disponível em: https://learn.adafruit.com/adafruit-macropad-rp2040. Acesso em: 4 dez. 2026.

<a id="ref2"></a>[2] ADAFRUIT INDUSTRIES. **Adafruit MACROPAD RP2040 Bare Bones — 3x4 Keys + Encoder + OLED (Product ID 5100)**. Página do produto. Disponível em: https://www.adafruit.com/product/5100. Acesso em: 4 dez. 2026.

<a id="ref3"></a>[3] ADAFRUIT INDUSTRIES. **Adafruit-MacroPad-RP2040-PCB** — arquivos EagleCAD (esquemático e placa, rev. D) e PDF de pinagem. GitHub. Disponível em: https://github.com/adafruit/Adafruit-MacroPad-RP2040-PCB. Acesso em: 4 dez. 2026.

<a id="ref4"></a>[4] RASPBERRY PI LTD. **RP2040 Tech Specs** e **RP2040 Datasheet**. Disponível em: https://www.raspberrypi.com/products/rp2040/specifications/ e https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf. Acesso em: 4 dez. 2026.

<a id="ref5"></a>[5] TOM'S HARDWARE. **Adafruit MacroPad RP2040 Review: The Ultimate DIY Keypad**. Disponível em: https://www.tomshardware.com/reviews/adafruit-macropad-rp2040. Acesso em: 4 dez. 2026.

<a id="ref6"></a>[6] ZEPHYR PROJECT. **Adafruit MacroPad RP2040 — board documentation**. Disponível em: https://docs.zephyrproject.org/latest/boards/adafruit/macropad_rp2040/doc/index.html. Acesso em: 4 dez. 2026.

<a id="ref7"></a>[7] CIRCUITPYTHON.ORG. **MacroPad RP2040 by Adafruit — downloads**. Disponível em: https://circuitpython.org/board/adafruit_macropad_rp2040/. Acesso em: 4 dez. 2026.

<a id="ref8"></a>[8] TINYGO. **Adafruit MacroPad RP2040 — interfaces suportadas**. Disponível em: https://tinygo.org/docs/reference/microcontrollers/boards/macropad-rp2040/. Acesso em: 4 dez. 2026.

<a id="ref24"></a>[24] MICROPYTHON. **General information about the RP2xxx port** (resumo de recursos do RP2040: 30 GPIOs, LDO interno, periféricos). Disponível em: https://docs.micropython.org/en/latest/rp2/general.html. Acesso em: 4 dez. 2026. — Complementar: RASPBERRY PI. *Raspberry Pi Pico: specifications, features and RP2040* (modos *sleep* e *dormant*). Disponível em: https://magazine.raspberrypi.com/articles/raspberry-pi-pico-microcontroller-specifications-features-and-rp2040.

### ESP32, ESP-IDF e padrões

<a id="ref9"></a>[9] ESPRESSIF SYSTEMS. **ESP32 Series Datasheet** (v5.2). Disponível em: https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf. Acesso em: 4 dez. 2026.

<a id="ref10"></a>[10] ESPRESSIF SYSTEMS. **ESP-IDF BT/BLE HID Device Demo** (`examples/bluetooth/esp_hid_device`). Repositório do ESP-IDF (espelho consultado: https://github.com/tyano463/esp32_ble_hid). Acesso em: 4 dez. 2026.

<a id="ref11"></a>[11] ESPRESSIF SYSTEMS. **ESP-IDF BLE HID device demo** (`examples/bluetooth/bluedroid/ble/ble_hid_device_demo`) — README. Disponível em: https://codex.ac6.fr/Zephyr/raw/hal_espressif-3.4.0/examples/bluetooth/bluedroid/ble/ble_hid_device_demo/README.md. Acesso em: 4 dez. 2026.

<a id="ref21"></a>[21] BLUETOOTH SIG. **HID over GATT Profile 1.0** (e versão 1.1). Disponível em: https://www.bluetooth.com/specifications/specs/hid-over-gatt-profile-1-0/. Acesso em: 4 dez. 2026.

<a id="ref23"></a>[23] USB IMPLEMENTERS FORUM. **Device Class Definition for HID 1.11** e **HID Usage Tables**. Disponível em: https://usb.org/hid. Acesso em: 4 dez. 2026.

### Produtos similares

<a id="ref12"></a>[12] ELGATO. **Elgato Stream Deck MK.2 — Technical Specifications**. Disponível em: https://help.elgato.com/hc/en-us/articles/18208816152333-Elgato-Stream-Deck-MK-2-Technical-Specifications. Acesso em: 4 dez. 2026.

<a id="ref13"></a>[13] ELGATO. **Elgato Stream Deck + — Technical Specifications**. Disponível em: https://help.elgato.com/hc/en-us/articles/10567379685901-Elgato-Stream-Deck-Technical-Specifications. Acesso em: 4 dez. 2026.

<a id="ref15"></a>[15] LOGITECH. **Specification — MX Creative Console**. Disponível em: https://support.logi.com/hc/en-ca/articles/24727157859351-Specification-MX-Creative-Console. Acesso em: 4 dez. 2026.

<a id="ref16"></a>[16] LOGITECH. **MX Creative Console** — página do produto e *Power and Charging*. Disponível em: https://logitech.com/products/keyboards/buy-mx-creative-console.html e https://support.logi.com/hc/en-my/articles/25407496364439-Power-and-Charging-MX-Creative-Console. Acesso em: 4 dez. 2026.

<a id="ref17"></a>[17] KEYCHRON. **Keychron Q0 Max QMK Wireless Custom Number Pad**. Disponível em: https://www.keychron.com/products/keychron-q0-max-qmk-custom-number-pad. Acesso em: 4 dez. 2026.

<a id="ref18"></a>[18] MICROSOFT. **Surface Dial** (especificações) e **Meet Surface Dial**. Disponível em: https://www.microsoft.com/en-gb/d/surface-dial/925r551sktgn e https://support.microsoft.com/en-US/Surface/dial/meet-surface-dial. Complementar: iFixit, *Microsoft Surface Dial*: https://www.ifixit.com/Device/Microsoft_Surface_Dial. Acesso em: 4 dez. 2026.

<a id="ref19"></a>[19] BEST BUY. **Elgato Stream Deck MK.2 (10GBA9901)** — preço de referência. Disponível em: https://www.bestbuy.com/site/elgato-stream-deck-mk-2-full-size-wired-usb-keypad-with-15-customizable-lcd-keys-and-interchangeable-faceplate-black/6470492.p. Acesso em: 4 dez. 2026.

<a id="ref20"></a>[20] IFIXIT. **Elgato Stream Deck Classic Teardown**. Disponível em: https://www.ifixit.com/Teardown/Elgato+Stream+Deck+Classic+Teardown/194063. Complementar (histórico da linha, lançamento do modelo clássico de 15 teclas em 23/03/2017): https://jp.ifixit.com/Device/Elgato_Stream_Deck. Acesso em: 4 dez. 2026.

<a id="ref22"></a>[22] ELGATO. **Stream Deck Module (6, 15 e 32 teclas)** — página do produto (MCU ARM, USB 2.0, teclas LCD 72×72, integração via SDK e HID). Disponível em: https://www.elgato.com/us/en/p/stream-deck-module-6-keys e https://www.elgato.com/ww/en/p/stream-deck-module-32-keys. Acesso em: 4 dez. 2026.

<a id="ref25"></a>[25] IFIXIT. **Logitech MX Creative Console** — página do dispositivo. Disponível em: https://www.ifixit.com/Device/Logitech_MX_CREATIVE_CONSOLE. Acesso em: 4 dez. 2026.

### Artigos científicos — tecnologias habilitadoras

<a id="refA1"></a>[A1] GOMEZ, C.; OLLER, J.; PARADELLS, J. Overview and Evaluation of Bluetooth Low Energy: An Emerging Low-Power Wireless Technology. **Sensors**, v. 12, n. 9, p. 11734–11753, 2012. DOI: 10.3390/s120911734. PDF: https://www.ncbi.nlm.nih.gov/pmc/articles/PMC3478807/

[A2] TOSI, J.; TAFFONI, F.; SANTACATTERINA, M.; SANNINO, R.; FORMICA, D. Performance Evaluation of Bluetooth Low Energy: A Systematic Review. **Sensors**, v. 17, n. 12, art. 2898, 2017. DOI: 10.3390/s17122898. PDF: https://www.ncbi.nlm.nih.gov/pmc/articles/PMC5751532/

<a id="refA3"></a>[A3] KURT PEKER, Y.; BELLO, G.; PEREZ, A. J. On the Security of Bluetooth Low Energy in Two Consumer Wearable Heart Rate Monitors/Sensing Devices. **Sensors**, v. 22, n. 3, art. 988, 2022. DOI: 10.3390/s22030988. PDF: https://www.ncbi.nlm.nih.gov/pmc/articles/PMC8839540/

[A4] HERCOG, D.; LERHER, T.; TRUNTIČ, M.; TEŽAK, O. Design and Implementation of ESP32-Based IoT Devices. **Sensors**, v. 23, n. 15, art. 6739, 2023. DOI: 10.3390/s23156739. PDF: https://www.ncbi.nlm.nih.gov/pmc/articles/PMC10422462/

### Artigos científicos — aplicações e uso

[B1] LANE, D. M.; NAPIER, H. A.; PERES, S. C.; SÁNDOR, A. Hidden Costs of Graphical User Interfaces: Failure to Make the Transition from Menus and Icon Toolbars to Keyboard Shortcuts. **International Journal of Human-Computer Interaction**, v. 18, n. 2, p. 133–144, 2005. Registro: https://dblp.org/rec/journals/ijhci/LaneNPS05.html

[B2] GRIGORIAN, A.; FANG, P.; KIRK, T.; EFENDIZADE, A.; JADIDI, J.; SIGHARY, M.; COHEN-ADDAD, D. I. Learning from Gamers: Integrating Alternative Input Devices and AutoHotkey Scripts to Simplify Repetitive Tasks and Improve Workflow. **RadioGraphics**, RSNA, 2020/2021. DOI: 10.1148/rg.2020190077. https://pubs.rsna.org/doi/full/10.1148/rg.2020190077

[B3] WATANABE, T.; TANIGUCHI, T. Semi-automated image acquisition and analyses for broad users utilizing macro keyboards. **Microscopy**, v. 74, n. 6, p. 437–442, 2025. DOI: 10.1093/jmicro/dfaf018. PDF: https://pmc.ncbi.nlm.nih.gov/articles/PMC12687464

[B4] SUH, Y.; FERRIS, T. K. On-Road Evaluation of In-Vehicle Interface Characteristics and Their Effects on Performance of Visual Detection on the Road and Manual Entry. **Human Factors**, 2018 (online). DOI: 10.1177/0018720818790841. PDF: https://rosap.ntl.bts.gov/view/dot/62506/dot_62506_DS1.pdf

### Leitura complementar (não contabilizada entre os oito artigos obrigatórios)

- BARUA, A.; AL ALAMIN, M. A.; HOSSAIN, M. S.; HOSSAIN, E. Security and Privacy Threats for Bluetooth Low Energy in IoT and Wearable Devices: A Comprehensive Survey. **IEEE Open Journal of the Communications Society**, v. 3, p. 251–281, 2022. DOI: 10.1109/OJCOMS.2022.3149732. — Levantamento amplo das vulnerabilidades do BLE; útil para aprofundar o desafio 4.
- LEE, S. N. et al. Quick Guide: Programming a Gaming Keyboard for PACS to Optimize Radiology Workflow. **Current Problems in Diagnostic Radiology**, v. 53, n. 1, p. 1–16, 2024. DOI: 10.1067/j.cpradiol.2023.09.002. — Guia de perfis e macros em teclado programável para radiologia.
- JOYCE, R. P. How I Do It: Leveraging AutoHotkey and programmable peripheral devices for high efficiency diagnostic radiology. **Current Problems in Diagnostic Radiology**, v. 54, n. 3, p. 318–331, 2025.
- TAK, S.; WESTENDORP, P.; VAN ROOIJ, I. Satisficing and the Use of Keyboard Shortcuts: Being Good Enough Is Enough? **Interacting with Computers**, 2013. DOI: 10.1093/iwc/iwt016. — Complementa B1, discutindo por que usuários não adotam atalhos.
