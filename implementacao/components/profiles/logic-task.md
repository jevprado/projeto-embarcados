# profiles — `logic_task`

- **Prioridade:** 6 (média) · **Gatilho:** bloqueada em `q_events`
- **Responsabilidade:** traduzir eventos de entrada em relatórios HID conforme o perfil ativo e publicá-los em `q_hid`. Executa macros com atrasos, troca de perfil (K8) e salva o perfil ativo na NVS (`deckmacro/profile`).
- **Periféricos:** nenhum (só NVS).
- **Testes:** T2, T3, T7.

## Arquivos

- `profile_table.c` — **a tabela dos 3 perfis**. Para mudar um atalho ou uma macro, edite aqui e grave de novo.
- `profiles.c` — a lógica: segura teclas enquanto o botão está pressionado (várias ao mesmo tempo, até 6), compõe o relatório de teclado, envia *consumer control* e roda macros.

## Perfis

| Controle | 1 · Midia | 2 · Edicao | 3 · Codigo |
| -------- | --------- | ---------- | ---------- |
| K1 | Play/Pause | Ctrl+C | Ctrl+Shift+P |
| K2 | Faixa anterior | Ctrl+V | Ctrl+J |
| K3 | Próxima faixa | Ctrl+Z | F5 |
| K4 | Mudo | Ctrl+Shift+Z | Ctrl+D |
| K5 | Ctrl+Shift+M (mudo no Teams/Meet) | Ctrl+S | Ctrl+Shift+F |
| K6 | Win+Shift+S (captura) | Ctrl+A | F12 |
| K7 | F13 | Ctrl+F | macro `git status` + Enter |
| K8 | troca de perfil | troca de perfil | troca de perfil |
| Encoder ↻ / ↺ | Volume + / − | Ctrl+= / Ctrl+- (zoom) | Ctrl+PgDn / Ctrl+PgUp (abas) |
| Clique do encoder | Mudo | Ctrl+0 | Ctrl+S |

Os atalhos usam a posição das teclas. Letras, números, F1–F24, `-` e `=` ficam no mesmo lugar no layout ABNT2; por isso a macro de texto só usa letras, números, espaço e `-`.
