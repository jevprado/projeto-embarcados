# power — `power_task`

- **Prioridade:** 2 (baixa) · **Período:** 1 s
- **Responsabilidade:** contar a inatividade e entrar em *deep sleep* (120 s anunciando sem conexão / 600 s conectado sem uso, configuráveis), acordando pelo **botão do encoder** (ext0, GPIO 4). Antes de dormir, pede à UI para apagar e espera o botão estar solto.
- **Bateria (opcional):** com a opção ligada, lê o GPIO 35 pelo ADC1 com calibração de fábrica, converte 3,3–4,2 V em 0–100 %, avisa abaixo de 15 % (com histerese até 20 %) e repassa ao Battery Service. Desligada, informa 100 % (alimentação USB).
- **Periféricos:** ADC1 canal 7 (GPIO 35) · controlador de sono / RTC IO no GPIO 4.
- **Testes:** T8, T9.
