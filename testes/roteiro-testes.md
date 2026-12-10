# Roteiro de testes — DeckMacro BLE

Como executar os testes do protótipo, na ordem. Os critérios de aceitação T1–T9 vêm da **Seção 3.3** do [`README.md`](../README.md) principal; os resultados vão em [`resultados-testes.md`](resultados-testes.md).

**Ordem:** primeiro a **bancada (B1–B5)**, que testa o hardware sem precisar de Bluetooth. Só passe para T1–T9 quando a bancada estiver toda certa; assim, uma falha em T2 não é confundida com um fio solto.

## Antes de começar

- [ ] Firmware gravado (`idf.py -p PORTA flash`), com as opções padrão do `menuconfig`.
- [ ] Monitor serial aberto e salvando o log: `idf.py -p PORTA monitor | tee testes/log-AAAA-MM-DD.txt`. O log é a evidência de vários testes.
- [ ] Hosts disponíveis: um **Windows**, um **Linux** e um **Android** (T1 e T6 usam os três).
- [ ] Para T5: celular que filme em câmera lenta (**240 fps** de preferência).
- [ ] Para T8: multímetro na escala de mA, ou medidor de corrente USB.
- [ ] Remova pareamentos antigos do "DeckMacro BLE" nos hosts.

### Mensagens do log usadas nos testes

| Mensagem | Significa |
| -------- | --------- |
| `main: todas as tarefas iniciadas` | Boot completo |
| `ble_hid: anunciando como "DeckMacro BLE"` | Visível para parear |
| `ble_hid: conectado (handle N)` | Host conectou |
| `ble_hid: enlace criptografado` | Pareamento/bond concluído |
| `ble_hid: intervalo de conexão X ms, latência Y` | Parâmetros aceitos pelo host (anote para T5) |
| `ble_hid: desconectado (motivo 0x..)` | Conexão caiu |
| `profiles: perfil N: Nome` | Troca de perfil |
| `power: inatividade: entrando em deep sleep` | Vai dormir |
| `power: acordou pelo botão do encoder` | Voltou do sono |
| `oled: OLED não respondeu no endereço 0x3C` | Display sem comunicação |
| `rst:0x...` ou `Task watchdog got triggered` | Reinício ou travamento (falha em T9) |

---

## Parte 1 — Bancada (sem host conectado)

Sem host, **cada comando enviado é descartado**, e o firmware avisa com **clarão vermelho no LED + bipe grave**. Isso permite testar todas as entradas sem Bluetooth.

### B1 — Boot

1. Ligue a placa pelo USB.
2. Confira: bipe de dois tons subindo, LED azul piscando 1 vez por segundo, e no log `todas as tarefas iniciadas` e `anunciando como "DeckMacro BLE"`.

**Passa se:** os três sinais aparecem e não há `rst:` repetido no log.

### B2 — OLED

1. Confira a tela: barra clara no topo com `1:Midia   Pareando`, duas linhas de legendas (`Play |<< >>| Mudo` / `Mic Print F13 >Perf`), a linha do encoder e `BT: DeckMacro BLE` embaixo.

**Passa se:** tudo legível e na orientação certa.
**Se falhar:** sem imagem e o log mostra `OLED não respondeu` → confira SDA=21, SCL=22, VCC em 3V3; tente o endereço 0x3D no `menuconfig`. Imagem de cabeça para baixo → `Girar a imagem do OLED em 180 graus`. Só metade da tela → altura 32.

### B3 — Teclas K1–K7

1. Aperte cada tecla de K1 a K7, uma por vez.

**Passa se:** cada aperto dá **um** clarão vermelho e **um** bipe grave; soltar a tecla não gera nada.
**Se falhar:** tecla sem reação → confira o GPIO em [`pinagem.md`](../hardware/pinagem.md) e se o outro lado vai no GND. Reação sem apertar → fio no pino errado ou módulo com S/− trocados.

### B4 — K8 e troca de perfil

1. Aperte K8 três vezes, devagar.

**Passa se:** a cada aperto o OLED troca o nome (Midia → Edicao → Codigo → Midia) e as legendas, o buzzer dá 1, 2 e 3 bipes, e o log mostra `perfil N: Nome`.

### B5 — Encoder

1. Gire **um detente** no sentido horário e observe; depois um no anti-horário.
2. Gire uma volta completa devagar, contando os detentes e os bipes.
3. Clique no botão do encoder.

**Passa se:** um bipe por detente (20 por volta no KY-040) e um clarão + bipe no clique.
**Se falhar:** dois bipes por detente → `Pulsos do PCNT por detente` = 2. Um bipe a cada dois detentes → valor 8 não existe; confira CLK/DT. Nenhum bipe → confira CLK=18, DT=19 e o + do módulo em **3V3**.

