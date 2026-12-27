# Crackme 02 — Senha ofuscada com XOR fixo

**Técnica:** leitura da lógica de validação + inversão de XOR
**Dificuldade:** iniciante/intermediário

## Alvo
Mesma interface do crackme 01, mas a senha **não** aparece em texto no binário.

## Abordagem
A busca de strings falha de propósito: só as mensagens aparecem, nenhuma senha.
Isso significa que a senha é verificada por lógica, não por comparação direta de
texto. É preciso ler a rotina de validação no decompilador.

No `main` decompilado (Ghidra) aparecem três elementos:

1. Um array de bytes fixos (a "chave"): `16 68 16 6B 09 02 6F 69`.
2. Uma constante de XOR: `0x5B`.
3. Um laço que compara byte a byte: `if ((buf[i] ^ 0x5B) != chave[i]) falhou`.

Para passar, é preciso `buf[i] ^ 0x5B == chave[i]`. Como XOR é reversível
(`a ^ k ^ k = a`), isola-se a entrada: `buf[i] = chave[i] ^ 0x5B`.

Aplicando o XOR a cada byte da chave: `M3M0RY42`.

## Resultado
Senha: `M3M0RY42` → "Acesso liberado!" (exit code 0).

## Lição
XOR é a ofuscação leve mais comum, justamente por ser trivial de aplicar — e
trivial de desfazer para quem lê a lógica. Sempre que houver um laço comparando a
entrada contra bytes fixos, o que transforma a entrada antes da comparação é o
algoritmo a inverter.