---

## Parte 2 — Testes de aceitação

### T1 — Enumeração BLE (RF01, RNF03)

Repita em **Windows, Linux e Android**.

1. Ligue a placa (LED azul piscando).
2. No host, abra as configurações de Bluetooth e adicione um dispositivo:
   - Windows: *Configurações → Bluetooth e dispositivos → Adicionar dispositivo → Bluetooth*
   - Linux: `bluetoothctl` → `scan on` → `pair <MAC>` → `connect <MAC>` (ou pelo painel do GNOME/KDE)
   - Android: *Configurações → Dispositivos conectados → Parear novo dispositivo*
3. Escolha **DeckMacro BLE**.
4. Confira o ícone/categoria do dispositivo no host (teclado) e, no Linux, `bluetoothctl info <MAC>` deve listar o serviço *Human Interface Device* (0x1812).

**Passa se:** pareou sem instalar driver, o host mostra como teclado, o OLED mudou para `Conectado`, o LED ficou verde e o log mostra `conectado` e `enlace criptografado`.
**Registrar:** sistema e versão, se pediu confirmação/senha, print da tela de dispositivos.

> **Variante com senha (opcional, desafio 4):** ative `Pareamento com senha` no `menuconfig`, grave, remova o pareamento e pareie de novo. O OLED deve mostrar 6 dígitos e o host deve pedir para digitá-los. Registre em quais sistemas funcionou.

### T2 — Relatórios de teclado (RF02)

Host: qualquer um dos três, já pareado.

1. **Perfil 1 (Midia):**
   - K5 (`Ctrl+Shift+M`): com uma chamada do Teams ou Meet aberta, o microfone alterna.
   - K6 (`Win+Shift+S`): no Windows, abre a ferramenta de captura.
   - K7 (`F13`): F13 não faz nada visível; confira com um testador de teclado (no Linux, `sudo evtest` → escolha *DeckMacro BLE* → deve aparecer `KEY_F13`).
2. **Perfil 2 (Edicao):** num editor de texto, confira K1–K7 (copiar, colar, desfazer, refazer, salvar, selecionar tudo, buscar).
3. **Perfil 3 (Codigo):** no VS Code, confira K1–K6, e K7 num terminal (deve digitar `git status` e dar Enter).
4. **Contagem de 50 acionamentos:** no perfil 2, copie a letra `x` (Ctrl+C), abra um arquivo em branco e aperte **K2 (colar) 50 vezes**. Conte as letras (a maioria dos editores mostra o número de caracteres).

**Passa se:** todos os atalhos fazem a ação certa e há exatamente **50** `x` no arquivo.
**Registrar:** host usado, atalhos que falharam, número de `x`.

### T3 — Consumer control (RF02, RF03)

1. Abra um player (Spotify, YouTube no navegador, VLC) com uma lista de músicas.
2. No perfil 1, aperte K1 (play/pause), K2 (anterior), K3 (próxima) e K4 (mudo).
3. Gire o encoder nos dois sentidos e veja o indicador de volume do sistema; clique no encoder (mudo).
4. Segure K1 por 2 s e solte: deve contar como **um** play/pause.

**Passa se:** cada controle faz a ação certa, o volume sobe no sentido horário e desce no anti-horário, um passo por detente.
**Registrar:** host e player usados; se algum comando não teve efeito no host (alguns players ignoram faixa anterior/próxima).

### T4 — Debounce (RNF02)

**Método principal (todas as teclas, Linux):**

1. No perfil 2, rode `sudo evtest`, escolha *DeckMacro BLE* e deixe aberto.
2. Para cada tecla K1–K7, faça **100 toques rápidos**, contando em voz alta ou com um contador de mão.
3. Grave os eventos num arquivo, aperte a tecla 100 vezes e encerre com Ctrl+C. Exemplo para K1 (Ctrl+C); descubra o `eventX` rodando `sudo evtest` sem argumentos:
   ```bash
   sudo evtest /dev/input/eventX > t4-k1.txt
   ```
   Depois conte os eventos de pressionar da tecla principal da combinação:
   ```bash
   grep -c "KEY_C), value 1" t4-k1.txt
   ```
4. Encoder: 100 cliques com o perfil 2 (Ctrl+0 → conte `KEY_0), value 1`).
5. K8: aperte 30 vezes; o perfil deve voltar ao inicial (30 é múltiplo de 3). Repita 3 vezes.

**Método rápido (qualquer sistema, só K2):** o mesmo da contagem do T2, com 100 toques em vez de 50.

**Passa se:** a contagem é exatamente **100** para cada tecla (zero acionamento duplo) e o K8 sempre volta ao perfil inicial.
**Registrar:** contagem por tecla. Se passar de 100, a tecla trepida mais de 5 ms; anote qual.

### T5 — Latência (RNF01)

1. No log, anote o `intervalo de conexão X ms` negociado com o host.
2. Perfil 2, editor aberto com a letra `x` copiada, celular filmando **ao mesmo tempo** a tecla K2 e a tela, em câmera lenta.
3. Aperte K2 **20 vezes**, com uma pausa de 1 s entre elas.
4. No vídeo, para cada aperto, conte os quadros entre **o momento em que a tecla chega ao fim do curso** e **o `x` aparecer na tela**. Latência = quadros × (1000 / fps). Em 240 fps, cada quadro vale 4,17 ms.
5. Calcule a **mediana** dos 20 valores.

**Passa se:** mediana **< 50 ms**.
**Registrar:** fps do vídeo, os 20 valores, mediana, intervalo de conexão, host. A medida inclui o atraso do monitor (~8–16 ms a 60 Hz), então é um limite superior. Para comparar com o artigo A1, repita em outro host se o intervalo negociado for diferente.

### T6 — Reconexão (RF01, RF07)

Repita em **Windows, Linux e Android**, com o dispositivo já pareado.

1. **Bluetooth do host:** com a placa conectada, desligue o Bluetooth do host, espere 10 s e ligue de novo. Cronometre até o OLED mostrar `Conectado`.
2. **Reinício da placa:** aperte o botão EN/RST da DevKit. Cronometre do reset até `Conectado`.
3. **Depois do deep sleep:** deixe a placa dormir (para não esperar 10 min, ajuste `Segundos conectado sem uso` para 30 no `menuconfig`). Clique no encoder e cronometre até `Conectado`.

**Passa se:** nas três situações reconecta **sem novo pareamento** em **< 5 s**.
**Registrar:** os 9 tempos (3 situações × 3 sistemas) e qualquer caso em que o host pediu para parear de novo.

### T7 — Perfis persistentes (RF04)

1. Troque para o perfil 3 (Codigo) com K8.
2. Tire o cabo USB, espere 5 s e ligue de novo.
3. Confira o OLED e o log (`perfil inicial 3: Codigo`) e teste uma tecla do perfil 3.
4. Repita com o perfil 2 e com o perfil 1.

**Passa se:** a placa volta sempre no último perfil escolhido, com o mapeamento certo.

### T8 — Consumo

**Montagem:** o multímetro precisa ficar em série com a alimentação. Duas opções:

- **Medidor USB** entre o computador e a placa (mais simples; já inclui o consumo do conversor USB-serial da DevKit).
- **Fonte de 5 V no pino VIN** com o multímetro em série (escala de 200 mA) e o cabo USB desconectado.

Meça e anote a corrente (média de ~10 s) em cada estado:

| Estado | Como chegar |
| ------ | ----------- |
| Anunciando | Ligar sem host por perto (LED azul piscando) |
| Conectado, ocioso | Pareado, sem apertar nada |
| Conectado, em uso | Girando o encoder continuamente |
| Deep sleep | Esperar a placa dormir (ou reduzir o tempo no `menuconfig`) |

**Passa se:** todos os valores medidos e registrados (o critério é medir).
**Registrar:** os 4 valores e o método. Espere que o *deep sleep* da DevKit fique em **mA**, não nos ~10 µA do chip: o LED de energia, o regulador e o conversor USB-serial continuam ligados (limitação 5 da Seção 3.3). Com o OLED e o LED ligados, o estado "conectado" também sobe.

### T9 — Robustez (2 h)

1. No `menuconfig`, ponha `Segundos conectado sem uso` = **0** (não dorme) e grave.
2. Conecte a um host e grave o log: `idf.py -p PORTA monitor | tee testes/log-t9.txt`.
3. Use normalmente por **2 h** (ou deixe um player tocando e mexa no volume e nos perfis de tempos em tempos).
4. No fim, procure reinícios e travamentos:
   ```bash
   grep -nE "rst:0x|watchdog|abort|Guru Meditation|desconectado" testes/log-t9.txt
   ```

**Passa se:** nenhum `rst:`, `watchdog`, `abort` ou `Guru Meditation` em 2 h.
**Registrar:** horário de início e fim, número de desconexões (e motivo), trechos do log se houver erro.

---

## Depois dos testes

- Preencha [`resultados-testes.md`](resultados-testes.md).
- Vídeos (T5) e prints (T1) vão em subpastas, como `testes/T5-latencia/`. Vídeos grandes: suba no Drive/YouTube e coloque só o link.
- Volte as opções do `menuconfig` mexidas em T6, T8 e T9 para o padrão antes da entrega.
